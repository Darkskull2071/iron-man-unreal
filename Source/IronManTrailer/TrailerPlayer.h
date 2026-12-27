#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "TrailerPlayer.generated.h"

class UCapsuleComponent;
class USpringArmComponent;
class UCameraComponent;
class USceneComponent;
class UStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;
class UPointLightComponent;

// Third-person original red/gold-style suit built from basic shapes.
// Manual velocity movement: hover/flight, boost, brake, dodge, landing.
UCLASS()
class IRONMANTRAILER_API ATrailerPlayer : public APawn
{
	GENERATED_BODY()

public:
	ATrailerPlayer();
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;

	bool IsFlying() const { return bFlying; }
	bool IsBoosting() const { return bBoosting; }
	FVector GetVelocity() const { return Velocity; }
	void RespawnAtPad();
	void SetLoadoutVisual(int32 Loadout);

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCapsuleComponent> Capsule;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> SpringArm;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SuitRoot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> ShoulderL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> ShoulderR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> HipL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> HipR;
	UPROPERTY() TObjectPtr<UPointLightComponent> ReactorLight;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ThrusterGlows;
	TArray<FVector> ThrusterBaseScales;
	TMap<FString, FLinearColor> PartColors;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> MissilePodL;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> MissilePodR;
	UPROPERTY() TObjectPtr<UMaterialInterface> BaseMaterial;

	FVector Velocity = FVector::ZeroVector;
	bool bFlying = true;
	bool bBoosting = false;
	bool bGrounded = false;
	float DodgeCooldown = 0.0f;
	float RepulsorCooldown = 0.0f;
	float MissileCooldown = 0.0f;
	float MeleeCooldown = 0.0f;
	float PunchTimer = 0.0f;
	float AimTimer = 0.0f;
	float BankRoll = 0.0f;
	int32 QualityTier = 1; // 0 low 1 medium 2 high
	bool bPrevQuality = false;
	bool bPrevRestart = false;
	bool bPrevMute = false;
	bool bPrevFlyToggle = false;
	bool bPrevDodge = false;
	bool bPrevMissile = false;
	bool bPrevMelee = false;
	bool bPrevBeam = false;
	bool bPrevMenu1 = false;
	bool bPrevMenu2 = false;
	bool bPrevMenu3 = false;

	UStaticMeshComponent* AddPart(USceneComponent* Parent, const FString& Name, UStaticMesh* Mesh,
		const FVector& Loc, const FVector& SizeCm, const FLinearColor& Color,
		const FRotator& Rot = FRotator::ZeroRotator);
	void BuildSuit();
	void CycleQuality();
	void UpdatePose(float DeltaSeconds, float ForwardInput, float RightInput);
};
