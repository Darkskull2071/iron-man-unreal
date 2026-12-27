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

// Brand-new Unreal project (v0.1.3), separate from the Unity cave game and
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

	// In-Unreal updater (v0.1.3): U checks GitHub, U again installs.
	// Install copies new Source/Config/Content over the project (backup
	// first); Tucker then restarts Unreal and rebuilds - a compiled
	// module cannot hot-swap itself.
	static const TCHAR* const GameVersion; // defined in TrailerGameMode.cpp
	FString UpdateStatus = TEXT("[U] check for updates");
	void OnUpdateKey();

	// City bounds (cm). Downtown is centred on origin, ~900 m across.
	static constexpr float CityHalf = 45000.0f;
	static constexpr float CityCeiling = 30000.0f;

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
	void BuildCity();
	// Modular facades (v0.1.3): instanced window panels, piers, floor
	// bands, storefronts and cornices in the same ISM buckets.
	void AddFacade(float Bx, float By, float W, float D, float BaseZ, float Height,
		int32 Style, bool bGroundFloor, FRandomStream& Rand);
	int32 FacadeInstances = 0;
	void BuildRiverAndBridges();
	void BuildElevatedLoop();
	void BuildTraffic();
	void UpdateTraffic(float DeltaSeconds);
	void UpdateTrain(float DeltaSeconds);

	// Instanced geometry: one component per (mesh, colour, collision,
	// shadow) bucket, so thousands of city pieces cost a few draw calls.
	void AddInstance(UStaticMesh* Mesh, const FVector& Location, const FVector& SizeCm,
		const FLinearColor& Color, const FRotator& Rotation = FRotator::ZeroRotator,
		bool bCollide = true, bool bCastShadow = true);
	void Box(const FVector& Loc, const FVector& Size, const FLinearColor& Color,
		const FRotator& Rot = FRotator::ZeroRotator, bool bCollide = true, bool bCastShadow = true);
	void Cyl(const FVector& Loc, float Diameter, float Height, const FLinearColor& Color,
		const FRotator& Rot = FRotator::ZeroRotator, bool bCollide = true, bool bCastShadow = true);
	void Sph(const FVector& Loc, float Diameter, const FLinearColor& Color,
		bool bCollide = false, bool bCastShadow = false);
	UInstancedStaticMeshComponent* BucketFor(UStaticMesh* Mesh, const FLinearColor& Color,
		bool bCollide, bool bCastShadow, bool bMovable = false);
	UMaterialInstanceDynamic* MaterialFor(const FLinearColor& Color);
	// A few genuinely moving pieces (train cars) stay individual actors.
	AStaticMeshActor* SpawnMovableBox(const FVector& Loc, const FVector& Size,
		const FLinearColor& Color);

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
	float TrainDistance = 0.0f; // cm travelled around the loop
};
