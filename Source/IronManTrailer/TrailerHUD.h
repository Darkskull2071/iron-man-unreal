#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "TrailerHUD.generated.h"

UCLASS()
class IRONMANTRAILER_API ATrailerHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
