#include "TrailerHUD.h"
#include "TrailerGameMode.h"
#include "TrailerPlayer.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"

// Minimal HUD: title, speed / altitude, controls footer. No bars,
// no reticle, no timer - just the city and the base player.
void ATrailerHUD::DrawHUD()
{
	Super::DrawHUD();
	if (!Canvas)
	{
		return;
	}
	ATrailerGameMode* GM = Cast<ATrailerGameMode>(GetWorld()->GetAuthGameMode());
	if (!GM)
	{
		return;
	}

	const float W = Canvas->SizeX;
	const float H = Canvas->SizeY;
	UFont* Large = GEngine ? GEngine->GetLargeFont() : nullptr;
	UFont* Small = GEngine ? GEngine->GetSmallFont() : nullptr;
	const FColor Gold(255, 190, 90);
	const FColor Pale(205, 215, 228);

	DrawText(TEXT("IRON MAN GAME UNREAL v0.1.3"), Gold, 28, 20, Small, 1.1f);

	if (!GM->UpdateStatus.IsEmpty())
	{
		DrawText(GM->UpdateStatus, Pale, 28, 78, Small, 1.0f);
	}

	if (APlayerController* PC = GetOwningPlayerController())
	{
		if (ATrailerPlayer* Player = Cast<ATrailerPlayer>(PC->GetPawn()))
		{
			const float SpeedKmh = Player->GetVelocity().Size() * 0.036f;
			const float AltM = FMath::Max(0.0f, Player->GetActorLocation().Z - 105.0f) / 100.0f;
			DrawText(FString::Printf(TEXT("%s   %.0f km/h   alt %.0f m"),
				Player->IsAiming() ? TEXT("AIMING") : (Player->IsFastFlight() ? TEXT("FAST FLIGHT") : (Player->IsFlying() ? TEXT("FLYING") : TEXT("ON FOOT"))), SpeedKmh, AltM),
				FColor::White, 28, 46, Large, 1.2f);
		}
	}

	if (GM->BannerTimer > 0.0f && !GM->BannerText.IsEmpty())
	{
		float TextW = 0.0f, TextH = 0.0f;
		GetTextSize(GM->BannerText, TextW, TextH, Large, 1.4f);
		DrawRect(FLinearColor(0, 0, 0, 0.45f), W * 0.5f - TextW * 0.5f - 18,
			H * 0.14f - 10, TextW + 36, TextH + 20);
		DrawText(GM->BannerText, Gold, W * 0.5f - TextW * 0.5f, H * 0.14f, Large, 1.4f);
	}

	DrawText(FString::Printf(TEXT("Quality: %s   [U] update   [M] mute   [R] restart"), *GM->QualityLabel),
		Pale, 28, H - 36, Small, 1.0f);
	DrawText(TEXT("Space jump, Space again fly/cancel   Shift fast flight   RMB aim"),
		Pale, W - 620, H - 64, Small, 1.0f);
	DrawText(TEXT("C dodge   1/2 flight type   WASD steer   Ctrl down   F2 quality"),
		Pale, W - 620, H - 38, Small, 1.0f);
}
