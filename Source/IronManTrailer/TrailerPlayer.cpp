#include "TrailerPlayer.h"
#include "TrailerGameMode.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FLinearColor SuitRed(0.62f, 0.06f, 0.05f);
	const FLinearColor SuitRedDark(0.40f, 0.04f, 0.04f);
	const FLinearColor SuitGold(0.85f, 0.58f, 0.16f);
	const FLinearColor SuitDark(0.10f, 0.10f, 0.12f);
	const FLinearColor GlowCyan(0.45f, 0.95f, 1.0f);
	const FLinearColor EyeCol(0.75f, 0.98f, 1.0f);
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
	SpringArm->TargetArmLength = 620.0f;
	SpringArm->SocketOffset = FVector(0, 55, 95);
	SpringArm->bUsePawnControlRotation = true;
	SpringArm->bDoCollisionTest = true;
	SpringArm->ProbeSize = 18.0f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->FieldOfView = 78.0f;

	SuitRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SuitRoot"));
	SuitRoot->SetupAttachment(Capsule);

	ShoulderL = CreateDefaultSubobject<USceneComponent>(TEXT("ShoulderL"));
	ShoulderL->SetupAttachment(SuitRoot);
	ShoulderL->SetRelativeLocation(FVector(0, -52, 58));
	ShoulderR = CreateDefaultSubobject<USceneComponent>(TEXT("ShoulderR"));
	ShoulderR->SetupAttachment(SuitRoot);
	ShoulderR->SetRelativeLocation(FVector(0, 52, 58));
	HipL = CreateDefaultSubobject<USceneComponent>(TEXT("HipL"));
	HipL->SetupAttachment(SuitRoot);
	HipL->SetRelativeLocation(FVector(0, -20, -28));
	HipR = CreateDefaultSubobject<USceneComponent>(TEXT("HipR"));
	HipR->SetupAttachment(SuitRoot);
	HipR->SetRelativeLocation(FVector(0, 20, -28));

	ReactorLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("ReactorLight"));
	ReactorLight->SetupAttachment(SuitRoot);
	ReactorLight->SetRelativeLocation(FVector(55, 0, 42));
	ReactorLight->SetIntensityUnits(ELightUnits::Candelas);
	ReactorLight->SetIntensity(650.0f);
	ReactorLight->SetAttenuationRadius(520.0f);
	ReactorLight->SetLightColor(GlowCyan);
	ReactorLight->SetCastShadows(false);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	BaseMaterial = MaterialFinder.Object;

	BuildSuit();
	for (UStaticMeshComponent* Glow : ThrusterGlows)
	{
		ThrusterBaseScales.Add(Glow ? Glow->GetRelativeScale3D() : FVector::OneVector);
	}
}

UStaticMeshComponent* ATrailerPlayer::AddPart(USceneComponent* Parent, const FString& Name, UStaticMesh* Mesh,
	const FVector& Loc, const FVector& SizeCm, const FLinearColor& Color, const FRotator& Rot)
{
	UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(FName(*Name));
	Comp->SetupAttachment(Parent);
	Comp->SetRelativeLocation(Loc);
	Comp->SetRelativeRotation(Rot);
	Comp->SetRelativeScale3D(SizeCm / 100.0f);
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Mesh)
	{
		Comp->SetStaticMesh(Mesh);
	}
	// Material is applied in BeginPlay (dynamic instances need a live world).
	PartColors.Add(Name, Color);
	return Comp;
}

void ATrailerPlayer::BuildSuit()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone"));
	UStaticMesh* Cube = CubeFinder.Object;
	UStaticMesh* Sphere = SphereFinder.Object;
	UStaticMesh* Cyl = CylinderFinder.Object;
	UStaticMesh* Cone = ConeFinder.Object;

	// Torso: angular red chest, gold abs, dark joints, glowing reactor.
	AddPart(SuitRoot, TEXT("Chest"), Cube, FVector(0, 0, 42), FVector(52, 78, 72), SuitRed, FRotator(0, 0, 0));
	AddPart(SuitRoot, TEXT("ChestPlate"), Cube, FVector(24, 0, 52), FVector(14, 62, 52), SuitRedDark);
	AddPart(SuitRoot, TEXT("Abs"), Cube, FVector(2, 0, -2), FVector(42, 52, 34), SuitGold);
	AddPart(SuitRoot, TEXT("Pelvis"), Cube, FVector(0, 0, -30), FVector(44, 58, 30), SuitRed);
	AddPart(SuitRoot, TEXT("Reactor"), Sphere, FVector(34, 0, 50), FVector(20), GlowCyan);
	AddPart(SuitRoot, TEXT("Backpack"), Cube, FVector(-34, 0, 44), FVector(26, 58, 66), SuitDark);
	MissilePodL = AddPart(SuitRoot, TEXT("PodL"), Cube, FVector(-6, -58, 86), FVector(52, 26, 24), SuitDark);
	MissilePodR = AddPart(SuitRoot, TEXT("PodR"), Cube, FVector(-6, 58, 86), FVector(52, 26, 24), SuitDark);

	// Helmet: red shell, gold faceplate, glowing eyes.
	AddPart(SuitRoot, TEXT("Helmet"), Sphere, FVector(2, 0, 98), FVector(46, 42, 50), SuitRed);
	AddPart(SuitRoot, TEXT("Faceplate"), Cube, FVector(20, 0, 94), FVector(16, 34, 42), SuitGold);
	AddPart(SuitRoot, TEXT("EyeL"), Cube, FVector(29, -11, 102), FVector(4, 12, 5), EyeCol);
	AddPart(SuitRoot, TEXT("EyeR"), Cube, FVector(29, 11, 102), FVector(4, 12, 5), EyeCol);
	AddPart(SuitRoot, TEXT("Neck"), CylinderFinder.Object, FVector(0, 0, 72), FVector(26, 26, 22), SuitDark);

	// Arms (pivot at shoulder so they can aim / punch / trail in flight).
	for (int32 Side = 0; Side < 2; ++Side)
	{
		USceneComponent* Shoulder = (Side == 0) ? ShoulderL.Get() : ShoulderR.Get();
		const FString S = (Side == 0) ? TEXT("L") : TEXT("R");
		AddPart(Shoulder, TEXT("ShoulderPad") + S, Sphere, FVector(0, 0, 4), FVector(44), SuitRed);
		AddPart(Shoulder, TEXT("UpperArm") + S, Cyl, FVector(0, 0, -34), FVector(30, 30, 58), SuitRed);
		AddPart(Shoulder, TEXT("Forearm") + S, Cyl, FVector(0, 0, -82), FVector(34, 34, 52), SuitGold);
		AddPart(Shoulder, TEXT("Hand") + S, Sphere, FVector(0, 0, -114), FVector(30), SuitRedDark);
		UStaticMeshComponent* Palm = AddPart(Shoulder, TEXT("PalmGlow") + S, Sphere,
			FVector(0, 0, -128), FVector(16), GlowCyan);
		ThrusterGlows.Add(Palm);
	}

	// Legs (pivot at hip).
	for (int32 Side = 0; Side < 2; ++Side)
	{
		USceneComponent* Hip = (Side == 0) ? HipL.Get() : HipR.Get();
		const FString S = (Side == 0) ? TEXT("L") : TEXT("R");
		AddPart(Hip, TEXT("Thigh") + S, Cyl, FVector(0, 0, -32), FVector(36, 36, 60), SuitRed);
		AddPart(Hip, TEXT("Shin") + S, Cyl, FVector(0, 0, -86), FVector(32, 32, 54), SuitGold);
		AddPart(Hip, TEXT("Boot") + S, Cube, FVector(10, 0, -120), FVector(52, 30, 22), SuitRedDark);
		UStaticMeshComponent* Jet = AddPart(Hip, TEXT("FootJet") + S, Cone,
			FVector(0, 0, -140), FVector(26, 26, 44), GlowCyan, FRotator(180, 0, 0));
		ThrusterGlows.Add(Jet);
	}
}

void ATrailerPlayer::BeginPlay()
{
	Super::BeginPlay();

	// Apply flat colours now that dynamic material instances can be created.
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
}

void ATrailerPlayer::SetLoadoutVisual(int32 Loadout)
{
	// Missile loadout gets bigger shoulder pods; Beam gets a bigger reactor light.
	const float PodScale = (Loadout == 1) ? 1.45f : 1.0f;
	if (MissilePodL) MissilePodL->SetRelativeScale3D(FVector(52, 26, 24) / 100.0f * PodScale);
	if (MissilePodR) MissilePodR->SetRelativeScale3D(FVector(52, 26, 24) / 100.0f * PodScale);
	if (ReactorLight) ReactorLight->SetIntensity(Loadout == 2 ? 1200.0f : 650.0f);
}

void ATrailerPlayer::RespawnAtPad()
{
	SetActorLocation(FVector(0, 0, 1500), false, nullptr, ETeleportType::TeleportPhysics);
	Velocity = FVector::ZeroVector;
	bFlying = true;
}

void ATrailerPlayer::CycleQuality()
{
	QualityTier = (QualityTier + 1) % 3;
	ATrailerGameMode* GM = Cast<ATrailerGameMode>(GetWorld()->GetAuthGameMode());

	// Ally-friendly scalability steps. Lumen stays off in all tiers.
	if (QualityTier == 0)
	{
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.ShadowQuality 1"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.PostProcessQuality 1"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.EffectsQuality 1"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.VolumetricFog.GridSizeZ 32"));
		if (GM) GM->QualityLabel = TEXT("Low (F2 to change)");
	}
	else if (QualityTier == 1)
	{
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.ShadowQuality 2"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.PostProcessQuality 2"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.EffectsQuality 2"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.VolumetricFog.GridSizeZ 64"));
		if (GM) GM->QualityLabel = TEXT("Medium (F2 to change)");
	}
	else
	{
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.ShadowQuality 3"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.PostProcessQuality 3"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("sg.EffectsQuality 3"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.VolumetricFog.GridSizeZ 96"));
		if (GM) GM->QualityLabel = TEXT("High (F2 to change)");
	}
}

void ATrailerPlayer::UpdatePose(float DeltaSeconds, float ForwardInput, float RightInput)
{
	const float Speed = Velocity.Size();
	const bool bAiming = AimTimer > 0.0f;
	const bool bPunching = PunchTimer > 0.0f;

	// Body pitch: lean into flight, upright hover, slight crouch on ground.
	float TargetPitch = 0.0f;
	if (bFlying && Speed > 700.0f)
	{
		TargetPitch = bBoosting ? -58.0f : -34.0f;
	}
	else if (bFlying)
	{
		TargetPitch = -8.0f + FMath::Sin(GetWorld()->GetTimeSeconds() * 2.1f) * 2.5f;
	}
	BankRoll = FMath::FInterpTo(BankRoll, -RightInput * 26.0f, DeltaSeconds, 5.0f);
	const FRotator Current = SuitRoot->GetRelativeRotation();
	SuitRoot->SetRelativeRotation(FRotator(
		FMath::FInterpTo(Current.Pitch, TargetPitch, DeltaSeconds, 4.5f), 0.0f, BankRoll));

	// Arms: aim forward to fire, trail back boosting, hang hovering, punch melee.
	float ArmPitchL = bFlying ? 14.0f : 4.0f;
	float ArmPitchR = ArmPitchL;
	if (bBoosting && bFlying)
	{
		ArmPitchL = 52.0f;
		ArmPitchR = 52.0f;
	}
	if (bAiming)
	{
		ArmPitchR = -88.0f;
		ArmPitchL = -30.0f;
	}
	if (bPunching)
	{
		ArmPitchR = -95.0f;
	}
	auto PoseArm = [DeltaSeconds](USceneComponent* Shoulder, float Pitch, float Roll)
	{
		const FRotator C = Shoulder->GetRelativeRotation();
		Shoulder->SetRelativeRotation(FRotator(
			FMath::FInterpTo(C.Pitch, Pitch, DeltaSeconds, 10.0f), 0.0f,
			FMath::FInterpTo(C.Roll, Roll, DeltaSeconds, 8.0f)));
	};
	PoseArm(ShoulderL.Get(), ArmPitchL, -10.0f);
	PoseArm(ShoulderR.Get(), ArmPitchR, 10.0f);

	// Legs: straight in flight, slight stride on the ground.
	const float LegSwing = (!bFlying && Speed > 80.0f)
		? FMath::Sin(GetWorld()->GetTimeSeconds() * 9.0f) * 26.0f : 0.0f;
	HipL->SetRelativeRotation(FRotator(LegSwing, 0, 0));
	HipR->SetRelativeRotation(FRotator(-LegSwing, 0, 0));

	// Thruster glow scales with flight / boost.
	const float GlowScale = bFlying ? (bBoosting ? 2.1f : 1.15f) : 0.35f;
	for (int32 i = 0; i < ThrusterGlows.Num(); ++i)
	{
		UStaticMeshComponent* Glow = ThrusterGlows[i];
		if (Glow && ThrusterBaseScales.IsValidIndex(i))
		{
			Glow->SetVisibility(bFlying);
			const FVector Target = ThrusterBaseScales[i] * GlowScale;
			Glow->SetRelativeScale3D(FMath::VInterpTo(
				Glow->GetRelativeScale3D(), Target, DeltaSeconds, 8.0f));
		}
	}
	(void)ForwardInput;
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
	RepulsorCooldown = FMath::Max(0.0f, RepulsorCooldown - DeltaSeconds);
	MissileCooldown = FMath::Max(0.0f, MissileCooldown - DeltaSeconds);
	MeleeCooldown = FMath::Max(0.0f, MeleeCooldown - DeltaSeconds);
	PunchTimer = FMath::Max(0.0f, PunchTimer - DeltaSeconds);
	AimTimer = FMath::Max(0.0f, AimTimer - DeltaSeconds);

	// Menu: 1/2/3 (or gamepad face buttons) pick a loadout and start.
	if (!GM->bStarted)
	{
		const bool b1 = PC->IsInputKeyDown(EKeys::One) || PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Left);
		const bool b2 = PC->IsInputKeyDown(EKeys::Two) || PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Top);
		const bool b3 = PC->IsInputKeyDown(EKeys::Three) || PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Right);
		if (b1 && !bPrevMenu1) GM->StartGame(0);
		if (b2 && !bPrevMenu2) GM->StartGame(1);
		if (b3 && !bPrevMenu3) GM->StartGame(2);
		bPrevMenu1 = b1; bPrevMenu2 = b2; bPrevMenu3 = b3;
		// Slow cinematic orbit behind the menu.
		AddControllerYawInput(DeltaSeconds * 7.0f);
		UpdatePose(DeltaSeconds, 0.0f, 0.0f);
		return;
	}

	// Look: mouse + right stick.
	float MouseX = 0.0f, MouseY = 0.0f;
	PC->GetInputMouseDelta(MouseX, MouseY);
	AddControllerYawInput(MouseX * 0.85f);
	AddControllerPitchInput(-MouseY * 0.85f);
	const float PadLookX = PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX);
	const float PadLookY = PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
	if (FMath::Abs(PadLookX) > 0.15f) AddControllerYawInput(PadLookX * DeltaSeconds * 110.0f);
	if (FMath::Abs(PadLookY) > 0.15f) AddControllerPitchInput(-PadLookY * DeltaSeconds * 90.0f);

	// Face where the camera looks (yaw only for the body).
	const FRotator Control = GetControlRotation();
	SetActorRotation(FRotator(0, Control.Yaw, 0));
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

	const bool bMuteKey = PC->IsInputKeyDown(EKeys::M);
	if (bMuteKey && !bPrevMute) GM->bMuted = !GM->bMuted;
	bPrevMute = bMuteKey;

	const bool bFlyKey = PC->IsInputKeyDown(EKeys::F) || PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Top);
	if (bFlyKey && !bPrevFlyToggle)
	{
		bFlying = !bFlying;
		if (bFlying && Velocity.Z < 350.0f)
		{
			Velocity.Z = 650.0f; // launch off the ground / rooftop
		}
		GM->PlaySfx(7);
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
	if (PC->IsInputKeyDown(EKeys::SpaceBar) || PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom)) Up += 1.0f;
	if (PC->IsInputKeyDown(EKeys::LeftControl) || PC->IsInputKeyDown(EKeys::C)
		|| PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Right)) Up -= 1.0f;

	bBoosting = (PC->IsInputKeyDown(EKeys::LeftShift)
		|| PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTrigger) > 0.35f) && bFlying;
	const bool bBrake = PC->IsInputKeyDown(EKeys::X)
		|| PC->IsInputKeyDown(EKeys::Gamepad_LeftThumbstick);

	// Dodge: quick burst sideways (or forward if no strafe held).
	const bool bDodgeKey = PC->IsInputKeyDown(EKeys::LeftAlt)
		|| PC->IsInputKeyDown(EKeys::Gamepad_RightThumbstick);
	if (bDodgeKey && !bPrevDodge && DodgeCooldown <= 0.0f && GM->PlayerEnergy >= 10.0f)
	{
		FVector DodgeDir = (FMath::Abs(Right) > 0.1f) ? RightYaw * FMath::Sign(Right) : ForwardYaw;
		Velocity += DodgeDir * 2100.0f;
		DodgeCooldown = 0.9f;
		GM->PlayerEnergy -= 10.0f;
		GM->PlaySfx(7);
	}
	bPrevDodge = bDodgeKey;

	// Velocity model.
	if (bFlying)
	{
		const float MaxSpeed = bBoosting ? 4200.0f : 1850.0f;
		const float Accel = bBoosting ? 5200.0f : 3400.0f;
		FVector Wish = ForwardYaw * Forward + RightYaw * Right + FVector::UpVector * Up;
		if (bBoosting && Forward > 0.1f)
		{
			Wish = AimDir * Forward + RightYaw * Right + FVector::UpVector * Up * 0.6f;
		}
		if (!Wish.IsNearlyZero())
		{
			Velocity += Wish.GetSafeNormal() * Accel * DeltaSeconds;
		}
		// Hover damping: no input = settle into a hover instead of drifting.
		const float Damp = bBrake ? 6.5f : (Wish.IsNearlyZero() ? 2.4f : 0.55f);
		Velocity = FMath::VInterpTo(Velocity, FVector::ZeroVector, DeltaSeconds, Damp);
		if (Velocity.Size() > MaxSpeed)
		{
			Velocity = Velocity.GetSafeNormal() * MaxSpeed;
		}
		if (bBoosting)
		{
			GM->PlayerEnergy = FMath::Max(0.0f, GM->PlayerEnergy - 7.0f * DeltaSeconds);
			if (GM->PlayerEnergy <= 0.0f)
			{
				bBoosting = false;
			}
		}
	}
	else
	{
		// Ground: walk / superhero landing recovery, gravity, jump.
		const float WalkSpeed = PC->IsInputKeyDown(EKeys::LeftShift) ? 780.0f : 520.0f;
		FVector Wish = ForwardYaw * Forward + RightYaw * Right;
		FVector Horizontal(Velocity.X, Velocity.Y, 0);
		Horizontal = FMath::VInterpTo(Horizontal,
			Wish.IsNearlyZero() ? FVector::ZeroVector : Wish.GetSafeNormal() * WalkSpeed,
			DeltaSeconds, bGrounded ? 10.0f : 2.0f);
		Velocity.X = Horizontal.X;
		Velocity.Y = Horizontal.Y;
		Velocity.Z -= 2400.0f * DeltaSeconds;
		if (bGrounded && Up > 0.0f)
		{
			Velocity.Z = 820.0f;
			bGrounded = false;
		}
	}

	// Move with sweep collision; slide along whatever we hit.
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
			if (bFlying && Up < -0.1f && Velocity.Size() < 500.0f)
			{
				bFlying = false; // touched down: superhero landing
			}
		}
		// Try the remaining slide once.
		const FVector Slide = (Delta - Normal * FVector::DotProduct(Delta, Normal)) * (1.0f - Hit.Time);
		if (!Slide.IsNearlyZero())
		{
			SetActorLocation(GetActorLocation() + Slide, true);
		}
	}

	// Arena bounds.
	FVector Loc = GetActorLocation();
	Loc.X = FMath::Clamp(Loc.X, -ATrailerGameMode::ArenaHalf, ATrailerGameMode::ArenaHalf);
	Loc.Y = FMath::Clamp(Loc.Y, -ATrailerGameMode::ArenaHalf, ATrailerGameMode::ArenaHalf);
	Loc.Z = FMath::Clamp(Loc.Z, 110.0f, ATrailerGameMode::ArenaCeiling);
	SetActorLocation(Loc);

	// Combat.
	const FVector HandOrigin = GetActorLocation() + ForwardYaw * 80.0f + RightYaw * 55.0f + FVector(0, 0, 35);
	const bool bFire = PC->IsInputKeyDown(EKeys::LeftMouseButton)
		|| PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTrigger) > 0.35f;
	if (bFire && RepulsorCooldown <= 0.0f)
	{
		GM->FireRepulsor(HandOrigin, AimDir);
		RepulsorCooldown = 0.22f;
		AimTimer = 0.35f;
	}

	const bool bMissileKey = PC->IsInputKeyDown(EKeys::Q)
		|| PC->IsInputKeyDown(EKeys::Gamepad_RightShoulder);
	if (bMissileKey && !bPrevMissile && MissileCooldown <= 0.0f)
	{
		GM->FireMissiles(GetActorLocation() + FVector(0, 0, 95), AimDir);
		MissileCooldown = (GM->Loadout == 1) ? 2.2f : 3.5f;
	}
	bPrevMissile = bMissileKey;

	const bool bBeamKey = PC->IsInputKeyDown(EKeys::RightMouseButton)
		|| PC->IsInputKeyDown(EKeys::Gamepad_LeftShoulder);
	if (bBeamKey)
	{
		GM->UnibeamCharge = FMath::Clamp(GM->UnibeamCharge + DeltaSeconds / 1.1f, 0.0f, 1.0f);
		AimTimer = 0.2f;
	}
	else if (bPrevBeam && GM->UnibeamCharge > 0.12f)
	{
		GM->ReleaseUnibeam(GetActorLocation() + ForwardYaw * 60.0f + FVector(0, 0, 45),
			AimDir, GM->UnibeamCharge);
		GM->UnibeamCharge = 0.0f;
	}
	else if (!bBeamKey)
	{
		GM->UnibeamCharge = FMath::Max(0.0f, GM->UnibeamCharge - DeltaSeconds * 2.0f);
	}
	bPrevBeam = bBeamKey;

	const bool bMeleeKey = PC->IsInputKeyDown(EKeys::V)
		|| PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Left);
	if (bMeleeKey && !bPrevMelee && MeleeCooldown <= 0.0f)
	{
		GM->MeleeStrike(GetActorLocation(), AimDir);
		MeleeCooldown = 0.55f;
		PunchTimer = 0.32f;
		Velocity += ForwardYaw * 650.0f; // lunge into the strike
	}
	bPrevMelee = bMeleeKey;

	// Camera: pull back and widen FOV while boosting.
	SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength,
		bBoosting ? 820.0f : 620.0f, DeltaSeconds, 3.5f);
	Camera->FieldOfView = FMath::FInterpTo(Camera->FieldOfView,
		bBoosting ? 88.0f : 78.0f, DeltaSeconds, 3.5f);

	UpdatePose(DeltaSeconds, Forward, Right);
}
