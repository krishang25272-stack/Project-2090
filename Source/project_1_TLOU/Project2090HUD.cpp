#include "Project2090HUD.h"

#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Project2090CombatComponent.h"
#include "Project2090HealthComponent.h"
#include "Project2090Mission.h"
#include "project_1_TLOUCharacter.h"

void AProject2090HUD::DrawHUD()
{
	Super::DrawHUD();

	const Aproject_1_TLOUCharacter* Player = Cast<Aproject_1_TLOUCharacter>(GetOwningPawn());
	if (!Canvas)
	{
		return;
	}

	const float CenterX = Canvas->ClipX * 0.5f;
	const float CenterY = Canvas->ClipY * 0.5f;
	const FLinearColor TextColor = FLinearColor::White;
	if (const AProject2090MissionGameMode* Mission = GetWorld()->GetAuthGameMode<AProject2090MissionGameMode>())
	{
		if (Mission->GetMissionState() != EProject2090MissionState::Active)
		{
			const bool bWon = Mission->GetMissionState() == EProject2090MissionState::Victory;
			const FString Header = bWon ? TEXT("Mission complete") : TEXT("Mission failed");
			const FString Retry = bWon ? TEXT("Press Enter to play again") : TEXT("Press Enter to restart from the checkpoint");
			DrawRect(FLinearColor(0.015f, 0.025f, 0.035f, 0.92f), 0, 0, Canvas->ClipX, Canvas->ClipY);
			float Width, Height;
			GetTextSize(Header, Width, Height, nullptr, 2.4f);
			DrawText(Header, TextColor, CenterX - Width * 0.5f, CenterY - 48.0f, nullptr, 2.4f);
			if (bWon && Mission->IsA<AProject2090IntroGameMode>())
			{
				const FString Ending = TEXT("Signal received. The evacuation crew marked a route into the tunnels.");
				GetTextSize(Ending, Width, Height, nullptr, 1.08f);
				DrawText(Ending, TextColor, CenterX - Width * 0.5f, CenterY + 6.0f, nullptr, 1.08f);
			}
			GetTextSize(Retry, Width, Height, nullptr, 1.15f);
			DrawText(Retry, FLinearColor(0.65f, 0.86f, 0.82f), CenterX - Width * 0.5f, CenterY + 39.0f, nullptr, 1.15f);
			return;
		}
		if (const AProject2090MissionZone* Objective = Mission->GetCurrentObjective())
		{
			const FString Heading = FString::Printf(TEXT("Objective %d / %d"),
				Mission->GetCompletedObjectives() + 1, Mission->GetObjectiveCount());
			FString Description = Objective->ObjectiveText.ToString();
			if (Objective->GetEncounterCount() > 0)
			{
				Description += FString::Printf(TEXT("   %d / %d"), Objective->GetDefeatedCount(), Objective->GetEncounterCount());
			}
			float Width, Height;
			GetTextSize(Description, Width, Height, nullptr, 1.1f);
			DrawRect(FLinearColor(0.02f, 0.04f, 0.05f, 0.8f), 20.0f, 20.0f, FMath::Max(175.0f, Width + 26.0f), 58.0f);
			DrawText(Heading, FLinearColor(0.65f, 0.86f, 0.82f), 32.0f, 28.0f);
			DrawText(Description, TextColor, 32.0f, 49.0f, nullptr, 1.1f);
			if (Player && PlayerOwner)
			{
				const FVector Mark = Objective->GetActorLocation() + FVector(0, 0, 130);
				FVector2D Screen;
				if (!PlayerOwner->ProjectWorldLocationToScreen(Mark, Screen, true))
				{
					const double Side = FVector::DotProduct(Mark - Player->GetActorLocation(),
						FRotationMatrix(PlayerOwner->GetControlRotation()).GetUnitAxis(EAxis::Y));
					Screen = FVector2D(Side < 0.0 ? 36.0 : Canvas->ClipX - 36.0, CenterY);
				}
				const float X = FMath::Clamp(static_cast<float>(Screen.X), 36.0f, Canvas->ClipX - 36.0f);
				const float Y = FMath::Clamp(static_cast<float>(Screen.Y), 95.0f, Canvas->ClipY - 103.0f);
				const FLinearColor Marker(0.62f, 0.89f, 0.81f);
				DrawLine(X - 6, Y, X, Y - 6, Marker, 2);
				DrawLine(X, Y - 6, X + 6, Y, Marker, 2);
				DrawLine(X + 6, Y, X, Y + 6, Marker, 2);
				DrawLine(X, Y + 6, X - 6, Y, Marker, 2);
				const int32 Meters = FMath::CeilToInt(FVector::Dist2D(Player->GetActorLocation(), Mark) * 0.01);
				DrawText(FString::Printf(TEXT("%d m"), Meters), Marker, X + 11, Y - 8);
				if (Objective->CanInteract(Player))
				{
					const FString Prompt = FString::Printf(TEXT("[E]  %s"), *Objective->InteractionPrompt.ToString());
					GetTextSize(Prompt, Width, Height, nullptr, 1.15f);
					DrawRect(FLinearColor(0.02f, 0.04f, 0.05f, 0.86f), CenterX - Width * 0.5f - 11,
						CenterY + 52, Width + 22, 30);
					DrawText(Prompt, TextColor, CenterX - Width * 0.5f, CenterY + 58, nullptr, 1.15f);
				}
			}
		}
	}
	if (!Player)
	{
		return;
	}
	const UProject2090HealthComponent* Health = Player->GetHealthComponent();
	const UProject2090CombatComponent* Combat = Player->GetCombatComponent();
	if (Health->IsAlive())
	{
		DrawRect(FLinearColor::Black, CenterX - 3.0f, CenterY - 3.0f, 6.0f, 6.0f);
		DrawRect(TextColor, CenterX - 1.0f, CenterY - 1.0f, 2.0f, 2.0f);
		if (Combat->HasImpactFeedback())
		{
			const FLinearColor ImpactColor = Combat->WasDamageImpact()
				? FLinearColor(1.0f, 0.68f, 0.18f) : TextColor;
			DrawLine(CenterX - 8.0f, CenterY - 8.0f, CenterX - 4.0f, CenterY - 4.0f, ImpactColor, 2.0f);
			DrawLine(CenterX + 8.0f, CenterY - 8.0f, CenterX + 4.0f, CenterY - 4.0f, ImpactColor, 2.0f);
			DrawLine(CenterX - 8.0f, CenterY + 8.0f, CenterX - 4.0f, CenterY + 4.0f, ImpactColor, 2.0f);
			DrawLine(CenterX + 8.0f, CenterY + 8.0f, CenterX + 4.0f, CenterY + 4.0f, ImpactColor, 2.0f);
		}
	}

	const EProject2090WeaponClass Weapon = Combat->GetSelectedWeapon();
	int32 Loaded = 0;
	int32 Reserve = 0;
	Combat->GetAmmo(Weapon, Loaded, Reserve);
	const FText WeaponName = StaticEnum<EProject2090WeaponClass>()->GetDisplayNameTextByValue(static_cast<int64>(Weapon));
	const FText AmmoText = FText::Format(NSLOCTEXT("Project2090", "AmmoHUD", "{0}   {1} / {2}"), WeaponName, Loaded, Reserve);
	const FText HealthText = FText::Format(NSLOCTEXT("Project2090", "HealthHUD", "Health   {0} / {1}"),
		FMath::CeilToInt(Health->GetHealth()), FMath::CeilToInt(Health->GetMaxHealth()));

	const float StatusY = Canvas->ClipY - 82.0f;
	DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.65f), 20.0f, StatusY, 240.0f, 62.0f);
	DrawText(HealthText.ToString(), TextColor, 32.0f, StatusY + 10.0f);
	DrawText(AmmoText.ToString(), TextColor, 32.0f, StatusY + 32.0f);
	if (!Health->IsAlive())
	{
		DrawText(NSLOCTEXT("Project2090", "PlayerDown", "Player Down").ToString(), TextColor, 32.0f, StatusY - 22.0f);
	}
	else if (Combat->IsReloading())
	{
		DrawText(NSLOCTEXT("Project2090", "Reloading", "Reloading").ToString(), TextColor, 32.0f, StatusY - 22.0f);
	}
}
