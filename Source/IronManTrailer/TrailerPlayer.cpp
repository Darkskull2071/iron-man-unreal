#include "TrailerPlayer.h"
#include "TrailerGameMode.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Animation/AnimSequence.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Plain base-player greys. No suit colours, no glow.
	const FLinearColor BodyGrey(0.52f, 0.54f, 0.58f);
	const FLinearColor BodyDark(0.34f, 0.36f, 0.40f);
	const FLinearColor BodyLight(0.68f, 0.70f, 0.74f);
	const FLinearColor SkinGrey(0.62f, 0.60f, 0.58f);
}

ATrailerPlayer::ATrailerPlayer()
{
	PrimaryActorTick.bCanEverTick = true;

	Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Capsule"));
	Capsule->InitCapsuleSize(42.0f, 95.0f);
	Capsule->SetCollisionProfileName(TEXT("Pawn"));
	RootComponent = Capsule;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(Capsule);
	SpringArm->TargetArmLength = 560.0f;
	SpringArm->SocketOffset = FVector(0, 45, 85);
	SpringArm->bUsePawnControlRotation = true;
	SpringArm->bDoCollisionTest = true;
	SpringArm->ProbeSize = 16.0f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->FieldOfView = 76.0f;

	BodyRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BodyRoot"));
	BodyRoot->SetupAttachment(Capsule);

	SuitMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("SuitMesh"));
	SuitMesh->SetupAttachment(BodyRoot);
	SuitMesh->SetRelativeLocation(FVector(0, 0, -95));
	SuitMesh->SetRelativeRotation(FRotator(0, -90, 0)); // glTF suit faces +Y, pawn forward is +X
	SuitMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SuitMesh->SetCastShadow(false);
	SuitMesh->SetVisibility(false);

	SuitPose = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("SuitPose"));
	SuitPose->SetupAttachment(BodyRoot);
	SuitPose->SetRelativeLocation(FVector(0, 0, -95));
	SuitPose->SetRelativeRotation(FRotator(0, -90, 0));
	SuitPose->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SuitPose->SetCastShadow(true);
	SuitPose->SetVisibility(false);

	ArmL = CreateDefaultSubobject<USceneComponent>(TEXT("ArmL"));
	ArmL->SetupAttachment(BodyRoot);
	ArmL->SetRelativeLocation(FVector(0, -46, 52));
	ArmR = CreateDefaultSubobject<USceneComponent>(TEXT("ArmR"));
	ArmR->SetupAttachment(BodyRoot);
	ArmR->SetRelativeLocation(FVector(0, 46, 52));
	LegL = CreateDefaultSubobject<USceneComponent>(TEXT("LegL"));
	LegL->SetupAttachment(BodyRoot);
	LegL->SetRelativeLocation(FVector(0, -18, -26));
	LegR = CreateDefaultSubobject<USceneComponent>(TEXT("LegR"));
	LegR->SetupAttachment(BodyRoot);
	LegR->SetRelativeLocation(FVector(0, 18, -26));

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	BaseMaterial = MaterialFinder.Object;

	BuildBody();
}

UStaticMeshComponent* ATrailerPlayer::AddPart(USceneComponent* Parent, const FString& Name,
	UStaticMesh* Mesh, const FVector& Loc, const FVector& SizeCm,
	const FLinearColor& Color, const FRotator& Rot)
{
	UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(FName(*Name));
	Comp->SetupAttachment(Parent);
	Comp->SetRelativeLocation(Loc);
	Comp->SetRelativeRotation(Rot);
	Comp->SetRelativeScale3D(SizeCm / 100.0f);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetCastShadow(true);
	if (Mesh)
	{
		Comp->SetStaticMesh(Mesh);
	}
	// Material applied in BeginPlay (dynamic instances need a live world).
	PartColors.Add(Name, Color);
	return Comp;
}

void ATrailerPlayer::BuildBody()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder"));
	UStaticMesh* Cube = CubeFinder.Object;
	UStaticMesh* Sphere = SphereFinder.Object;
	UStaticMesh* Cyl = CylinderFinder.Object;

	// Neutral grey humanoid: torso, pelvis, head, arms, legs. That's it.
	AddPart(BodyRoot, TEXT("Torso"), Cube, FVector(0, 0, 34), FVector(40, 62, 66), BodyGrey);
	AddPart(BodyRoot, TEXT("Pelvis"), Cube, FVector(0, 0, -14), FVector(38, 52, 30), BodyDark);
	AddPart(BodyRoot, TEXT("Head"), Sphere, FVector(0, 0, 88), FVector(38, 36, 42), SkinGrey);
	AddPart(BodyRoot, TEXT("Neck"), Cyl, FVector(0, 0, 66), FVector(20, 20, 18), SkinGrey);

	for (int32 Side = 0; Side < 2; ++Side)
	{
		USceneComponent* Arm = (Side == 0) ? ArmL.Get() : ArmR.Get();
		USceneComponent* Leg = (Side == 0) ? LegL.Get() : LegR.Get();
		const FString S = (Side == 0) ? TEXT("L") : TEXT("R");
		AddPart(Arm, TEXT("UpperArm") + S, Cyl, FVector(0, 0, -28), FVector(24, 24, 52), BodyGrey);
		AddPart(Arm, TEXT("Forearm") + S, Cyl, FVector(0, 0, -74), FVector(21, 21, 46), SkinGrey);
		AddPart(Arm, TEXT("Hand") + S, Sphere, FVector(0, 0, -102), FVector(22), SkinGrey);
		AddPart(Leg, TEXT("Thigh") + S, Cyl, FVector(0, 0, -30), FVector(30, 30, 56), BodyDark);
		AddPart(Leg, TEXT("Shin") + S, Cyl, FVector(0, 0, -82), FVector(25, 25, 52), BodyDark);
		AddPart(Leg, TEXT("Shoe") + S, Cube, FVector(8, 0, -112), FVector(44, 24, 16), BodyLight);
	}
}

void ATrailerPlayer::BeginPlay()
{
	Super::BeginPlay();

	TArray<UStaticMeshComponent*> Parts;
	GetComponents<UStaticMeshComponent>(Parts);
	TMap<FString, UMaterialInstanceDynamic*> Cache;
	for (UStaticMeshComponent* Comp : Parts)
	{
		const FLinearColor* FoundColor = Comp ? PartColors.Find(Comp->GetName()) : nullptr;
		if (!Comp || !FoundColor)
		{
			continue;
		}
		const FString Key = FoundColor->ToString();
		UMaterialInstanceDynamic** Found = Cache.Find(Key);
		UMaterialInstanceDynamic* MID = Found ? *Found : nullptr;
		if (!MID)
		{
			MID = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			if (MID)
			{
				MID->SetVectorParameterValue(FName("Color"), *FoundColor);
			}
			Cache.Add(Key, MID);
		}
		if (MID)
		{
			Comp->SetMaterial(0, MID);
		}
	}

	SetupSuit();

	// ROG Ally default: start on Low scalability. F2 cycles up.
	ApplyQuality();
}


void ATrailerPlayer::PlaySuitAnim(const FString& Name, float Rate)
{
	if (!bSuitLoaded || CurrentAnim == Name)
	{
		return;
	}
	TObjectPtr<UAnimSequence>* Found = SuitAnims.Find(Name);
	if (Found && *Found)
	{
		SuitMesh->PlayAnimation(*Found, true);
		SuitMesh->SetPlayRate(Rate);
		CurrentAnim = Name;
	}
}

void ATrailerPlayer::SetupSuit()
{
	USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr,
		TEXT("/Game/Suit/mark43_ue5/SkeletalMeshes/mark43_ue5.mark43_ue5"));
	if (!Mesh)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Suit] mark43_ue5 not found, grey fallback"));
		return;
	}
	SuitMesh->SetSkeletalMesh(Mesh);
	SuitMesh->SetVisibility(false); // hidden base-anim source
	SuitPose->SetSkeletalMesh(Mesh);
	SuitPose->SetVisibility(true);
	bSuitLoaded = true;

	// Hide the grey base body parts; suit is the player now.
	TArray<UStaticMeshComponent*> Parts;
	GetComponents<UStaticMeshComponent>(Parts);
	for (UStaticMeshComponent* Comp : Parts)
	{
		if (Comp)
		{
			Comp->SetVisibility(false);
			Comp->SetCastShadow(false);
		}
	}

	// Materials: parent /Game/Suit/M_Suit with texture params, one MID
	// per slot (Clean + Internal + LED, in GLB primitive order).
	UMaterialInterface* Parent = LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Suit/M_Suit.M_Suit"));
	if (Parent)
	{
		struct FSlot { const TCHAR* Base; const TCHAR* Normal; const TCHAR* Rough; const TCHAR* Metal; float MetalVal; };
		const FSlot Slots[] = {
			{ TEXT("mark43_head_arms_BaseColor"), TEXT("mark43_head_arms_Normal"), TEXT("mark43_head_arms_Roughness"), nullptr, 0.32f },
			{ TEXT("mark43_head_arms_internal_BaseColor"), TEXT("mark43_head_arms_internal_Normal"), TEXT("mark43_head_arms_internal_Roughness"), TEXT("mark43_head_arms_internal_Metallic"), 0.42f },
			{ TEXT("mark43_torso_BaseColor"), TEXT("mark43_torso_Normal"), TEXT("mark43_torso_Roughness"), nullptr, 0.32f },
			{ TEXT("mark43_torso_internal_BaseColor"), TEXT("mark43_torso_internal_Normal"), TEXT("mark43_torso_internal_Roughness"), TEXT("mark43_torso_internal_Metallic"), 0.42f },
			{ TEXT("mark43_legs_BaseColor"), TEXT("mark43_legs_Normal"), TEXT("mark43_legs_Roughness"), nullptr, 0.32f },
			{ TEXT("mark43_legs_internal_BaseColor"), TEXT("mark43_legs_internal_Normal"), TEXT("mark43_legs_internal_Roughness"), TEXT("mark43_legs_internal_Metallic"), 0.42f },
		};
		auto LoadTex = [](const TCHAR* Name) -> UTexture2D*
		{
			if (!Name) { return nullptr; }
			return LoadObject<UTexture2D>(nullptr,
				*FString::Printf(TEXT("/Game/Suit/Textures/%s.%s"), Name, Name));
		};
		for (int32 i = 0; i < 6; ++i)
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Parent, this);
			if (!MID) { continue; }
			if (UTexture2D* T = LoadTex(Slots[i].Base)) { MID->SetTextureParameterValue(TEXT("BaseColorTex"), T); }
			if (UTexture2D* T = LoadTex(Slots[i].Normal)) { MID->SetTextureParameterValue(TEXT("NormalTex"), T); }
			if (UTexture2D* T = LoadTex(Slots[i].Rough)) { MID->SetTextureParameterValue(TEXT("RoughnessTex"), T); }
			if (UTexture2D* T = LoadTex(Slots[i].Metal)) { MID->SetTextureParameterValue(TEXT("MetallicTex"), T); }
			MID->SetScalarParameterValue(TEXT("MetallicValue"), Slots[i].MetalVal);
			SuitPose->SetMaterial(i, MID);
		}
		// LED slot (eyes / arc reactor): emissive cyan-white.
		UMaterialInstanceDynamic* Led = UMaterialInstanceDynamic::Create(Parent, this);
		if (Led)
		{
			Led->SetVectorParameterValue(TEXT("EmissiveColor"),
				FLinearColor(0.65f, 0.9f, 1.0f));
			Led->SetScalarParameterValue(TEXT("EmissiveStrength"), 10.0f); // v0.1.3 reactor/eyes
			SuitPose->SetMaterial(6, Led);
		}
	}

	SetupThrusters(Parent);

	// Animations (single-node playback, switched by movement state).
	const TCHAR* AnimNames[] = {
		TEXT("MM_Idle2"), TEXT("MM_Walk_Fwd"), TEXT("MM_Run_Fwd"),
		TEXT("MM_Jump"), TEXT("MM_Fall_Loop"),
		TEXT("A_Flight_Idle_A"), TEXT("A_Flight_FastMove_A"),
	};
	for (const TCHAR* Name : AnimNames)
	{
		UAnimSequence* Anim = LoadObject<UAnimSequence>(nullptr,
			*FString::Printf(TEXT("/Game/Suit/Animations/%s/SkeletalMeshes/%s_Anim.%s_Anim"), Name, Name, Name));
		if (Anim)
		{
			SuitAnims.Add(Name, Anim);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[Suit] loaded, %d anims"), SuitAnims.Num());
	PlaySuitAnim(TEXT("MM_Idle2"));
}

void ATrailerPlayer::ApplyQuality()
{
	ATrailerGameMode* GM = Cast<ATrailerGameMode>(GetWorld()->GetAuthGameMode());
	// Lumen / VSM stay off in every tier (project settings). Tiers move
	// shadow resolution, view distance, fog grid and screen percentage.
	if (QualityTier == 0)
	{
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.MotionBlurQuality 0"));
		// Upscaling (v0.1.1): FSR plugin is not in this UE 5.9 install
		// (AMD FidelityFX plugin is a separate download), so use TSR
		// with the quality-tier screen percentage. FSR CVars are set
		// too so they take effect if the plugin is added later.
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.AntiAliasingMethod 4"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.TSR.History.ScreenPercentage 200"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.FidelityFX.FSR3.Enabled 1"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.FidelityFX.FSR3.QualityMode 2"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.ShadowQuality 1"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.PostProcessQuality 1"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.EffectsQuality 1"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.ViewDistanceQuality 1"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.VolumetricFog.GridSizeZ 24"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.ScreenPercentage 67"));
		if (GM) { GM->QualityLabel = TEXT("Low (F2 to change)"); GM->SetChunkRadius(1); }
	}
	else if (QualityTier == 1)
	{
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.ShadowQuality 2"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.PostProcessQuality 2"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.EffectsQuality 2"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.ViewDistanceQuality 2"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.VolumetricFog.GridSizeZ 64"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.ScreenPercentage 90"));
		if (GM) { GM->QualityLabel = TEXT("Medium (F2 to change)"); GM->SetChunkRadius(2); }
	}
	else
	{
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.ShadowQuality 3"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.PostProcessQuality 3"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.EffectsQuality 3"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.ViewDistanceQuality 3"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.VolumetricFog.GridSizeZ 96"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.ScreenPercentage 100"));
		if (GM) { GM->QualityLabel = TEXT("High (F2 to change)"); GM->SetChunkRadius(2); }
	}
}

void ATrailerPlayer::CycleQuality()
{
	QualityTier = (QualityTier + 1) % 3;
	ApplyQuality();
}

void ATrailerPlayer::UpdatePose(float DeltaSeconds, float RightInput)
{
	const float Speed = Velocity.Size2D();
	const bool bMoving = Speed > 60.0f;
	if (!bFlying && bGrounded && bMoving)
	{
		WalkPhase += DeltaSeconds * Speed * 0.022f;
	}
	const float Swing = (!bFlying && bGrounded && bMoving)
		? FMath::Sin(WalkPhase) * 34.0f : 0.0f;

	// Body: slight lean when sprinting / flying fast, bank on strafe.
	float TargetPitch = 0.0f;
	if (bFlying && Velocity.Size() > 900.0f)
	{
		TargetPitch = -42.0f;
	}
	else if (!bFlying && Speed > 700.0f)
	{
		TargetPitch = -4.0f; // v0.1.2: was -10, suit leaned oddly
	}
	const FRotator Current = BodyRoot->GetRelativeRotation();
	BodyRoot->SetRelativeRotation(FRotator(
		FMath::FInterpTo(Current.Pitch, TargetPitch, DeltaSeconds, 4.5f),
		FMath::FixedTurn(Current.Yaw, BodyYaw, DeltaSeconds * 540.0f),
		FMath::FInterpTo(Current.Roll, -RightInput * (bFlying ? 22.0f : 6.0f),
			DeltaSeconds, 5.0f)));

	// Arms swing opposite the legs walking; trail back in fast flight.
	const float ArmBase = (bFlying && Velocity.Size() > 900.0f) ? 38.0f : 4.0f;
	ArmL->SetRelativeRotation(FRotator(ArmBase - Swing * 0.8f, 0, -6));
	ArmR->SetRelativeRotation(FRotator(ArmBase + Swing * 0.8f, 0, 6));
	LegL->SetRelativeRotation(FRotator(bFlying ? 6.0f : Swing, 0, 0));
	LegR->SetRelativeRotation(FRotator(bFlying ? -4.0f : -Swing, 0, 0));

	if (bSuitLoaded)
	{
		if (bFlying)
		{
			// Procedural flight pose over idle base (extracted flight
			// anims had limp trailing arms).
			PlaySuitAnim(TEXT("MM_Idle2"));
		}
		else if (!bGrounded)
		{
			PlaySuitAnim(Velocity.Z > 120.0f ? TEXT("MM_Jump") : TEXT("MM_Fall_Loop"));
		}
		else
		{
			// v0.1.2 brand-new procedural gait drives walk/run;
			// extracted MM_Walk_Fwd/MM_Run_Fwd retired (lean+slide).
			PlaySuitAnim(TEXT("MM_Idle2"));
		}
	}
}

void ATrailerPlayer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	APlayerController* PC = Cast<APlayerController>(GetController());
	ATrailerGameMode* GM = Cast<ATrailerGameMode>(GetWorld()->GetAuthGameMode());
	if (!PC || !GM)
	{
		return;
	}
	DodgeCooldown = FMath::Max(0.0f, DodgeCooldown - DeltaSeconds);

	// Look: mouse + right stick.
	float MouseX = 0.0f, MouseY = 0.0f;
	PC->GetInputMouseDelta(MouseX, MouseY);
	AddControllerYawInput(MouseX * 0.85f);
	AddControllerPitchInput(-MouseY * 0.85f);
	const float PadLookX = PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX);
	const float PadLookY = PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
	if (FMath::Abs(PadLookX) > 0.15f) AddControllerYawInput(PadLookX * DeltaSeconds * 110.0f);
	if (FMath::Abs(PadLookY) > 0.15f) AddControllerPitchInput(-PadLookY * DeltaSeconds * 90.0f);

	const FRotator Control = GetControlRotation();
	// Orbit camera (v0.1.1): actor does not follow camera yaw; suit
	// turns toward movement direction so mouse/right-stick can orbit
	// around and see the front/sides of the suit.
	const FVector AimDir = Control.Vector();
	const FVector ForwardYaw = FRotator(0, Control.Yaw, 0).Vector();
	const FVector RightYaw = FRotationMatrix(FRotator(0, Control.Yaw, 0)).GetUnitAxis(EAxis::Y);

	// One-shot keys.
	const bool bQualityKey = PC->IsInputKeyDown(EKeys::F2);
	if (bQualityKey && !bPrevQuality) CycleQuality();
	bPrevQuality = bQualityKey;

	const bool bRestartKey = PC->IsInputKeyDown(EKeys::R);
	if (bRestartKey && !bPrevRestart)
	{
		UGameplayStatics::OpenLevel(this, FName("Entry"));
	}
	bPrevRestart = bRestartKey;

	const bool bUpdateKey = PC->IsInputKeyDown(EKeys::U);
	if (bUpdateKey && !bPrevUpdate) GM->OnUpdateKey();
	bPrevUpdate = bUpdateKey;

	const bool bMuteKey = PC->IsInputKeyDown(EKeys::M);
	if (bMuteKey && !bPrevMute) GM->bMuted = !GM->bMuted;
	bPrevMute = bMuteKey;
	if (PC->WasInputKeyJustPressed(EKeys::B)) GM->SetDayNight(false);
	if (PC->WasInputKeyJustPressed(EKeys::N)) GM->SetDayNight(true);
	LandingTimer = FMath::Max(0.0f, LandingTimer - DeltaSeconds);

	// v0.1.3 old-game scheme (PleaseFridayUseThis tutorial):
	// Space jump; Space again in air = flight mode; Space again
	// in flight cancels. F / pad top stays as fallback toggle.
	const bool bJumpKey = PC->IsInputKeyDown(EKeys::SpaceBar)
		|| PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom);
	const bool bJumpPressed = bJumpKey && !bPrevJump;
	bPrevJump = bJumpKey;
	if (bJumpPressed && !bGrounded)
	{
		bFlying = !bFlying;
		if (bFlying && Velocity.Z < 200.0f) Velocity.Z = 420.0f;
		GM->PlaySfx(2);
	}
	const bool bFlyKey = PC->IsInputKeyDown(EKeys::F)
		|| PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Top);
	if (bFlyKey && !bPrevFlyToggle)
	{
		bFlying = !bFlying;
		if (bFlying && Velocity.Z < 300.0f) Velocity.Z = 620.0f;
		GM->PlaySfx(2);
	}
	bPrevFlyToggle = bFlyKey;
	// Flight type 1/2 (old game: 5 types) cycles speed/accel scale.
	if (bFlying && PC->WasInputKeyJustPressed(EKeys::One))
		FlightType = FlightType <= 1 ? 5 : FlightType - 1;
	if (bFlying && PC->WasInputKeyJustPressed(EKeys::Two))
		FlightType = FlightType >= 5 ? 1 : FlightType + 1;

	// Movement input.
	float Forward = 0.0f, Right = 0.0f, Up = 0.0f;
	if (PC->IsInputKeyDown(EKeys::W) || PC->IsInputKeyDown(EKeys::Up)) Forward += 1.0f;
	if (PC->IsInputKeyDown(EKeys::S) || PC->IsInputKeyDown(EKeys::Down)) Forward -= 1.0f;
	if (PC->IsInputKeyDown(EKeys::D) || PC->IsInputKeyDown(EKeys::Right)) Right += 1.0f;
	if (PC->IsInputKeyDown(EKeys::A) || PC->IsInputKeyDown(EKeys::Left)) Right -= 1.0f;
	const float PadX = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
	const float PadY = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
	if (FMath::Abs(PadY) > 0.15f) Forward += PadY;
	if (FMath::Abs(PadX) > 0.15f) Right += PadX;
	if (!bFlying && bJumpKey) Up += 1.0f; // jump handled on ground
	if (bFlying && PC->IsInputKeyDown(EKeys::E)) Up += 1.0f;
	if (PC->IsInputKeyDown(EKeys::LeftControl)
		|| PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Right)) Up -= 1.0f;
	// C is old-game Dodge (below), no longer descend.

	// Old game: LShift/RB in flight = Fast Flight (auto camera dir).
	// On ground Shift still sprints. LT is Aiming, not sprint.
	const bool bFastKey = PC->IsInputKeyDown(EKeys::LeftShift)
		|| PC->IsInputKeyDown(EKeys::Gamepad_RightShoulder);
	const bool bSprint = !bFlying && bFastKey;
	bFastFlight = bFlying && bFastKey;
	bAiming = bFlying && (PC->IsInputKeyDown(EKeys::RightMouseButton)
		|| PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTrigger) > 0.35f);
	const bool bBrake = PC->IsInputKeyDown(EKeys::X)
		|| PC->IsInputKeyDown(EKeys::Gamepad_LeftThumbstick);

	// Dodge / dash burst (exploration movement, no suit effects).
	const bool bDodgeKey = PC->IsInputKeyDown(EKeys::C)
		|| PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Right)
		|| PC->IsInputKeyDown(EKeys::LeftAlt);
	if (bDodgeKey && !bPrevDodge && DodgeCooldown <= 0.0f
		&& (!bFlying || bFastFlight || PC->IsInputKeyDown(EKeys::LeftAlt)))
	{
		// Old game: dodge toward camera facing; no input = upward.
		FVector DodgeDir;
		if (bFlying && FMath::Abs(Right) < 0.1f && FMath::Abs(Forward) < 0.1f)
			DodgeDir = FVector::UpVector;
		else if (FMath::Abs(Right) > 0.1f)
			DodgeDir = RightYaw * FMath::Sign(Right);
		else
			DodgeDir = bFlying ? AimDir : ForwardYaw;
		Velocity += DodgeDir.GetSafeNormal() * (bFlying ? 2100.0f : 1250.0f);
		DodgeCooldown = 0.9f;
		GM->PlaySfx(2);
	}
	bPrevDodge = bDodgeKey;

	if (bFlying)
	{
		// Old-game flight: move in camera direction. Normal flight
		// steers with WASD relative to camera; Fast Flight (Shift)
		// auto-flies camera direction with no movement input needed;
		// Aiming (RMB) slows to a hover-aim, suit faces camera dir.
		const float TypeScale = 0.55f + 0.22f * FlightType; // 0.77..1.65
		const float MaxSpeed = (bFastFlight ? 5600.0f : (bAiming ? 1100.0f : 2300.0f)) * TypeScale;
		const float Accel = (bFastFlight ? 6800.0f : 3800.0f) * TypeScale;
		FVector Wish;
		if (bFastFlight)
		{
			Wish = AimDir + RightYaw * Right * 0.35f;
		}
		else if (bAiming)
		{
			Wish = ForwardYaw * Forward + RightYaw * Right + FVector::UpVector * Up;
		}
		else
		{
			Wish = AimDir * Forward + RightYaw * Right + FVector::UpVector * Up * 0.7f;
			if (Forward < -0.1f) Wish = -ForwardYaw + RightYaw * Right;
		}
		if (!Wish.IsNearlyZero())
		{
			Velocity += Wish.GetSafeNormal() * Accel * DeltaSeconds;
		}
		const float Damp = bBrake ? 6.5f : (Wish.IsNearlyZero() ? 2.4f : 0.35f);
		Velocity = FMath::VInterpTo(Velocity, FVector::ZeroVector, DeltaSeconds, Damp);
		if (Velocity.Size() > MaxSpeed)
		{
			Velocity = Velocity.GetSafeNormal() * MaxSpeed;
		}
	}
	else
	{
		// Ground: walk / sprint, gravity, jump.
		const float WalkSpeed = bSprint ? 900.0f : 540.0f;
		// Old-game takeoff: forward + look up + hold fast flight.
		if (bGrounded && Forward > 0.1f && Control.Pitch > 18.0f
			&& PC->IsInputKeyDown(EKeys::LeftShift))
		{
			bFlying = true; bFastFlight = true;
			Velocity = AimDir * 1500.0f + FVector::UpVector * 500.0f;
			bGrounded = false; GM->PlaySfx(2);
		}
		const FVector Wish = ForwardYaw * Forward + RightYaw * Right;
		FVector Horizontal(Velocity.X, Velocity.Y, 0);
		Horizontal = FMath::VInterpTo(Horizontal,
			Wish.IsNearlyZero() ? FVector::ZeroVector
				: Wish.GetSafeNormal() * FMath::Min(WalkSpeed, Wish.Size() * WalkSpeed),
			DeltaSeconds, bGrounded ? 10.0f : 1.6f);
		Velocity.X = Horizontal.X;
		Velocity.Y = Horizontal.Y;
		Velocity.Z -= 2400.0f * DeltaSeconds;
		if (bGrounded && Up > 0.0f)
		{
			Velocity.Z = 860.0f;
			bGrounded = false;
			GM->PlaySfx(0);
		}
	}

	// Move with sweep collision; slide along whatever we hit.
	// v0.1.2: substep so fast flight cannot tunnel through thin
	// storefronts/awnings (was clipping through at 76 km/h).
	const bool bWasGrounded = bGrounded;
	const float FallSpeed = Velocity.Z;
	const FVector Delta = Velocity * DeltaSeconds;
	const int32 Steps = FMath::Clamp(
		FMath::CeilToInt(Delta.Size() / 35.0f), 1, 10);
	bGrounded = false;
	for (int32 Step = 0; Step < Steps; ++Step)
	{
		FHitResult Hit;
		const FVector Sub = Velocity * DeltaSeconds / Steps;
		SetActorLocation(GetActorLocation() + Sub, true, &Hit);
		if (Hit.bBlockingHit)
		{
			const FVector Normal = Hit.Normal;
			Velocity -= Normal * FVector::DotProduct(Velocity, Normal);
			if (Normal.Z > 0.65f)
			{
				bGrounded = true;
				if (!bWasGrounded && FallSpeed < -700.0f)
				{
					GM->PlaySfx(1); // landing thud
				}
				// Old game: land by hitting ground while facing down.
				if (bFlying && bFastFlight && Velocity.Size() > 1400.0f)
				{
					// Superhero landing: hit ground in fast flight.
					bFlying = false; bFastFlight = false; bAiming = false;
					Velocity = FVector::ZeroVector; LandingTimer = 0.85f;
					GM->PlaySfx(1);
				}
				else if (bFlying && (AimDir.Z < -0.35f || Up < -0.1f)
					&& Velocity.Size() < 1400.0f)
				{
					bFlying = false; bFastFlight = false; bAiming = false;
				}
			}
			const FVector Slide = (Sub - Normal * FVector::DotProduct(Sub, Normal))
				* (1.0f - Hit.Time);
			if (!Slide.IsNearlyZero())
			{
				SetActorLocation(GetActorLocation() + Slide, true);
			}
		}
	}

	// Endless city: no X/Y bounds, only floor and ceiling.
	FVector Loc = GetActorLocation();
	Loc.Z = FMath::Clamp(Loc.Z, 105.0f, ATrailerGameMode::CityCeiling);
	SetActorLocation(Loc);

	// Camera pulls back a little at flight speed.
	const float TargetArm = bAiming ? 380.0f : ((bFlying && Velocity.Size() > 2600.0f) ? 820.0f : 560.0f);
	SpringArm->TargetArmLength = FMath::FInterpTo(
		SpringArm->TargetArmLength, TargetArm, DeltaSeconds, 3.0f);
	Camera->FieldOfView = FMath::FInterpTo(Camera->FieldOfView,
		bFastFlight ? 86.0f : (bAiming ? 68.0f : 76.0f), DeltaSeconds, 3.0f);

	// Suit faces horizontal movement direction (orbit camera).
	{
		if (bAiming || bFastFlight)
		{
			BodyYaw = Control.Yaw; // old game: faces camera direction
		}
		else
		{
			const FVector FlatVel(Velocity.X, Velocity.Y, 0);
			if (FlatVel.SizeSquared() > 400.0f)
			{
				BodyYaw = FlatVel.Rotation().Yaw;
			}
		}
	}
	UpdatePose(DeltaSeconds, Right);
	ApplyProceduralPose(DeltaSeconds);
}

// ------------------------------------------------------------------
// v0.1.2 brand-new procedural animation system.
// Research basis (web/YouTube): distance-driven gait phase so feet
// cannot skate, duty-factor stance/swing, pelvis bob at 2x step
// frequency, sway/roll toward the stance leg, counter-phase arm
// swing, rectified knee bend, chest counter-rotation. PoseableMesh
// is the only component with runtime bone setters; the hidden
// SuitMesh plays the base anim (idle/air), we copy its pose, then
// apply gait/flight deltas parent-before-children in component
// space. Suit mesh local space: forward +Y, side +X, up +Z, so
// pitch motions rotate about X (hip flex +, knee bend -, elbow
// flex +, spine lean -), roll about Y, yaw about Z.
// ------------------------------------------------------------------

void ATrailerPlayer::RotateBone(const FName& Bone, const FVector& Axis, float Degrees)
{
	if (FMath::Abs(Degrees) < 0.01f)
	{
		return;
	}
	FTransform TM = SuitPose->GetBoneTransformByName(Bone, EBoneSpaces::ComponentSpace);
	const FQuat Delta(Axis, FMath::DegreesToRadians(Degrees));
	TM.SetRotation((Delta * TM.GetRotation()).GetNormalized());
	SuitPose->SetBoneTransformByName(Bone, TM, EBoneSpaces::ComponentSpace);
}

void ATrailerPlayer::SetupThrusters(UMaterialInterface* Parent)
{
	if (!Parent)
	{
		return;
	}
	UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr,
		TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	const FName Bones[] = { TEXT("hand_l"), TEXT("hand_r"), TEXT("foot_l"), TEXT("foot_r") };
	for (int32 i = 0; i < 4; ++i)
	{
		const bool bHand = i < 2;
		UStaticMeshComponent* Glow = NewObject<UStaticMeshComponent>(this);
		Glow->SetStaticMesh(SphereMesh);
		Glow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Glow->SetCastShadow(false);
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Parent, this);
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("EmissiveColor"),
				FLinearColor(0.55f, 0.85f, 1.0f));
			MID->SetScalarParameterValue(TEXT("EmissiveStrength"), 8.0f);
			Glow->SetMaterial(0, MID);
		}
		AddInstanceComponent(Glow);
		Glow->AttachToComponent(SuitPose,
			FAttachmentTransformRules::SnapToTargetNotIncludingScale, Bones[i]);
		Glow->SetRelativeLocation(bHand ? FVector(0, 6, -4) : FVector(0, -4, -8));
		Glow->SetRelativeScale3D(FVector(0.001f));
		Glow->RegisterComponent();
		ThrusterGlows.Add(Glow);

		UPointLightComponent* Light = NewObject<UPointLightComponent>(this);
		Light->SetCastShadows(false);
		Light->SetIntensity(0.0f);
		Light->SetAttenuationRadius(420.0f);
		Light->SetLightColor(FLinearColor(0.55f, 0.82f, 1.0f));
		AddInstanceComponent(Light);
		Light->AttachToComponent(SuitPose,
			FAttachmentTransformRules::SnapToTargetNotIncludingScale, Bones[i]);
		Light->RegisterComponent();
		ThrusterLights.Add(Light);
	}
	// Arc reactor glow disc on chest front (pawn forward +X),
	// guarantees reactor reads even if LED slot mapping is off.
	{
		UStaticMeshComponent* Reactor = NewObject<UStaticMeshComponent>(this);
		Reactor->SetStaticMesh(SphereMesh);
		Reactor->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Reactor->SetCastShadow(false);
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(Parent, this);
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("EmissiveColor"), FLinearColor(0.75f, 0.93f, 1.0f));
			MID->SetScalarParameterValue(TEXT("EmissiveStrength"), 12.0f);
			Reactor->SetMaterial(0, MID);
		}
		AddInstanceComponent(Reactor);
		Reactor->AttachToComponent(BodyRoot, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		Reactor->SetRelativeLocation(FVector(-21.0f, 0.0f, 48.0f));
		Reactor->SetRelativeScale3D(FVector(0.035f, 0.085f, 0.085f));
		Reactor->RegisterComponent();
		UPointLightComponent* RLight = NewObject<UPointLightComponent>(this);
		RLight->SetCastShadows(false);
		RLight->SetIntensity(260.0f);
		RLight->SetAttenuationRadius(260.0f);
		RLight->SetLightColor(FLinearColor(0.65f, 0.88f, 1.0f));
		AddInstanceComponent(RLight);
		RLight->AttachToComponent(BodyRoot, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		RLight->SetRelativeLocation(FVector(-34.0f, 0.0f, 48.0f));
		RLight->RegisterComponent();
	}
}

void ATrailerPlayer::ApplyProceduralPose(float DeltaSeconds)
{
	if (!bSuitLoaded)
	{
		return;
	}
	SuitPose->CopyPoseFromSkeletalComponent(SuitMesh);
	// v0.1.3 corrective pose (Tucker photo: feet splayed ~90deg,
	// chest twisted in base idle). Toe-forward foot yaw correction
	// always applied; spine counter-yaw straightens the chest.
	RotateBone(TEXT("foot_l"), FVector(0, 0, 1), 38.0f);
	RotateBone(TEXT("foot_r"), FVector(0, 0, 1), -38.0f);
	RotateBone(TEXT("ball_l"), FVector(0, 0, 1), 12.0f);
	RotateBone(TEXT("ball_r"), FVector(0, 0, 1), -12.0f);
	RotateBone(TEXT("spine_02"), FVector(0, 0, 1), -6.0f);
	RotateBone(TEXT("spine_03"), FVector(0, 0, 1), -6.0f);

	const float Speed = Velocity.Size2D();
	const float FlySpeed = Velocity.Size();
	const bool bGroundGait = !bFlying && bGrounded && Speed > 40.0f;
	GaitBlend = FMath::FInterpTo(GaitBlend, bGroundGait ? 1.0f : 0.0f,
		DeltaSeconds, 7.0f);
	FlightBlend = FMath::FInterpTo(FlightBlend, bFlying ? 1.0f : 0.0f,
		DeltaSeconds, 4.0f);

	// Thruster glow/lights: on in flight, brighter with speed.
	const float Thrust = FlightBlend * FMath::Clamp(0.45f + FlySpeed / 2600.0f, 0.45f, 1.6f);
	for (int32 i = 0; i < ThrusterGlows.Num(); ++i)
	{
		const float Base = (i < 2) ? 0.07f : 0.10f;
		ThrusterGlows[i]->SetRelativeScale3D(FVector(FMath::Max(Thrust * Base, 0.001f)));
	}
	for (UPointLightComponent* Light : ThrusterLights)
	{
		Light->SetIntensity(Thrust * 1400.0f);
	}

	if (GaitBlend > 0.01f && !bFlying)
	{
		// Distance-driven phase: stride grows with speed, cadence
		// follows, so stance feet track the ground instead of skating.
		const float RunAlpha = FMath::Clamp((Speed - 560.0f) / 340.0f, 0.0f, 1.0f);
		const float Stride = FMath::Lerp(300.0f, 470.0f, RunAlpha); // cm per cycle
		if (bGroundGait)
		{
			GaitPhase += Speed * DeltaSeconds / Stride;
		}
		const float Phi = GaitPhase * 2.0f * PI;
		const float A = GaitBlend;
		const float HipAmp = FMath::Lerp(22.0f, 34.0f, RunAlpha) * A;
		const float KneeAmp = FMath::Lerp(44.0f, 70.0f, RunAlpha) * A;
		const float ArmAmp = FMath::Lerp(24.0f, 42.0f, RunAlpha) * A;

		// Pelvis: bob 2x step freq, sway+roll toward stance leg,
		// yaw with the stride, heavy-suit lumber.
		{
			FTransform TM = SuitPose->GetBoneTransformByName(
				TEXT("pelvis"), EBoneSpaces::ComponentSpace);
			FVector Loc = TM.GetLocation();
			Loc.Z -= (0.5f - 0.5f * FMath::Cos(2.0f * Phi))
				* FMath::Lerp(4.5f, 7.0f, RunAlpha) * A;
			Loc.X += FMath::Cos(Phi) * 3.2f * A;
			TM.SetLocation(Loc);
			SuitPose->SetBoneTransformByName(TEXT("pelvis"), TM,
				EBoneSpaces::ComponentSpace);
		}
		RotateBone(TEXT("pelvis"), FVector(0, 1, 0), FMath::Cos(Phi) * 3.0f * A);
		RotateBone(TEXT("pelvis"), FVector(0, 0, 1), FMath::Sin(Phi) * 3.0f * A);

		// Spine: slight forward lean (authored, no lateral lean),
		// chest counter-rotates against pelvis.
		const float Lean = FMath::Lerp(3.5f, 9.0f, RunAlpha) * A;
		RotateBone(TEXT("spine_01"), FVector(1, 0, 0), -Lean * 0.4f);
		RotateBone(TEXT("spine_02"), FVector(1, 0, 0), -Lean * 0.35f);
		RotateBone(TEXT("spine_02"), FVector(0, 0, 1), -FMath::Sin(Phi) * 2.0f * A);
		RotateBone(TEXT("spine_03"), FVector(1, 0, 0), -Lean * 0.25f);
		RotateBone(TEXT("neck"), FVector(1, 0, 0), Lean * 0.55f); // head stays level
		RotateBone(TEXT("head"), FVector(1, 0, 0), Lean * 0.3f);

		// Legs: hip swing sin, knee rectified bend peaking in swing,
		// ankle compensates so the boot stays flat-ish in stance.
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const float P = Phi + (Side == 0 ? 0.0f : PI);
			const FString S = (Side == 0) ? TEXT("_l") : TEXT("_r");
			RotateBone(FName(*("thigh" + S)), FVector(1, 0, 0),
				FMath::Sin(P) * HipAmp);
			const float Knee = KneeAmp
				* FMath::Max(0.0f, FMath::Sin(P - PI * 0.55f));
			RotateBone(FName(*("calf" + S)), FVector(1, 0, 0), -Knee);
			RotateBone(FName(*("foot" + S)), FVector(1, 0, 0),
				-FMath::Sin(P) * HipAmp * 0.55f + Knee * 0.35f);
		}

		// Arms counter-phase to same-side leg, elbows flexed,
		// slight abduction for armor clearance.
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const float P = Phi + (Side == 0 ? PI : 0.0f);
			const FString S = (Side == 0) ? TEXT("_l") : TEXT("_r");
			const float Out = (Side == 0 ? -1.0f : 1.0f);
			RotateBone(FName(*("upperarm" + S)), FVector(1, 0, 0),
				FMath::Sin(P) * ArmAmp);
			RotateBone(FName(*("upperarm" + S)), FVector(0, 1, 0),
				Out * -3.0f * A);
			RotateBone(FName(*("lowerarm" + S)), FVector(1, 0, 0),
				(16.0f + 14.0f * FMath::Max(0.0f, FMath::Sin(P))) * A
				+ RunAlpha * 22.0f * A);
		}
	}

	if (LandingTimer > 0.0f)
	{
		// Superhero landing crouch: one knee down, fist to ground.
		const float L = FMath::Sin(FMath::Clamp(LandingTimer / 0.85f, 0.0f, 1.0f) * PI);
		RotateBone(TEXT("thigh_l"), FVector(1, 0, 0), 62.0f * L);
		RotateBone(TEXT("calf_l"), FVector(1, 0, 0), -78.0f * L);
		RotateBone(TEXT("thigh_r"), FVector(1, 0, 0), -38.0f * L);
		RotateBone(TEXT("calf_r"), FVector(1, 0, 0), -88.0f * L);
		RotateBone(TEXT("spine_02"), FVector(1, 0, 0), -26.0f * L);
		RotateBone(TEXT("upperarm_r"), FVector(1, 0, 0), 58.0f * L);
		RotateBone(TEXT("upperarm_l"), FVector(1, 0, 0), -34.0f * L);
		RotateBone(TEXT("head"), FVector(1, 0, 0), 14.0f * L);
	}
	if (FlightBlend > 0.01f)
	{
		// Flight pose: fast = arms swept back along the body, legs
		// straight together, head up. Hover = arms out/down in the
		// classic repulsor hover, knees soft.
		const float Fast = FMath::Clamp((FlySpeed - 700.0f) / 1600.0f, 0.0f, 1.0f);
		const float F = FlightBlend;
		for (int32 Side = 0; Side < 2; ++Side)
		{
			const FString S = (Side == 0) ? TEXT("_l") : TEXT("_r");
			const float Out = (Side == 0 ? -1.0f : 1.0f);
			RotateBone(FName(*("upperarm" + S)), FVector(1, 0, 0),
				FMath::Lerp(-18.0f, -58.0f, Fast) * F);
			RotateBone(FName(*("upperarm" + S)), FVector(0, 1, 0),
				Out * FMath::Lerp(26.0f, 6.0f, Fast) * F);
			RotateBone(FName(*("lowerarm" + S)), FVector(1, 0, 0),
				FMath::Lerp(24.0f, 6.0f, Fast) * F);
			RotateBone(FName(*("thigh" + S)), FVector(1, 0, 0),
				FMath::Lerp(10.0f, 2.0f, Fast) * F);
			RotateBone(FName(*("thigh" + S)), FVector(0, 1, 0),
				-Out * 4.0f * Fast * F);
			RotateBone(FName(*("calf" + S)), FVector(1, 0, 0),
				-FMath::Lerp(20.0f, 3.0f, Fast) * F);
			RotateBone(FName(*("foot" + S)), FVector(1, 0, 0),
				-28.0f * Fast * F); // toes pointed
		}
		RotateBone(TEXT("spine_02"), FVector(1, 0, 0), 10.0f * Fast * F);
		RotateBone(TEXT("neck"), FVector(1, 0, 0), 16.0f * Fast * F);
		RotateBone(TEXT("head"), FVector(1, 0, 0), 10.0f * Fast * F);
	}
}
