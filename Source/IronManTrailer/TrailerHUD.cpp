#include "TrailerHUD.h"
#include "TrailerGameMode.h"

#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"

namespace
{
	void DrawCentered(AHUD* HUD, const FString& Text, const FColor& Color,
		float CenterX, float Y, UFont* Font, float Scale)
	{
		float TextW = 0.0f, TextH = 0.0f;
		HUD->GetTextSize(Text, TextW, TextH, Font, Scale);
		HUD->DrawText(Text, Color, CenterX - TextW * 0.5f, Y, Font, Scale);
	}

	void DrawBar(AHUD* HUD, float X, float Y, float W, float H, float Frac,
		const FLinearColor& Fill, const FString& Label, UFont* Font)
	{
		HUD->DrawRect(FLinearColor(0, 0, 0, 0.55f), X - 3, Y - 3, W + 6, H + 6);
		HUD->DrawRect(FLinearColor(0.16f, 0.20f, 0.26f, 0.9f), X, Y, W, H);
		HUD->DrawRect(Fill, X, Y, W * FMath::Clamp(Frac, 0.0f, 1.0f), H);
		HUD->DrawText(Label, FColor::White, X + 8, Y + H * 0.5f - 9, Font, 1.0f);
	}
}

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
	const FColor Cyan(140, 235, 255);

	// ---- Title / loadout menu ----
	if (!GM->bStarted)
	{
		DrawRect(FLinearColor(0, 0, 0, 0.38f), 0, 0, W, H);
		DrawCentered(this, TEXT("IRON MAN GAME"), Gold, W * 0.5f, H * 0.16f, Large, 3.0f);
		DrawCentered(this, TEXT("UNREAL - TRAILER MODE  v0.1.0"), Cyan, W * 0.5f, H * 0.16f + 74, Large, 1.5f);
		DrawCentered(this, TEXT("Third-person city arena flight and combat. Original homage."),
			FColor::White, W * 0.5f, H * 0.16f + 118, Small, 1.15f);

		const float BoxY = H * 0.46f;
		DrawRect(FLinearColor(0, 0, 0, 0.55f), W * 0.5f - 430, BoxY - 24, 860, 238);
		DrawCentered(this, TEXT("CHOOSE YOUR LOADOUT"), Gold, W * 0.5f, BoxY, Large, 1.5f);
		DrawCentered(this, TEXT("[1]  BALANCED   -  even repulsors, missiles and unibeam"),
			FColor::White, W * 0.5f, BoxY + 52, Large, 1.25f);
		DrawCentered(this, TEXT("[2]  MISSILE    -  8 lock-on missiles, cheaper, faster reload"),
			FColor::White, W * 0.5f, BoxY + 94, Large, 1.25f);
		DrawCentered(this, TEXT("[3]  BEAM       -  stronger, cheaper charged unibeam"),
			FColor::White, W * 0.5f, BoxY + 136, Large, 1.25f);
		DrawCentered(this, TEXT("Gamepad: X = Balanced    Y = Missile    B = Beam"),
			FColor(190, 200, 215), W * 0.5f, BoxY + 182, Small, 1.05f);
		DrawCentered(this, FString::Printf(TEXT("Quality: %s"), *GM->QualityLabel),
			FColor(190, 200, 215), W * 0.5f, H - 44, Small, 1.0f);
		return;
	}

	// ---- In-game suit HUD ----
	DrawText(TEXT("IRON MAN - UNREAL TRAILER MODE v0.1.0"), Gold, 28, 20, Small, 1.1f);
	DrawText(FString::Printf(TEXT("WAVE %d   Enemies: %d   Loadout: %s"),
		GM->Wave, GM->EnemiesAlive(), *GM->GetLoadoutName()), FColor::White, 28, 48, Large, 1.3f);
	DrawText(FString::Printf(TEXT("Quality: %s   [M] mute   [R] restart"), *GM->QualityLabel),
		FColor(190, 200, 215), 28, H - 36, Small, 1.0f);

	// Health / energy bars, bottom left. No timer, per standing rule.
	DrawBar(this, 34, H - 118, 330, 24, GM->PlayerHealth / GM->PlayerMaxHealth,
		FLinearColor(0.25f, 0.90f, 0.45f, 0.95f),
		FString::Printf(TEXT("HULL %d"), FMath::RoundToInt(GM->PlayerHealth)), Small);
	DrawBar(this, 34, H - 82, 330, 24, GM->PlayerEnergy / GM->PlayerMaxEnergy,
		FLinearColor(0.30f, 0.80f, 1.0f, 0.95f),
		FString::Printf(TEXT("ENERGY %d"), FMath::RoundToInt(GM->PlayerEnergy)), Small);

	// Unibeam charge, under the reticle.
	if (GM->UnibeamCharge > 0.01f)
	{
		DrawBar(this, W * 0.5f - 110, H * 0.5f + 44, 220, 14, GM->UnibeamCharge,
			FLinearColor(0.75f, 0.98f, 1.0f, 0.95f), TEXT("UNIBEAM"), Small);
	}

	// Reticle + hit marker.
	const float Cx = W * 0.5f;
	const float Cy = H * 0.5f;
	DrawRect(FLinearColor(0.55f, 0.95f, 1.0f, 0.9f), Cx - 14, Cy - 1.5f, 10, 3);
	DrawRect(FLinearColor(0.55f, 0.95f, 1.0f, 0.9f), Cx + 4, Cy - 1.5f, 10, 3);
	DrawRect(FLinearColor(0.55f, 0.95f, 1.0f, 0.9f), Cx - 1.5f, Cy - 14, 3, 10);
	DrawRect(FLinearColor(0.55f, 0.95f, 1.0f, 0.9f), Cx - 1.5f, Cy + 4, 3, 10);
	if (GM->HitMarkerTimer > 0.0f)
	{
		const FLinearColor Hit(1.0f, 0.45f, 0.20f, 0.95f);
		DrawRect(Hit, Cx - 20, Cy - 20, 12, 4);
		DrawRect(Hit, Cx + 8, Cy - 20, 12, 4);
		DrawRect(Hit, Cx - 20, Cy + 16, 12, 4);
		DrawRect(Hit, Cx + 8, Cy + 16, 12, 4);
	}

	// Lock-on bracket on the current target.
	if (APlayerController* PC = GetOwningPlayerController())
	{
		if (APawn* Pawn = PC->GetPawn())
		{
			const FVector AimDir = PC->GetControlRotation().Vector();
			if (AStaticMeshActor* Target = GM->GetLockTarget(Pawn->GetActorLocation(), AimDir))
			{
				FVector2D Screen;
				if (PC->ProjectWorldLocationToScreen(Target->GetActorLocation(), Screen, false))
				{
					const float S = 46.0f;
					const FLinearColor Lock(1.0f, 0.62f, 0.20f, 0.95f);
					DrawRect(Lock, Screen.X - S, Screen.Y - S, 22, 4);
					DrawRect(Lock, Screen.X - S, Screen.Y - S, 4, 22);
					DrawRect(Lock, Screen.X + S - 22, Screen.Y - S, 22, 4);
					DrawRect(Lock, Screen.X + S - 4, Screen.Y - S, 4, 22);
					DrawRect(Lock, Screen.X - S, Screen.Y + S - 4, 22, 4);
					DrawRect(Lock, Screen.X - S, Screen.Y + S - 22, 4, 22);
					DrawRect(Lock, Screen.X + S - 22, Screen.Y + S - 4, 22, 4);
					DrawRect(Lock, Screen.X + S - 4, Screen.Y + S - 22, 4, 22);
					// Target health under the bracket.
					DrawBar(this, Screen.X - 55, Screen.Y + S + 10, 110, 10,
						GM->GetEnemyHealthFrac(Target),
						FLinearColor(1.0f, 0.35f, 0.20f, 0.95f), TEXT(""), Small);
				}
			}
		}
	}

	// Banner (wave incoming, reboot, etc).
	if (GM->BannerTimer > 0.0f && !GM->BannerText.IsEmpty() && !GM->bVictory)
	{
		DrawCentered(this, GM->BannerText, Gold, W * 0.5f, H * 0.20f, Large, 1.7f);
	}

	// Controls footer, right side.
	DrawText(TEXT("LMB repulsor   Q missiles   hold RMB unibeam   V melee"),
		FColor(205, 215, 228), W - 560, H - 72, Small, 1.0f);
	DrawText(TEXT("Shift boost   X brake   Alt dodge   F fly/land   Space up   Ctrl down"),
		FColor(205, 215, 228), W - 560, H - 44, Small, 1.0f);

	// Victory.
	if (GM->bVictory)
	{
		DrawRect(FLinearColor(0, 0, 0, 0.55f), 0, 0, W, H);
		DrawCentered(this, TEXT("ARENA CLEAR"), FColor(140, 255, 190), W * 0.5f, H * 0.38f, Large, 2.6f);
		DrawCentered(this, TEXT("Drones down, mech scrapped. The city is yours."),
			FColor::White, W * 0.5f, H * 0.38f + 76, Large, 1.25f);
		DrawCentered(this, TEXT("[Enter] endless waves      [R] restart"),
			Gold, W * 0.5f, H * 0.38f + 126, Large, 1.3f);
	}
}
