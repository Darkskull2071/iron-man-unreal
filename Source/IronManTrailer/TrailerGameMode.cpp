#include "TrailerGameMode.h"
#include "TrailerPlayer.h"
#include "TrailerHUD.h"

#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/SkyLight.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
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
	const FLinearColor Asphalt(0.11f, 0.11f, 0.13f);
	const FLinearColor Sidewalk(0.40f, 0.40f, 0.42f);
	const FLinearColor PlazaCol(0.38f, 0.36f, 0.33f);
	const FLinearColor RoadLine(0.90f, 0.75f, 0.22f);
	const FLinearColor Crosswalk(0.80f, 0.82f, 0.85f);
	const FLinearColor GlassBlue(0.20f, 0.36f, 0.54f);
	const FLinearColor GlassTeal(0.15f, 0.40f, 0.44f);
	const FLinearColor GlassDark(0.13f, 0.18f, 0.26f);
	const FLinearColor Concrete(0.54f, 0.52f, 0.49f);
	const FLinearColor Limestone(0.66f, 0.62f, 0.54f);
	const FLinearColor BrickCol(0.46f, 0.27f, 0.19f);
	const FLinearColor BrickDark(0.36f, 0.20f, 0.15f);
	const FLinearColor DarkTower(0.19f, 0.21f, 0.27f);
	const FLinearColor WindowWarm(1.00f, 0.80f, 0.42f);
	const FLinearColor WindowCool(0.62f, 0.82f, 1.00f);
	const FLinearColor MetalDark(0.15f, 0.16f, 0.19f);
	const FLinearColor MetalMid(0.44f, 0.46f, 0.51f);
	const FLinearColor SteelBlue(0.30f, 0.42f, 0.55f);
	const FLinearColor RiverCol(0.10f, 0.34f, 0.42f);
	const FLinearColor ParkGreen(0.20f, 0.42f, 0.22f);
	const FLinearColor TreeGreen(0.16f, 0.38f, 0.18f);
	const FLinearColor TrunkCol(0.30f, 0.20f, 0.13f);
	const FLinearColor TrainCol(0.72f, 0.74f, 0.78f);
	const FLinearColor TrainStripe(0.72f, 0.15f, 0.11f);
	const FLinearColor PadCol(0.20f, 0.85f, 0.55f);
	// Modular facade palette (v0.1.3).
	const FLinearColor FacadeGlassLit(1.00f, 0.72f, 0.34f);
	const FLinearColor FacadeGlassReflect(0.34f, 0.52f, 0.72f);
	const FLinearColor FacadeGlassDark(0.10f, 0.14f, 0.20f);
	const FLinearColor FacadeStonePier(0.74f, 0.70f, 0.62f);
	const FLinearColor FacadeBrickPier(0.52f, 0.32f, 0.22f);
	const FLinearColor FacadeAwningRed(0.55f, 0.16f, 0.13f);
	const FLinearColor FacadeAwningTeal(0.10f, 0.42f, 0.44f);
	const FLinearColor FacadeAwningNavy(0.13f, 0.20f, 0.42f);
	const FLinearColor FacadeSignGlow(0.25f, 0.85f, 0.80f);

	// City layout (cm). Tight Manhattan-ish grid: avenues along Y and
	// streets along X every 60 m, dense blocks between them. A Chicago-
	// style river cuts through at X = RiverX and an elevated loop train
	// circles downtown. ~900 m across, taller/denser in the core.
	constexpr float BlockPitch = 6000.0f;
	constexpr int32 GridHalf = 7;              // blocks -7..7
	constexpr float RiverX = 18000.0f;
	constexpr float RiverHalfWidth = 2600.0f;  // 52 m wide river
	constexpr float LoopHalf = 15000.0f;       // elevated loop half-extent
	constexpr float LoopZ = 1150.0f;           // elevated track height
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
	// Spawn standing in the central plaza, looking across downtown.
	ATrailerPlayer* Player = GetWorld()->SpawnActor<ATrailerPlayer>(
		FVector(-1500, -1500, 130), FRotator(-6, 45, 0), Params);

	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (Player)
		{
			PC->Possess(Player);
		}
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
	BannerText = TEXT("Iron Man Game Unreal v0.1.4 - WASD walk, Shift sprint, Space jump, F fly, U update");
	BannerTimer = 9.0f;
	CheckForUpdate(); // silent auto-check; banner only if an update exists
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

UInstancedStaticMeshComponent* ATrailerGameMode::BucketFor(UStaticMesh* Mesh,
	const FLinearColor& Color, bool bCollide, bool bCastShadow, bool bMovable)
{
	const FString Key = FString::Printf(TEXT("%s|%s|%d|%d|%d"),
		Mesh ? *Mesh->GetName() : TEXT("none"), *Color.ToString(),
		bCollide ? 1 : 0, bCastShadow ? 1 : 0, bMovable ? 1 : 0);
	if (TObjectPtr<UInstancedStaticMeshComponent>* Found = Buckets.Find(Key))
	{
		return *Found;
	}
	if (!CityActor)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		CityActor = GetWorld()->SpawnActor<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
		if (CityActor && !CityActor->GetRootComponent())
		{
			USceneComponent* Root = NewObject<USceneComponent>(CityActor);
			// Static root for static ISM buckets: a static component
			// cannot attach to a movable parent (52 attach errors and
			// an invisible city in v0.1.1's first PIE run).
			Root->SetMobility(EComponentMobility::Static);
			CityActor->SetRootComponent(Root);
			Root->RegisterComponent();
		}
	}
	if (!CityActor)
	{
		return nullptr;
	}
	UInstancedStaticMeshComponent* Comp = NewObject<UInstancedStaticMeshComponent>(CityActor);
	Comp->SetStaticMesh(Mesh);
	Comp->SetMaterial(0, MaterialFor(Color));
	Comp->SetMobility(bMovable ? EComponentMobility::Movable : EComponentMobility::Static);
	Comp->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics
		: ECollisionEnabled::NoCollision);
	Comp->SetCastShadow(bCastShadow);
	Comp->bUseAsOccluder = bCollide;
	CityActor->AddInstanceComponent(Comp);
	Comp->AttachToComponent(CityActor->GetRootComponent(),
		FAttachmentTransformRules::KeepWorldTransform);
	Comp->RegisterComponent();
	Buckets.Add(Key, Comp);
	return Comp;
}

void ATrailerGameMode::AddInstance(UStaticMesh* Mesh, const FVector& Location,
	const FVector& SizeCm, const FLinearColor& Color, const FRotator& Rotation,
	bool bCollide, bool bCastShadow)
{
	if (UInstancedStaticMeshComponent* Comp = BucketFor(Mesh, Color, bCollide, bCastShadow))
	{
		Comp->AddInstance(FTransform(Rotation, Location, SizeCm / 100.0f));
	}
}

void ATrailerGameMode::Box(const FVector& Loc, const FVector& Size, const FLinearColor& Color,
	const FRotator& Rot, bool bCollide, bool bCastShadow)
{
	AddInstance(CubeMesh, Loc, Size, Color, Rot, bCollide, bCastShadow);
}

void ATrailerGameMode::Cyl(const FVector& Loc, float Diameter, float Height,
	const FLinearColor& Color, const FRotator& Rot, bool bCollide, bool bCastShadow)
{
	AddInstance(CylinderMesh, Loc, FVector(Diameter, Diameter, Height), Color, Rot,
		bCollide, bCastShadow);
}

void ATrailerGameMode::Sph(const FVector& Loc, float Diameter, const FLinearColor& Color,
	bool bCollide, bool bCastShadow)
{
	AddInstance(SphereMesh, Loc, FVector(Diameter), Color, FRotator::ZeroRotator,
		bCollide, bCastShadow);
}

AStaticMeshActor* ATrailerGameMode::SpawnMovableBox(const FVector& Loc, const FVector& Size,
	const FLinearColor& Color)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(
		Loc, FRotator::ZeroRotator, Params);
	if (!Actor)
	{
		return nullptr;
	}
	UStaticMeshComponent* Comp = Actor->GetStaticMeshComponent();
	Comp->SetStaticMesh(CubeMesh);
	Comp->SetMaterial(0, MaterialFor(Color));
	Comp->SetMobility(EComponentMobility::Movable);
	Comp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Actor->SetActorScale3D(Size / 100.0f);
	return Actor;
}

void ATrailerGameMode::BuildWorld()
{
	BuildLighting();
	BuildCity();
	BuildRiverAndBridges();
	BuildElevatedLoop();
	BuildTraffic();
}

void ATrailerGameMode::BuildLighting()
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	// One directional sun only - no dynamic point lights anywhere, Ally rule.
	Sun = GetWorld()->SpawnActor<ADirectionalLight>(FVector(0, 0, 20000), FRotator(-52, 38, 0), Params);
	if (Sun)
	{
		UDirectionalLightComponent* SunComp = Sun->GetComponent();
		SunComp->SetMobility(EComponentMobility::Movable);
		SunComp->SetIntensity(7.5f);
		SunComp->SetLightColor(FLinearColor(1.0f, 0.93f, 0.82f));
		SunComp->SetCastShadows(true);
		// Shadows only matter near the player; cap the distance hard.
		SunComp->DynamicShadowDistanceMovableLight = 22000.0f;
		SunComp->SetVolumetricScatteringIntensity(0.5f);
	}

	// Sky atmosphere via component on a plain actor (no ASkyAtmosphere
	// actor header in UE 5.9 - that missing include broke v0.1.0's build).
	if (AActor* SkyActor = GetWorld()->SpawnActor<AActor>(
			FVector::ZeroVector, FRotator::ZeroRotator, Params))
	{
		USkyAtmosphereComponent* Atmo = NewObject<USkyAtmosphereComponent>(SkyActor);
		SkyActor->SetRootComponent(Atmo);
		SkyActor->AddInstanceComponent(Atmo);
		Atmo->RegisterComponent();
	}
	if (ASkyLight* Sky = GetWorld()->SpawnActor<ASkyLight>(FVector(0, 0, 6000), FRotator::ZeroRotator, Params))
	{
		Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
		Sky->GetLightComponent()->SetIntensity(1.1f);
		Sky->GetLightComponent()->SetLightColor(FLinearColor(0.62f, 0.74f, 0.95f));
	}

	// Haze doubles as the draw-distance limiter: far towers fade instead
	// of popping. Colour kept dark (UE 5.9 inscattering runs bright).
	if (AExponentialHeightFog* Fog = GetWorld()->SpawnActor<AExponentialHeightFog>(
			FVector(0, 0, 120), FRotator::ZeroRotator, Params))
	{
		UExponentialHeightFogComponent* FogComp = Fog->GetComponent();
		FogComp->SetFogDensity(0.0038f);
		FogComp->SetFogHeightFalloff(0.06f);
		FogComp->FogInscatteringLuminance = FLinearColor(0.050f, 0.065f, 0.090f);
		FogComp->DirectionalInscatteringLuminance = FLinearColor(0.05f, 0.045f, 0.035f);
		FogComp->SetVolumetricFog(true);
		FogComp->VolumetricFogExtinctionScale = 0.30f;
		FogComp->VolumetricFogAlbedo = FColor(150, 170, 205);
		FogComp->VolumetricFogEmissive = FLinearColor(0.004f, 0.005f, 0.007f);
	}

	if (APostProcessVolume* PP = GetWorld()->SpawnActor<APostProcessVolume>(
			FVector::ZeroVector, FRotator::ZeroRotator, Params))
	{
		PP->bUnbound = true;
		FPostProcessSettings& S = PP->Settings;
		S.bOverride_BloomIntensity = true;
		S.BloomIntensity = 0.35f;
		S.bOverride_BloomThreshold = true;
		S.BloomThreshold = 1.0f;
		S.bOverride_VignetteIntensity = true;
		S.VignetteIntensity = 0.22f;
		S.bOverride_AutoExposureMinBrightness = true;
		S.AutoExposureMinBrightness = 0.55f;
		S.bOverride_AutoExposureMaxBrightness = true;
		S.AutoExposureMaxBrightness = 1.9f;
		S.bOverride_WhiteTemp = true;
		S.WhiteTemp = 6500.0f;
	}
}


void ATrailerGameMode::AddFacade(float Bx, float By, float W, float D, float BaseZ,
	float Height, int32 Style, bool bGroundFloor, FRandomStream& Rand)
{
	// Styles: 0 glass curtain wall, 1 stone grid, 2 brick, 3 modern slab.
	// Every module is a scaled cube in an existing colour bucket: static
	// mobility (city root is static), no collision, no shadows, so tens
	// of thousands of facade pieces cost a handful of draw calls.
	const FLinearColor PierCol = (Style == 1) ? FacadeStonePier
		: (Style == 2) ? FacadeBrickPier
		: (Style == 3) ? MetalDark : SteelBlue;
	const FLinearColor BandCol = (Style == 1) ? Limestone
		: (Style == 2) ? BrickDark : MetalMid;
	const float LitChance = (Style == 0) ? 0.16f : 0.28f;
	const float GroundH = bGroundFloor ? 560.0f : 160.0f;
	const float UsableH = FMath::Max(Height - GroundH - 140.0f, 300.0f);
	const int32 Rows = FMath::Clamp(FMath::RoundToInt(UsableH / 820.0f), 1, 20);
	const float RowH = UsableH / Rows;

	// Cornice / parapet crown module at the top of this tier.
	Box(FVector(Bx, By, BaseZ + Height - 45.0f), FVector(W + 90.0f, D + 90.0f, 90.0f),
		BandCol, FRotator::ZeroRotator, false, false);
	++FacadeInstances;

	for (int32 Face = 0; Face < 4; ++Face)
	{
		// Face 0/1: south/north (normal Y, width W). Face 2/3: west/east.
		const bool bAlongX = Face < 2;
		const float Sign = (Face % 2 == 0) ? -1.0f : 1.0f;
		const float FaceW = bAlongX ? W : D;
		const float HalfDepth = (bAlongX ? D : W) * 0.5f;
		const int32 Bays = FMath::Clamp(FMath::RoundToInt(FaceW / 520.0f), 3, 8);
		const float BayW = FaceW / Bays;

		auto Place = [&](float Along, float Out, float Z, float AlongSize,
			float Thick, float ZSize, const FLinearColor& Col,
			const FRotator& Rot = FRotator::ZeroRotator)
		{
			const FVector Loc = bAlongX
				? FVector(Bx + Along, By + Sign * (HalfDepth + Out), Z)
				: FVector(Bx + Sign * (HalfDepth + Out), By + Along, Z);
			const FVector Size = bAlongX
				? FVector(AlongSize, Thick, ZSize) : FVector(Thick, AlongSize, ZSize);
			Box(Loc, Size, Col, Rot, false, false);
			++FacadeInstances;
		};

		// Vertical piers / mullions, one full-height module per bay line.
		for (int32 Bay = 0; Bay <= Bays; ++Bay)
		{
			const float Along = -FaceW * 0.5f + Bay * BayW;
			Place(Along, 8.0f, BaseZ + GroundH + UsableH * 0.5f,
				(Style == 0) ? 34.0f : 58.0f, 26.0f, UsableH, PierCol);
		}
		// Window panel modules + floor bands, row by row.
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			const float Z = BaseZ + GroundH + RowH * (Row + 0.5f);
			Place(0.0f, 10.0f, BaseZ + GroundH + RowH * Row,
				FaceW * 0.99f, 30.0f, (Style == 1) ? 52.0f : 34.0f, BandCol);
			for (int32 Bay = 0; Bay < Bays; ++Bay)
			{
				const float Along = -FaceW * 0.5f + BayW * (Bay + 0.5f);
				const float Roll = Rand.FRand();
				FLinearColor Panel;
				if (Roll < LitChance)
				{
					Panel = (Rand.FRand() < 0.72f) ? FacadeGlassLit : WindowCool;
				}
				else if (Style == 0)
				{
					Panel = (Roll < 0.62f) ? FacadeGlassReflect : FacadeGlassDark;
				}
				else
				{
					Panel = (Roll < 0.55f) ? FacadeGlassDark : GlassDark;
				}
				Place(Along, 4.0f, Z, BayW - 62.0f, 14.0f, RowH - 72.0f, Panel);
			}
		}

		if (bGroundFloor)
		{
			// Storefront module: glass base, awning, signage glow strip.
			Place(0.0f, 6.0f, BaseZ + 250.0f, FaceW * 0.92f, 16.0f, 420.0f,
				(Rand.FRand() < 0.5f) ? WindowWarm : FacadeGlassReflect);
			const FLinearColor AwningCols[] = {
				FacadeAwningRed, FacadeAwningTeal, FacadeAwningNavy };
			const FLinearColor Awning = AwningCols[Rand.RandRange(0, 2)];
			// Sloped awning: tilt around the face's horizontal axis.
			// Roll for north/south faces, pitch for east/west, outer
			// edge down either way.
			const FRotator AwningRot = bAlongX
				? FRotator(0, 0, Sign * 24.0f) : FRotator(-Sign * 24.0f, 0, 0);
			Place(0.0f, 95.0f, BaseZ + 500.0f, FaceW * 0.94f, 190.0f, 22.0f,
				Awning, AwningRot);
			const FLinearColor SignCols[] = {
				FacadeSignGlow, WindowWarm, TrainStripe, WindowCool };
			Place(0.0f, 14.0f, BaseZ + 545.0f, FaceW * 0.80f, 20.0f, 46.0f,
				SignCols[Rand.RandRange(0, 3)]);
		}
	}
}

void ATrailerGameMode::BuildCity()
{
	const float Extent = (GridHalf + 1) * BlockPitch; // 48000
	// Ground slab (roads show between sidewalk blocks) + outer apron.
	Box(FVector(0, 0, -70), FVector(Extent * 2 + 4000, Extent * 2 + 4000, 140), Asphalt,
		FRotator::ZeroRotator, true, false);

	// Avenue / street centre-line dashes, instanced, visual only.
	for (int32 i = -GridHalf - 1; i <= GridHalf + 1; ++i)
	{
		const float P = (i + 0.5f) * BlockPitch; // roads sit between blocks
		for (int32 Dash = -40; Dash <= 40; ++Dash)
		{
			const float D = Dash * 1150.0f;
			if (FMath::Abs(P - RiverX) > RiverHalfWidth + 400.0f)
			{
				Box(FVector(P, D, 6), FVector(24, 430, 6), RoadLine,
					FRotator::ZeroRotator, false, false);
			}
			Box(FVector(D, P, 7), FVector(430, 24, 6), RoadLine,
				FRotator::ZeroRotator, false, false);
		}
	}

	const FLinearColor TowerCols[] = {
		GlassBlue, GlassTeal, GlassDark, Concrete, Limestone,
		BrickCol, BrickDark, DarkTower, SteelBlue, Concrete
	};
	FRandomStream Rand(20261227);
	int32 BuildingIndex = 0;

	for (int32 BlockX = -GridHalf; BlockX <= GridHalf; ++BlockX)
	{
		for (int32 BlockY = -GridHalf; BlockY <= GridHalf; ++BlockY)
		{
			const float Cx = BlockX * BlockPitch;
			const float Cy = BlockY * BlockPitch;
			const float Dist = FMath::Sqrt(Cx * Cx + Cy * Cy);
			const bool bRiverBlock = FMath::Abs(Cx - RiverX) < RiverHalfWidth + 2200.0f;
			const bool bPlaza = (BlockX == 0 && BlockY == 0);
			const bool bPark = (BlockX == -3 && BlockY == 2) || (BlockX == 2 && BlockY == -4);

			// Sidewalk slab for every block (river blocks handled later).
			if (!bRiverBlock)
			{
				Box(FVector(Cx, Cy, 9), FVector(4700, 4700, 18),
					(bPlaza ? PlazaCol : (bPark ? ParkGreen : Sidewalk)),
					FRotator::ZeroRotator, true, false);
			}
			if (bRiverBlock)
			{
				continue;
			}
			if (bPlaza)
			{
				// Central plaza: pad, fountain, trees, benches.
				Cyl(FVector(0, 0, 26), 1500, 20, MetalDark);
				Cyl(FVector(0, 0, 40), 1280, 10, PadCol, FRotator::ZeroRotator, false, false);
				Cyl(FVector(1500, 1500, 55), 900, 80, Concrete);
				Cyl(FVector(1500, 1500, 100), 780, 16, RiverCol, FRotator::ZeroRotator, false, false);
				for (int32 T = 0; T < 10; ++T)
				{
					const float A = T * 36.0f * PI / 180.0f;
					const float Tx = FMath::Cos(A) * 1950.0f;
					const float Ty = FMath::Sin(A) * 1950.0f;
					Cyl(FVector(Tx, Ty, 190), 34, 380, TrunkCol);
					Sph(FVector(Tx, Ty, 560), 430, TreeGreen, false, true);
				}
				continue;
			}
			if (bPark)
			{
				for (int32 T = 0; T < 16; ++T)
				{
					const float Tx = Cx + Rand.FRandRange(-1900, 1900);
					const float Ty = Cy + Rand.FRandRange(-1900, 1900);
					Cyl(FVector(Tx, Ty, 210), 36, 420, TrunkCol);
					Sph(FVector(Tx, Ty, 640), Rand.FRandRange(420, 620), TreeGreen, false, true);
				}
				Box(FVector(Cx, Cy, 22), FVector(4400, 420, 10), PlazaCol,
					FRotator::ZeroRotator, false, false);
				Box(FVector(Cx, Cy, 23), FVector(420, 4400, 10), PlazaCol,
					FRotator::ZeroRotator, false, false);
				continue;
			}

			// Dense downtown: 1 big tower in the core, 2-4 slimmer
			// buildings per outer block. Heights fall off from centre.
			const bool bCore = Dist < 21000.0f;
			const int32 Count = bCore ? (Rand.RandRange(0, 2) == 0 ? 2 : 1)
				: Rand.RandRange(2, 4);
			for (int32 B = 0; B < Count; ++B)
			{
				float Ox = 0.0f, Oy = 0.0f;
				if (Count == 2)
				{
					Ox = (B == 0 ? -1150.0f : 1150.0f);
					Oy = (B == 0 ? 700.0f : -700.0f);
				}
				else if (Count > 2)
				{
					Ox = (B % 2 == 0 ? -1180.0f : 1180.0f);
					Oy = (B < 2 ? -1180.0f : 1180.0f);
				}
				Ox += Rand.FRandRange(-180, 180);
				Oy += Rand.FRandRange(-180, 180);
				const float W = (Count == 1) ? Rand.FRandRange(3000, 3800)
					: Rand.FRandRange(1750, 2250);
				const float D = (Count == 1) ? Rand.FRandRange(3000, 3800)
					: Rand.FRandRange(1750, 2250);
				const float HeightCap = FMath::Clamp(23000.0f - Dist * 0.34f, 4200.0f, 23000.0f);
				const float H = Rand.FRandRange(HeightCap * 0.45f, HeightCap);
				const int32 StyleIndex = BuildingIndex % 10;
				const FLinearColor Col = TowerCols[StyleIndex];
				++BuildingIndex;
				float Bx = Cx + Ox;
				const float By = Cy + Oy;
				// Keep towers clear of the river channel and embankments.
				if (Bx < RiverX)
				{
					Bx = FMath::Min(Bx, RiverX - RiverHalfWidth - 800.0f - W * 0.5f);
				}
				else
				{
					Bx = FMath::Max(Bx, RiverX + RiverHalfWidth + 800.0f + W * 0.5f);
				}

				// Main shaft, then setback tiers on tall towers
				// (Empire-State / Chicago-tower style massing).
				const float Tier1H = (H > 11000.0f) ? H * 0.62f : H;
				Box(FVector(Bx, By, Tier1H * 0.5f), FVector(W, D, Tier1H), Col);
				float TopZ = Tier1H;
				float TopW = W, TopD = D;
				if (H > 11000.0f)
				{
					const float Tier2H = H * 0.26f;
					TopW = W * 0.74f; TopD = D * 0.74f;
					Box(FVector(Bx, By, Tier1H + Tier2H * 0.5f),
						FVector(TopW, TopD, Tier2H), Col);
					TopZ = Tier1H + Tier2H;
					const float Tier3H = H - TopZ;
					TopW = W * 0.5f; TopD = D * 0.5f;
					Box(FVector(Bx, By, TopZ + Tier3H * 0.5f),
						FVector(TopW, TopD, Tier3H), Col);
					TopZ = H;
				}
				// Roof cap, rooftop boxes, water tower or antenna.
				Box(FVector(Bx, By, TopZ + 40), FVector(TopW * 0.94f, TopD * 0.94f, 80), MetalDark);
				Box(FVector(Bx + TopW * 0.2f, By - TopD * 0.18f, TopZ + 190),
					FVector(420, 380, 220), MetalMid);
				if (H > 15000.0f)
				{
					Cyl(FVector(Bx, By, TopZ + 850), 26, 1700, MetalMid,
						FRotator::ZeroRotator, false, false);
					Sph(FVector(Bx, By, TopZ + 1720), 60, TrainStripe, false, false);
				}
				else if (Rand.RandRange(0, 2) == 0)
				{
					Cyl(FVector(Bx - TopW * 0.26f, By + TopD * 0.24f, TopZ + 330),
						300, 420, BrickDark);
					AddInstance(ConeMesh, FVector(Bx - TopW * 0.26f, By + TopD * 0.24f, TopZ + 650),
						FVector(360, 360, 240), MetalDark, FRotator::ZeroRotator, false, true);
				}
				// Modular facades (v0.1.3) on every tier, style by
				// building seed: glass / stone / brick / modern slab.
				const int32 FacadeStyle = (StyleIndex == 5 || StyleIndex == 6) ? 2
					: (StyleIndex == 3 || StyleIndex == 4 || StyleIndex == 9) ? 1
					: (StyleIndex == 7) ? 3 : 0;
				AddFacade(Bx, By, W, D, 0.0f, Tier1H, FacadeStyle, true, Rand);
				if (H > 11000.0f)
				{
					AddFacade(Bx, By, W * 0.74f, D * 0.74f, Tier1H, H * 0.26f,
						FacadeStyle, false, Rand);
					AddFacade(Bx, By, W * 0.5f, D * 0.5f, Tier1H + H * 0.26f,
						H - Tier1H - H * 0.26f, FacadeStyle, false, Rand);
				}
			}

			// Street lamps at block corners (downtown only, perf).
			if (Dist < 33000.0f)
			{
				for (int32 C = 0; C < 4; ++C)
				{
					const float Sx = Cx + ((C % 2 == 0) ? -2480.0f : 2480.0f);
					const float Sy = Cy + ((C < 2) ? -2480.0f : 2480.0f);
					Cyl(FVector(Sx, Sy, 340), 20, 680, MetalDark,
						FRotator::ZeroRotator, false, false);
					Sph(FVector(Sx, Sy, 710), 46, WindowWarm, false, false);
				}
			}
		}
	}

	// Backdrop skyline ring outside the playable bounds, no collision,
	// no shadows: the city feels like it keeps going into the haze.
	for (int32 i = 0; i < 90; ++i)
	{
		const float A = i * (360.0f / 90.0f) * PI / 180.0f;
		const float R = Rand.FRandRange(56000, 72000);
		const float Bx = FMath::Cos(A) * R;
		const float By = FMath::Sin(A) * R;
		const float W = Rand.FRandRange(3200, 5200);
		const float H = Rand.FRandRange(7000, 21000);
		Box(FVector(Bx, By, H * 0.5f), FVector(W, W, H),
			TowerCols[i % 10], FRotator(0, Rand.FRandRange(0, 45), 0), false, false);
	}
	UE_LOG(LogTemp, Log, TEXT("[City] modular facade instances: %d, ISM buckets: %d"),
		FacadeInstances, Buckets.Num());
}

void ATrailerGameMode::BuildRiverAndBridges()
{
	const float Extent = (GridHalf + 1) * BlockPitch;
	// River channel running north-south through downtown, Chicago style.
	Box(FVector(RiverX, 0, -260), FVector(RiverHalfWidth * 2, Extent * 2 + 4000, 60),
		RiverCol, FRotator::ZeroRotator, false, false);
	// Stone embankments / riverwalk on both banks.
	Box(FVector(RiverX - RiverHalfWidth - 350, 0, 60),
		FVector(700, Extent * 2, 320), Concrete);
	Box(FVector(RiverX + RiverHalfWidth + 350, 0, 60),
		FVector(700, Extent * 2, 320), Concrete);
	Box(FVector(RiverX - RiverHalfWidth - 350, 0, 230),
		FVector(760, Extent * 2, 30), PlazaCol, FRotator::ZeroRotator, true, false);
	Box(FVector(RiverX + RiverHalfWidth + 350, 0, 230),
		FVector(760, Extent * 2, 30), PlazaCol, FRotator::ZeroRotator, true, false);
	// Riverwalk trees + lamps.
	for (int32 i = -14; i <= 14; ++i)
	{
		const float Y = i * 3200.0f;
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			const float X = RiverX + Side * (RiverHalfWidth + 350.0f);
			Cyl(FVector(X, Y, 430), 30, 380, TrunkCol, FRotator::ZeroRotator, false, false);
			Sph(FVector(X, Y, 800), 400, TreeGreen, false, true);
		}
	}

	// Bridges where the east-west streets cross the river: steel deck,
	// truss sides, towers. Streets sit at (i + 0.5) * BlockPitch.
	for (int32 i = -GridHalf; i < GridHalf; ++i)
	{
		const float Y = (i + 0.5f) * BlockPitch;
		if (i % 2 != 0)
		{
			continue; // bridge every other street, like the real river
		}
		const float Span = RiverHalfWidth * 2 + 2400.0f;
		Box(FVector(RiverX, Y, 250), FVector(Span, 1150, 90), SteelBlue);
		Box(FVector(RiverX, Y, 305), FVector(Span, 1000, 24), Asphalt,
			FRotator::ZeroRotator, true, false);
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			Box(FVector(RiverX, Y + Side * 540.0f, 620), FVector(Span, 60, 60), SteelBlue,
				FRotator::ZeroRotator, false, true);
			for (int32 Post = -4; Post <= 4; ++Post)
			{
				Box(FVector(RiverX + Post * Span / 9.0f, Y + Side * 540.0f, 470),
					FVector(55, 55, 360), SteelBlue, FRotator::ZeroRotator, false, false);
			}
		}
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			Box(FVector(RiverX + Side * (RiverHalfWidth - 500.0f), Y, 700),
				FVector(320, 1250, 1150), Limestone);
		}
	}

	// A couple of simple tour boats moored / drifting on the river.
	FRandomStream Rand(77);
	for (int32 B = 0; B < 3; ++B)
	{
		const float Y = -24000.0f + B * 21000.0f + Rand.FRandRange(-2000, 2000);
		const float X = RiverX + (B % 2 == 0 ? -900.0f : 900.0f);
		Box(FVector(X, Y, -120), FVector(520, 2600, 260), TrainCol);
		Box(FVector(X, Y, 90), FVector(440, 1900, 200), GlassBlue);
		Box(FVector(X, Y, 230), FVector(480, 2100, 60), TrainStripe,
			FRotator::ZeroRotator, false, false);
	}
}

void ATrailerGameMode::BuildElevatedLoop()
{
	// Elevated loop train circling downtown, Chicago 'L' style: steel
	// girders on columns above the streets, stations at the corners.
	const float Z = LoopZ;
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		// North / south runs (along X) and east / west runs (along Y).
		Box(FVector(0, Side * LoopHalf - 200, Z), FVector(LoopHalf * 2, 80, 90), MetalDark);
		Box(FVector(0, Side * LoopHalf + 200, Z), FVector(LoopHalf * 2, 80, 90), MetalDark);
		Box(FVector(Side * LoopHalf - 200, 0, Z), FVector(80, LoopHalf * 2, 90), MetalDark);
		Box(FVector(Side * LoopHalf + 200, 0, Z), FVector(80, LoopHalf * 2, 90), MetalDark);
		Box(FVector(0, Side * LoopHalf, Z - 70), FVector(LoopHalf * 2, 620, 50), MetalMid,
			FRotator::ZeroRotator, false, true);
		Box(FVector(Side * LoopHalf, 0, Z - 70), FVector(620, LoopHalf * 2, 50), MetalMid,
			FRotator::ZeroRotator, false, true);
	}
	for (int32 i = -5; i <= 5; ++i)
	{
		const float P = i * 3000.0f;
		Cyl(FVector(P, -LoopHalf, Z * 0.5f), 110, Z, Concrete);
		Cyl(FVector(P, LoopHalf, Z * 0.5f), 110, Z, Concrete);
		Cyl(FVector(-LoopHalf, P, Z * 0.5f), 110, Z, Concrete);
		Cyl(FVector(LoopHalf, P, Z * 0.5f), 110, Z, Concrete);
	}
	// Corner stations: platform + canopy + stairs block.
	for (int32 Sx = -1; Sx <= 1; Sx += 2)
	{
		for (int32 Sy = -1; Sy <= 1; Sy += 2)
		{
			const float X = Sx * LoopHalf;
			const float Y = Sy * LoopHalf;
			Box(FVector(X, Y, Z + 60), FVector(2600, 2600, 70), Concrete);
			Box(FVector(X, Y, Z + 560), FVector(2400, 2400, 60), SteelBlue);
			for (int32 Px = -1; Px <= 1; Px += 2)
			{
				for (int32 Py = -1; Py <= 1; Py += 2)
				{
					Cyl(FVector(X + Px * 1050.0f, Y + Py * 1050.0f, Z + 310),
						40, 500, MetalDark, FRotator::ZeroRotator, false, false);
				}
			}
			Box(FVector(X + Sx * 1700.0f, Y, Z * 0.5f), FVector(700, 900, Z), BrickCol);
		}
	}

	// The train: 4 cars, each body + stripe + windows, moved in Tick
	// around the rectangular loop. Only 12 movable actors in the city.
	for (int32 Car = 0; Car < 4; ++Car)
	{
		AStaticMeshActor* Body = SpawnMovableBox(FVector(0, -LoopHalf, Z + 260),
			FVector(1500, 340, 340), TrainCol);
		AStaticMeshActor* Stripe = SpawnMovableBox(FVector(0, -LoopHalf, Z + 330),
			FVector(1510, 350, 90), TrainStripe);
		AStaticMeshActor* Windows = SpawnMovableBox(FVector(0, -LoopHalf, Z + 395),
			FVector(1420, 352, 85), GlassBlue);
		if (Stripe) Stripe->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (Windows) Windows->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		TrainParts.Add(Body);
		TrainParts.Add(Stripe);
		TrainParts.Add(Windows);
	}
}

void ATrailerGameMode::UpdateTrain(float DeltaSeconds)
{
	// Rectangular loop path, constant speed, cars follow at fixed spacing.
	TrainDistance += 1500.0f * DeltaSeconds;
	const float SideLen = LoopHalf * 2.0f;
	const float Perimeter = SideLen * 4.0f;
	for (int32 i = 0; i < TrainParts.Num(); ++i)
	{
		AStaticMeshActor* Part = TrainParts[i];
		if (!Part)
		{
			continue;
		}
		const int32 Car = i / 3;
		const float HeightOff = (i % 3 == 0) ? 260.0f : ((i % 3 == 1) ? 330.0f : 395.0f);
		float D = FMath::Fmod(TrainDistance - Car * 1650.0f, Perimeter);
		if (D < 0.0f) D += Perimeter;
		FVector Loc;
		float Yaw = 0.0f;
		if (D < SideLen)            // south run, heading +X
		{
			Loc = FVector(-LoopHalf + D, -LoopHalf, LoopZ + HeightOff);
			Yaw = 0.0f;
		}
		else if (D < SideLen * 2)   // east run, heading +Y
		{
			Loc = FVector(LoopHalf, -LoopHalf + (D - SideLen), LoopZ + HeightOff);
			Yaw = 90.0f;
		}
		else if (D < SideLen * 3)   // north run, heading -X
		{
			Loc = FVector(LoopHalf - (D - SideLen * 2), LoopHalf, LoopZ + HeightOff);
			Yaw = 180.0f;
		}
		else                        // west run, heading -Y
		{
			Loc = FVector(-LoopHalf, LoopHalf - (D - SideLen * 3), LoopZ + HeightOff);
			Yaw = 270.0f;
		}
		Part->SetActorLocation(Loc);
		Part->SetActorRotation(FRotator(0, Yaw, 0));
	}
}

void ATrailerGameMode::BuildTraffic()
{
	// Simple instanced traffic: car bodies + cabins in colour buckets,
	// transforms updated per frame for ~48 cars. No collision, no shadows.
	const FLinearColor CarCols[] = {
		FLinearColor(0.75f, 0.16f, 0.12f), FLinearColor(0.85f, 0.86f, 0.88f),
		FLinearColor(0.12f, 0.14f, 0.20f), FLinearColor(0.16f, 0.32f, 0.62f),
		FLinearColor(0.95f, 0.72f, 0.12f), FLinearColor(0.45f, 0.47f, 0.52f)
	};
	FRandomStream Rand(4242);
	for (int32 i = 0; i < 48; ++i)
	{
		FCar Car;
		Car.bAlongY = (i % 2 == 0);
		// Roads sit between blocks at (n + 0.5) * BlockPitch; two lanes.
		const int32 Road = Rand.RandRange(-6, 6);
		const float RoadPos = (Road + 0.5f) * BlockPitch;
		const float LaneOff = (i % 4 < 2) ? -420.0f : 420.0f;
		Car.Lane = RoadPos + LaneOff;
		Car.Pos = Rand.FRandRange(-44000, 44000);
		Car.Speed = (LaneOff < 0.0f ? 1.0f : -1.0f) * Rand.FRandRange(750, 1150);
		// Keep cars out of the river channel on east-west streets.
		if (!Car.bAlongY && FMath::Abs(Car.Pos - RiverX) < RiverHalfWidth + 1500.0f)
		{
			Car.Pos = RiverX - RiverHalfWidth - 4000.0f;
		}
		const FLinearColor Col = CarCols[i % 6];
		Car.Body = BucketFor(CubeMesh, Col, false, false, true);
		Car.Cabin = BucketFor(CubeMesh, GlassDark, false, false, true);
		if (Car.Body && Car.Cabin)
		{
			Car.BodyIndex = Car.Body->AddInstance(FTransform::Identity);
			Car.CabinIndex = Car.Cabin->AddInstance(FTransform::Identity);
			Cars.Add(Car);
		}
	}
	UpdateTraffic(0.0f);
}

void ATrailerGameMode::UpdateTraffic(float DeltaSeconds)
{
	for (FCar& Car : Cars)
	{
		Car.Pos += Car.Speed * DeltaSeconds;
		if (Car.Pos > 45500.0f) Car.Pos = -45500.0f;
		if (Car.Pos < -45500.0f) Car.Pos = 45500.0f;
		// East-west cars turn around at the river instead of driving in.
		if (!Car.bAlongY && FMath::Abs(Car.Pos - RiverX) < RiverHalfWidth + 600.0f)
		{
			Car.Speed = -Car.Speed;
			Car.Pos += Car.Speed * 0.5f;
		}
		const float Yaw = Car.bAlongY
			? (Car.Speed > 0.0f ? 90.0f : 270.0f)
			: (Car.Speed > 0.0f ? 0.0f : 180.0f);
		const FVector BodyLoc = Car.bAlongY
			? FVector(Car.Lane, Car.Pos, 62) : FVector(Car.Pos, Car.Lane, 62);
		const FVector CabinLoc = BodyLoc + FVector(0, 0, 68);
		if (Car.Body && Car.BodyIndex >= 0)
		{
			Car.Body->UpdateInstanceTransform(Car.BodyIndex,
				FTransform(FRotator(0, Yaw, 0), BodyLoc, FVector(4.7f, 2.1f, 0.95f)),
				true, true);
		}
		if (Car.Cabin && Car.CabinIndex >= 0)
		{
			Car.Cabin->UpdateInstanceTransform(Car.CabinIndex,
				FTransform(FRotator(0, Yaw, 0), CabinLoc, FVector(2.5f, 1.85f, 0.70f)),
				true, true);
		}
	}
}

namespace
{
	// Procedural PCM one-shots: no audio assets needed.
	// 0 jump blip, 1 landing thud, 2 fly-toggle whoosh.
	TArray<int16> MakeSfx(int32 Kind, int32 SampleRate)
	{
		const float Durations[] = { 0.18f, 0.28f, 0.55f };
		const float Duration = Durations[FMath::Clamp(Kind, 0, 2)];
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
			case 0:
				V = 0.30f * FMath::Sin(2.0f * PI * (420.0f + 380.0f * Frac) * T) * Env;
				break;
			case 1:
				V = (Brown * 1.6f + 0.30f * FMath::Sin(2.0f * PI * 95.0f * T)) * Env;
				break;
			default:
				V = Brown * 1.7f * FMath::Sin(PI * Frac);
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

	UAudioComponent* Audio = nullptr;
	if (SfxPool.Num() < 4)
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
		Audio->SetVolumeMultiplier(0.5f);
		Audio->Play();
	}
}

void ATrailerGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (BannerTimer > 0.0f)
	{
		BannerTimer = FMath::Max(0.0f, BannerTimer - DeltaSeconds);
	}
	UpdateTrain(DeltaSeconds);
	UpdateTraffic(DeltaSeconds);
}

// ---------------------------------------------------------------------
// In-Unreal updater (v0.1.2, still current). U checks GitHub; U again downloads the
// repo zip and copies Source/Config/Content/updates over this project
// (old Source/Config backed up to Saved/Update/ first; Binaries,
// Intermediate, Saved and .git are never touched). The compiled module
// cannot replace itself, so after installing Tucker closes Unreal,
// reopens the .uproject and says Yes to rebuild. That restart is the
// honest last step - everything before it happens in-game.
// ---------------------------------------------------------------------

#include "HttpModule.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"

const TCHAR* const ATrailerGameMode::GameVersion = TEXT("0.1.4");

namespace
{
	// Numeric dotted-version compare: >0 if A is newer than B.
	int32 CompareVersions(const FString& A, const FString& B)
	{
		TArray<FString> PartsA, PartsB;
		A.ParseIntoArray(PartsA, TEXT("."));
		B.ParseIntoArray(PartsB, TEXT("."));
		const int32 Count = FMath::Max(PartsA.Num(), PartsB.Num());
		for (int32 i = 0; i < Count; ++i)
		{
			const int32 NumA = i < PartsA.Num() ? FCString::Atoi(*PartsA[i]) : 0;
			const int32 NumB = i < PartsB.Num() ? FCString::Atoi(*PartsB[i]) : 0;
			if (NumA != NumB)
			{
				return NumA > NumB ? 1 : -1;
			}
		}
		return 0;
	}

	FString PsQuote(const FString& Path)
	{
		// Single-quoted PowerShell literal; double any embedded quote.
		return TEXT("'") + Path.Replace(TEXT("'"), TEXT("''")) + TEXT("'");
	}
}

void ATrailerGameMode::SetUpdateStatus(const FString& Text, float BannerSeconds)
{
	UpdateStatus = Text;
	if (BannerSeconds > 0.0f)
	{
		BannerText = Text;
		BannerTimer = BannerSeconds;
	}
	UE_LOG(LogTemp, Log, TEXT("[Updater] %s"), *Text);
}

void ATrailerGameMode::OnUpdateKey()
{
	if (UpdateState == 2)
	{
		InstallUpdate();
	}
	else if (UpdateState == 1 || UpdateState == 3)
	{
		// Already checking/downloading; ignore extra presses.
	}
	else
	{
		CheckForUpdate();
	}
}

void ATrailerGameMode::CheckForUpdate()
{
	UpdateState = 1;
	SetUpdateStatus(TEXT("Checking for updates..."));

	// GitHub API contents route with the raw Accept header returns the
	// manifest file directly, bypassing the raw.githubusercontent CDN
	// cache that served a stale manifest in v0.1.2. The timestamp is a
	// harmless extra cache-bust.
	const FString Url = FString::Printf(
		TEXT("https://api.github.com/repos/Darkskull2071/iron-man-unreal/contents/updates/latest.json?ref=main&t=%lld"),
		static_cast<long long>(FDateTime::UtcNow().ToUnixTimestamp()));

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(Url);
	Request->SetVerb(TEXT("GET"));
	Request->SetHeader(TEXT("User-Agent"), TEXT("IronManGameUnreal-Updater"));
	Request->SetHeader(TEXT("Accept"), TEXT("application/vnd.github.raw+json"));
	Request->OnProcessRequestComplete().BindUObject(this, &ATrailerGameMode::OnManifestResponse);
	if (!Request->ProcessRequest())
	{
		UpdateState = 0;
		SetUpdateStatus(TEXT("Update check failed to start - press U to retry"), 6.0f);
	}
}

void ATrailerGameMode::OnManifestResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful)
{
	if (!bWasSuccessful || !Response.IsValid() || Response->GetResponseCode() != 200)
	{
		UpdateState = 0;
		const int32 Code = Response.IsValid() ? Response->GetResponseCode() : 0;
		SetUpdateStatus(Code == 403
			? TEXT("Update check failed (GitHub API rate limit) - wait a bit, press U to retry")
			: FString::Printf(TEXT("Update check failed (HTTP %d) - press U to retry"), Code), 6.0f);
		return;
	}

	TSharedPtr<FJsonObject> Json;
	const TSharedRef<TJsonReader<TCHAR>> Reader =
		TJsonReaderFactory<TCHAR>::Create(Response->GetContentAsString());
	if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
	{
		UpdateState = 0;
		SetUpdateStatus(TEXT("Update check failed (bad manifest) - press U to retry"), 6.0f);
		return;
	}

	FString Latest, Url;
	Json->TryGetStringField(TEXT("version"), Latest);
	Json->TryGetStringField(TEXT("url"), Url);
	if (Latest.IsEmpty())
	{
		UpdateState = 0;
		SetUpdateStatus(TEXT("Update check failed (no version) - press U to retry"), 6.0f);
		return;
	}
	if (Url.IsEmpty())
	{
		Url = TEXT("https://github.com/Darkskull2071/iron-man-unreal/archive/refs/heads/main.zip");
	}

	if (CompareVersions(Latest, GameVersion) > 0)
	{
		UpdateState = 2;
		PendingVersion = Latest;
		PendingUrl = Url;
		SetUpdateStatus(FString::Printf(
			TEXT("Update v%s available (you have v%s) - press U to install"),
			*Latest, GameVersion), 14.0f);
	}
	else
	{
		UpdateState = 0;
		SetUpdateStatus(FString::Printf(TEXT("Up to date (v%s) - [U] check again"), GameVersion));
	}
}

void ATrailerGameMode::InstallUpdate()
{
	UpdateState = 3;
	SetUpdateStatus(FString::Printf(TEXT("Downloading update v%s..."), *PendingVersion), 8.0f);

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(PendingUrl);
	Request->SetVerb(TEXT("GET"));
	Request->SetHeader(TEXT("User-Agent"), TEXT("IronManGameUnreal-Updater"));
	Request->OnRequestProgress64().BindUObject(this, &ATrailerGameMode::OnZipProgress);
	Request->OnProcessRequestComplete().BindUObject(this, &ATrailerGameMode::OnZipResponse);
	if (!Request->ProcessRequest())
	{
		UpdateState = 2;
		SetUpdateStatus(TEXT("Download failed to start - press U to retry"), 6.0f);
	}
}

void ATrailerGameMode::OnZipProgress(FHttpRequestPtr Request, uint64 BytesSent, uint64 BytesReceived)
{
	int64 Total = 0;
	if (Request.IsValid() && Request->GetResponse().IsValid())
	{
		Total = FCString::Atoi64(*Request->GetResponse()->GetHeader(TEXT("Content-Length")));
	}
	if (Total > 0)
	{
		const int32 Percent = static_cast<int32>(
			FMath::Clamp(static_cast<double>(BytesReceived) * 100.0 / static_cast<double>(Total), 0.0, 100.0));
		UpdateStatus = FString::Printf(TEXT("Downloading update v%s... %d%%"), *PendingVersion, Percent);
	}
	else
	{
		UpdateStatus = FString::Printf(TEXT("Downloading update v%s... %lld KB"),
			*PendingVersion, static_cast<long long>(BytesReceived / 1024));
	}
}

void ATrailerGameMode::OnZipResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful)
{
	if (!bWasSuccessful || !Response.IsValid() || Response->GetResponseCode() != 200
		|| Response->GetContent().Num() == 0)
	{
		UpdateState = 2;
		SetUpdateStatus(FString::Printf(TEXT("Download failed (HTTP %d) - press U to retry"),
			Response.IsValid() ? Response->GetResponseCode() : 0), 6.0f);
		return;
	}

	const FString ProjectDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
	const FString UpdateDir = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir())
		/ TEXT("Update");
	IFileManager::Get().MakeDirectory(*UpdateDir, true);

	const FString ZipPath = UpdateDir / TEXT("update.zip");
	if (!FFileHelper::SaveArrayToFile(Response->GetContent(), *ZipPath))
	{
		UpdateState = 2;
		SetUpdateStatus(TEXT("Install failed (could not save zip) - press U to retry"), 6.0f);
		return;
	}

	// PowerShell does the extract + copy: Expand-Archive handles the
	// GitHub archive top folder (iron-man-unreal-main/), the backup
	// keeps the old Source/Config, and only project files are copied -
	// Binaries/Intermediate/Saved/.git are preserved.
	const FString ExtractDir = UpdateDir / TEXT("extract");
	const FString BackupDir = UpdateDir / FString::Printf(TEXT("backup-%s"), GameVersion);
	const FString Script = FString::Printf(TEXT(
		"$ErrorActionPreference = 'Stop'\n"
		"try {\n"
		"  $zip = %s; $extract = %s; $proj = %s; $backup = %s\n"
		"  if (Test-Path $extract) { Remove-Item $extract -Recurse -Force }\n"
		"  Expand-Archive -LiteralPath $zip -DestinationPath $extract -Force\n"
		"  $src = $extract\n"
		"  if (-not (Test-Path (Join-Path $src 'Source'))) {\n"
		"    $d = Get-ChildItem $src -Directory | Select-Object -First 1\n"
		"    if ($d) { $src = $d.FullName }\n"
		"  }\n"
		"  if (-not (Test-Path (Join-Path $src 'Source'))) { throw 'No Source folder in update zip' }\n"
		"  New-Item -ItemType Directory -Force -Path $backup | Out-Null\n"
		"  foreach ($i in @('Source','Config')) {\n"
		"    $s = Join-Path $proj $i\n"
		"    if (Test-Path $s) { Copy-Item $s -Destination $backup -Recurse -Force }\n"
		"  }\n"
		"  foreach ($i in @('Source','Config','Content','updates','README.md','IronManTrailer.uproject')) {\n"
		"    $s = Join-Path $src $i\n"
		"    if (Test-Path $s) { Copy-Item $s -Destination $proj -Recurse -Force }\n"
		"  }\n"
		"  exit 0\n"
		"} catch { Write-Error $_; exit 1 }\n"),
		*PsQuote(ZipPath), *PsQuote(ExtractDir), *PsQuote(ProjectDir), *PsQuote(BackupDir));

	const FString ScriptPath = UpdateDir / TEXT("install-update.ps1");
	if (!FFileHelper::SaveStringToFile(Script, *ScriptPath,
		FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UpdateState = 2;
		SetUpdateStatus(TEXT("Install failed (could not write script) - press U to retry"), 6.0f);
		return;
	}

	SetUpdateStatus(FString::Printf(TEXT("Installing update v%s..."), *PendingVersion), 8.0f);

	// Blocks briefly (the zip is tiny); exit code is the verdict.
	int32 ReturnCode = -1;
	FString StdOut, StdErr;
	const FString Args = FString::Printf(
		TEXT("-NoProfile -ExecutionPolicy Bypass -File \"%s\""), *ScriptPath);
	const bool bRan = FPlatformProcess::ExecProcess(
		TEXT("powershell.exe"), *Args, &ReturnCode, &StdOut, &StdErr);

	if (bRan && ReturnCode == 0)
	{
		UpdateState = 4;
		SetUpdateStatus(FString::Printf(
			TEXT("Update v%s installed - close Unreal, reopen the project, Yes to rebuild"),
			*PendingVersion), 20.0f);
	}
	else
	{
		UpdateState = 2;
		SetUpdateStatus(FString::Printf(
			TEXT("Install failed (code %d) - press U to retry; backup in Saved/Update"),
			ReturnCode), 10.0f);
		UE_LOG(LogTemp, Error, TEXT("[Updater] PowerShell failed (%d): %s"), ReturnCode, *StdErr);
	}
}
