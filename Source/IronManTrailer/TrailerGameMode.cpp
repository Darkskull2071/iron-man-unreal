#include "TrailerGameMode.h"
#include "TrailerPlayer.h"
#include "TrailerHUD.h"

#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Engine/SkyAtmosphere.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FLinearColor Asphalt(0.13f, 0.13f, 0.15f);
	const FLinearColor Sidewalk(0.42f, 0.42f, 0.44f);
	const FLinearColor PlazaCol(0.36f, 0.34f, 0.32f);
	const FLinearColor RoadLine(0.95f, 0.80f, 0.25f);
	const FLinearColor GlassBlue(0.22f, 0.38f, 0.55f);
	const FLinearColor GlassTeal(0.16f, 0.42f, 0.46f);
	const FLinearColor Concrete(0.55f, 0.53f, 0.50f);
	const FLinearColor BrickCol(0.48f, 0.28f, 0.20f);
	const FLinearColor DarkTower(0.20f, 0.22f, 0.28f);
	const FLinearColor WindowWarm(1.0f, 0.82f, 0.45f);
	const FLinearColor WindowCool(0.65f, 0.85f, 1.0f);
	const FLinearColor MetalDark(0.16f, 0.17f, 0.20f);
	const FLinearColor MetalMid(0.45f, 0.47f, 0.52f);
	const FLinearColor PadCol(0.15f, 0.95f, 0.55f);
	const FLinearColor DroneCol(0.28f, 0.30f, 0.36f);
	const FLinearColor DroneEye(1.0f, 0.18f, 0.12f);
	const FLinearColor MechCol(0.32f, 0.34f, 0.30f);
	const FLinearColor MechAccent(0.85f, 0.45f, 0.10f);
	const FLinearColor RepulsorCol(0.55f, 0.95f, 1.0f);
	const FLinearColor MissileCol(1.0f, 0.62f, 0.20f);
	const FLinearColor EnemyShotCol(1.0f, 0.30f, 0.16f);
	const FLinearColor BeamCol(0.75f, 0.98f, 1.0f);
}

ATrailerGameMode::ATrailerGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = nullptr; // spawned manually after the city exists
	HUDClass = ATrailerHUD::StaticClass();

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	CubeMesh = CubeFinder.Object;
	SphereMesh = SphereFinder.Object;
	CylinderMesh = CylinderFinder.Object;
	ConeMesh = ConeFinder.Object;
	BaseMaterial = MaterialFinder.Object;
}

void ATrailerGameMode::BeginPlay()
{
	Super::BeginPlay();
	BuildWorld();

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ATrailerPlayer* Player = GetWorld()->SpawnActor<ATrailerPlayer>(
		FVector(0, 0, 1500), FRotator(-8, 35, 0), Params);

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (Player)
		{
			PC->Possess(Player);
		}
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
	BannerText = TEXT("Choose a loadout to start");
	BannerTimer = 999.0f;
}

FString ATrailerGameMode::GetLoadoutName() const
{
	switch (Loadout)
	{
	case 1: return TEXT("MISSILE");
	case 2: return TEXT("BEAM");
	default: return TEXT("BALANCED");
	}
}

UMaterialInstanceDynamic* ATrailerGameMode::MaterialFor(const FLinearColor& Color)
{
	const FString Key = Color.ToString();
	if (TObjectPtr<UMaterialInstanceDynamic>* Found = MaterialCache.Find(Key))
	{
		return *Found;
	}
	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMaterial, this);
	if (MID)
	{
		MID->SetVectorParameterValue(FName("Color"), Color);
	}
	MaterialCache.Add(Key, MID);
	return MID;
}

AStaticMeshActor* ATrailerGameMode::SpawnShape(UStaticMesh* Mesh, const FVector& Location, const FVector& SizeCm,
	const FLinearColor& Color, const FRotator& Rotation, bool bCollide, bool bMovable)
{
	if (!Mesh)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(Location, Rotation, Params);
	if (!Actor)
	{
		return nullptr;
	}
	UStaticMeshComponent* Comp = Actor->GetStaticMeshComponent();
	Comp->SetStaticMesh(Mesh);
	Comp->SetMaterial(0, MaterialFor(Color));
	Comp->SetMobility(bMovable ? EComponentMobility::Movable : EComponentMobility::Static);
	Comp->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	Actor->SetActorScale3D(SizeCm / 100.0f);
	return Actor;
}

AStaticMeshActor* ATrailerGameMode::Box(const FVector& Loc, const FVector& Size, const FLinearColor& Color,
	const FRotator& Rot, bool bCollide, bool bMovable)
{
	return SpawnShape(CubeMesh, Loc, Size, Color, Rot, bCollide, bMovable);
}

AStaticMeshActor* ATrailerGameMode::Sphere(const FVector& Loc, float Diameter, const FLinearColor& Color,
	bool bCollide, bool bMovable)
{
	return SpawnShape(SphereMesh, Loc, FVector(Diameter), Color, FRotator::ZeroRotator, bCollide, bMovable);
}

AStaticMeshActor* ATrailerGameMode::Cylinder(const FVector& Loc, float Diameter, float Height,
	const FLinearColor& Color, const FRotator& Rot, bool bCollide, bool bMovable)
{
	return SpawnShape(CylinderMesh, Loc, FVector(Diameter, Diameter, Height), Color, Rot, bCollide, bMovable);
}

AStaticMeshActor* ATrailerGameMode::Cone(const FVector& Loc, float Diameter, float Height,
	const FLinearColor& Color, const FRotator& Rot, bool bMovable)
{
	return SpawnShape(ConeMesh, Loc, FVector(Diameter, Diameter, Height), Color, Rot, false, bMovable);
}

void ATrailerGameMode::AttachPart(AStaticMeshActor* Part, AStaticMeshActor* Parent)
{
	if (Part && Parent)
	{
		Part->AttachToActor(Parent, FAttachmentTransformRules::KeepWorldTransform);
	}
}

void ATrailerGameMode::BuildWorld()
{
	BuildLighting();
	BuildCity();
	BuildTrainTrack();
}

void ATrailerGameMode::BuildLighting()
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// Daylight sun, trailer-style: bright city, long shadows between towers.
	Sun = GetWorld()->SpawnActor<ADirectionalLight>(FVector(0, 0, 9000), FRotator(-48, 38, 0), Params);
	if (Sun)
	{
		UDirectionalLightComponent* SunComp = Sun->GetComponent();
		SunComp->SetMobility(EComponentMobility::Movable);
		SunComp->SetIntensity(7.5f);
		SunComp->SetLightColor(FLinearColor(1.0f, 0.93f, 0.82f));
		SunComp->SetCastShadows(true);
		SunComp->SetVolumetricScatteringIntensity(0.7f);
		SunComp->bEnableLightShaftBloom = true;
		SunComp->LightShaftBloomScale = 0.22f;
		SunComp->LightShaftBloomThreshold = 0.7f;
	}

	GetWorld()->SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (ASkyLight* Sky = GetWorld()->SpawnActor<ASkyLight>(FVector(0, 0, 3000), FRotator::ZeroRotator, Params))
	{
		Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		Sky->GetLightComponent()->SetIntensity(1.15f);
		Sky->GetLightComponent()->SetLightColor(FLinearColor(0.62f, 0.74f, 0.95f));
	}

	// Light city haze only - the arena has to stay readable at flight speed.
	// Fog colour is kept dark: UE 5.9 inscattering comes out much brighter
	// than 5.8 for the same value, so a pale colour would wash the city out.
	if (AExponentialHeightFog* Fog = GetWorld()->SpawnActor<AExponentialHeightFog>(
			FVector(0, 0, 120), FRotator::ZeroRotator, Params))
	{
		UExponentialHeightFogComponent* FogComp = Fog->GetComponent();
		FogComp->SetFogDensity(0.0045f);
		FogComp->SetFogHeightFalloff(0.08f);
		FogComp->FogInscatteringColor = FLinearColor(0.045f, 0.060f, 0.085f);
		FogComp->DirectionalInscatteringColor = FLinearColor(0.05f, 0.045f, 0.035f);
		FogComp->SetVolumetricFog(true);
		FogComp->VolumetricFogExtinctionScale = 0.35f;
		FogComp->VolumetricFogAlbedo = FColor(150, 170, 205);
		FogComp->VolumetricFogEmissive = FLinearColor(0.004f, 0.005f, 0.007f);
	}

	if (APostProcessVolume* PP = GetWorld()->SpawnActor<APostProcessVolume>(
			FVector::ZeroVector, FRotator::ZeroRotator, Params))
	{
		PP->bUnbound = true;
		FPostProcessSettings& S = PP->Settings;
		S.bOverride_BloomIntensity = true;
		S.BloomIntensity = 0.5f;
		S.bOverride_BloomThreshold = true;
		S.BloomThreshold = 0.9f;
		S.bOverride_VignetteIntensity = true;
		S.VignetteIntensity = 0.28f;
		S.bOverride_AutoExposureMinBrightness = true;
		S.AutoExposureMinBrightness = 0.55f;
		S.bOverride_AutoExposureMaxBrightness = true;
		S.AutoExposureMaxBrightness = 1.9f;
		S.bOverride_WhiteTemp = true;
		S.WhiteTemp = 6500.0f;
	}
}

void ATrailerGameMode::BuildCity()
{
	// Ground, central plaza and avenues. Arena is about 190m square: big
	// enough to weave between towers, small enough for the Ally.
	Box(FVector(0, 0, -60), FVector(21000, 21000, 120), Asphalt);
	Box(FVector(0, 0, 4), FVector(3600, 3600, 10), PlazaCol, FRotator::ZeroRotator, false);
	// Rooftop-style landing pad in the plaza centre.
	Cylinder(FVector(0, 0, 16), 760, 24, MetalDark);
	Cylinder(FVector(0, 0, 30), 620, 8, PadCol, FRotator::ZeroRotator, false);
	Cylinder(FVector(0, 0, 34), 300, 8, MetalMid, FRotator::ZeroRotator, false);

	// Avenue strips + centre lines (visual only, just above the ground).
	for (int32 i = -2; i <= 2; ++i)
	{
		const float P = i * 4200.0f;
		Box(FVector(P, 0, 3), FVector(1500, 20500, 8), FLinearColor(0.10f, 0.10f, 0.12f),
			FRotator::ZeroRotator, false);
		Box(FVector(0, P, 4), FVector(20500, 1500, 8), FLinearColor(0.10f, 0.10f, 0.12f),
			FRotator::ZeroRotator, false);
		for (int32 Dash = -9; Dash <= 9; ++Dash)
		{
			Box(FVector(P, Dash * 1050.0f, 9), FVector(26, 420, 4), RoadLine, FRotator::ZeroRotator, false);
			Box(FVector(Dash * 1050.0f, P, 10), FVector(420, 26, 4), RoadLine, FRotator::ZeroRotator, false);
		}
	}

	// Buildings on blocks between avenues, plaza block kept clear.
	FRandomStream Rand(2026);
	const FLinearColor TowerCols[] = { GlassBlue, GlassTeal, Concrete, BrickCol, DarkTower };
	int32 BuildingIndex = 0;
	for (int32 BlockX = -2; BlockX <= 2; ++BlockX)
	{
		for (int32 BlockY = -2; BlockY <= 2; ++BlockY)
		{
			if (BlockX == 0 && BlockY == 0)
			{
				continue; // plaza
			}
			const float Cx = BlockX * 4200.0f;
			const float Cy = BlockY * 4200.0f;
			// Two towers per block, offset so flight lines stay interesting.
			for (int32 T = 0; T < 2; ++T)
			{
				const float Ox = (T == 0 ? -620.0f : 620.0f) + Rand.FRandRange(-160, 160);
				const float Oy = (T == 0 ? 520.0f : -520.0f) + Rand.FRandRange(-160, 160);
				const float W = Rand.FRandRange(1050, 1450);
				const float D = Rand.FRandRange(1050, 1450);
				const float Dist = FMath::Sqrt(Cx * Cx + Cy * Cy);
				const float H = FMath::Clamp(Rand.FRandRange(2400, 5200) - Dist * 0.12f, 1500.0f, 5200.0f);
				const FLinearColor Col = TowerCols[BuildingIndex % 5];
				++BuildingIndex;

				Box(FVector(Cx + Ox, Cy + Oy, H * 0.5f), FVector(W, D, H), Col);
				BuildingBounds.Add(FBox(FVector(Cx + Ox - W * 0.5f, Cy + Oy - D * 0.5f, 0),
					FVector(Cx + Ox + W * 0.5f, Cy + Oy + D * 0.5f, H)));
				// Roof cap + rooftop props you can land on / skim past.
				Box(FVector(Cx + Ox, Cy + Oy, H + 35), FVector(W * 0.92f, D * 0.92f, 70), MetalDark);
				Box(FVector(Cx + Ox + W * 0.22f, Cy + Oy - D * 0.2f, H + 150),
					FVector(340, 300, 170), MetalMid);
				Cylinder(FVector(Cx + Ox - W * 0.26f, Cy + Oy + D * 0.24f, H + 190),
					170, 260, BrickCol);
				// Window bands (emissive-look strips, no collision).
				const int32 Bands = FMath::Clamp(static_cast<int32>(H / 620.0f), 2, 7);
				for (int32 B = 1; B <= Bands; ++B)
				{
					const float Z = H * B / (Bands + 1.0f);
					const FLinearColor Win = (B % 2 == 0) ? WindowWarm : WindowCool;
					Box(FVector(Cx + Ox, Cy + Oy - D * 0.5f - 6, Z), FVector(W * 0.86f, 10, 95),
						Win, FRotator::ZeroRotator, false);
					Box(FVector(Cx + Ox, Cy + Oy + D * 0.5f + 6, Z), FVector(W * 0.86f, 10, 95),
						Win, FRotator::ZeroRotator, false);
					Box(FVector(Cx + Ox - W * 0.5f - 6, Cy + Oy, Z), FVector(10, D * 0.86f, 95),
						Win, FRotator::ZeroRotator, false);
					Box(FVector(Cx + Ox + W * 0.5f + 6, Cy + Oy, Z), FVector(10, D * 0.86f, 95),
						Win, FRotator::ZeroRotator, false);
				}
			}
			// Street props: lamps and crates at block corners.
			for (int32 C = 0; C < 4; ++C)
			{
				const float Sx = Cx + ((C % 2 == 0) ? -1250.0f : 1250.0f);
				const float Sy = Cy + ((C < 2) ? -1250.0f : 1250.0f);
				Cylinder(FVector(Sx, Sy, 330), 22, 660, MetalDark);
				Sphere(FVector(Sx, Sy, 690), 42, WindowWarm);
			}
		}
	}

	// A few parked "cars" (simple rounded boxes) along the central avenue.
	for (int32 i = 0; i < 14; ++i)
	{
		const float X = (i % 2 == 0 ? -420.0f : 420.0f);
		const float Y = -8400.0f + i * 1250.0f;
		if (FMath::Abs(Y) < 2100.0f)
		{
			continue;
		}
		const FLinearColor CarCol = TowerCols[i % 5];
		Box(FVector(X, Y, 62), FVector(210, 470, 95), CarCol);
		Box(FVector(X, Y - 20, 132), FVector(185, 250, 70), GlassBlue);
	}

	// Arena edge: low glowing boundary posts so the limit reads in flight.
	for (int32 i = -4; i <= 4; ++i)
	{
		const float P = i * 2350.0f;
		Sphere(FVector(P, -ArenaHalf, 900), 55, PadCol);
		Sphere(FVector(P, ArenaHalf, 900), 55, PadCol);
		Sphere(FVector(-ArenaHalf, P, 900), 55, PadCol);
		Sphere(FVector(ArenaHalf, P, 900), 55, PadCol);
	}
}

void ATrailerGameMode::BuildTrainTrack()
{
	// Elevated train line across the arena, like the trailer's city weaving.
	const float TrackY = 4200.0f;
	const float TrackZ = 1150.0f;
	Box(FVector(0, TrackY - 190, TrackZ), FVector(20500, 70, 60), MetalMid);
	Box(FVector(0, TrackY + 190, TrackZ), FVector(20500, 70, 60), MetalMid);
	for (int32 i = -8; i <= 8; ++i)
	{
		Box(FVector(i * 1200.0f, TrackY, TrackZ - 40), FVector(180, 560, 45), MetalDark,
			FRotator::ZeroRotator, false);
		if (i % 2 == 0)
		{
			Cylinder(FVector(i * 1200.0f, TrackY, TrackZ * 0.5f), 95, TrackZ, Concrete);
		}
	}

	// The train itself: three cars, parts move together in Tick.
	for (int32 Car = 0; Car < 3; ++Car)
	{
		const float X = TrainX - Car * 980.0f;
		AStaticMeshActor* Body = Box(FVector(X, TrackY, TrackZ + 235), FVector(920, 330, 330),
			FLinearColor(0.72f, 0.74f, 0.78f), FRotator::ZeroRotator, true, true);
		AStaticMeshActor* Stripe = Box(FVector(X, TrackY, TrackZ + 300), FVector(930, 340, 95),
			FLinearColor(0.75f, 0.16f, 0.12f), FRotator::ZeroRotator, false, true);
		AStaticMeshActor* Windows = Box(FVector(X, TrackY, TrackZ + 360), FVector(880, 342, 80),
			GlassBlue, FRotator::ZeroRotator, false, true);
		TrainParts.Add(Body);
		TrainParts.Add(Stripe);
		TrainParts.Add(Windows);
	}
}

bool ATrailerGameMode::PointInBuilding(const FVector& P) const
{
	for (const FBox& Bounds : BuildingBounds)
	{
		if (Bounds.IsInside(P))
		{
			return true;
		}
	}
	return false;
}

void ATrailerGameMode::StartGame(int32 InLoadout)
{
	Loadout = FMath::Clamp(InLoadout, 0, 2);
	bStarted = true;
	bVictory = false;
	bEndless = false;
	PlayerHealth = PlayerMaxHealth;
	PlayerEnergy = PlayerMaxEnergy;
	UnibeamCharge = 0.0f;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (ATrailerPlayer* Player = Cast<ATrailerPlayer>(PC->GetPawn()))
		{
			Player->SetLoadoutVisual(Loadout);
			Player->RespawnAtPad();
		}
		PC->SetControlRotation(FRotator(-6, 35, 0));
	}
	BannerText = FString::Printf(TEXT("%s loadout - Wave 1 incoming"), *GetLoadoutName());
	BannerTimer = 3.5f;
	SpawnWave(1);
	PlaySfx(7);
}

void ATrailerGameMode::SpawnWave(int32 InWave)
{
	Wave = InWave;
	const int32 DroneCount = bEndless ? FMath::Min(4 + Wave, 10) : (Wave == 1 ? 4 : 6);
	for (int32 i = 0; i < DroneCount; ++i)
	{
		const float Angle = i * (360.0f / DroneCount) + Wave * 23.0f;
		const float Rad = FMath::DegreesToRadians(Angle);
		SpawnDrone(FVector(FMath::Cos(Rad) * 5200.0f, FMath::Sin(Rad) * 5200.0f,
			2100.0f + (i % 3) * 650.0f));
	}
	if (Wave >= 3)
	{
		SpawnMech(FVector(2600, -2600, 420));
		if (bEndless && Wave >= 5)
		{
			SpawnMech(FVector(-3000, 2400, 420));
		}
	}
	if (Wave > 1)
	{
		BannerText = (Wave == 3 && !bEndless)
			? TEXT("Wave 3 - heavy mech detected")
			: FString::Printf(TEXT("Wave %d incoming"), Wave);
		BannerTimer = 3.5f;
	}
}

void ATrailerGameMode::SpawnDrone(const FVector& Loc)
{
	FTrailerEnemy Enemy;
	Enemy.bMech = false;
	Enemy.Health = Enemy.MaxHealth = 55.0f + Wave * 10.0f;
	Enemy.Phase = FMath::FRand() * 100.0f;
	Enemy.ShootCooldown = FMath::FRandRange(1.2f, 2.6f);

	Enemy.Root = Sphere(Loc, 150, DroneCol, false, true);
	auto Add = [this, &Enemy](AStaticMeshActor* Part)
	{
		if (Part)
		{
			AttachPart(Part, Enemy.Root);
			Enemy.Parts.Add(Part);
		}
	};
	Add(Sphere(Loc + FVector(62, 0, 8), 52, DroneEye, false, true));            // eye
	Add(Box(Loc + FVector(0, -150, 18), FVector(120, 190, 22), MetalDark, FRotator::ZeroRotator, false, true)); // wing L
	Add(Box(Loc + FVector(0, 150, 18), FVector(120, 190, 22), MetalDark, FRotator::ZeroRotator, false, true));  // wing R
	Add(Cylinder(Loc + FVector(-40, -215, 30), 62, 26, MetalMid, FRotator::ZeroRotator, false, true)); // rotor L
	Add(Cylinder(Loc + FVector(-40, 215, 30), 62, 26, MetalMid, FRotator::ZeroRotator, false, true));  // rotor R
	Add(Cone(Loc + FVector(0, 0, -105), 70, 95, MechAccent, FRotator(180, 0, 0), true)); // thruster cone
	Enemies.Add(Enemy);
}

void ATrailerGameMode::SpawnMech(const FVector& Loc)
{
	FTrailerEnemy Enemy;
	Enemy.bMech = true;
	Enemy.Health = Enemy.MaxHealth = 650.0f;
	Enemy.Phase = FMath::FRand() * 100.0f;
	Enemy.ShootCooldown = 2.2f;

	// Root is the torso; everything else hangs off it.
	Enemy.Root = Box(Loc + FVector(0, 0, 330), FVector(260, 340, 380), MechCol,
		FRotator::ZeroRotator, false, true);
	auto Add = [this, &Enemy](AStaticMeshActor* Part)
	{
		if (Part)
		{
			AttachPart(Part, Enemy.Root);
			Enemy.Parts.Add(Part);
		}
	};
	const FVector Base = Loc;
	Add(Box(Base + FVector(30, 0, 640), FVector(150, 170, 150), MechCol, FRotator::ZeroRotator, false, true)); // head
	Add(Box(Base + FVector(112, 0, 650), FVector(18, 110, 34), DroneEye, FRotator::ZeroRotator, false, true)); // visor
	Add(Sphere(Base + FVector(145, 0, 360), 74, MechAccent, false, true));      // core
	Add(Box(Base + FVector(-30, -285, 520), FVector(210, 190, 210), MechAccent, FRotator::ZeroRotator, false, true)); // shoulder L
	Add(Box(Base + FVector(-30, 285, 520), FVector(210, 190, 210), MechAccent, FRotator::ZeroRotator, false, true));  // shoulder R
	Add(Cylinder(Base + FVector(0, -320, 300), 105, 330, MechCol, FRotator::ZeroRotator, false, true)); // arm L
	Add(Cylinder(Base + FVector(0, 320, 300), 105, 330, MechCol, FRotator::ZeroRotator, false, true));  // arm R
	Add(Box(Base + FVector(60, -320, 105), FVector(190, 150, 150), MetalDark, FRotator::ZeroRotator, false, true)); // fist L
	Add(Box(Base + FVector(60, 320, 105), FVector(190, 150, 150), MetalDark, FRotator::ZeroRotator, false, true));  // fist R
	Add(Cylinder(Base + FVector(0, -125, 105), 125, 300, MechCol, FRotator::ZeroRotator, false, true)); // leg L
	Add(Cylinder(Base + FVector(0, 125, 105), 125, 300, MechCol, FRotator::ZeroRotator, false, true));  // leg R
	Add(Box(Base + FVector(45, -125, -32), FVector(260, 170, 65), MetalDark, FRotator::ZeroRotator, false, true)); // foot L
	Add(Box(Base + FVector(45, 125, -32), FVector(260, 170, 65), MetalDark, FRotator::ZeroRotator, false, true));  // foot R
	Add(Box(Base + FVector(-185, 0, 470), FVector(110, 300, 300), MetalDark, FRotator::ZeroRotator, false, true)); // backpack
	Enemies.Add(Enemy);
}

AStaticMeshActor* ATrailerGameMode::GetLockTarget(const FVector& From, const FVector& AimDir) const
{
	AStaticMeshActor* Best = nullptr;
	float BestScore = -1.0f;
	for (const FTrailerEnemy& Enemy : Enemies)
	{
		if (!Enemy.Root)
		{
			continue;
		}
		const FVector To = Enemy.Root->GetActorLocation() - From;
		const float Dist = To.Size();
		if (Dist > 14000.0f || Dist < 1.0f)
		{
			continue;
		}
		const float Dot = FVector::DotProduct(AimDir, To / Dist);
		if (Dot < 0.82f)
		{
			continue;
		}
		const float Score = Dot - Dist / 60000.0f;
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Enemy.Root;
		}
	}
	return Best;
}

float ATrailerGameMode::GetEnemyHealthFrac(AStaticMeshActor* Root) const
{
	for (const FTrailerEnemy& Enemy : Enemies)
	{
		if (Enemy.Root == Root && Enemy.MaxHealth > 0.0f)
		{
			return FMath::Clamp(Enemy.Health / Enemy.MaxHealth, 0.0f, 1.0f);
		}
	}
	return 0.0f;
}

void ATrailerGameMode::SpawnEffect(const FVector& Loc, float Diameter, const FLinearColor& Color,
	float Life, float EndScale)
{
	FTrailerEffect Effect;
	Effect.Actor = Sphere(Loc, Diameter, Color, false, true);
	Effect.Life = Effect.MaxLife = Life;
	Effect.StartScale = Diameter / 100.0f;
	Effect.EndScale = EndScale;
	Effects.Add(Effect);
}

void ATrailerGameMode::DamageEnemy(int32 Index, float Damage, const FVector& HitLoc)
{
	if (!Enemies.IsValidIndex(Index))
	{
		return;
	}
	Enemies[Index].Health -= Damage;
	HitMarkerTimer = 0.18f;
	SpawnEffect(HitLoc, 70, MissileCol, 0.22f, 2.2f);
	PlaySfx(3);
	if (Enemies[Index].Health <= 0.0f)
	{
		KillEnemy(Index);
	}
}

void ATrailerGameMode::KillEnemy(int32 Index)
{
	if (!Enemies.IsValidIndex(Index))
	{
		return;
	}
	const FVector Loc = Enemies[Index].Root ? Enemies[Index].Root->GetActorLocation() : FVector::ZeroVector;
	const bool bWasMech = Enemies[Index].bMech;
	SpawnEffect(Loc, bWasMech ? 420.0f : 190.0f, MissileCol, 0.55f, 3.2f);
	SpawnEffect(Loc, bWasMech ? 260.0f : 120.0f, BeamCol, 0.35f, 2.4f);
	PlaySfx(4);
	for (AStaticMeshActor* Part : Enemies[Index].Parts)
	{
		if (Part) Part->Destroy();
	}
	if (Enemies[Index].Root)
	{
		Enemies[Index].Root->Destroy();
	}
	Enemies.RemoveAt(Index);
	PlayerEnergy = FMath::Min(PlayerMaxEnergy, PlayerEnergy + (bWasMech ? 45.0f : 14.0f));
}

void ATrailerGameMode::DamagePlayer(float Amount)
{
	if (!bStarted || bVictory)
	{
		return;
	}
	PlayerHealth -= Amount;
	LastDamageTime = Elapsed;
	PlaySfx(6);
	if (PlayerHealth <= 0.0f)
	{
		// Suit reboot at the pad; wave keeps going, health restored.
		PlayerHealth = PlayerMaxHealth;
		PlayerEnergy = PlayerMaxEnergy;
		BannerText = TEXT("Suit rebooted at the pad");
		BannerTimer = 3.0f;
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			if (ATrailerPlayer* Player = Cast<ATrailerPlayer>(PC->GetPawn()))
			{
				SpawnEffect(Player->GetActorLocation(), 300, BeamCol, 0.6f, 3.0f);
				Player->RespawnAtPad();
			}
		}
	}
}

void ATrailerGameMode::FireRepulsor(const FVector& Origin, const FVector& AimDir)
{
	const float Cost = 4.0f;
	if (PlayerEnergy < Cost)
	{
		return;
	}
	PlayerEnergy -= Cost;
	FTrailerProjectile P;
	P.Actor = Sphere(Origin, 34, RepulsorCol, false, true);
	if (P.Actor)
	{
		P.Actor->SetActorRotation(AimDir.Rotation());
		P.Actor->SetActorScale3D(FVector(1.15f, 0.34f, 0.34f));
	}
	P.Velocity = AimDir * 9500.0f;
	P.Life = 1.8f;
	P.Damage = (Loadout == 1) ? 16.0f : 24.0f;
	P.bFromPlayer = true;
	Projectiles.Add(P);
	SpawnEffect(Origin, 55, RepulsorCol, 0.14f, 1.8f);
	PlaySfx(0);
}

void ATrailerGameMode::FireMissiles(const FVector& Origin, const FVector& AimDir)
{
	const float Cost = (Loadout == 1) ? 14.0f : 24.0f;
	if (PlayerEnergy < Cost)
	{
		BannerText = TEXT("Not enough energy for missiles");
		BannerTimer = 1.4f;
		return;
	}
	PlayerEnergy -= Cost;
	const int32 Count = (Loadout == 1) ? 8 : 5;

	// Spread missiles across distinct enemies when possible.
	TArray<AStaticMeshActor*> Targets;
	for (const FTrailerEnemy& Enemy : Enemies)
	{
		if (Enemy.Root)
		{
			Targets.Add(Enemy.Root);
		}
	}
	Targets.Sort([&Origin](const AStaticMeshActor& A, const AStaticMeshActor& B)
	{
		return FVector::DistSquared(A.GetActorLocation(), Origin)
			< FVector::DistSquared(B.GetActorLocation(), Origin);
	});

	const FVector Right = FRotationMatrix(AimDir.Rotation()).GetUnitAxis(EAxis::Y);
	for (int32 i = 0; i < Count; ++i)
	{
		const float Side = (i % 2 == 0) ? -1.0f : 1.0f;
		const FVector Start = Origin + Right * Side * 70.0f + FVector(0, 0, 30 + (i / 2) * 18.0f);
		FTrailerProjectile P;
		P.Actor = Cone(Start, 34, 95, MissileCol, FRotator(-90, 0, 0), true);
		if (P.Actor)
		{
			// Cone tip is +Z; rotate +Z onto the launch direction.
			const FVector LaunchDir = (AimDir * 0.55f + FVector::UpVector * 0.85f
				+ Right * Side * 0.35f).GetSafeNormal();
			P.Actor->SetActorRotation(FQuat::FindBetweenNormals(FVector::UpVector, LaunchDir).Rotator());
		}
		P.Velocity = (AimDir * 0.55f + FVector::UpVector * 0.85f + Right * Side * 0.35f).GetSafeNormal() * 2600.0f;
		P.Life = 6.0f;
		P.Damage = (Loadout == 1) ? 46.0f : 34.0f;
		P.bFromPlayer = true;
		P.bHoming = true;
		if (Targets.Num() > 0)
		{
			P.Target = Targets[i % Targets.Num()];
		}
		Projectiles.Add(P);
		SpawnEffect(Start, 60, MissileCol, 0.25f, 2.0f);
	}
	PlaySfx(1);
}

void ATrailerGameMode::ReleaseUnibeam(const FVector& Origin, const FVector& AimDir, float Charge)
{
	const float Cost = ((Loadout == 2) ? 18.0f : 30.0f) * FMath::Max(Charge, 0.25f);
	if (PlayerEnergy < Cost * 0.5f)
	{
		BannerText = TEXT("Not enough energy for unibeam");
		BannerTimer = 1.4f;
		return;
	}
	PlayerEnergy = FMath::Max(0.0f, PlayerEnergy - Cost);

	const float Range = 12500.0f;
	const FVector End = Origin + AimDir * Range;
	// Beam visual: stretched cylinder from chest to aim point.
	if (BeamActor)
	{
		BeamActor->Destroy();
	}
	BeamActor = Cylinder((Origin + End) * 0.5f, 46.0f + Charge * 85.0f, Range, BeamCol,
		FRotator::ZeroRotator, false, true);
	if (BeamActor)
	{
		// Cylinder axis is Z; rotate Z onto the aim direction.
		const FQuat Q = FQuat::FindBetweenNormals(FVector::UpVector, AimDir);
		BeamActor->SetActorRotation(Q.Rotator());
	}
	BeamTimer = 0.38f;
	SpawnEffect(Origin, 120 + Charge * 160, BeamCol, 0.3f, 2.2f);
	PlaySfx(2);

	// Damage everything close to the beam line.
	const float Damage = ((Loadout == 2) ? 260.0f : 170.0f) * (0.35f + Charge);
	for (int32 i = Enemies.Num() - 1; i >= 0; --i)
	{
		if (!Enemies[i].Root)
		{
			continue;
		}
		const FVector Loc = Enemies[i].Root->GetActorLocation();
		const float Along = FVector::DotProduct(Loc - Origin, AimDir);
		if (Along < 0.0f || Along > Range)
		{
			continue;
		}
		const FVector Closest = Origin + AimDir * Along;
		const float Radius = Enemies[i].bMech ? 330.0f : 190.0f;
		if (FVector::Dist(Loc, Closest) < Radius + Charge * 130.0f)
		{
			DamageEnemy(i, Damage, Loc);
		}
	}
}

void ATrailerGameMode::MeleeStrike(const FVector& Origin, const FVector& AimDir)
{
	PlaySfx(5);
	SpawnEffect(Origin + AimDir * 230.0f, 110, BeamCol, 0.2f, 2.0f);
	for (int32 i = Enemies.Num() - 1; i >= 0; --i)
	{
		if (!Enemies[i].Root)
		{
			continue;
		}
		const FVector To = Enemies[i].Root->GetActorLocation() - Origin;
		const float Range = Enemies[i].bMech ? 620.0f : 460.0f;
		if (To.Size() < Range && FVector::DotProduct(AimDir, To.GetSafeNormal()) > 0.35f)
		{
			Enemies[i].Velocity += AimDir * 900.0f;
			DamageEnemy(i, Enemies[i].bMech ? 55.0f : 85.0f, Enemies[i].Root->GetActorLocation());
		}
	}
}

void ATrailerGameMode::UpdateEnemies(float DeltaSeconds)
{
	APawn* Pawn = nullptr;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		Pawn = PC->GetPawn();
	}
	if (!Pawn)
	{
		return;
	}
	const FVector PlayerLoc = Pawn->GetActorLocation();

	for (FTrailerEnemy& Enemy : Enemies)
	{
		if (!Enemy.Root)
		{
			continue;
		}
		FVector Loc = Enemy.Root->GetActorLocation();
		const FVector ToPlayer = PlayerLoc - Loc;
		const float Dist = ToPlayer.Size();
		const FVector Dir = Dist > 1.0f ? ToPlayer / Dist : FVector::ForwardVector;

		// Face the player (yaw only).
		Enemy.Root->SetActorRotation(FRotator(0, Dir.Rotation().Yaw, 0));

		if (Enemy.bMech)
		{
			// Ground mech: stomps toward the plaza / player, stays grounded.
			FVector FlatDir(Dir.X, Dir.Y, 0);
			FlatDir = FlatDir.GetSafeNormal();
			if (Dist > 1500.0f)
			{
				Loc += FlatDir * 330.0f * DeltaSeconds;
			}
			Loc.Z = 362.0f + FMath::Abs(FMath::Sin(Elapsed * 3.2f + Enemy.Phase)) * 26.0f;
			Enemy.Root->SetActorLocation(Loc);

			Enemy.ShootCooldown -= DeltaSeconds;
			if (Enemy.ShootCooldown <= 0.0f && Dist < 9500.0f)
			{
				Enemy.ShootCooldown = 2.4f;
				for (int32 Burst = 0; Burst < 3; ++Burst)
				{
					FTrailerProjectile P;
					const FVector Start = Loc + FVector(0, (Burst - 1) * 300.0f, 260);
					P.Actor = Sphere(Start, 42, EnemyShotCol, false, true);
					const FVector Aim = (PlayerLoc + FVector(FMath::FRandRange(-260, 260),
						FMath::FRandRange(-260, 260), FMath::FRandRange(-160, 160)) - Start).GetSafeNormal();
					P.Velocity = Aim * 4200.0f;
					P.Life = 3.5f;
					P.Damage = 9.0f;
					P.bFromPlayer = false;
					Projectiles.Add(P);
				}
				PlaySfx(0);
			}
			// Slam if the player gets close and low.
			if (Dist < 760.0f && PlayerLoc.Z < 900.0f && Enemy.ShootCooldown > 0.4f)
			{
				Enemy.ShootCooldown = 0.4f;
				SpawnEffect(Loc + FVector(0, 0, -260), 520, MissileCol, 0.45f, 2.6f);
				DamagePlayer(16.0f);
				PlaySfx(4);
			}
		}
		else
		{
			// Drone: closes to mid range, strafes/orbits, bobs, keeps altitude.
			const float Desired = 2600.0f;
			FVector Wish = FVector::ZeroVector;
			if (Dist > Desired + 500.0f)
			{
				Wish += Dir * 1150.0f;
			}
			else if (Dist < Desired - 700.0f)
			{
				Wish -= Dir * 850.0f;
			}
			const FVector Strafe = FVector::CrossProduct(FVector::UpVector, Dir)
				* FMath::Sin(Elapsed * 0.9f + Enemy.Phase) * 760.0f;
			Wish += Strafe;
			Wish.Z += FMath::Sin(Elapsed * 1.7f + Enemy.Phase) * 320.0f;
			Enemy.Velocity = FMath::VInterpTo(Enemy.Velocity, Wish, DeltaSeconds, 2.2f);
			Loc += Enemy.Velocity * DeltaSeconds;
			Loc.X = FMath::Clamp(Loc.X, -ArenaHalf, ArenaHalf);
			Loc.Y = FMath::Clamp(Loc.Y, -ArenaHalf, ArenaHalf);
			Loc.Z = FMath::Clamp(Loc.Z, 650.0f, 5600.0f);
			if (PointInBuilding(Loc))
			{
				Loc.Z += 1400.0f * DeltaSeconds; // climb out of towers
			}
			Enemy.Root->SetActorLocation(Loc);

			Enemy.ShootCooldown -= DeltaSeconds;
			if (Enemy.ShootCooldown <= 0.0f && Dist < 8200.0f)
			{
				Enemy.ShootCooldown = FMath::FRandRange(1.7f, 3.0f);
				FTrailerProjectile P;
				P.Actor = Sphere(Loc + Dir * 120.0f, 34, EnemyShotCol, false, true);
				const FVector Aim = (PlayerLoc + FVector(FMath::FRandRange(-330, 330),
					FMath::FRandRange(-330, 330), FMath::FRandRange(-220, 220)) - Loc).GetSafeNormal();
				P.Velocity = Aim * 4600.0f;
				P.Life = 3.2f;
				P.Damage = 7.0f;
				P.bFromPlayer = false;
				Projectiles.Add(P);
			}
		}
	}
}

void ATrailerGameMode::UpdateProjectiles(float DeltaSeconds)
{
	APawn* Pawn = nullptr;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		Pawn = PC->GetPawn();
	}
	const FVector PlayerLoc = Pawn ? Pawn->GetActorLocation() : FVector::ZeroVector;

	for (int32 i = Projectiles.Num() - 1; i >= 0; --i)
	{
		FTrailerProjectile& P = Projectiles[i];
		if (!P.Actor)
		{
			Projectiles.RemoveAt(i);
			continue;
		}
		P.Life -= DeltaSeconds;

		if (P.bHoming && P.Target)
		{
			const FVector ToTarget = P.Target->GetActorLocation() - P.Actor->GetActorLocation();
			const FVector Desired = ToTarget.GetSafeNormal() * 5400.0f;
			P.Velocity = FMath::VInterpTo(P.Velocity, Desired, DeltaSeconds, 3.4f);
			P.Actor->SetActorRotation(FQuat::FindBetweenNormals(FVector::UpVector, P.Velocity.GetSafeNormal()).Rotator());
		}

		const FVector NewLoc = P.Actor->GetActorLocation() + P.Velocity * DeltaSeconds;
		P.Actor->SetActorLocation(NewLoc);

		bool bDead = P.Life <= 0.0f || NewLoc.Z < 12.0f
			|| FMath::Abs(NewLoc.X) > ArenaHalf + 1200.0f
			|| FMath::Abs(NewLoc.Y) > ArenaHalf + 1200.0f
			|| NewLoc.Z > ArenaCeiling + 1500.0f;

		if (!bDead && PointInBuilding(NewLoc))
		{
			SpawnEffect(NewLoc, 90, MissileCol, 0.25f, 2.0f);
			bDead = true;
		}

		if (!bDead && P.bFromPlayer)
		{
			for (int32 E = Enemies.Num() - 1; E >= 0; --E)
			{
				if (!Enemies[E].Root)
				{
					continue;
				}
				const float Radius = Enemies[E].bMech ? 330.0f : 165.0f;
				if (FVector::Dist(NewLoc, Enemies[E].Root->GetActorLocation()) < Radius)
				{
					DamageEnemy(E, P.Damage, NewLoc);
					bDead = true;
					break;
				}
			}
		}
		else if (!bDead && !P.bFromPlayer && Pawn)
		{
			if (FVector::Dist(NewLoc, PlayerLoc) < 150.0f)
			{
				DamagePlayer(P.Damage);
				SpawnEffect(NewLoc, 90, EnemyShotCol, 0.25f, 2.0f);
				bDead = true;
			}
		}

		if (bDead)
		{
			if (P.bHoming)
			{
				SpawnEffect(NewLoc, 130, MissileCol, 0.3f, 2.4f);
			}
			P.Actor->Destroy();
			Projectiles.RemoveAt(i);
		}
	}
}

void ATrailerGameMode::UpdateEffects(float DeltaSeconds)
{
	for (int32 i = Effects.Num() - 1; i >= 0; --i)
	{
		FTrailerEffect& Effect = Effects[i];
		Effect.Life -= DeltaSeconds;
		if (!Effect.Actor || Effect.Life <= 0.0f)
		{
			if (Effect.Actor) Effect.Actor->Destroy();
			Effects.RemoveAt(i);
			continue;
		}
		const float T = 1.0f - Effect.Life / Effect.MaxLife;
		const float Scale = FMath::Lerp(Effect.StartScale, Effect.StartScale * Effect.EndScale, T);
		Effect.Actor->SetActorScale3D(FVector(Scale));
	}
	if (BeamTimer > 0.0f)
	{
		BeamTimer -= DeltaSeconds;
		if (BeamTimer <= 0.0f && BeamActor)
		{
			BeamActor->Destroy();
			BeamActor = nullptr;
		}
	}
}

namespace
{
	// Procedural PCM one-shots: no audio assets needed.
	TArray<int16> MakeSfx(int32 Kind, int32 SampleRate)
	{
		const float Durations[] = { 0.22f, 0.55f, 0.65f, 0.16f, 0.7f, 0.28f, 0.25f, 0.6f };
		const float Duration = Durations[FMath::Clamp(Kind, 0, 7)];
		const int32 Count = static_cast<int32>(Duration * SampleRate);
		TArray<int16> Samples;
		Samples.SetNum(Count);
		FRandomStream Rand(Kind * 131 + 17);
		float Brown = 0.0f;
		for (int32 i = 0; i < Count; ++i)
		{
			const float T = static_cast<float>(i) / SampleRate;
			const float Frac = static_cast<float>(i) / FMath::Max(Count, 1);
			const float Env = FMath::Pow(1.0f - Frac, 1.6f);
			Brown = Brown * 0.92f + Rand.FRandRange(-1.0f, 1.0f) * 0.16f;
			float V = 0.0f;
			switch (Kind)
			{
			case 0: // repulsor: falling zap
				V = 0.42f * FMath::Sin(2.0f * PI * (1500.0f - 1050.0f * Frac) * T) * Env;
				break;
			case 1: // missile launch: noise whoosh rising
				V = (Brown * 1.5f + 0.16f * FMath::Sin(2.0f * PI * (300.0f + 700.0f * Frac) * T)) * Env;
				break;
			case 2: // unibeam: deep hum + crackle
				V = (0.38f * FMath::Sin(2.0f * PI * 92.0f * T)
					+ 0.22f * FMath::Sin(2.0f * PI * 184.0f * T)
					+ Brown * 0.8f) * Env;
				break;
			case 3: // hit tick
				V = 0.35f * FMath::Sin(2.0f * PI * 2100.0f * T) * Env + Brown * 0.5f * Env;
				break;
			case 4: // explosion: brown-noise boom
				V = Brown * 3.2f * Env + 0.30f * FMath::Sin(2.0f * PI * 58.0f * T) * Env;
				break;
			case 5: // melee whoosh
				V = Brown * 1.8f * FMath::Sin(PI * Frac);
				break;
			case 6: // hurt thud
				V = 0.45f * FMath::Sin(2.0f * PI * 130.0f * T) * Env + Brown * Env;
				break;
			default: // thruster swell
				V = (Brown * 1.6f + 0.10f * FMath::Sin(2.0f * PI * 220.0f * T))
					* FMath::Sin(PI * Frac);
				break;
			}
			Samples[i] = static_cast<int16>(FMath::Clamp(V, -0.92f, 0.92f) * 32767.0f);
		}
		return Samples;
	}
}

void ATrailerGameMode::PlaySfx(int32 Kind)
{
	if (bMuted)
	{
		return;
	}
	const int32 SampleRate = 22050;
	const TArray<int16> Samples = MakeSfx(Kind, SampleRate);
	USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
	Wave->SetSampleRate(SampleRate);
	Wave->NumChannels = 1;
	Wave->Duration = static_cast<float>(Samples.Num()) / SampleRate;
	Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),
		Samples.Num() * sizeof(int16));

	// Small round-robin pool so rapid fire does not pile up components.
	UAudioComponent* Audio = nullptr;
	if (SfxPool.Num() < 6)
	{
		Audio = NewObject<UAudioComponent>(this);
		Audio->bAutoActivate = false;
		Audio->bAllowSpatialization = false;
		Audio->RegisterComponent();
		SfxPool.Add(Audio);
	}
	else
	{
		Audio = SfxPool[SfxIndex % SfxPool.Num()];
		++SfxIndex;
	}
	if (Audio)
	{
		Audio->Stop();
		Audio->SetSound(Wave);
		Audio->SetVolumeMultiplier(0.55f);
		Audio->Play();
	}
}

void ATrailerGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;
	HitMarkerTimer = FMath::Max(0.0f, HitMarkerTimer - DeltaSeconds);
	if (BannerTimer > 0.0f && BannerTimer < 900.0f)
	{
		BannerTimer = FMath::Max(0.0f, BannerTimer - DeltaSeconds);
	}

	// Train rolls through the arena and wraps around.
	TrainX += 2100.0f * DeltaSeconds;
	if (TrainX > 12500.0f)
	{
		TrainX = -12500.0f;
	}
	for (int32 i = 0; i < TrainParts.Num(); ++i)
	{
		if (!TrainParts[i])
		{
			continue;
		}
		const int32 Car = i / 3;
		FVector Loc = TrainParts[i]->GetActorLocation();
		Loc.X = TrainX - Car * 980.0f;
		TrainParts[i]->SetActorLocation(Loc);
	}

	if (!bStarted)
	{
		return;
	}

	// Energy regen + slow health regen after a breather.
	PlayerEnergy = FMath::Min(PlayerMaxEnergy, PlayerEnergy + 11.0f * DeltaSeconds);
	if (Elapsed - LastDamageTime > 5.0f && PlayerHealth > 0.0f)
	{
		PlayerHealth = FMath::Min(PlayerMaxHealth, PlayerHealth + 4.5f * DeltaSeconds);
	}

	UpdateEnemies(DeltaSeconds);
	UpdateProjectiles(DeltaSeconds);
	UpdateEffects(DeltaSeconds);

	// Wave flow.
	if (!bVictory && Enemies.Num() == 0)
	{
		WaveDelay += DeltaSeconds;
		if (WaveDelay > 2.2f)
		{
			WaveDelay = 0.0f;
			if (Wave >= 3 && !bEndless)
			{
				bVictory = true;
				BannerText = TEXT("Arena clear");
				BannerTimer = 999.0f;
			}
			else
			{
				SpawnWave(Wave + 1);
			}
		}
	}
	else
	{
		WaveDelay = 0.0f;
	}

	// Victory screen: Enter continues into endless waves.
	if (bVictory)
	{
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			if (PC->IsInputKeyDown(EKeys::Enter) || PC->IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom))
			{
				bVictory = false;
				bEndless = true;
				BannerText = TEXT("Endless waves");
				BannerTimer = 3.0f;
				SpawnWave(4);
			}
		}
	}
}
