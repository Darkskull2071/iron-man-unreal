#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "TrailerGameMode.generated.h"

class AStaticMeshActor;
class ADirectionalLight;
class UStaticMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UInstancedStaticMeshComponent;
class UAudioComponent;
class UTexture2D;

// PBR surface kinds (v0.1.5). Flat = plain colour bucket as before.
// Others get procedural albedo/normal/roughness textures generated in
// code at Play (no binary assets), tinted by the bucket colour.
enum class ESurface : uint8
{
	Flat, Glass, Stone, Brick, Concrete, Asphalt, Sidewalk, Roof, Metal, Grass
};

// Brand-new Unreal project (v0.1.5: endless chunked city + PBR), separate from the Unity cave game and
// from the older Unreal cave experiment. Tucker's direction for the start:
// JUST a big city, Chicago / New York style (dense downtown skyscrapers,
// tight avenues, elevated loop train, river with bridges), with a plain
// base player to explore it. No suit, no combat, no loadouts yet.
// Original homage only: no Marvel assets, logos, landmarks or city replica.
// Everything is generated in C++ from engine basic shapes: no .umap, no
// binary assets, opens on the empty Entry map and builds at BeginPlay.
// ROG Ally performance: the city is a handful of instanced-mesh components
// (one per colour), Lumen / VSM / Nanite off, one directional light,
// distance fog, low default scalability, F2 quality toggle.
UCLASS()
class IRONMANTRAILER_API ATrailerGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATrailerGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	bool bMuted = false;
	FString QualityLabel = TEXT("Low (F2 to change)");
	FString BannerText;
	float BannerTimer = 0.0f;

	void PlaySfx(int32 Kind); // 0 jump 1 land 2 fly toggle
	void SetDayNight(bool bNight);

	// In-Unreal updater (v0.1.3): U checks GitHub, U again installs.
	// Install copies new Source/Config/Content over the project (backup
	// first); Tucker then restarts Unreal and rebuilds - a compiled
	// module cannot hot-swap itself.
	static const TCHAR* const GameVersion; // defined in TrailerGameMode.cpp
	FString UpdateStatus = TEXT("[U] check for updates");
	void OnUpdateKey();

	// Endless city (v0.1.5): no X/Y bounds any more, only a ceiling.
	static constexpr float CityCeiling = 30000.0f;
	// F2 quality: Low loads a 3x3 chunk ring, Medium/High 5x5.
	void SetChunkRadius(int32 Radius);

private:
	struct FCar
	{
		UInstancedStaticMeshComponent* Body = nullptr;
		UInstancedStaticMeshComponent* Cabin = nullptr;
		int32 BodyIndex = -1;
		int32 CabinIndex = -1;
		bool bAlongY = true;      // driving along Y (avenue) or X (street)
		float Lane = 0.0f;        // fixed coordinate on the other axis
		float Pos = 0.0f;         // position along the driving axis
		float Speed = 900.0f;     // cm/s, signed by direction
	};

	void CheckForUpdate();
	void InstallUpdate();
	void SetUpdateStatus(const FString& Text, float BannerSeconds = 0.0f);
	void OnManifestResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful);
	void OnZipProgress(FHttpRequestPtr Request, uint64 BytesSent, uint64 BytesReceived);
	void OnZipResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful);
	int32 UpdateState = 0; // 0 idle 1 checking 2 available 3 downloading 4 done
	FString PendingVersion;
	FString PendingUrl;

	void BuildWorld();
	void BuildLighting();
	// Endless city: deterministic 240 m chunks (4x4 blocks) generated
	// around the player, one per tick, destroyed beyond the ring.
	// Origin chunk keeps the plaza; the river runs endless at x=180 m;
	// elevated loop + train stay as the permanent downtown centrepiece.
	void BuildChunk(FIntPoint Coord);
	void BuildBlock(int32 BlockX, int32 BlockY);
	void AddTree(float Tx, float Ty, float Scale, FRandomStream& Rand, float BaseZ = 0.0f);
	void BuildRiverSegment(FIntPoint Coord);
	void UpdateChunks(bool bInitial);
	FIntPoint ChunkOf(const FVector& Loc) const;
	// Plain struct: actor/components are owned by the world/actor, so
	// no GC tracking needed here.
	struct FChunk
	{
		TObjectPtr<AActor> Actor;
		TMap<FString, TObjectPtr<UInstancedStaticMeshComponent>> Buckets;
		int32 Instances = 0;
	};
	TMap<FIntPoint, FChunk> Chunks;
	TArray<FIntPoint> ChunkQueue;
	int32 ChunkRadius = 1;
	// Build context: Box/Cyl/Sph write into the current chunk's buckets
	// while a chunk generates, else the permanent centre actor.
	UPROPERTY() TObjectPtr<AActor> BuildActor;
	TMap<FString, TObjectPtr<UInstancedStaticMeshComponent>>* BuildBuckets = nullptr;
	FChunk* CurrentChunk = nullptr;
	// Procedural PBR (v0.1.5): one parameterized parent material built
	// in code (editor/PIE), MIDs per (surface, colour). Packaged or on
	// any failure it falls back to the flat colour buckets.
	void EnsurePbrMaterials();
	UTexture2D* MakeSurfaceTexture(ESurface Surface, int32 Kind); // 0 albedo 1 normal 2 rough
	UPROPERTY() TObjectPtr<UMaterialInterface> PbrParent;
	UPROPERTY() TMap<FString, TObjectPtr<UTexture2D>> TextureCache;
	bool bPbrTried = false;
	// Modular facades (v0.1.3): instanced window panels, piers, floor
	// bands, storefronts and cornices in the same ISM buckets.
	void AddFacade(float Bx, float By, float W, float D, float BaseZ, float Height,
		int32 Style, bool bGroundFloor, FRandomStream& Rand);
	int32 FacadeInstances = 0;
	void BuildElevatedLoop();
	void BuildTraffic();
	void UpdateTraffic(float DeltaSeconds);
	void UpdateTrain(float DeltaSeconds);

	// Instanced geometry: one component per (mesh, colour, collision,
	// shadow) bucket, so thousands of city pieces cost a few draw calls.
	void AddInstance(UStaticMesh* Mesh, const FVector& Location, const FVector& SizeCm,
		const FLinearColor& Color, const FRotator& Rotation = FRotator::ZeroRotator,
		bool bCollide = true, bool bCastShadow = true, ESurface Surface = ESurface::Flat);
	void Box(const FVector& Loc, const FVector& Size, const FLinearColor& Color,
		const FRotator& Rot = FRotator::ZeroRotator, bool bCollide = true, bool bCastShadow = true,
		ESurface Surface = ESurface::Flat);
	void Cyl(const FVector& Loc, float Diameter, float Height, const FLinearColor& Color,
		const FRotator& Rot = FRotator::ZeroRotator, bool bCollide = true, bool bCastShadow = true,
		ESurface Surface = ESurface::Flat);
	void Sph(const FVector& Loc, float Diameter, const FLinearColor& Color,
		bool bCollide = false, bool bCastShadow = false);
	UInstancedStaticMeshComponent* BucketFor(UStaticMesh* Mesh, const FLinearColor& Color,
		bool bCollide, bool bCastShadow, bool bMovable = false,
		ESurface Surface = ESurface::Flat);
	UMaterialInstanceDynamic* MaterialFor(const FLinearColor& Color,
		ESurface Surface = ESurface::Flat);
	// A few genuinely moving pieces (train cars) stay individual actors.
	AStaticMeshActor* SpawnMovableBox(const FVector& Loc, const FVector& Size,
		const FLinearColor& Color, ESurface Surface = ESurface::Flat);

	UPROPERTY() TObjectPtr<UStaticMesh> CubeMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> SphereMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> CylinderMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> ConeMesh;
	UPROPERTY() TObjectPtr<UMaterialInterface> BaseMaterial;
	UPROPERTY() TMap<FString, TObjectPtr<UMaterialInstanceDynamic>> MaterialCache;
	UPROPERTY() TMap<FString, TObjectPtr<UInstancedStaticMeshComponent>> Buckets;
	UPROPERTY() TObjectPtr<AActor> CityActor;

	UPROPERTY() TObjectPtr<ADirectionalLight> Sun;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> TrainParts;
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> SfxPool;
	int32 SfxIndex = 0;

	TArray<FCar> Cars;
	FRandomStream TrafficRand = FRandomStream(987654);
	float TrainDistance = 0.0f; // cm travelled around the loop
};
