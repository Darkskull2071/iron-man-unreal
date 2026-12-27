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

// Plain base player: neutral grey humanoid from basic shapes, third person.
// Walk / sprint / jump on the ground, simple fly toggle to explore the city.
// No suit, no weapons, no effects - the city is the focus for v0.1.3.
UCLASS()
class IRONMANTRAILER_API ATrailerPlayer : public APawn
{
	GENERATED_BODY()

public:
	ATrailerPlayer();
	virtual void Tick(float DeltaSeconds) override;
	virtual void BeginPlay() override;

	bool IsFlying() const { return bFlying; }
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

	UStaticMeshComponent* AddPart(USceneComponent* Parent, const FString& Name, UStaticMesh* Mesh,
		const FVector& Loc, const FVector& SizeCm, const FLinearColor& Color,
		const FRotator& Rot = FRotator::ZeroRotator);
	void BuildBody();
	void CycleQuality();
	void ApplyQuality();
	void UpdatePose(float DeltaSeconds, float RightInput);
};
