#include "Project2090HUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Project2090CombatComponent.h"
#include "Project2090HealthComponent.h"
#include "Project2090Mission.h"
#include "Project2090Settings.h"
#include "project_1_TLOUPlayerController.h"
#include "project_1_TLOUCharacter.h"

namespace
{
	// Layout in logical pixels. Use the same transform for text, lines and the projected waypoint.
	struct FProject2090HUDCanvas
	{
		AHUD& HUD;
		UCanvas& Surface;
		const TSharedRef<FSlateFontMeasure> Metrics = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
		float Scale;
		float Width;
		float Height;
		const FLinearColor Plate{0.008f, 0.017f, 0.021f, 0.87f};
		const FLinearColor Ink{0.94f, 0.92f, 0.81f};
		const FLinearColor Muted{0.56f, 0.65f, 0.64f};
		const FLinearColor Teal{0.24f, 0.86f, 0.71f};
		const FLinearColor Gold{1.f, 0.55f, 0.16f};
		const FLinearColor Warning{1.f, 0.27f, 0.13f};
		static constexpr float Margin = 24.f;

		FProject2090HUDCanvas(AHUD& InHUD, UCanvas& InCanvas)
			: HUD(InHUD)
			, Surface(InCanvas)
			, Scale(FMath::Min3(FMath::Max(1.f, InCanvas.ClipY / 820.f), InCanvas.ClipX / 680.f, InCanvas.ClipY / 410.f))
			, Width(InCanvas.ClipX / Scale)
			, Height(InCanvas.ClipY / Scale)
		{
		}

		void Box(float X, float Y, float W, float H, FLinearColor Color) const
		{
			if (W > 0 && H > 0) { HUD.DrawRect(Color, X * Scale, Y * Scale, W * Scale, H * Scale); }
		}

		void Line(float X1, float Y1, float X2, float Y2, FLinearColor Color, float Thickness = 1.7f) const
		{
			HUD.DrawLine(X1 * Scale, Y1 * Scale, X2 * Scale, Y2 * Scale, Color, Thickness * Scale);
		}

		// Rasterize at the target pixel size. Scaling the default tiny bitmap makes
		// the inventory counts and the objective text look soft at 1080p and above.
		FSlateFontInfo Font(float Size) const
		{
			// Canvas requires a UFont-backed style, even when Slate can measure a composite font.
			return FSlateFontInfo(GEngine->GetMediumFont(), FMath::Max(6,FMath::RoundToInt(10.f * Scale * Size)),
				Size >= 1.f ? FName(TEXT("Bold")) : FName(TEXT("Regular")));
		}

		float Measure(const FString& Text, float Size = 1.f) const
		{
			return Metrics->Measure(FStringView(Text), Font(Size)).X / Scale;
		}

		// X is the left edge, centre or right edge according to Anchor. Y is always the vertical centre.
		void Label(const FString& Text, float X, float Y, FLinearColor Color, float Size = 1.f,
			float Anchor = 0.f, float Limit = 0.f) const
		{
			const auto Style = Font(Size);
			FCanvasTextStringViewItem Item(FVector2D::ZeroVector, FStringView(Text), Style, Color);
			FVector2D Extent = Metrics->Measure(FStringView(Text), Style);
			if (Limit > 0 && Extent.X > Limit * Scale)
			{
				const double Fit = Limit * Scale / Extent.X;
				Item.Scale = FVector2D(Fit, Fit);
				Extent *= Fit;
			}
			Item.Position = FVector2D(FMath::RoundToDouble(X * Scale - Extent.X * Anchor),
				FMath::RoundToDouble(Y * Scale - Extent.Y * .5));
			Surface.DrawItem(Item);
		}

		void Gauge(float X, float Y, float W, float Percent, FLinearColor Tint) const
		{
			Box(X, Y, W, 4, {0.12f, 0.19f, 0.19f});
			Box(X, Y, W * FMath::Clamp(Percent, 0.f, 1.f), 4, Tint);
			for (int32 I = 1; I < 4; ++I) { Box(X + W * I / 4.f, Y, 2, 4, Plate); }
		}

		void SlotGlyph(int32 Slot, float X, float Y, FLinearColor Tint) const
		{
			// Separate silhouettes keep the three slots recognizable without colour.
			if (Slot == 0)
			{
				for (float Offset : {-5.f, 2.f})
				{
					Line(X + Offset - 2, Y + 6, X + Offset + 4, Y - 6, Tint, 3);
					Line(X + Offset + 4, Y - 6, X + Offset + 4, Y, Tint);
				}
			}
			else if (Slot == 1)
			{
				const auto Hex = [&](float CX, float CY)
				{
					for (float Side : {-1.f, 1.f})
					{
						Line(CX, CY - 4, CX + Side * 3.5f, CY - 2, Tint, 1.35f);
						Line(CX + Side * 3.5f, CY - 2, CX + Side * 3.5f, CY + 2, Tint, 1.35f);
						Line(CX + Side * 3.5f, CY + 2, CX, CY + 4, Tint, 1.35f);
					}
				};
				Hex(X, Y - 3);
				Hex(X - 3.5f, Y + 3);
				Hex(X + 3.5f, Y + 3);
			}
			else
			{
				static constexpr float Arc[][2] = {{5,-5},{2,-7},{-2,-7},{-5,-5},{-7,-2},{-7,2},{-5,5},{-2,7},{2,7},{5,5}};
				for (int32 I = 1; I < UE_ARRAY_COUNT(Arc); ++I)
				{
					Line(X + Arc[I-1][0], Y + Arc[I-1][1], X + Arc[I][0], Y + Arc[I][1], Tint, 2);
				}
				Line(X, Y, X + 8, Y, Tint, 2);
			}
		}

		void DrawInventory(const UProject2090CombatComponent& Combat) const
		{
			// UEnum display-name metadata is stripped in cooked builds.
			static const FText Labels[] = {
				NSLOCTEXT("Project2090", "Slot01", "Assault Rifle"),
				NSLOCTEXT("Project2090", "Slot02", "Shotgun"),
				NSLOCTEXT("Project2090", "Slot03", "Pistol")
			};
			static constexpr const TCHAR* Models[] = {TEXT("VESPER"), TEXT("CINDER"), TEXT("HALO")};
			const FLinearColor Accents[] = {Teal, Gold, {0.54f, 0.72f, 1.f}};
			constexpr float Cell = 118.f;
			const float Left = Width - Margin - Cell * UE_ARRAY_COUNT(Labels);
			const float Y = Height - Margin - 76;
			for (int32 I = 0; I < UE_ARRAY_COUNT(Labels); ++I)
			{
				const auto Item = static_cast<EProject2090WeaponClass>(I);
				const bool bActive = Combat.GetSelectedWeapon() == Item;
				const float X = Left + Cell * I;
				const FLinearColor Accent = Accents[I];
				const FLinearColor Secondary = bActive ? Ink : Muted;
				int32 Count = 0, Reserve = 0;
				Combat.GetAmmo(Item, Count, Reserve);
				Box(X + 2, Y, Cell - 2, 76, Plate);
				if (bActive)
				{
					Box(X + 2, Y, Cell - 2, 76, {Accent.R, Accent.G, Accent.B, 0.09f});
					Box(X + 2, Y + 73, Cell - 2, 3, Accent);
				}
				Box(X + 11, Y + 9, 18, 18, bActive ? Accent : FLinearColor(0.09f, 0.13f, 0.14f));
				Label(FString::FromInt(I + 1), X + 20, Y + 18, bActive ? FLinearColor::Black : Ink, 1.f, 0.5f);
				SlotGlyph(I, X + 44, Y + 18, Accent);
				Label(FString::FromInt(Count), X + 76, Y + 18, Count == 0 ? Warning : Secondary, bActive ? 1.36f : 1.1f, 1.f, 22);
				Label(FString::Printf(TEXT("/ %d"), Reserve), X + 80, Y + 19, Muted, 0.93f, 0, 30);
				Label(Models[I], X + 12, Y + 40, bActive ? Accent : Ink, 1.06f, 0, Cell - 24);
				Label(Labels[I].ToString(), X + 12, Y + 58, Secondary, 0.98f, 0, Cell - 24);
			}
			if (Combat.IsReloading())
			{
				Box(Width - Margin - 110, Y - 30, 110, 26, Plate);
				Label(NSLOCTEXT("Project2090", "Reloading", "Reloading").ToString(), Width - Margin - 55, Y - 17, Gold, 1.f, 0.5f, 100);
			}
		}

		void DrawVitals(const UProject2090HealthComponent& Health, const AProject2090DepthsGameMode* Depths) const
		{
			const float X = Margin;
			const float Y = Height - Margin - 60;
			const float Ratio = Health.GetHealth() / FMath::Max(1.f, Health.GetMaxHealth());
			const FLinearColor Tint = Ratio < 0.3f ? Warning : Teal;
			Box(X, Y, 222, 60, Plate);
			Box(X + 15, Y + 20, 14, 4, Tint);
			Box(X + 20, Y + 15, 4, 14, Tint);
			Label(Health.IsAlive() ? TEXT("HEALTH") : TEXT("PLAYER DOWN"), X + 39, Y + 22, Ink, 0.98f, 0, 90);
			Label(FString::Printf(TEXT("%d / %d"), FMath::CeilToInt(Health.GetHealth()), FMath::CeilToInt(Health.GetMaxHealth())),
				X + 207, Y + 22, Tint, 1.12f, 1.f, 75);
			Gauge(X + 15, Y + 41, 192, Ratio, Tint);
			if (!Depths) { return; }
			const float Value = Depths->GetContamination();
			const FLinearColor Air = Value >= 75 ? Warning : Depths->IsInMist() ? Gold : Teal;
			const TCHAR* Status = Depths->GetCompletedObjectives() == 0 ? TEXT("Mask required")
				: Value >= 75 ? TEXT("Leave the mist") : Depths->IsInMist() ? TEXT("Mask active   /   In mist") : TEXT("Mask active   /   Clear air");
			Box(X, Y - 75, 222, 71, Plate);
			Label(TEXT("CONTAMINATION"), X + 15, Y - 58, Ink, 0.98f);
			Label(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Value)), X + 207, Y - 58, Air, 1.12f, 1.f);
			Gauge(X + 15, Y - 43, 192, Value / 100.f, Air);
			Label(Status, X + 15, Y - 23, Air);
		}

		void DrawTask(const AProject2090MissionGameMode& Mission, const AProject2090MissionZone& Objective) const
		{
			const auto* Route = Cast<AProject2090IntroGameMode>(&Mission);
			const FString Heading = Route ? Route->ChapterName().ToUpper() : FString::Printf(TEXT("OBJECTIVE %d / %d"),
				Mission.GetCompletedObjectives() + 1, Mission.GetObjectiveCount());
			FString Description = Objective.ObjectiveId == TEXT("IntroEvacuation") ? FString(TEXT("Reach the metro entrance"))
				: Objective.ObjectiveText.ToString();
			if (Objective.GetEncounterCount() > 0)
			{
				Description += FString::Printf(TEXT("   %d / %d"), Objective.GetDefeatedCount(), Objective.GetEncounterCount());
			}
			const float W = FMath::Min(Width - Margin * 2, FMath::Max3(246.f, Measure(Heading) + 36, Measure(Description, 1.22f) + 36));
			Box(Margin, Margin, W, 66, Plate);
			Box(Margin, Margin, 3, 66, Gold);
			Label(Heading, Margin + 17, Margin + 19, Gold, 1.f, 0, W - 32);
			Label(Description, Margin + 17, Margin + 43, Ink, 1.22f, 0, W - 32);
			if (Route && Project2090Settings::Subtitles())
			{
				const FString Hint = Route->RouteHint();
				if (!Hint.IsEmpty())
				{
					const float HintWidth = FMath::Min(Width - Margin * 2, Measure(Hint, 1.08f) + 32);
					Box(Margin, Margin + 69, HintWidth, 32, Plate);
					Label(Hint, Margin + 16, Margin + 85, Ink, 1.08f, 0, HintWidth - 32);
				}
			}
		}

		void DrawWaypoint(const AProject2090MissionZone& Objective, const Aproject_1_TLOUCharacter& Player, APlayerController& PC) const
		{
			const FVector Mark = Objective.GetActorLocation() + FVector(0, 0, 130);
			FVector2D Screen;
			if (!PC.ProjectWorldLocationToScreen(Mark, Screen, true))
			{
				const double Side = FVector::DotProduct(Mark - Player.GetActorLocation(),
					FRotationMatrix(PC.GetControlRotation()).GetUnitAxis(EAxis::Y));
				Screen = FVector2D(Side < 0.0 ? -1.0 : Width + 1.0, Height * 0.5f);
			}
			else
			{
				Screen /= Scale;
			}
			const int32 Meters = FMath::CeilToInt(FVector::Dist2D(Player.GetActorLocation(), Mark) * 0.01);
			const FString Distance = FString::Printf(TEXT("%d m"), Meters);
			const float W = Measure(Distance, 1.06f) + 41.f;
			const bool bLeft = Screen.X < 0;
			const bool bRight = Screen.X > Width;
			const float X = FMath::Clamp(static_cast<float>(Screen.X), Margin + 15, Width - Margin - W + 15);
			float Y = FMath::Clamp(static_cast<float>(Screen.Y), 142.f, Height - 179.f);
			// Reserve the centre for the existing reticle and leave room for the interaction card.
			const bool bInteract = Objective.CanInteract(&Player);
			if (X - 15 < Width * 0.5f + 14 && X + W - 15 > Width * 0.5f - 14 && FMath::Abs(Y - Height * 0.5f) < 29)
			{
				Y = Height * 0.5f - 29;
			}
			if (bInteract && Y > Height * 0.5f + 40 && Y < Height * 0.5f + 114) { Y = Height * 0.5f + 40; }
			Box(X - 15, Y - 13, W, 26, Plate);
			if (bLeft || bRight)
			{
				const float Dir = bLeft ? -1.f : 1.f;
				Line(X - 3 * Dir, Y - 6, X + 3 * Dir, Y, Gold, 2.4f);
				Line(X + 3 * Dir, Y, X - 3 * Dir, Y + 6, Gold, 2.4f);
			}
			else
			{
				for (float Side : {-1.f, 1.f})
				{
					Line(X, Y - 6, X + 6 * Side, Y, Gold);
					Line(X + 6 * Side, Y, X, Y + 6, Gold);
				}
			}
			Label(Distance, X + 12, Y, Ink, 1.06f);
			if (bInteract)
			{
				const FString Prompt = Objective.InteractionPrompt.ToString();
				const float PromptWidth = FMath::Min(Width - Margin * 2, Measure(Prompt, 1.15f) + 62);
				const float Left = (Width - PromptWidth) * 0.5f;
				const float Top = Height * 0.5f + 57;
				Box(Left, Top, PromptWidth, 40, Plate);
				Box(Left + 8, Top + 8, 24, 24, Gold);
				Label(TEXT("E"), Left + 20, Top + 20, FLinearColor::Black, 1.18f, 0.5f);
				Label(Prompt, Left + 44, Top + 20, Ink, 1.15f, 0, PromptWidth - 58);
			}
		}
	};
}

void AProject2090HUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas || Canvas->ClipX < 1 || Canvas->ClipY < 1) { return; }
	const auto* Controller = Cast<Aproject_1_TLOUPlayerController>(PlayerOwner);
	if (Controller && Controller->GetProjectMenu() != EProject2090Menu::None) { return; }

	const FProject2090HUDCanvas UI(*this, *Canvas);
	const Aproject_1_TLOUCharacter* Player = Cast<Aproject_1_TLOUCharacter>(GetOwningPawn());
	const auto* Mission = GetWorld()->GetAuthGameMode<AProject2090MissionGameMode>();
	if (Mission)
	{
		if (Mission->GetMissionState() != EProject2090MissionState::Active)
		{
			const bool bWon = Mission->GetMissionState() == EProject2090MissionState::Victory;
			const FString Header = bWon ? TEXT("Mission complete") : TEXT("Mission failed");
			const FString Retry = bWon ? TEXT("Press Enter to play again") : TEXT("Press Enter to restart from the checkpoint");
			const float X = UI.Width * 0.5f;
			const float Y = UI.Height * 0.5f;
			UI.Box(0, 0, UI.Width, UI.Height, UI.Plate);
			UI.Box(X - 19, Y - 63, 38, 3, bWon ? UI.Teal : UI.Gold);
			UI.Label(Header, X, Y - 27, UI.Ink, 2.4f, 0.5f);
			if (bWon && Mission->IsA<AProject2090IntroGameMode>())
			{
				UI.Label(TEXT("Signal received. The evacuation crew marked a route into the tunnels."),
					X, Y + 14, UI.Ink, 1.1f, 0.5f, UI.Width - 48);
			}
			UI.Label(Retry, X, Y + 46, UI.Gold, 1.15f, 0.5f);
			return;
		}
		if (const auto* Objective = Mission->GetCurrentObjective())
		{
			UI.DrawTask(*Mission, *Objective);
			if (Player && PlayerOwner) { UI.DrawWaypoint(*Objective, *Player, *PlayerOwner); }
		}
	}
	if (!Player) { return; }
	const auto* Health = Player->GetHealthComponent();
	const auto* Combat = Player->GetCombatComponent();
	UI.DrawVitals(*Health, Cast<AProject2090DepthsGameMode>(Mission));
	UI.DrawInventory(*Combat);
	const float CenterX = Canvas->ClipX * 0.5f;
	const float CenterY = Canvas->ClipY * 0.5f;
	const FLinearColor TextColor = FLinearColor::White;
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
}
