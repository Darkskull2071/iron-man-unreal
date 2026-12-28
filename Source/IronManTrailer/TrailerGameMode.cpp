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
#include "Engine/Texture2D.h"
#if WITH_EDITOR
#include "Materials/Material.h"
// UMaterialEditorOnlyData is declared in Materials/Material.h (UE5);
// there is no Materials/MaterialEditorOnlyData.h header.
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionAppendVector.h"
#endif
#include "Sound/SoundWaveProcedural.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FLinearColor Asphalt(0.11f, 0.11f, 0.13f);
	const FLinearColor Sidewalk(0.29f, 0.29f, 0.31f);
	const FLinearColor PlazaCol(0.26f, 0.24f, 0.22f);
	const FLinearColor RoadLine(0.90f, 0.75f, 0.22f);
	const FLinearColor Crosswalk(0.80f, 0.82f, 0.85f);
	const FLinearColor GlassBlue(0.13f, 0.26f, 0.42f);
	const FLinearColor GlassTeal(0.09f, 0.30f, 0.34f);
	const FLinearColor GlassDark(0.13f, 0.18f, 0.26f);
	const FLinearColor Concrete(0.40f, 0.38f, 0.35f);
	const FLinearColor Limestone(0.50f, 0.46f, 0.39f);
	const FLinearColor BrickCol(0.46f, 0.27f, 0.19f);
	const FLinearColor BrickDark(0.36f, 0.20f, 0.15f);
	const FLinearColor DarkTower(0.19f, 0.21f, 0.27f);
	const FLinearColor WindowWarm(1.00f, 0.80f, 0.42f);
	const FLinearColor WindowCool(0.62f, 0.82f, 1.00f);
	const FLinearColor MetalDark(0.15f, 0.16f, 0.19f);
	const FLinearColor MetalMid(0.44f, 0.46f, 0.51f);
	const FLinearColor SteelBlue(0.20f, 0.30f, 0.42f);
	const FLinearColor RiverCol(0.10f, 0.34f, 0.42f);
	const FLinearColor ParkGreen(0.13f, 0.32f, 0.15f);
	const FLinearColor TreeGreen(0.10f, 0.28f, 0.12f);
	const FLinearColor TreeGreenMid(0.15f, 0.36f, 0.16f);
	const FLinearColor TreeGreenLight(0.22f, 0.44f, 0.20f);
	const FLinearColor TrunkCol(0.30f, 0.20f, 0.13f);
	const FLinearColor TrainCol(0.72f, 0.74f, 0.78f);
	const FLinearColor TrainStripe(0.72f, 0.15f, 0.11f);
	const FLinearColor PadCol(0.015f, 0.13f, 0.11f);
	// Modular facade palette (v0.1.3).
	const FLinearColor FacadeGlassLit(1.00f, 0.72f, 0.34f);
	const FLinearColor FacadeGlassReflect(0.22f, 0.38f, 0.56f);
	const FLinearColor FacadeGlassDark(0.10f, 0.14f, 0.20f);
	const FLinearColor FacadeStonePier(0.56f, 0.52f, 0.45f);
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
	constexpr int32 ChunkBlocks = 4;           // 4x4 blocks = 240 m chunk
	constexpr float ChunkSize = ChunkBlocks * BlockPitch;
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
	BannerText = TEXT("Iron Man Game Unreal v0.1.3 - Space jump, Space again fly, Shift fast flight, RMB aim, U update");
	BannerTimer = 9.0f;
	CheckForUpdate(); // silent auto-check; banner only if an update exists
}

namespace
{
	// Per-surface PBR scalars / UV repeats (v0.1.5). UVs on the engine
	// cube are 0..1 per face, so repeats are tuned per surface kind:
	// asphalt repeats every ~3 m on a chunk slab, brick courses land
	// near real size on a tower shaft, etc. Detail grain, not exact
	// world scale on every box size.
	struct FSurfaceInfo { float Rough; float Metal; float UvU; float UvV; float TintBoost; };
	FSurfaceInfo SurfaceInfo(ESurface S)
	{
		switch (S)
		{
		case ESurface::Glass:    return { 0.16f, 0.10f, 10.0f, 16.0f, 1.25f };
		case ESurface::Stone:    return { 0.82f, 0.00f, 6.0f, 12.0f, 1.30f };
		case ESurface::Brick:    return { 0.90f, 0.00f, 10.0f, 20.0f, 1.35f };
		case ESurface::Concrete: return { 0.88f, 0.00f, 8.0f, 8.0f, 1.28f };
		case ESurface::Asphalt:  return { 0.94f, 0.00f, 80.0f, 80.0f, 1.45f };
		case ESurface::Sidewalk: return { 0.90f, 0.00f, 16.0f, 16.0f, 1.30f };
		case ESurface::Roof:     return { 0.96f, 0.00f, 10.0f, 10.0f, 1.40f };
		case ESurface::Metal:    return { 0.38f, 0.85f, 4.0f, 4.0f, 1.20f };
		case ESurface::Grass:    return { 1.00f, 0.00f, 24.0f, 24.0f, 1.35f };
		default:                 return { 0.85f, 0.00f, 1.0f, 1.0f, 1.00f };
		}
	}

	// Deterministic value noise for procedural textures.
	float TexHash(int32 X, int32 Y, int32 Seed)
	{
		uint32 H = static_cast<uint32>(X) * 374761393u
			+ static_cast<uint32>(Y) * 668265263u
			+ static_cast<uint32>(Seed) * 974634211u;
		H = (H ^ (H >> 13)) * 1274126177u;
		return static_cast<float>((H ^ (H >> 16)) & 0xFFFFu) / 65535.0f;
	}
	float TexNoise(float X, float Y, int32 Seed)
	{
		const int32 Xi = FMath::FloorToInt(X), Yi = FMath::FloorToInt(Y);
		const float Xf = X - Xi, Yf = Y - Yi;
		const float Sx = Xf * Xf * (3.0f - 2.0f * Xf);
		const float Sy = Yf * Yf * (3.0f - 2.0f * Yf);
		return FMath::Lerp(
			FMath::Lerp(TexHash(Xi, Yi, Seed), TexHash(Xi + 1, Yi, Seed), Sx),
			FMath::Lerp(TexHash(Xi, Yi + 1, Seed), TexHash(Xi + 1, Yi + 1, Seed), Sx), Sy);
	}

	// Height field per surface (drives albedo shading + normal map).
	// U,V in 0..1 across one texture repeat; patterns tile.
	float SurfaceHeight(ESurface S, float U, float V)
	{
		const float Grain = TexNoise(U * 48.0f, V * 48.0f, 11) * 0.5f
			+ TexNoise(U * 12.0f, V * 12.0f, 23) * 0.5f;
		switch (S)
		{
		case ESurface::Brick:
		{
			const float Row = V * 16.0f;
			const float Offset = (FMath::FloorToInt(Row) % 2) * 0.5f;
			const float Col = U * 8.0f + Offset;
			const float Mortar = (FMath::Frac(Row) < 0.14f || FMath::Frac(Col) < 0.07f) ? 0.0f : 1.0f;
			return Mortar * (0.75f + Grain * 0.25f);
		}
		case ESurface::Stone:
		{
			const float Row = V * 6.0f;
			const float Offset = (FMath::FloorToInt(Row) % 2) * 0.5f;
			const float Col = U * 3.0f + Offset;
			const float Joint = (FMath::Frac(Row) < 0.05f || FMath::Frac(Col) < 0.035f) ? 0.25f : 1.0f;
			return Joint * (0.8f + Grain * 0.2f);
		}
		case ESurface::Sidewalk:
		{
			const float Joint = (FMath::Frac(U * 2.0f) < 0.03f || FMath::Frac(V * 2.0f) < 0.03f) ? 0.3f : 1.0f;
			return Joint * (0.85f + Grain * 0.15f);
		}
		case ESurface::Concrete:
		{
			const float Joint = (FMath::Frac(U * 2.0f) < 0.025f || FMath::Frac(V * 3.0f) < 0.025f) ? 0.35f : 1.0f;
			return Joint * (0.82f + Grain * 0.18f);
		}
		case ESurface::Glass:
		{
			const float Mullion = (FMath::Frac(U * 4.0f) < 0.06f || FMath::Frac(V * 4.0f) < 0.05f) ? 0.2f : 1.0f;
			return Mullion * (0.92f + Grain * 0.08f);
		}
		case ESurface::Metal:
			return 0.85f + TexNoise(U * 160.0f, V * 6.0f, 37) * 0.15f; // brushed
		case ESurface::Roof:
			return 0.55f + TexHash(FMath::FloorToInt(U * 256.0f), FMath::FloorToInt(V * 256.0f), 41) * 0.45f;
		case ESurface::Grass:
			return 0.5f + TexNoise(U * 96.0f, V * 96.0f, 53) * 0.5f;
		default: // Asphalt
			return 0.6f + Grain * 0.4f;
		}
	}
}

UTexture2D* ATrailerGameMode::MakeSurfaceTexture(ESurface Surface, int32 Kind)
{
	const FString Key = FString::Printf(TEXT("%d|%d"), static_cast<int32>(Surface), Kind);
	if (TObjectPtr<UTexture2D>* Found = TextureCache.Find(Key))
	{
		return *Found;
	}
	constexpr int32 Size = 256;
	UTexture2D* Tex = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8);
	if (!Tex || !Tex->GetPlatformData() || Tex->GetPlatformData()->Mips.Num() == 0)
	{
		return nullptr;
	}
	Tex->SRGB = (Kind == 0);
	Tex->CompressionSettings = (Kind == 1) ? TC_Normalmap
		: (Kind == 2) ? TC_Grayscale : TC_Default;
	Tex->AddressX = TA_Wrap;
	Tex->AddressY = TA_Wrap;
	Tex->Filter = TF_Bilinear;

	// Height grid shared by albedo/normal/rough for this surface
	// (deterministic, so a function-static cache is safe across PIE).
	static TMap<int32, TArray<float>> HeightCache;
	TArray<float>& Heights = HeightCache.FindOrAdd(static_cast<int32>(Surface));
	if (Heights.Num() != Size * Size)
	{
		Heights.SetNum(Size * Size);
		for (int32 Y = 0; Y < Size; ++Y)
		{
			for (int32 X = 0; X < Size; ++X)
			{
				Heights[Y * Size + X] = SurfaceHeight(Surface,
					static_cast<float>(X) / Size, static_cast<float>(Y) / Size);
			}
		}
	}
	TArray<FColor> Pixels;
	Pixels.SetNum(Size * Size);
	const float BaseRough = SurfaceInfo(Surface).Rough;
	for (int32 Y = 0; Y < Size; ++Y)
	{
		for (int32 X = 0; X < Size; ++X)
		{
			const float U = static_cast<float>(X) / Size;
			const float V = static_cast<float>(Y) / Size;
			FColor& Px = Pixels[Y * Size + X];
			if (Kind == 0)
			{
				// Albedo detail around white; bucket colour tints it.
				const float H = Heights[Y * Size + X];
				float Lum = 0.45f + H * 0.55f;
				float R = Lum, G = Lum, B = Lum;
				if (Surface == ESurface::Brick)
				{
					const float Var = TexHash(FMath::FloorToInt(U * 8.0f + (FMath::FloorToInt(V * 16.0f) % 2) * 0.5f),
						FMath::FloorToInt(V * 16.0f), 67);
					R = Lum * (0.92f + Var * 0.16f);
					G = Lum * (0.86f + Var * 0.10f);
					B = Lum * 0.84f;
				}
				else if (Surface == ESurface::Grass)
				{
					G = Lum * 1.05f; R = Lum * 0.82f; B = Lum * 0.78f;
				}
				else if (Surface == ESurface::Asphalt)
				{
					const float Speck = TexHash(X, Y, 71);
					if (Speck > 0.93f) { R = G = B = Lum * 1.35f; }
				}
				Px = FColor(
					static_cast<uint8>(FMath::Clamp(R, 0.0f, 1.0f) * 255.0f),
					static_cast<uint8>(FMath::Clamp(G, 0.0f, 1.0f) * 255.0f),
					static_cast<uint8>(FMath::Clamp(B, 0.0f, 1.0f) * 255.0f), 255);
			}
			else if (Kind == 1)
			{
				// Normal from height gradient (wrapping samples).
				const float Hx = Heights[Y * Size + (X + 1) % Size]
					- Heights[Y * Size + (X + Size - 1) % Size];
				const float Hy = Heights[((Y + 1) % Size) * Size + X]
					- Heights[((Y + Size - 1) % Size) * Size + X];
				const float Strength = (Surface == ESurface::Glass) ? 1.2f : 2.2f;
				FVector N(-Hx * Strength, Hy * Strength, 1.0f);
				N.Normalize();
				Px = FColor(
					static_cast<uint8>((N.X * 0.5f + 0.5f) * 255.0f),
					static_cast<uint8>((N.Y * 0.5f + 0.5f) * 255.0f),
					static_cast<uint8>((N.Z * 0.5f + 0.5f) * 255.0f), 255);
			}
			else
			{
				const float H = Heights[Y * Size + X];
				const float Rough = FMath::Clamp(
					BaseRough + (0.5f - H) * 0.18f
					+ (TexNoise(U * 32.0f, V * 32.0f, 83) - 0.5f) * 0.10f,
					0.05f, 1.0f);
				const uint8 Byte = static_cast<uint8>(Rough * 255.0f);
				Px = FColor(Byte, Byte, Byte, 255);
			}
		}
	}
	void* Data = Tex->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
	if (Data)
	{
		FMemory::Memcpy(Data, Pixels.GetData(), Size * Size * sizeof(FColor));
		Tex->GetPlatformData()->Mips[0].BulkData.Unlock();
		Tex->UpdateResource();
	}
	TextureCache.Add(Key, Tex);
	return Tex;
}

void ATrailerGameMode::EnsurePbrMaterials()
{
	if (bPbrTried)
	{
		return;
	}
	bPbrTried = true;
#if WITH_EDITOR
	// One parameterized parent material, built in code. This only
	// works where the editor material compiler exists (PIE - how
	// Tucker plays). Packaged builds skip this and use flat buckets.
	UMaterial* Mat = NewObject<UMaterial>(this, TEXT("PbrParent"));
	if (!Mat)
	{
		return;
	}
	UMaterialEditorOnlyData* Data = Mat->GetEditorOnlyData();
	if (!Data)
	{
		return;
	}
	auto AddExpr = [&](UMaterialExpression* Expr) -> UMaterialExpression*
	{
		Data->ExpressionCollection.Expressions.Add(Expr);
		return Expr;
	};

	UMaterialExpressionTextureCoordinate* TexCoord =
		NewObject<UMaterialExpressionTextureCoordinate>(Mat);
	AddExpr(TexCoord);
	UMaterialExpressionScalarParameter* UvU =
		NewObject<UMaterialExpressionScalarParameter>(Mat);
	UvU->ParameterName = TEXT("UvU");
	UvU->DefaultValue = 8.0f;
	AddExpr(UvU);
	UMaterialExpressionScalarParameter* UvV =
		NewObject<UMaterialExpressionScalarParameter>(Mat);
	UvV->ParameterName = TEXT("UvV");
	UvV->DefaultValue = 8.0f;
	AddExpr(UvV);
	UMaterialExpressionAppendVector* UvScale =
		NewObject<UMaterialExpressionAppendVector>(Mat);
	UvScale->A.Expression = UvU;
	UvScale->B.Expression = UvV;
	AddExpr(UvScale);
	UMaterialExpressionMultiply* UvMul = NewObject<UMaterialExpressionMultiply>(Mat);
	UvMul->A.Expression = TexCoord;
	UvMul->B.Expression = UvScale;
	AddExpr(UvMul);

	auto MakeTexParam = [&](const TCHAR* Name, EMaterialSamplerType Sampler,
		int32 Kind) -> UMaterialExpressionTextureSampleParameter2D*
	{
		UMaterialExpressionTextureSampleParameter2D* Param =
			NewObject<UMaterialExpressionTextureSampleParameter2D>(Mat);
		Param->ParameterName = Name;
		Param->SamplerType = Sampler;
		// Default texture so the node always references a real texture
		// at material compile time (instances override per surface).
		Param->Texture = MakeSurfaceTexture(ESurface::Concrete, Kind);
		Param->Coordinates.Expression = UvMul;
		AddExpr(Param);
		return Param;
	};
	UMaterialExpressionTextureSampleParameter2D* Albedo =
		MakeTexParam(TEXT("AlbedoTex"), SAMPLERTYPE_Color, 0);
	UMaterialExpressionTextureSampleParameter2D* Normal =
		MakeTexParam(TEXT("NormalTex"), SAMPLERTYPE_Normal, 1);
	UMaterialExpressionTextureSampleParameter2D* Rough =
		MakeTexParam(TEXT("RoughTex"), SAMPLERTYPE_LinearColor, 2);

	UMaterialExpressionVectorParameter* Tint =
		NewObject<UMaterialExpressionVectorParameter>(Mat);
	Tint->ParameterName = TEXT("Tint");
	Tint->DefaultValue = FLinearColor::White;
	AddExpr(Tint);
	UMaterialExpressionMultiply* BaseMul = NewObject<UMaterialExpressionMultiply>(Mat);
	BaseMul->A.Expression = Albedo;
	BaseMul->B.Expression = Tint;
	AddExpr(BaseMul);

	UMaterialExpressionScalarParameter* Metal =
		NewObject<UMaterialExpressionScalarParameter>(Mat);
	Metal->ParameterName = TEXT("Metallic");
	Metal->DefaultValue = 0.0f;
	AddExpr(Metal);

	Data->BaseColor.Expression = BaseMul;
	Data->Normal.Expression = Normal;
	Data->Roughness.Expression = Rough;
	Data->Roughness.Mask = 1;
	Data->Roughness.MaskR = 1;
	Data->Roughness.MaskG = 0;
	Data->Roughness.MaskB = 0;
	Data->Roughness.MaskA = 0;
	Data->Metallic.Expression = Metal;
	Mat->bUsedWithInstancedStaticMeshes = true;
	Mat->PreEditChange(nullptr);
	Mat->PostEditChange();
	PbrParent = Mat;
	UE_LOG(LogTemp, Log, TEXT("[PBR] procedural parent material built"));
#else
	UE_LOG(LogTemp, Log, TEXT("[PBR] no editor material compiler - flat colour fallback"));
#endif
}

UMaterialInstanceDynamic* ATrailerGameMode::MaterialFor(const FLinearColor& Color,
	ESurface Surface)
{
	const FString Key = FString::Printf(TEXT("%s|%d"), *Color.ToString(),
		static_cast<int32>(Surface));
	if (TObjectPtr<UMaterialInstanceDynamic>* Found = MaterialCache.Find(Key))
	{
		return *Found;
	}
	UMaterialInstanceDynamic* MID = nullptr;
	if (Surface != ESurface::Flat)
	{
		EnsurePbrMaterials();
	}
	if (Surface != ESurface::Flat && PbrParent)
	{
		MID = UMaterialInstanceDynamic::Create(PbrParent, this);
		if (MID)
		{
			const FSurfaceInfo Info = SurfaceInfo(Surface);
			MID->SetTextureParameterValue(TEXT("AlbedoTex"), MakeSurfaceTexture(Surface, 0));
			MID->SetTextureParameterValue(TEXT("NormalTex"), MakeSurfaceTexture(Surface, 1));
			MID->SetTextureParameterValue(TEXT("RoughTex"), MakeSurfaceTexture(Surface, 2));
			MID->SetVectorParameterValue(TEXT("Tint"),
				FLinearColor(Color.R * Info.TintBoost, Color.G * Info.TintBoost,
					Color.B * Info.TintBoost, 1.0f));
			MID->SetScalarParameterValue(TEXT("Metallic"), Info.Metal);
			MID->SetScalarParameterValue(TEXT("UvU"), Info.UvU);
			MID->SetScalarParameterValue(TEXT("UvV"), Info.UvV);
		}
	}
	if (!MID)
	{
		// Flat fallback (also the packaged-build path): PBR scalars are
		// set too, in case the base material ever exposes them.
		MID = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (MID)
		{
			MID->SetVectorParameterValue(FName("Color"), Color);
			const FSurfaceInfo Info = SurfaceInfo(Surface);
			MID->SetScalarParameterValue(TEXT("Roughness"), Info.Rough);
			MID->SetScalarParameterValue(TEXT("Metallic"), Info.Metal);
		}
	}
	MaterialCache.Add(Key, MID);
	return MID;
}

UInstancedStaticMeshComponent* ATrailerGameMode::BucketFor(UStaticMesh* Mesh,
	const FLinearColor& Color, bool bCollide, bool bCastShadow, bool bMovable,
	ESurface Surface)
{
	// Buckets live on the chunk being built, or on the permanent
	// centre actor (loop/train/traffic) outside chunk generation.
	// Per-chunk buckets are what let a whole chunk despawn cleanly.
	AActor* BucketOwner = BuildActor.Get();
	TMap<FString, TObjectPtr<UInstancedStaticMeshComponent>>* Map = BuildBuckets;
	if (!BucketOwner || !Map)
	{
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
		BucketOwner = CityActor.Get();
		Map = &Buckets;
	}
	if (!BucketOwner || !Map)
	{
		return nullptr;
	}
	const FString Key = FString::Printf(TEXT("%s|%s|%d|%d|%d|%d"),
		Mesh ? *Mesh->GetName() : TEXT("none"), *Color.ToString(),
		bCollide ? 1 : 0, bCastShadow ? 1 : 0, bMovable ? 1 : 0,
		static_cast<int32>(Surface));
	if (TObjectPtr<UInstancedStaticMeshComponent>* Found = Map->Find(Key))
	{
		return *Found;
	}
	UInstancedStaticMeshComponent* Comp = NewObject<UInstancedStaticMeshComponent>(BucketOwner);
	Comp->SetStaticMesh(Mesh);
	Comp->SetMaterial(0, MaterialFor(Color, Surface));
	Comp->SetMobility(bMovable ? EComponentMobility::Movable : EComponentMobility::Static);
	Comp->SetCollisionEnabled(bCollide ? ECollisionEnabled::QueryAndPhysics
		: ECollisionEnabled::NoCollision);
	Comp->SetCastShadow(bCastShadow);
	Comp->bUseAsOccluder = bCollide;
	BucketOwner->AddInstanceComponent(Comp);
	Comp->AttachToComponent(BucketOwner->GetRootComponent(),
		FAttachmentTransformRules::KeepWorldTransform);
	Comp->RegisterComponent();
	Map->Add(Key, Comp);
	return Comp;
}

void ATrailerGameMode::AddInstance(UStaticMesh* Mesh, const FVector& Location,
	const FVector& SizeCm, const FLinearColor& Color, const FRotator& Rotation,
	bool bCollide, bool bCastShadow, ESurface Surface)
{
	if (UInstancedStaticMeshComponent* Comp =
		BucketFor(Mesh, Color, bCollide, bCastShadow, false, Surface))
	{
		Comp->AddInstance(FTransform(Rotation, Location, SizeCm / 100.0f));
		if (CurrentChunk)
		{
			++CurrentChunk->Instances;
		}
	}
}

void ATrailerGameMode::Box(const FVector& Loc, const FVector& Size, const FLinearColor& Color,
	const FRotator& Rot, bool bCollide, bool bCastShadow, ESurface Surface)
{
	AddInstance(CubeMesh, Loc, Size, Color, Rot, bCollide, bCastShadow, Surface);
}

void ATrailerGameMode::Cyl(const FVector& Loc, float Diameter, float Height,
	const FLinearColor& Color, const FRotator& Rot, bool bCollide, bool bCastShadow,
	ESurface Surface)
{
	AddInstance(CylinderMesh, Loc, FVector(Diameter, Diameter, Height), Color, Rot,
		bCollide, bCastShadow, Surface);
}

void ATrailerGameMode::Sph(const FVector& Loc, float Diameter, const FLinearColor& Color,
	bool bCollide, bool bCastShadow)
{
	AddInstance(SphereMesh, Loc, FVector(Diameter), Color, FRotator::ZeroRotator,
		bCollide, bCastShadow);
}

AStaticMeshActor* ATrailerGameMode::SpawnMovableBox(const FVector& Loc, const FVector& Size,
	const FLinearColor& Color, ESurface Surface)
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
	Comp->SetMaterial(0, MaterialFor(Color, Surface));
	Comp->SetMobility(EComponentMobility::Movable);
	Comp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Actor->SetActorScale3D(Size / 100.0f);
	return Actor;
}

void ATrailerGameMode::BuildWorld()
{
	EnsurePbrMaterials();
	BuildLighting();
	UpdateChunks(true); // initial 3x3 ring around spawn, synchronous
	BuildElevatedLoop();
	BuildTraffic();
}

void ATrailerGameMode::SetChunkRadius(int32 Radius)
{
	ChunkRadius = FMath::Clamp(Radius, 1, 2);
}

FIntPoint ATrailerGameMode::ChunkOf(const FVector& Loc) const
{
	// Chunk (0,0) covers blocks -2..1 on each axis (plaza block 0,0
	// inside it), so chunk min corner sits at -15000 cm.
	return FIntPoint(
		FMath::FloorToInt((Loc.X + 15000.0f) / ChunkSize),
		FMath::FloorToInt((Loc.Y + 15000.0f) / ChunkSize));
}

void ATrailerGameMode::UpdateChunks(bool bInitial)
{
	FVector PlayerLoc = FVector::ZeroVector;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			PlayerLoc = Pawn->GetActorLocation();
		}
	}
	const FIntPoint Centre = ChunkOf(PlayerLoc);

	// Queue missing chunks nearest-first.
	TArray<FIntPoint> Missing;
	for (int32 Dx = -ChunkRadius; Dx <= ChunkRadius; ++Dx)
	{
		for (int32 Dy = -ChunkRadius; Dy <= ChunkRadius; ++Dy)
		{
			const FIntPoint Coord(Centre.X + Dx, Centre.Y + Dy);
			if (!Chunks.Contains(Coord) && !ChunkQueue.Contains(Coord))
			{
				Missing.Add(Coord);
			}
		}
	}
	Missing.Sort([&](const FIntPoint& A, const FIntPoint& B)
	{
		const int32 Da = FMath::Max(FMath::Abs(A.X - Centre.X), FMath::Abs(A.Y - Centre.Y));
		const int32 Db = FMath::Max(FMath::Abs(B.X - Centre.X), FMath::Abs(B.Y - Centre.Y));
		return Da < Db;
	});
	ChunkQueue.Append(Missing);

	// Generation budget: all of them up front, then one chunk per
	// tick so flying never hitches on a whole ring at once.
	if (bInitial)
	{
		while (ChunkQueue.Num() > 0)
		{
			BuildChunk(ChunkQueue[0]);
			ChunkQueue.RemoveAt(0);
		}
	}
	else if (ChunkQueue.Num() > 0)
	{
		BuildChunk(ChunkQueue[0]);
		ChunkQueue.RemoveAt(0);
	}

	// Despawn beyond ring + 1 (hysteresis so border-hopping does not
	// thrash generation). Destroying the actor destroys its buckets.
	TArray<FIntPoint> ToRemove;
	for (const TPair<FIntPoint, FChunk>& Pair : Chunks)
	{
		const int32 Dist = FMath::Max(
			FMath::Abs(Pair.Key.X - Centre.X), FMath::Abs(Pair.Key.Y - Centre.Y));
		if (Dist > ChunkRadius + 1)
		{
			ToRemove.Add(Pair.Key);
		}
	}
	for (const FIntPoint& Coord : ToRemove)
	{
		if (FChunk* Chunk = Chunks.Find(Coord))
		{
			if (Chunk->Actor)
			{
				Chunk->Actor->Destroy();
			}
		}
		Chunks.Remove(Coord);
	}
}

void ATrailerGameMode::SetDayNight(bool bNight)
{
	// Old game: B day / N night.
	if (Sun && Sun->GetComponent())
	{
		Sun->SetActorRotation(bNight ? FRotator(-18, 210, 0) : FRotator(-52, 38, 0));
		Sun->GetComponent()->SetIntensity(bNight ? 0.55f : 6.4f);
		Sun->GetComponent()->SetLightColor(bNight
			? FLinearColor(0.55f, 0.68f, 1.0f) : FLinearColor(1.0f, 0.88f, 0.72f));
	}
	SetUpdateStatus(bNight ? TEXT("Night [B] day") : TEXT("Day [N] night"), 2.0f);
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
		SunComp->SetIntensity(6.4f);
		SunComp->SetLightColor(FLinearColor(1.0f, 0.88f, 0.72f));
		SunComp->SetCastShadows(true);
		// Shadows only matter near the player; cap the distance hard.
		SunComp->DynamicShadowDistanceMovableLight = 15000.0f;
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
		Sky->GetLightComponent()->SetIntensity(0.85f);
		Sky->GetLightComponent()->SetLightColor(FLinearColor(0.45f, 0.60f, 0.88f));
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
		S.BloomIntensity = 0.5f;
		S.bOverride_BloomThreshold = true;
		S.BloomThreshold = 0.85f;
		S.bOverride_VignetteIntensity = true;
		S.VignetteIntensity = 0.22f;
		S.bOverride_AutoExposureMinBrightness = true;
		S.AutoExposureMinBrightness = 0.45f;
		S.bOverride_AutoExposureMaxBrightness = true;
		S.AutoExposureMaxBrightness = 1.35f;
		S.bOverride_AutoExposureBias = true;
		S.AutoExposureBias = -0.32f;
		S.bOverride_ColorSaturation = true;
		S.ColorSaturation = FVector4(1.14f, 1.14f, 1.14f, 1.0f);
		S.bOverride_ColorContrast = true;
		S.ColorContrast = FVector4(1.09f, 1.09f, 1.09f, 1.0f);
		S.bOverride_ColorGamma = true;
		S.ColorGamma = FVector4(0.98f, 0.98f, 0.98f, 1.0f);
		S.bOverride_FilmToe = true;
		S.FilmToe = 0.42f;
		S.bOverride_WhiteTemp = true;
		S.WhiteTemp = 5800.0f;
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
			const FRotator& Rot = FRotator::ZeroRotator, bool bCollide = false)
		{
			const FVector Loc = bAlongX
				? FVector(Bx + Along, By + Sign * (HalfDepth + Out), Z)
				: FVector(Bx + Sign * (HalfDepth + Out), By + Along, Z);
			const FVector Size = bAlongX
				? FVector(AlongSize, Thick, ZSize) : FVector(Thick, AlongSize, ZSize);
			Box(Loc, Size, Col, Rot, bCollide, false);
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
				(Rand.FRand() < 0.5f) ? WindowWarm : FacadeGlassReflect,
				FRotator::ZeroRotator, true);
			const FLinearColor AwningCols[] = {
				FacadeAwningRed, FacadeAwningTeal, FacadeAwningNavy };
			const FLinearColor Awning = AwningCols[Rand.RandRange(0, 2)];
			// Sloped awning: tilt around the face's horizontal axis.
			// Roll for north/south faces, pitch for east/west, outer
			// edge down either way.
			const FRotator AwningRot = bAlongX
				? FRotator(0, 0, Sign * 24.0f) : FRotator(-Sign * 24.0f, 0, 0);
			Place(0.0f, 95.0f, BaseZ + 500.0f, FaceW * 0.94f, 190.0f, 22.0f,
				Awning, AwningRot, true);
			const FLinearColor SignCols[] = {
				FacadeSignGlow, WindowWarm, TrainStripe, WindowCool };
			Place(0.0f, 14.0f, BaseZ + 545.0f, FaceW * 0.80f, 20.0f, 46.0f,
				SignCols[Rand.RandRange(0, 3)], FRotator::ZeroRotator, true);
		}
	}
}

void ATrailerGameMode::BuildChunk(FIntPoint Coord)
{
	if (Chunks.Contains(Coord))
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Actor = GetWorld()->SpawnActor<AActor>(
		FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (!Actor)
	{
		return;
	}
	USceneComponent* Root = NewObject<USceneComponent>(Actor);
	Root->SetMobility(EComponentMobility::Static); // static ISM buckets
	Actor->SetRootComponent(Root);
	Root->RegisterComponent();

	FChunk& Chunk = Chunks.Add(Coord);
	Chunk.Actor = Actor;
	BuildActor = Actor;
	BuildBuckets = &Chunk.Buckets;
	CurrentChunk = &Chunk;

	// Chunk world centre: blocks 4c-2..4c+1, centres at multiples of
	// BlockPitch, so the slab centre sits half a block off-axis.
	const float CentreX = (Coord.X * ChunkBlocks - 0.5f) * BlockPitch;
	const float CentreY = (Coord.Y * ChunkBlocks - 0.5f) * BlockPitch;
	// Asphalt ground slab; roads show between sidewalk blocks. Global
	// grid math, so streets line up across chunk boundaries forever.
	if (Coord.X == 1)
	{
		// River chunk column: split the slab so the channel is open.
		const float MinX = CentreX - ChunkSize * 0.5f;
		const float MaxX = CentreX + ChunkSize * 0.5f;
		const float WestW = (RiverX - RiverHalfWidth) - MinX;
		const float EastW = MaxX - (RiverX + RiverHalfWidth);
		Box(FVector(MinX + WestW * 0.5f, CentreY, -70),
			FVector(WestW, ChunkSize, 140), Asphalt,
			FRotator::ZeroRotator, true, false, ESurface::Asphalt);
		Box(FVector(RiverX + RiverHalfWidth + EastW * 0.5f, CentreY, -70),
			FVector(EastW, ChunkSize, 140), Asphalt,
			FRotator::ZeroRotator, true, false, ESurface::Asphalt);
	}
	else
	{
		Box(FVector(CentreX, CentreY, -70), FVector(ChunkSize, ChunkSize, 140), Asphalt,
			FRotator::ZeroRotator, true, false, ESurface::Asphalt);
	}

	// Avenue / street centre-line dashes inside this chunk.
	for (int32 i = Coord.X * ChunkBlocks - 2; i <= Coord.X * ChunkBlocks + 1; ++i)
	{
		const float RoadX = (i + 0.5f) * BlockPitch;
		if (FMath::Abs(RoadX - RiverX) > RiverHalfWidth + 400.0f)
		{
			for (float D = CentreY - ChunkSize * 0.5f + 600.0f;
				D < CentreY + ChunkSize * 0.5f; D += 1150.0f)
			{
				Box(FVector(RoadX, D, 6), FVector(24, 430, 6), RoadLine,
					FRotator::ZeroRotator, false, false);
			}
		}
	}
	for (int32 i = Coord.Y * ChunkBlocks - 2; i <= Coord.Y * ChunkBlocks + 1; ++i)
	{
		const float RoadY = (i + 0.5f) * BlockPitch;
		for (float D = CentreX - ChunkSize * 0.5f + 600.0f;
			D < CentreX + ChunkSize * 0.5f; D += 1150.0f)
		{
			if (FMath::Abs(D - RiverX) > RiverHalfWidth + 400.0f)
			{
				Box(FVector(D, RoadY, 7), FVector(430, 24, 6), RoadLine,
					FRotator::ZeroRotator, false, false);
			}
		}
	}

	for (int32 Bx = Coord.X * ChunkBlocks - 2; Bx <= Coord.X * ChunkBlocks + 1; ++Bx)
	{
		for (int32 By = Coord.Y * ChunkBlocks - 2; By <= Coord.Y * ChunkBlocks + 1; ++By)
		{
			BuildBlock(Bx, By);
		}
	}
	BuildRiverSegment(Coord);

	UE_LOG(LogTemp, Log, TEXT("[City] chunk %d,%d built: %d instances, %d buckets, %d chunks live"),
		Coord.X, Coord.Y, Chunk.Instances, Chunk.Buckets.Num(), Chunks.Num());
	BuildActor = nullptr;
	BuildBuckets = nullptr;
	CurrentChunk = nullptr;
}

void ATrailerGameMode::AddTree(float Tx, float Ty, float Scale, FRandomStream& Rand, float BaseZ)
{
	// v0.1.2: layered canopy tree instead of a lollipop sphere.
	// Tapered trunk (two stacked cylinders), two angled branches,
	// 4-5 flattened canopy blobs in three greens. Same ISM buckets,
	// only the main canopy casts shadow (Ally perf).
	const float TrunkH = 380.0f * Scale;
	Cyl(FVector(Tx, Ty, BaseZ + TrunkH * 0.32f), 44.0f * Scale, TrunkH * 0.64f, TrunkCol);
	Cyl(FVector(Tx, Ty, BaseZ + TrunkH * 0.82f), 28.0f * Scale, TrunkH * 0.42f, TrunkCol);
	for (int32 B = 0; B < 2; ++B)
	{
		const float Ang = Rand.FRandRange(0.0f, 360.0f);
		const float Tilt = Rand.FRandRange(28.0f, 42.0f);
		const FRotator Rot(Tilt * FMath::Cos(FMath::DegreesToRadians(Ang)),
			Ang, Tilt * FMath::Sin(FMath::DegreesToRadians(Ang)));
		Cyl(FVector(Tx, Ty, BaseZ + TrunkH * 0.98f), 15.0f * Scale, 210.0f * Scale,
			TrunkCol, Rot, false, false);
	}
	const FLinearColor Greens[] = { TreeGreen, TreeGreenMid, TreeGreenLight, TreeGreenMid };
	const float CanopyZ = BaseZ + TrunkH + 150.0f * Scale;
	AddInstance(SphereMesh, FVector(Tx, Ty, CanopyZ + 60.0f * Scale),
		FVector(460, 460, 380) * Scale, TreeGreenMid, FRotator::ZeroRotator,
		false, true);
	const int32 Blobs = Rand.RandRange(3, 4);
	for (int32 i = 0; i < Blobs; ++i)
	{
		const float Ang = Rand.FRandRange(0.0f, 360.0f);
		const float Rad = Rand.FRandRange(110.0f, 210.0f) * Scale;
		const float D = Rand.FRandRange(260.0f, 380.0f) * Scale;
		AddInstance(SphereMesh,
			FVector(Tx + FMath::Cos(FMath::DegreesToRadians(Ang)) * Rad,
				Ty + FMath::Sin(FMath::DegreesToRadians(Ang)) * Rad,
				CanopyZ + Rand.FRandRange(-40.0f, 130.0f) * Scale),
			FVector(D, D, D * 0.78f), Greens[i % 4], FRotator::ZeroRotator,
			false, false);
	}
}

void ATrailerGameMode::BuildBlock(int32 BlockX, int32 BlockY)
{
	// Deterministic per-block seed: revisiting a chunk after it
	// despawned rebuilds the identical block.
	const uint32 Seed = 20261227u
		^ (static_cast<uint32>(BlockX) * 73856093u)
		^ (static_cast<uint32>(BlockY) * 19349663u);
	FRandomStream Rand(static_cast<int32>(Seed));
	const float Cx = BlockX * BlockPitch;
	const float Cy = BlockY * BlockPitch;
	const float Dist = FMath::Sqrt(Cx * Cx + Cy * Cy);
	const bool bRiverBlock = FMath::Abs(Cx - RiverX) < RiverHalfWidth + 2200.0f;
	const bool bPlaza = (BlockX == 0 && BlockY == 0);
	const bool bPark = (BlockX == -3 && BlockY == 2) || (BlockX == 2 && BlockY == -4)
		|| (!bPlaza && !bRiverBlock && Rand.RandRange(0, 99) < 6);

	if (!bRiverBlock)
	{
		Box(FVector(Cx, Cy, 9), FVector(4700, 4700, 18),
			(bPlaza ? PlazaCol : (bPark ? ParkGreen : Sidewalk)),
			FRotator::ZeroRotator, true, false,
			bPark ? ESurface::Grass : (bPlaza ? ESurface::Concrete : ESurface::Sidewalk));
	}
	if (bRiverBlock)
	{
		return;
	}
	if (bPlaza)
	{
		// Central plaza: pad, fountain, trees, benches.
		Cyl(FVector(0, 0, 26), 1500, 20, MetalDark, FRotator::ZeroRotator,
			true, true, ESurface::Metal);
		Cyl(FVector(0, 0, 40), 1280, 10, PadCol, FRotator::ZeroRotator, false, false);
		Cyl(FVector(1500, 1500, 55), 900, 80, Concrete, FRotator::ZeroRotator,
			true, true, ESurface::Concrete);
		Cyl(FVector(1500, 1500, 100), 780, 16, RiverCol, FRotator::ZeroRotator, false, false);
		for (int32 T = 0; T < 10; ++T)
		{
			const float A = T * 36.0f * PI / 180.0f;
			const float Tx = FMath::Cos(A) * 1950.0f;
			const float Ty = FMath::Sin(A) * 1950.0f;
			AddTree(Tx, Ty, Rand.FRandRange(0.95f, 1.15f), Rand);
		}
		return;
	}
	if (bPark)
	{
		for (int32 T = 0; T < 16; ++T)
		{
			const float Tx = Cx + Rand.FRandRange(-1900, 1900);
			const float Ty = Cy + Rand.FRandRange(-1900, 1900);
			AddTree(Tx, Ty, Rand.FRandRange(0.9f, 1.35f), Rand);
		}
		Box(FVector(Cx, Cy, 22), FVector(4400, 420, 10), PlazaCol,
			FRotator::ZeroRotator, false, false, ESurface::Concrete);
		Box(FVector(Cx, Cy, 23), FVector(420, 4400, 10), PlazaCol,
			FRotator::ZeroRotator, false, false, ESurface::Concrete);
		return;
	}

	const FLinearColor TowerCols[] = {
		GlassBlue, GlassTeal, GlassDark, Concrete, Limestone,
		BrickCol, BrickDark, DarkTower, SteelBlue, Concrete
	};
	// Heights: downtown core at origin, then endless secondary
	// clusters from a smooth deterministic field so flying forever
	// keeps finding new skylines instead of uniform sprawl.
	const float Cluster = 0.5f + 0.5f
		* FMath::Sin(BlockX * 0.33f + 1.7f) * FMath::Cos(BlockY * 0.29f - 0.6f);
	const float CoreBonus = 15000.0f * FMath::Exp(-Dist / 26000.0f);
	const float HeightCap = FMath::Clamp(
		6000.0f + 10500.0f * FMath::Pow(Cluster, 1.5f) + CoreBonus,
		4200.0f, 23000.0f);
	const bool bCore = Dist < 21000.0f || Cluster > 0.78f;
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
		const float H = Rand.FRandRange(HeightCap * 0.45f, HeightCap);
		const int32 StyleIndex = Rand.RandRange(0, 9);
		const FLinearColor Col = TowerCols[StyleIndex];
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

		const int32 FacadeStyle = (StyleIndex == 5 || StyleIndex == 6) ? 2
			: (StyleIndex == 3 || StyleIndex == 4 || StyleIndex == 9) ? 1
			: (StyleIndex == 7) ? 3 : 0;
		const ESurface ShaftSurface = (FacadeStyle == 2) ? ESurface::Brick
			: (FacadeStyle == 1) ? ESurface::Stone
			: (FacadeStyle == 3) ? ESurface::Concrete : ESurface::Glass;

		// Main shaft, then setback tiers on tall towers.
		const float Tier1H = (H > 11000.0f) ? H * 0.62f : H;
		Box(FVector(Bx, By, Tier1H * 0.5f), FVector(W, D, Tier1H), Col,
			FRotator::ZeroRotator, true, true, ShaftSurface);
		float TopZ = Tier1H;
		float TopW = W, TopD = D;
		if (H > 11000.0f)
		{
			const float Tier2H = H * 0.26f;
			TopW = W * 0.74f; TopD = D * 0.74f;
			Box(FVector(Bx, By, Tier1H + Tier2H * 0.5f),
				FVector(TopW, TopD, Tier2H), Col,
				FRotator::ZeroRotator, true, true, ShaftSurface);
			TopZ = Tier1H + Tier2H;
			const float Tier3H = H - TopZ;
			TopW = W * 0.5f; TopD = D * 0.5f;
			Box(FVector(Bx, By, TopZ + Tier3H * 0.5f),
				FVector(TopW, TopD, Tier3H), Col,
				FRotator::ZeroRotator, true, true, ShaftSurface);
			TopZ = H;
		}
		// Roof cap, rooftop boxes, water tower or antenna.
		Box(FVector(Bx, By, TopZ + 40), FVector(TopW * 0.94f, TopD * 0.94f, 80),
			MetalDark, FRotator::ZeroRotator, true, true, ESurface::Roof);
		Box(FVector(Bx + TopW * 0.2f, By - TopD * 0.18f, TopZ + 190),
			FVector(420, 380, 220), MetalMid,
			FRotator::ZeroRotator, true, true, ESurface::Metal);
		if (H > 15000.0f)
		{
			Cyl(FVector(Bx, By, TopZ + 850), 26, 1700, MetalMid,
				FRotator::ZeroRotator, false, false);
			Sph(FVector(Bx, By, TopZ + 1720), 60, TrainStripe, false, false);
		}
		else if (Rand.RandRange(0, 2) == 0)
		{
			Cyl(FVector(Bx - TopW * 0.26f, By + TopD * 0.24f, TopZ + 330),
				300, 420, BrickDark, FRotator::ZeroRotator,
				true, true, ESurface::Brick);
			AddInstance(ConeMesh, FVector(Bx - TopW * 0.26f, By + TopD * 0.24f, TopZ + 650),
				FVector(360, 360, 240), MetalDark, FRotator::ZeroRotator, false, true,
				ESurface::Roof);
		}
		// Modular facades (v0.1.3) on every tier.
		AddFacade(Bx, By, W, D, 0.0f, Tier1H, FacadeStyle, true, Rand);
		if (H > 11000.0f)
		{
			AddFacade(Bx, By, W * 0.74f, D * 0.74f, Tier1H, H * 0.26f,
				FacadeStyle, false, Rand);
			AddFacade(Bx, By, W * 0.5f, D * 0.5f, Tier1H + H * 0.26f,
				H - Tier1H - H * 0.26f, FacadeStyle, false, Rand);
		}
	}

	// Street lamps at block corners.
	for (int32 C = 0; C < 4; ++C)
	{
		const float Sx = Cx + ((C % 2 == 0) ? -2480.0f : 2480.0f);
		const float Sy = Cy + ((C < 2) ? -2480.0f : 2480.0f);
		Cyl(FVector(Sx, Sy, 340), 20, 680, MetalDark,
			FRotator::ZeroRotator, false, false);
		Sph(FVector(Sx, Sy, 710), 46, WindowWarm, false, false);
	}
}

void ATrailerGameMode::BuildRiverSegment(FIntPoint Coord)
{
	// The river is an endless north-south line at x = RiverX (block
	// column 3, inside chunk column 1). Only that chunk column builds
	// a segment; bridges where east-west streets cross it.
	if (Coord.X != 1)
	{
		return;
	}
	const float CentreY = (Coord.Y * ChunkBlocks - 0.5f) * BlockPitch;
	Box(FVector(RiverX, CentreY, -260), FVector(RiverHalfWidth * 2, ChunkSize, 60),
		RiverCol, FRotator::ZeroRotator, false, false);
	Box(FVector(RiverX - RiverHalfWidth - 350, CentreY, -40),
		FVector(700, ChunkSize, 520), Concrete,
		FRotator::ZeroRotator, true, true, ESurface::Concrete);
	Box(FVector(RiverX + RiverHalfWidth + 350, CentreY, -40),
		FVector(700, ChunkSize, 520), Concrete,
		FRotator::ZeroRotator, true, true, ESurface::Concrete);
	Box(FVector(RiverX - RiverHalfWidth - 350, CentreY, 230),
		FVector(760, ChunkSize, 30), PlazaCol,
		FRotator::ZeroRotator, true, false, ESurface::Concrete);
	Box(FVector(RiverX + RiverHalfWidth + 350, CentreY, 230),
		FVector(760, ChunkSize, 30), PlazaCol,
		FRotator::ZeroRotator, true, false, ESurface::Concrete);
	for (float Y = CentreY - ChunkSize * 0.5f + 1600.0f;
		Y < CentreY + ChunkSize * 0.5f; Y += 3200.0f)
	{
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			const float X = RiverX + Side * (RiverHalfWidth + 350.0f);
			FRandomStream TreeRand(static_cast<int32>(Y * 0.37f) + Side * 7919);
			AddTree(X, Y, TreeRand.FRandRange(0.9f, 1.2f), TreeRand, 245.0f);
		}
	}
	for (int32 i = Coord.Y * ChunkBlocks - 2; i <= Coord.Y * ChunkBlocks + 1; ++i)
	{
		if (i % 2 != 0)
		{
			continue; // bridge every other street
		}
		const float Y = (i + 0.5f) * BlockPitch;
		const float Span = RiverHalfWidth * 2 + 2400.0f;
		Box(FVector(RiverX, Y, 250), FVector(Span, 1150, 90), SteelBlue,
			FRotator::ZeroRotator, true, true, ESurface::Metal);
		Box(FVector(RiverX, Y, 305), FVector(Span, 1000, 24), Asphalt,
			FRotator::ZeroRotator, true, false, ESurface::Asphalt);
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			Box(FVector(RiverX, Y + Side * 540.0f, 620), FVector(Span, 60, 60), SteelBlue,
				FRotator::ZeroRotator, false, true, ESurface::Metal);
			for (int32 Post = -4; Post <= 4; ++Post)
			{
				Box(FVector(RiverX + Post * Span / 9.0f, Y + Side * 540.0f, 470),
					FVector(55, 55, 360), SteelBlue, FRotator::ZeroRotator, false, false);
			}
		}
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			Box(FVector(RiverX + Side * (RiverHalfWidth - 500.0f), Y, 700),
				FVector(320, 1250, 1150), Limestone,
				FRotator::ZeroRotator, true, true, ESurface::Stone);
		}
	}
	// Tour boats only in the downtown river chunk.
	if (Coord.Y == 0)
	{
		FRandomStream Rand(77);
		for (int32 B = 0; B < 3; ++B)
		{
			const float Y = -9000.0f + B * 9000.0f + Rand.FRandRange(-1500, 1500);
			const float X = RiverX + (B % 2 == 0 ? -900.0f : 900.0f);
			Box(FVector(X, Y, -120), FVector(520, 2600, 260), TrainCol,
				FRotator::ZeroRotator, true, true, ESurface::Metal);
			Box(FVector(X, Y, 90), FVector(440, 1900, 200), GlassBlue,
				FRotator::ZeroRotator, true, true, ESurface::Glass);
			Box(FVector(X, Y, 230), FVector(480, 2100, 60), TrainStripe,
				FRotator::ZeroRotator, false, false);
		}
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
			FRotator::ZeroRotator, false, true, ESurface::Metal);
		Box(FVector(Side * LoopHalf, 0, Z - 70), FVector(620, LoopHalf * 2, 50), MetalMid,
			FRotator::ZeroRotator, false, true, ESurface::Metal);
	}
	for (int32 i = -5; i <= 5; ++i)
	{
		const float P = i * 3000.0f;
		Cyl(FVector(P, -LoopHalf, Z * 0.5f), 110, Z, Concrete, FRotator::ZeroRotator, true, true, ESurface::Concrete);
		Cyl(FVector(P, LoopHalf, Z * 0.5f), 110, Z, Concrete, FRotator::ZeroRotator, true, true, ESurface::Concrete);
		Cyl(FVector(-LoopHalf, P, Z * 0.5f), 110, Z, Concrete, FRotator::ZeroRotator, true, true, ESurface::Concrete);
		Cyl(FVector(LoopHalf, P, Z * 0.5f), 110, Z, Concrete, FRotator::ZeroRotator, true, true, ESurface::Concrete);
	}
	// Corner stations: platform + canopy + stairs block.
	for (int32 Sx = -1; Sx <= 1; Sx += 2)
	{
		for (int32 Sy = -1; Sy <= 1; Sy += 2)
		{
			const float X = Sx * LoopHalf;
			const float Y = Sy * LoopHalf;
			Box(FVector(X, Y, Z + 60), FVector(2600, 2600, 70), Concrete, FRotator::ZeroRotator, true, true, ESurface::Concrete);
			Box(FVector(X, Y, Z + 560), FVector(2400, 2400, 60), SteelBlue, FRotator::ZeroRotator, true, true, ESurface::Metal);
			for (int32 Px = -1; Px <= 1; Px += 2)
			{
				for (int32 Py = -1; Py <= 1; Py += 2)
				{
					Cyl(FVector(X + Px * 1050.0f, Y + Py * 1050.0f, Z + 310),
						40, 500, MetalDark, FRotator::ZeroRotator, false, false);
				}
			}
			Box(FVector(X + Sx * 1700.0f, Y, Z * 0.5f), FVector(700, 900, Z), BrickCol, FRotator::ZeroRotator, true, true, ESurface::Brick);
		}
	}

	// The train: 4 cars, each body + stripe + windows, moved in Tick
	// around the rectangular loop. Only 12 movable actors in the city.
	for (int32 Car = 0; Car < 4; ++Car)
	{
		AStaticMeshActor* Body = SpawnMovableBox(FVector(0, -LoopHalf, Z + 260),
			FVector(1500, 340, 340), TrainCol, ESurface::Metal);
		AStaticMeshActor* Stripe = SpawnMovableBox(FVector(0, -LoopHalf, Z + 330),
			FVector(1510, 350, 90), TrainStripe);
		AStaticMeshActor* Windows = SpawnMovableBox(FVector(0, -LoopHalf, Z + 395),
			FVector(1420, 352, 85), GlassBlue, ESurface::Glass);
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
	// Cars recycle around the player, so traffic exists wherever he
	// is in the endless city, not just downtown. Lanes snap to the
	// global road grid ((n + 0.5) * BlockPitch) near the player.
	FVector PlayerLoc = FVector::ZeroVector;
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			PlayerLoc = Pawn->GetActorLocation();
		}
	}
	for (FCar& Car : Cars)
	{
		Car.Pos += Car.Speed * DeltaSeconds;
		const float Centre = Car.bAlongY ? PlayerLoc.Y : PlayerLoc.X;
		const float Other = Car.bAlongY ? PlayerLoc.X : PlayerLoc.Y;
		if (Car.Pos > Centre + 48000.0f || Car.Pos < Centre - 48000.0f
			|| FMath::Abs(Car.Lane - Other) > 52000.0f)
		{
			// Respawn on the far side, on a road near the player.
			Car.Pos = Centre + (Car.Speed > 0.0f ? -46000.0f : 46000.0f);
			const int32 Road = FMath::RoundToInt(Other / BlockPitch - 0.5f)
				+ TrafficRand.RandRange(-3, 3);
			const float LaneOff = (Car.Speed > 0.0f) ? -420.0f : 420.0f;
			Car.Lane = (Road + 0.5f) * BlockPitch + LaneOff;
			if (!Car.bAlongY && FMath::Abs(Car.Pos - RiverX) < RiverHalfWidth + 1500.0f)
			{
				Car.Pos = RiverX - RiverHalfWidth - 4000.0f;
			}
		}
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
	UpdateChunks(false); // at most one new chunk per tick
	UpdateTrain(DeltaSeconds);
	UpdateTraffic(DeltaSeconds);
}

// ---------------------------------------------------------------------
// In-Unreal updater (v0.1.2, API manifest since v0.1.4). U checks GitHub; U again downloads the
// repo zip and copies Source/Config/Content/updates over this project
// (old Source/Config backed up to Saved/Update/ first; Saved and .git
// are never touched). Since v0.1.6 the install also verifies the copied
// DefaultGame.ini version, touches Source/.uproject timestamps, and
// deletes (or renames, if the running editor locks it) the built module
// DLL/PDB + UnrealEditor.modules and the module Intermediate dirs -
// v0.1.5 installed fine but the next launch never prompted a rebuild
// because the old binaries still looked up to date, so the old module
// kept loading. With the binaries gone the rebuild prompt is forced:
// Tucker closes Unreal, reopens the .uproject and says Yes to rebuild.
// Everything is logged to Saved/Update/install.log.
// ---------------------------------------------------------------------

#include "HttpModule.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"

const TCHAR* const ATrailerGameMode::GameVersion = TEXT("0.1.3");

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
	// keeps the old Source/Config, and only project files are copied.
	// Saved/.git are preserved; the built module binaries are removed
	// on purpose (v0.1.6) to force the rebuild prompt.
	const FString ExtractDir = UpdateDir / TEXT("extract");
	const FString BackupDir = UpdateDir / FString::Printf(TEXT("backup-%s"), GameVersion);
	const FString InstallLogPath = UpdateDir / TEXT("install.log");
	// v0.1.6: after copying, verify the ini version, touch timestamps,
	// and remove/rename the built module binaries so the next launch
	// MUST rebuild (v0.1.5 installed but never prompted, old module
	// kept loading). The running editor locks the loaded DLL, so a
	// failed delete falls back to renaming it aside. All steps log to
	// Saved/Update/install.log; exit 2 = copied version mismatch.
	const FString Script = FString::Printf(TEXT(
		"$ErrorActionPreference = 'Stop'\n"
		"$zip = %s; $extract = %s; $proj = %s; $backup = %s; $log = %s; $ver = %s\n"
		"function Log($m) { Add-Content -LiteralPath $log -Value ((Get-Date -Format 'yyyy-MM-dd HH:mm:ss') + ' ' + $m) }\n"
		"try {\n"
		"  if (Test-Path $log) { Remove-Item $log -Force }\n"
		"  Log ('install start: update to v' + $ver)\n"
		"  if (Test-Path $extract) { Remove-Item $extract -Recurse -Force }\n"
		"  Expand-Archive -LiteralPath $zip -DestinationPath $extract -Force\n"
		"  $src = $extract\n"
		"  if (-not (Test-Path (Join-Path $src 'Source'))) {\n"
		"    $d = Get-ChildItem $src -Directory | Select-Object -First 1\n"
		"    if ($d) { $src = $d.FullName }\n"
		"  }\n"
		"  if (-not (Test-Path (Join-Path $src 'Source'))) { throw 'No Source folder in update zip' }\n"
		"  Log ('extracted from ' + $src)\n"
		"  New-Item -ItemType Directory -Force -Path $backup | Out-Null\n"
		"  foreach ($i in @('Source','Config')) {\n"
		"    $s = Join-Path $proj $i\n"
		"    if (Test-Path $s) { Copy-Item $s -Destination $backup -Recurse -Force }\n"
		"  }\n"
		"  Log ('backed up old Source/Config to ' + $backup)\n"
		"  foreach ($i in @('Source','Config','Content','updates','README.md','IronManTrailer.uproject')) {\n"
		"    $s = Join-Path $src $i\n"
		"    if (Test-Path $s) { Copy-Item $s -Destination $proj -Recurse -Force; Log ('copied ' + $i) }\n"
		"  }\n"
		"  $iniText = Get-Content -LiteralPath (Join-Path $proj 'Config\\DefaultGame.ini') -Raw\n"
		"  if ($iniText -notmatch [regex]::Escape('ProjectVersion=' + $ver)) {\n"
		"    Log ('VERSION MISMATCH: DefaultGame.ini does not contain ProjectVersion=' + $ver)\n"
		"    exit 2\n"
		"  }\n"
		"  Log ('verified ProjectVersion=' + $ver + ' in DefaultGame.ini')\n"
		"  $now = Get-Date\n"
		"  Get-ChildItem (Join-Path $proj 'Source') -Recurse -File | ForEach-Object { $_.LastWriteTime = $now }\n"
		"  (Get-Item (Join-Path $proj 'IronManTrailer.uproject')).LastWriteTime = $now\n"
		"  Log 'touched Source + uproject timestamps to now'\n"
		"  $bin = Join-Path $proj 'Binaries\\Win64'\n"
		"  if (Test-Path $bin) {\n"
		"    Get-ChildItem $bin -File | Where-Object { $_.Name -like 'UnrealEditor-IronManTrailer*' -or $_.Name -eq 'UnrealEditor.modules' } | ForEach-Object {\n"
		"      $f = $_\n"
		"      try { Remove-Item $f.FullName -Force -ErrorAction Stop; Log ('deleted binary ' + $f.Name) }\n"
		"      catch {\n"
		"        try { Move-Item $f.FullName ($f.FullName + '.old-' + $ver) -Force -ErrorAction Stop; Log ('renamed locked binary ' + $f.Name) }\n"
		"        catch { Log ('WARNING could not remove ' + $f.Name + ': ' + $_.Exception.Message) }\n"
		"      }\n"
		"    }\n"
		"  }\n"
		"  foreach ($rel in @('Intermediate\\Build\\Win64\\UnrealEditor\\Inc\\IronManTrailer','Intermediate\\Build\\Win64\\UnrealEditor\\IronManTrailer')) {\n"
		"    $d = Join-Path $proj $rel\n"
		"    if (Test-Path $d) { Remove-Item $d -Recurse -Force -ErrorAction SilentlyContinue; Log ('removed ' + $rel) }\n"
		"  }\n"
		"  Log 'install complete - rebuild forced on next launch'\n"
		"  exit 0\n"
		"} catch { try { Log ('FAILED: ' + $_.Exception.Message) } catch {}; Write-Error $_; exit 1 }\n"),
		*PsQuote(ZipPath), *PsQuote(ExtractDir), *PsQuote(ProjectDir),
		*PsQuote(BackupDir), *PsQuote(InstallLogPath), *PsQuote(PendingVersion));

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
			TEXT("Update v%s installed, old binaries removed - close Unreal, reopen the project, Yes to rebuild"),
			*PendingVersion), 20.0f);
	}
	else if (bRan && ReturnCode == 2)
	{
		UpdateState = 2;
		SetUpdateStatus(FString::Printf(
			TEXT("Install copied wrong version (expected v%s) - check Saved/Update/install.log, press U to retry"),
			*PendingVersion), 14.0f);
		UE_LOG(LogTemp, Error, TEXT("[Updater] Version mismatch after copy, see install.log"));
	}
	else
	{
		UpdateState = 2;
		SetUpdateStatus(FString::Printf(
			TEXT("Install failed (code %d) - press U to retry; see Saved/Update/install.log"),
			ReturnCode), 10.0f);
		UE_LOG(LogTemp, Error, TEXT("[Updater] PowerShell failed (%d): %s"), ReturnCode, *StdErr);
	}
}
