#include "TrailerPlayer.h"
#include "TrailerGameMode.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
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
	SuitMesh->SetCastShadow(true);
	SuitMesh->SetVisibility(false);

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
	SuitMesh->SetVisibility(true);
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
			{ TEXT("mark43_head_arms_BaseColor"), TEXT("mark43_head_arms_Normal"), TEXT("mark43_head_arms_Roughness"), nullptr, 0.85f },
			{ TEXT("mark43_head_arms_internal_BaseColor"), TEXT("mark43_head_arms_internal_Normal"), TEXT("mark43_head_arms_internal_Roughness"), TEXT("mark43_head_arms_internal_Metallic"), 0.9f },
			{ TEXT("mark43_torso_BaseColor"), TEXT("mark43_torso_Normal"), TEXT("mark43_torso_Roughness"), nullptr, 0.85f },
			{ TEXT("mark43_torso_internal_BaseColor"), TEXT("mark43_torso_internal_Normal"), TEXT("mark43_torso_internal_Roughness"), TEXT("mark43_torso_internal_Metallic"), 0.9f },
			{ TEXT("mark43_legs_BaseColor"), TEXT("mark43_legs_Normal"), TEXT("mark43_legs_Roughness"), nullptr, 0.85f },
			{ TEXT("mark43_legs_internal_BaseColor"), TEXT("mark43_legs_internal_Normal"), TEXT("mark43_legs_internal_Roughness"), TEXT("mark43_legs_internal_Metallic"), 0.9f },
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
			SuitMesh->SetMaterial(i, MID);
		}
		// LED slot (eyes / arc reactor): emissive cyan-white.
		UMaterialInstanceDynamic* Led = UMaterialInstanceDynamic::Create(Parent, this);
		if (Led)
		{
			Led->SetVectorParameterValue(TEXT("EmissiveColor"),
				FLinearColor(0.65f, 0.9f, 1.0f));
			Led->SetScalarParameterValue(TEXT("EmissiveStrength"), 6.0f);
			SuitMesh->SetMaterial(6, Led);
		}
	}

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
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.VolumetricFog.GridSizeZ 32"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.ScreenPercentage 75"));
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
		TargetPitch = -10.0f;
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
			PlaySuitAnim(Velocity.Size() > 1400.0f
				? TEXT("A_Flight_FastMove_A") : TEXT("A_Flight_Idle_A"));
		}
		else if (!bGrounded)
		{
			PlaySuitAnim(Velocity.Z > 120.0f ? TEXT("MM_Jump") : TEXT("MM_Fall_Loop"));
		}
		else if (Speed > 700.0f)
		{
			PlaySuitAnim(TEXT("MM_Run_Fwd"));
		}
		else if (bMoving)
		{
			PlaySuitAnim(TEXT("MM_Walk_Fwd"));
		}
		else
		{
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

	const bool bFlyKey = PC->IsInputKeyDown(EKeys::F)
		|| PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Top);
	if (bFlyKey && !bPrevFlyToggle)
	{
		bFlying = !bFlying;
		if (bFlying && Velocity.Z < 300.0f)
		{
			Velocity.Z = 620.0f; // hop into flight
		}
		GM->PlaySfx(2);
	}
	bPrevFlyToggle = bFlyKey;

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
	if (PC->IsInputKeyDown(EKeys::SpaceBar)
		|| PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom)) Up += 1.0f;
	if (PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::C)
		|| PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Right)) Up -= 1.0f;

	const bool bSprint = PC->IsInputKeyDown(EKeys::LeftShift)
		|| PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTrigger) > 0.35f;
	const bool bBrake = PC->IsInputKeyDown(EKeys::X)
		|| PC->IsInputKeyDown(EKeys::Gamepad_LeftThumbstick);

	// Dodge / dash burst (exploration movement, no suit effects).
	const bool bDodgeKey = PC->IsInputKeyDown(EKeys::LeftAlt)
		|| PC->IsInputKeyDown(EKeys::Gamepad_RightThumbstick);
	if (bDodgeKey && !bPrevDodge && DodgeCooldown <= 0.0f)
	{
		const FVector DodgeDir = (FMath::Abs(Right) > 0.1f)
			? RightYaw * FMath::Sign(Right) : ForwardYaw;
		Velocity += DodgeDir * (bFlying ? 1900.0f : 1250.0f);
		DodgeCooldown = 0.9f;
		GM->PlaySfx(2);
	}
	bPrevDodge = bDodgeKey;

	if (bFlying)
	{
		// Simple exploration flight: hover damping, Shift = fast.
		const float MaxSpeed = bSprint ? 5200.0f : 2100.0f;
		const float Accel = bSprint ? 6200.0f : 3600.0f;
		FVector Wish = ForwardYaw * Forward + RightYaw * Right + FVector::UpVector * Up;
		if (bSprint && Forward > 0.1f)
		{
			Wish = AimDir * Forward + RightYaw * Right + FVector::UpVector * Up * 0.6f;
		}
		if (!Wish.IsNearlyZero())
		{
			Velocity += Wish.GetSafeNormal() * Accel * DeltaSeconds;
		}
		const float Damp = bBrake ? 6.5f : (Wish.IsNearlyZero() ? 2.2f : 0.5f);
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
	const bool bWasGrounded = bGrounded;
	const float FallSpeed = Velocity.Z;
	FHitResult Hit;
	const FVector Delta = Velocity * DeltaSeconds;
	SetActorLocation(GetActorLocation() + Delta, true, &Hit);
	bGrounded = false;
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
			if (bFlying && Up < -0.1f && Velocity.Size() < 450.0f)
			{
				bFlying = false; // touched down
			}
		}
		const FVector Slide = (Delta - Normal * FVector::DotProduct(Delta, Normal))
			* (1.0f - Hit.Time);
		if (!Slide.IsNearlyZero())
		{
			SetActorLocation(GetActorLocation() + Slide, true);
		}
	}

	// Endless city: no X/Y bounds, only floor and ceiling.
	FVector Loc = GetActorLocation();
	Loc.Z = FMath::Clamp(Loc.Z, 105.0f, ATrailerGameMode::CityCeiling);
	SetActorLocation(Loc);

	// Camera pulls back a little at flight speed.
	const float TargetArm = (bFlying && Velocity.Size() > 2600.0f) ? 820.0f : 560.0f;
	SpringArm->TargetArmLength = FMath::FInterpTo(
		SpringArm->TargetArmLength, TargetArm, DeltaSeconds, 3.0f);
	Camera->FieldOfView = FMath::FInterpTo(Camera->FieldOfView,
		(bFlying && bSprint) ? 84.0f : 76.0f, DeltaSeconds, 3.0f);

	// Suit faces horizontal movement direction (orbit camera).
	{
		const FVector FlatVel(Velocity.X, Velocity.Y, 0);
		if (FlatVel.SizeSquared() > 400.0f)
		{
			BodyYaw = FlatVel.Rotation().Yaw;
		}
	}
	UpdatePose(DeltaSeconds, Right);
}
