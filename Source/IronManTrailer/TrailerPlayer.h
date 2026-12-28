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
class USkeletalMeshComponent;
class UPoseableMeshComponent;
class UPointLightComponent;
class UAnimSequence;

// Mark 43 suit player (v0.1): extracted suit mesh/textures/anims from
// Tucker old game, driven by the existing walk/sprint/jump/fly movement.
// No gameplay yet: no repulsors, no combat, no HUD changes. Grey base
// body remains as fallback if the suit asset fails to load.
UCLASS()
class IRONMANTRAILER_API ATrailerPlayer : public APawn
{
	GENERATED_BODY()

public:
	ATrailerPlayer();
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;

	bool IsFlying() const { return bFlying; }
	bool IsAiming() const { return bAiming; }
	bool IsFastFlight() const { return bFastFlight; }
	int32 GetFlightType() const { return FlightType; }
	FVector GetVelocity() const { return Velocity; }

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCapsuleComponent> Capsule;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> SpringArm;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> BodyRoot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> ArmL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> ArmR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> LegL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> LegR;
	TMap<FString, FLinearColor> PartColors;
	UPROPERTY() TObjectPtr<UMaterialInterface> BaseMaterial;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkeletalMeshComponent> SuitMesh;
	// v0.1.2: visible suit is poseable; SuitMesh plays the base anim
	// (idle/air) hidden, pose is copied each tick, then the brand-new
	// procedural gait/flight pose is applied on top bone by bone.
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPoseableMeshComponent> SuitPose;
	UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UPointLightComponent>> ThrusterLights;
	UPROPERTY(VisibleAnywhere) TArray<TObjectPtr<UStaticMeshComponent>> ThrusterGlows;
	float GaitPhase = 0.0f;   // cycles, distance-driven (no foot skate)
	float GaitBlend = 0.0f;   // 0 idle .. 1 full gait
	float FlightBlend = 0.0f; // 0 ground .. 1 flight pose
	void ApplyProceduralPose(float DeltaSeconds);
	void RotateBone(const FName& Bone, const FVector& Axis, float Degrees);
	void SetupThrusters(UMaterialInterface* Parent);
	UPROPERTY() TMap<FString, TObjectPtr<UAnimSequence>> SuitAnims;
	FString CurrentAnim;
	bool bSuitLoaded = false;
	float BodyYaw = 0.0f; // suit faces movement, camera orbits freely

	FVector Velocity = FVector::ZeroVector;
	bool bFlying = false;
	bool bGrounded = false;
	float WalkPhase = 0.0f;
	float DodgeCooldown = 0.0f;
	int32 QualityTier = 0; // 0 low (Ally default) 1 medium 2 high
	bool bPrevQuality = false;
	bool bPrevRestart = false;
	bool bPrevMute = false;
	bool bPrevFlyToggle = false;
	bool bPrevDodge = false;
	bool bPrevUpdate = false;
	bool bPrevJump = false;
	bool bAiming = false;
	bool bFastFlight = false;
	int32 FlightType = 3;
	float LandingTimer = 0.0f; // superhero landing pose // old game: 5 flight types, 1/2 cycle

	UStaticMeshComponent* AddPart(USceneComponent* Parent, const FString& Name, UStaticMesh* Mesh,
		const FVector& Loc, const FVector& SizeCm, const FLinearColor& Color,
		const FRotator& Rot = FRotator::ZeroRotator);
	void BuildBody();
	void CycleQuality();
	void ApplyQuality();
	void UpdatePose(float DeltaSeconds, float RightInput);
	void SetupSuit();
	void PlaySuitAnim(const FString& Name, float Rate = 1.0f);
};
