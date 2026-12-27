#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TrailerGameMode.generated.h"

class AStaticMeshActor;
class ADirectionalLight;
class UStaticMesh;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UAudioComponent;

USTRUCT()
struct FTrailerEnemy
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<AStaticMeshActor> Root = nullptr;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Parts;
	float Health = 60.0f;
	float MaxHealth = 60.0f;
	bool bMech = false;
	float ShootCooldown = 2.0f;
	float Phase = 0.0f;
	FVector Velocity = FVector::ZeroVector;
};

USTRUCT()
struct FTrailerProjectile
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<AStaticMeshActor> Actor = nullptr;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Target = nullptr;
	FVector Velocity = FVector::ZeroVector;
	float Life = 3.0f;
	float Damage = 20.0f;
	bool bFromPlayer = true;
	bool bHoming = false;
};

USTRUCT()
struct FTrailerEffect
{
	GENERATED_BODY()

	UPROPERTY() TObjectPtr<AStaticMeshActor> Actor = nullptr;
	float Life = 0.35f;
	float MaxLife = 0.35f;
	float StartScale = 1.0f;
	float EndScale = 3.0f;
};

// Brand-new Unreal trailer-inspired version (v0.1.0), separate from the Unity
// cave game and from the older Unreal cave experiment. Third-person suit,
// small city arena, flight + air/ground combat, drone waves and a mech.
// Original homage only: no Marvel assets, logos, dialogue or city replica.
// Everything is generated in C++ from engine basic shapes: no .umap, no
// binary assets, opens on the empty Entry map and builds at BeginPlay.
UCLASS()
class IRONMANTRAILER_API ATrailerGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ATrailerGameMode();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	// State read by HUD / player.
	bool bStarted = false;
	bool bVictory = false;
	bool bMuted = false;
	int32 Loadout = 0; // 0 Balanced, 1 Missile, 2 Beam
	int32 Wave = 0;
	float PlayerHealth = 100.0f;
	float PlayerMaxHealth = 100.0f;
	float PlayerEnergy = 100.0f;
	float PlayerMaxEnergy = 100.0f;
	float UnibeamCharge = 0.0f; // 0..1 while holding
	float HitMarkerTimer = 0.0f;
	float Elapsed = 0.0f;
	FString QualityLabel = TEXT("Medium (F2 to change)");
	FString BannerText;
	float BannerTimer = 0.0f;

	FString GetLoadoutName() const;
	int32 EnemiesAlive() const { return Enemies.Num(); }
	// Nearest enemy roughly in front of the camera, for lock-on / HUD bracket.
	AStaticMeshActor* GetLockTarget(const FVector& From, const FVector& AimDir) const;
	float GetEnemyHealthFrac(AStaticMeshActor* Root) const;

	void StartGame(int32 InLoadout);
	void FireRepulsor(const FVector& Origin, const FVector& AimDir);
	void FireMissiles(const FVector& Origin, const FVector& AimDir);
	void ReleaseUnibeam(const FVector& Origin, const FVector& AimDir, float Charge);
	void MeleeStrike(const FVector& Origin, const FVector& AimDir);
	void DamagePlayer(float Amount);
	void PlaySfx(int32 Kind); // 0 repulsor 1 missile 2 beam 3 hit 4 explosion 5 melee 6 hurt 7 thruster

	// Arena bounds (cm). City is centred on origin.
	static constexpr float ArenaHalf = 9500.0f;
	static constexpr float ArenaCeiling = 6500.0f;

private:
	void BuildWorld();
	void BuildLighting();
	void BuildCity();
	void BuildTrainTrack();
	void SpawnWave(int32 InWave);
	void SpawnDrone(const FVector& Loc);
	void SpawnMech(const FVector& Loc);
	void UpdateEnemies(float DeltaSeconds);
	void UpdateProjectiles(float DeltaSeconds);
	void UpdateEffects(float DeltaSeconds);
	void DamageEnemy(int32 Index, float Damage, const FVector& HitLoc);
	void KillEnemy(int32 Index);
	void SpawnEffect(const FVector& Loc, float Diameter, const FLinearColor& Color, float Life, float EndScale);
	bool PointInBuilding(const FVector& P) const;

	AStaticMeshActor* SpawnShape(UStaticMesh* Mesh, const FVector& Location, const FVector& SizeCm,
		const FLinearColor& Color, const FRotator& Rotation = FRotator::ZeroRotator,
		bool bCollide = true, bool bMovable = false);
	AStaticMeshActor* Box(const FVector& Loc, const FVector& Size, const FLinearColor& Color,
		const FRotator& Rot = FRotator::ZeroRotator, bool bCollide = true, bool bMovable = false);
	AStaticMeshActor* Sphere(const FVector& Loc, float Diameter, const FLinearColor& Color,
		bool bCollide = false, bool bMovable = false);
	AStaticMeshActor* Cylinder(const FVector& Loc, float Diameter, float Height, const FLinearColor& Color,
		const FRotator& Rot = FRotator::ZeroRotator, bool bCollide = true, bool bMovable = false);
	AStaticMeshActor* Cone(const FVector& Loc, float Diameter, float Height, const FLinearColor& Color,
		const FRotator& Rot = FRotator::ZeroRotator, bool bMovable = false);
	UMaterialInstanceDynamic* MaterialFor(const FLinearColor& Color);
	void AttachPart(AStaticMeshActor* Part, AStaticMeshActor* Parent);

	UPROPERTY() TObjectPtr<UStaticMesh> CubeMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> SphereMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> CylinderMesh;
	UPROPERTY() TObjectPtr<UStaticMesh> ConeMesh;
	UPROPERTY() TObjectPtr<UMaterialInterface> BaseMaterial;
	UPROPERTY() TMap<FString, TObjectPtr<UMaterialInstanceDynamic>> MaterialCache;

	UPROPERTY() TObjectPtr<ADirectionalLight> Sun;
	UPROPERTY() TArray<FTrailerEnemy> Enemies;
	UPROPERTY() TArray<FTrailerProjectile> Projectiles;
	UPROPERTY() TArray<FTrailerEffect> Effects;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> TrainParts;
	UPROPERTY() TObjectPtr<AStaticMeshActor> BeamActor;
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> SfxPool;
	int32 SfxIndex = 0;

	TArray<FBox> BuildingBounds;
	float BeamTimer = 0.0f;
	float WaveDelay = 0.0f;
	float LastDamageTime = -100.0f;
	float TrainX = -8000.0f;
	bool bEndless = false;
};
