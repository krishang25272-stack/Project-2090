// Copyright Epic Games, Inc. All Rights Reserved.


#include "project_1_TLOUPlayerController.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/PackageName.h"
#include "Project2090Route.h"
#include "Project2090Mission.h"
#include "Project2090Settings.h"
#include "Project2090CombatComponent.h"
#include "Project2090Audio.h"
#include "UObject/ConstructorHelpers.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "project_1_TLOUCharacter.h"

namespace
{
	const FName MainMenuMap(TEXT("/Game/Project2090/Generated/Lvl_2090_MainMenu"));
	const FName DepthsMap(Project2090Route::Depths);

	// Static title art lives entirely in Slate. Pausing in a level draws only the
	// contrast veil so the world stays visible beside the chapter text.
	class SProject2090Backdrop final : public SLeafWidget
	{
	public:
		SLATE_BEGIN_ARGS(SProject2090Backdrop) : _TitleScreen(false) {}
			SLATE_ARGUMENT(bool, TitleScreen)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args) { bTitleScreen = Args._TitleScreen; }

	private:
		bool bTitleScreen = false;
		virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }

		virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
			FSlateWindowElementList& Draw, int32 Layer, const FWidgetStyle&, bool) const override
		{
			const FVector2f Size(Geometry.GetLocalSize());
			if (Size.X <= 0 || Size.Y <= 0) { return Layer; }
			const FLinearColor Ink(0.004f, 0.009f, 0.010f);
			if (bTitleScreen)
			{
				FSlateDrawElement::MakeGradient(Draw, Layer++, Geometry.ToPaintGeometry(), {
					FSlateGradientStop(FVector2f::ZeroVector, FLinearColor(0.013f, 0.045f, 0.064f)),
					FSlateGradientStop(Size * 0.30f, FLinearColor(0.13f, 0.23f, 0.23f)),
					FSlateGradientStop(Size * 0.54f, FLinearColor(0.66f, 0.39f, 0.16f)),
					FSlateGradientStop(Size, Ink) }, Orient_Horizontal);

				// Relative to the mast so that circles and cables keep their shape on ultrawide displays.
				const float Scale = FMath::Min(Size.X / 1050.f, Size.Y / 720.f);
				const FVector2f Origin(Size.X * 0.764f, Size.Y * 0.48f);
				const auto Quad = [&](float X, float Y, float W, float H, FLinearColor Color, bool bDisc = false)
				{
					static const FSlateColorBrush Solid(FLinearColor::White);
					static const FSlateRoundedBoxBrush Disc(FLinearColor::White);
					const auto& Brush = bDisc ? static_cast<const FSlateBrush&>(Disc) : static_cast<const FSlateBrush&>(Solid);
					const auto Offset = Origin + FVector2f(X, Y) * Scale;
					FSlateDrawElement::MakeBox(Draw, Layer, Geometry.ToPaintGeometry(FVector2f(W,H) * Scale, FSlateLayoutTransform(Offset)),
						&Brush, ESlateDrawEffect::None, Color);
				};
				const auto Stroke = [&](TArray<FVector2f> Points, float Width, FLinearColor Color)
				{
					for (auto& P : Points) { P = Origin + P * Scale; }
					FSlateDrawElement::MakeLines(Draw, Layer, Geometry.ToPaintGeometry(), MoveTemp(Points),
						ESlateDrawEffect::None, Color, true, Width * Scale);
				};
				for (int32 Radius = 198; Radius > 105; Radius -= 12)
				{
					Quad(-48 - Radius, -52 - Radius, 2 * Radius, 2 * Radius, FLinearColor(1.f, .55f, .20f, .026f), true);
				}
				Quad(-152, -156, 208, 208, FLinearColor(1.f, .70f, .33f), true);
				// Distant silhouettes cross the negative space above the skyline.
				for (FVector2f Bird : {FVector2f(-183,-114),FVector2f(-222,-96),FVector2f(-149,-88),
					FVector2f(-129,-116),FVector2f(-201,-77)})
				{
					const float S = Bird.Y < -100 ? .8f : .47f;
					Stroke({Bird+FVector2f(-11,-3)*S,Bird+FVector2f(-6,-3)*S,Bird,
						Bird+FVector2f(4,-5)*S,Bird+FVector2f(10,-7)*S},1.7f*S,Ink);
				}
				++Layer;
				FRandomStream Noise(2090);
				FRandomStream Windows(2091);
				const float Width = Size.X / Scale;
				const float Bottom = Size.Y * .52f / Scale;
				const auto Skyline = [&](float Baseline, float Relief, float Span, FLinearColor Shade)
				{
					for (float X = -.77f * Width; X < .24f * Width;)
					{
						const float W = Noise.FRandRange(.45f, 1.4f) * Span;
						const float Y = Baseline - Noise.FRandRange(.12f, 1.f) * Relief;
						Quad(X, Y, W + 1, Bottom - Y, Shade);
						Quad(X + W * .13f, Y - 6, W * .45f, 7, Shade);
						if (Noise.FRand() < .4f) { Quad(X + W * .29f, Y - 24, 1, 20, Shade); }
						Quad(X, Y, W * .23f, Bottom - Y, FLinearColor(.002f,.009f,.011f,.2f));
						if (X > -.4f * Width && Windows.FRand() < .55f)
						{
							const float RowY = Y + Windows.RandRange(1, 6) * 9.f;
							for (float Step = W*.28f; Step < W-4; Step+=6)
							{
								if (Windows.FRand() < .66f)
								{
									Quad(X+Step, RowY, 3, 4, FLinearColor(.78f,.46f,.18f,.19f));
								}
							}
						}
						X += W;
					}
					++Layer;
				};
				Skyline(96, 116, 32, FLinearColor(.16f, .185f, .16f));
				Skyline(184, 155, 46, FLinearColor(.046f, .084f, .084f));
				const FLinearColor Steel(.012f,.026f,.027f);
				Stroke({{-43,252}, {-5,-115}, {5,-115}, {43,252}}, 5, Steel);
				for (int32 I = 0; I < 10; ++I)
				{
					const float Y = -110 + I * 36.f;
					const float R = 5.f + I * 3.7f;
					Stroke({{-R,Y}, {R,Y}, {-R-3.7f,Y+36}, {R+3.7f,Y+36}, {-R,Y}}, 2, Steel);
				}
				Quad(-2,-228,4,119,Steel);
				Quad(-22,-116,44,6,Steel);
				Quad(-14,-166,28,4,Steel);
				Quad(-17,-184,6,42,Steel);
				Quad(11,-184,6,42,Steel);
				Quad(-6,-235,12,12,FLinearColor(1.f,.20f,.025f,.23f),true);
				Quad(-2.5f,-232,5,5,FLinearColor(1.f,.34f,.048f),true);
				Stroke({{-15,-113}, {-175,235}}, 1, Steel);
				Stroke({{15,-113}, {175,235}}, 1, Steel);
				++Layer;
				Skyline(295, 127, 87, Steel);
				Quad(-284, 133, 6, 192, Ink);
				Quad(-298, 142, 34, 4, Ink);
				Quad(161, 71, 7, 174, Ink);
				Quad(141, 86, 47, 5, Ink);
				for (float Sag : { 0.f, 22.f })
				{
					TArray<FVector2f> Cable;
					for (int32 I = 0; I <= 32; ++I)
					{
						const float T = I / 32.f;
						Cable.Add(FVector2f(165 - T * 446, 88 + T * 56 + T * (1 - T) * (210 + Sag)));
					}
					Stroke(MoveTemp(Cable), 2, Ink);
				}
				++Layer;
				FSlateDrawElement::MakeGradient(Draw, Layer++, Geometry.ToPaintGeometry(), {
					FSlateGradientStop(Size * .60f, Ink.CopyWithNewOpacity(0)),
					FSlateGradientStop(Size, Ink) }, Orient_Horizontal);
			}
			FSlateDrawElement::MakeGradient(Draw, Layer, Geometry.ToPaintGeometry(), {
				FSlateGradientStop(FVector2f::ZeroVector, Ink),
				FSlateGradientStop(Size * .37f, Ink.CopyWithNewOpacity(.96f)),
				FSlateGradientStop(Size * .66f, Ink.CopyWithNewOpacity(bTitleScreen ? .10f : .61f)),
				FSlateGradientStop(Size, Ink.CopyWithNewOpacity(bTitleScreen ? .06f : .18f)) }, Orient_Vertical);
			return Layer;
		}
	};

	const FButtonStyle* Project2090ActionStyle(bool bPrimary)
	{
		const auto MakeStyle = [](FLinearColor Normal, FLinearColor Hovered, FLinearColor Pressed)
		{
			FButtonStyle Style;
			Style.SetNormal(FSlateColorBrush(Normal)).SetHovered(FSlateColorBrush(Hovered))
				.SetPressed(FSlateColorBrush(Pressed)).SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0,2,0,0));
			return Style;
		};
		static const FButtonStyle Primary = MakeStyle(FLinearColor(.92f,.48f,.125f), FLinearColor(1.f,.67f,.27f), FLinearColor(.75f,.34f,.06f));
		static const FButtonStyle Secondary = MakeStyle(FLinearColor(.022f,.041f,.043f,.90f), FLinearColor(.09f,.17f,.16f), FLinearColor(.04f,.09f,.09f));
		return bPrimary ? &Primary : &Secondary;
	}
}

AProject2090FrontEndMode::AProject2090FrontEndMode()
{
	DefaultPawnClass = nullptr;
	static ConstructorHelpers::FClassFinder<APlayerController> Controller(
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonPlayerController"));
	PlayerControllerClass = Controller.Class;
}

void Aproject_1_TLOUPlayerController::ShowIntroduction()
{
	SetProjectMenu(EProject2090Menu::Introduction);
}

void Aproject_1_TLOUPlayerController::ShowChapterResult(bool bFinal)
{
	SetProjectMenu(bFinal ? EProject2090Menu::Ending : EProject2090Menu::Descent);
}

void Aproject_1_TLOUPlayerController::ToggleProjectPause()
{
	if (ProjectMenu == EProject2090Menu::Settings)
	{
		SetProjectMenu(SettingsParent);
	}
	else if (ProjectMenu == EProject2090Menu::Pause)
	{
		SetProjectMenu(EProject2090Menu::None);
	}
	else if (ProjectMenu == EProject2090Menu::None && GetWorld()->GetAuthGameMode<AProject2090MissionGameMode>())
	{
		Project2090Audio::UI(this, TEXT("UI_Pause"));
		SetProjectMenu(EProject2090Menu::Pause);
	}
}

bool Aproject_1_TLOUPlayerController::ChooseMenuAction(EProject2090MenuChoice Choice)
{
	switch (Choice)
	{
	case EProject2090MenuChoice::Play:
		if (ProjectMenu == EProject2090Menu::Main)
		{
			if (!Project2090Route::MissingContent().IsEmpty()) { return false; }
			Project2090Audio::UI(this, TEXT("UI_Menu"), true);
			UGameplayStatics::OpenLevel(this, FName(Project2090Route::FirstChapter()), true, TEXT("Campaign2090"));
			return true;
		}
		break;
	case EProject2090MenuChoice::Load:
		if (ProjectMenu == EProject2090Menu::Main && Project2090Route::MissingContent().IsEmpty())
		{
			if (const auto* Save = UProject2090Progress::Read())
			{
				UGameplayStatics::OpenLevel(this, Save->Map, true, TEXT("Campaign2090?Resume2090"));
				return true;
			}
		}
		break;
	case EProject2090MenuChoice::Settings:
		if (ProjectMenu == EProject2090Menu::Main || ProjectMenu == EProject2090Menu::Pause)
		{
			SettingsParent = ProjectMenu;
			SetProjectMenu(EProject2090Menu::Settings);
			return true;
		}
		break;
	case EProject2090MenuChoice::Back:
		if (ProjectMenu == EProject2090Menu::Settings)
		{
			SetProjectMenu(SettingsParent);
			return true;
		}
		break;
	case EProject2090MenuChoice::Continue:
		if (ProjectMenu == EProject2090Menu::Descent && FPackageName::DoesPackageExist(DepthsMap.ToString()))
		{
			const auto* Mode = GetWorld()->GetAuthGameMode<AProject2090IntroGameMode>();
			const bool bCampaign = Mode && UGameplayStatics::HasOption(Mode->OptionsString, TEXT("Campaign2090"));
			SetProjectMenu(EProject2090Menu::None);
			Project2090Audio::UI(this, TEXT("UI_Transition"), true);
			UGameplayStatics::OpenLevel(this, DepthsMap, true, bCampaign ? TEXT("Campaign2090") : TEXT(""));
			return true;
		}
		if (ProjectMenu == EProject2090Menu::Ending)
		{
			SetProjectMenu(EProject2090Menu::Completion);
			return true;
		}
		[[fallthrough]];
	case EProject2090MenuChoice::Resume:
		if ((ProjectMenu == EProject2090Menu::Introduction && Choice == EProject2090MenuChoice::Continue)
			|| (ProjectMenu == EProject2090Menu::Pause && Choice == EProject2090MenuChoice::Resume))
		{
			SetProjectMenu(EProject2090Menu::None);
			Project2090Audio::UI(this, TEXT("UI_Menu"));
			return true;
		}
		break;
	case EProject2090MenuChoice::Restart:
		if (ProjectMenu == EProject2090Menu::Pause)
		{
			SetProjectMenu(EProject2090Menu::None);
			if (auto* Mission = GetWorld()->GetAuthGameMode<AProject2090MissionGameMode>())
			{
				Mission->RequestRestart(true);
				Project2090Audio::UI(this, TEXT("UI_Menu"));
				return true;
			}
		}
		break;
	case EProject2090MenuChoice::MainMenu:
		if (ProjectMenu == EProject2090Menu::Pause || ProjectMenu == EProject2090Menu::Descent
			|| ProjectMenu == EProject2090Menu::Completion || ProjectMenu == EProject2090Menu::ContentError)
		{
			SetProjectMenu(EProject2090Menu::None);
			Project2090Audio::UI(this, TEXT("UI_Menu"), true);
			UGameplayStatics::OpenLevel(this, MainMenuMap);
			return true;
		}
		break;
	case EProject2090MenuChoice::Quit:
		if (ProjectMenu == EProject2090Menu::Main)
		{
			UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
			return true;
		}
		break;
	}
	return false;
}

void Aproject_1_TLOUPlayerController::SetProjectMenu(EProject2090Menu NewMenu)
{
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (Viewport && ProjectMenuWidget.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(ProjectMenuWidget.ToSharedRef());
	}
	ProjectMenuWidget.Reset();
	ProjectMenu = NewMenu;
	if (NewMenu == EProject2090Menu::None)
	{
		SetPause(false);
		bShowMouseCursor = false;
		SetInputMode(FInputModeGameOnly());
		return;
	}
	if (NewMenu != EProject2090Menu::Main && NewMenu != EProject2090Menu::Settings)
	{
		if (auto* ProjectPawn = Cast<Aproject_1_TLOUCharacter>(GetPawn()))
		{
			ProjectPawn->GetCombatComponent()->StopActions();
			ProjectPawn->SetAimRequested(false);
			ProjectPawn->SetSprintRequested(false);
			ProjectPawn->SetCrouchRequested(false);
		}
		SetPause(true);
	}
	if (!Viewport)
	{
		return;
	}

	const bool bMain = NewMenu == EProject2090Menu::Main;
	const bool bIntro = NewMenu == EProject2090Menu::Introduction;
	const bool bDescent = NewMenu == EProject2090Menu::Descent;
	const bool bEnding = NewMenu == EProject2090Menu::Ending;
	const bool bComplete = NewMenu == EProject2090Menu::Completion;
	const bool bSettings = NewMenu == EProject2090Menu::Settings;
	const auto* Route = GetWorld()->GetAuthGameMode<AProject2090IntroGameMode>();
	const bool bUnderground = GetWorld()->GetAuthGameMode<AProject2090DepthsGameMode>() != nullptr;
	const bool bHasDepths = !bDescent || FPackageName::DoesPackageExist(DepthsMap.ToString());
	FString Title = TEXT("Paused");
	FString Story;
	if (bMain)
	{
		Title = TEXT("2090");
		Story = Project2090Route::MissingContent();
		if (!Story.IsEmpty()) { UE_LOG(LogTemp, Error, TEXT("%s"), *Story); }
	}
	if (NewMenu == EProject2090Menu::ContentError)
	{
		Title = TEXT("Campaign unavailable");
		Story = TEXT("The Quantum character or mission layout could not be loaded. Check the installed campaign content.");
	}
	if (bSettings) { Title = TEXT("Settings"); }
	if (bIntro && Route)
	{
		Title = Route->ChapterName();
		if (!bUnderground)
		{
			Story = TEXT("2026     An asteroid broke apart above the city. An alien organism arrived in the debris. Within a generation the streets went quiet.\n\n")
				TEXT("2090     An evacuation relay has started calling again. Reach it and find out who is still transmitting.");
		}
		else if (!Route->IsFinalChapter())
		{
			Story = TEXT("The call is a recording. It repeats a platform number and the words 'research archive'. The metro is the only way in.\n\n")
				TEXT("Take the mist mask. Watch the contamination meter in teal mist. Retreat to clear air before it fills.");
		}
		else
		{
			Story = TEXT("The lift opens onto a silent transmission hall. An archive terminal still draws power. Recover the last research log and send it to the evacuation network.");
		}
		if (Route->GetCompletedObjectives() > 0 && (!Route->IsFinalChapter() || Route->GetCompletedObjectives() > 4))
		{
			Story = TEXT("Checkpoint restored.  ") + Route->RouteHint();
		}
	}
	if (bDescent)
	{
		Title = TEXT("Below the city");
		Story = bHasDepths ? TEXT("A transmission from the old metro repeats every sixty seconds. The relay traces it to a maintenance platform below the evacuation point.")
			: TEXT("The underground map is unavailable. Return to the menu and check the installation.");
	}
	if (bEnding)
	{
		Title = TEXT("Signal received");
		Story = TEXT("For sixty-four years every colony in the archive kept growing. One stopped. The final entry is dated yesterday.\n\n")
			TEXT("A voice breaks through the static.  \"We have the record. We can start from here.\" ");
	}
	if (bComplete)
	{
		Title = TEXT("Game complete");
		Story = TEXT("PROJECT 2090     /     The Last Signal\n\nResearch log delivered. All three chapters complete.");
	}
	const FLinearColor Paper(.91f, .89f, .79f);
	const FLinearColor Amber(.95f, .52f, .16f);
	FString Section = bMain ? TEXT("PROJECT") : TEXT("PROJECT  2090");
	if (bIntro && Route)
	{
		Section = FString::Printf(TEXT("CHAPTER  %02d"), !bUnderground ? 1 : Route->IsFinalChapter() ? 3 : 2);
		Title = Title.Mid(2).TrimStart();
	}
	else if (NewMenu == EProject2090Menu::Pause && Route) { Section = Route->ChapterName().ToUpper(); }
	FSlateFontInfo Kicker = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), bMain ? 18 : 11);
	Kicker.LetterSpacing = bMain ? 520 : 185;
	FSlateFontInfo Heading = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), bMain ? 96 : 32);
	Heading.LetterSpacing = bMain ? 14 : -16;
	const auto Body = FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 15);
	const auto ActionFont = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 14);
	const TSharedRef<SVerticalBox> Content = SNew(SVerticalBox);
	Content->AddSlot().AutoHeight().Padding(bMain ? 6.f : 2.f, 0, 0, bMain ? -15.f : 5.f)
	[
		SNew(STextBlock).Font(Kicker).ColorAndOpacity(Amber).Text(FText::FromString(Section))
	];
	Content->AddSlot().AutoHeight().Padding(0, 0, 0, bMain ? 29.f : 20.f)
	[
		SNew(STextBlock).Font(Heading).WrapTextAt(510.f).ColorAndOpacity(Paper)
		.Text(FText::FromString(Title))
	];
	if (!Story.IsEmpty())
	{
		Content->AddSlot().AutoHeight().Padding(0, 0, 0, 30)
		[
			SNew(STextBlock).Font(Body).WrapTextAt(490.f).LineHeightPercentage(1.18f)
			.ColorAndOpacity(FLinearColor(.80f, .85f, .80f))
			.Text(FText::FromString(Story))
		];
	}
	TSharedPtr<SButton> FirstButton;
	const auto Button = [this, &Content, &ActionFont, &FirstButton, Paper](const FText& Text, EProject2090MenuChoice Choice)
	{
		const bool bPrimary = !FirstButton;
		TSharedPtr<SButton> Control;
		Content->AddSlot().AutoHeight().Padding(0, 0, 0, 6).HAlign(HAlign_Left)
		[
			SNew(SBox).MinDesiredWidth(302.f).MinDesiredHeight(46.f)
			[
				SAssignNew(Control,SButton).ButtonStyle(Project2090ActionStyle(bPrimary))
				.ContentPadding(FMargin(19, 8)).HAlign(HAlign_Left).VAlign(VAlign_Center)
				.OnClicked_Lambda([this, Choice] { ChooseMenuAction(Choice); return FReply::Handled(); })
				[ SNew(STextBlock).Font(ActionFont).ColorAndOpacity(bPrimary ? FLinearColor(.009f,.014f,.013f) : Paper).Text(Text) ]
			]
		];
		if (!FirstButton) { FirstButton = Control; }
	};
	if (bMain)
	{
		if (Story.IsEmpty() && UProject2090Progress::Read())
		{
			Button(FText::FromString(TEXT("Continue")), EProject2090MenuChoice::Load);
		}
		if (Story.IsEmpty()) { Button(FText::FromString(TEXT("New Game")), EProject2090MenuChoice::Play); }
		Button(FText::FromString(TEXT("Settings")), EProject2090MenuChoice::Settings);
		Button(NSLOCTEXT("Project2090", "Quit", "Quit"), EProject2090MenuChoice::Quit);
	}
	else if (bSettings)
	{
		Project2090Settings::AddControls(this, Content);
		Button(FText::FromString(TEXT("Back")), EProject2090MenuChoice::Back);
	}
	else if (bDescent || bComplete || NewMenu == EProject2090Menu::ContentError)
	{
		if (bDescent && bHasDepths)
		{
			Button(FText::FromString(TEXT("Enter the metro")), EProject2090MenuChoice::Continue);
		}
		Button(FText::FromString(TEXT("Main Menu")), EProject2090MenuChoice::MainMenu);
	}
	else if (bIntro || bEnding)
	{
		Button(NSLOCTEXT("Project2090", "Continue", "Continue"), EProject2090MenuChoice::Continue);
	}
	else
	{
		Button(NSLOCTEXT("Project2090", "Resume", "Resume"), EProject2090MenuChoice::Resume);
		Button(FText::FromString(TEXT("Settings")), EProject2090MenuChoice::Settings);
		Button(NSLOCTEXT("Project2090", "Restart", "Restart checkpoint"), EProject2090MenuChoice::Restart);
		Button(NSLOCTEXT("Project2090", "MainMenu", "Main Menu"), EProject2090MenuChoice::MainMenu);
	}
	const bool bFrontEnd = bMain || (bSettings && SettingsParent == EProject2090Menu::Main);
	ProjectMenuWidget = SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SProject2090Backdrop).Visibility(EVisibility::HitTestInvisible).TitleScreen(bFrontEnd || (bIntro && !bUnderground))
		]
		+ SOverlay::Slot()
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(1280.f).HeightOverride(720.f)
				.Padding(FMargin(120, 24, 0, 24)).HAlign(HAlign_Left).VAlign(VAlign_Center)
				[ SNew(SBox).WidthOverride(510.f)[ Content ] ]
			]
		];
	Viewport->AddViewportWidgetContent(ProjectMenuWidget.ToSharedRef(), 100);
	bShowMouseCursor = true;
	FInputModeGameAndUI MenuInput;
	MenuInput.SetWidgetToFocus(FirstButton);
	MenuInput.SetHideCursorDuringCapture(false);
	SetInputMode(MenuInput);
}

void Aproject_1_TLOUPlayerController::InteractWithObjective()
{
	if (ProjectMenu == EProject2090Menu::None)
	{
		if (auto* Mission = GetWorld()->GetAuthGameMode<AProject2090MissionGameMode>())
		{
			Mission->TryInteract(GetPawn());
		}
	}
}

void Aproject_1_TLOUPlayerController::EndPlay(EEndPlayReason::Type Reason)
{
	if (ProjectMenuWidget.IsValid())
	{
		if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
		{
			Viewport->RemoveViewportWidgetContent(ProjectMenuWidget.ToSharedRef());
		}
		ProjectMenuWidget.Reset();
	}
	Super::EndPlay(Reason);
}

void Aproject_1_TLOUPlayerController::Project2090Restart()
{
	if (ProjectMenu != EProject2090Menu::None) { return; }
	if (AProject2090MissionGameMode* Mission = GetWorld()->GetAuthGameMode<AProject2090MissionGameMode>())
	{
		Mission->RequestRestart();
	}
}
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "Blueprint/UserWidget.h"
#include "project_1_TLOU.h"
#include "Widgets/Input/SVirtualJoystick.h"

void Aproject_1_TLOUPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (IsLocalPlayerController()) { Project2090Settings::ApplyAudio(); }
	if (IsLocalPlayerController() && GetWorld()->GetAuthGameMode<AProject2090FrontEndMode>())
	{
		SetProjectMenu(EProject2090Menu::Main);
		return;
	}

	// only spawn touch controls on local player controllers
	if (IsLocalPlayerController() && ShouldUseTouchControls())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(Logproject_1_TLOU, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}
}

void Aproject_1_TLOUPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (GetWorld()->GetAuthGameMode<AProject2090MissionGameMode>())
	{
		InputComponent->BindKey(EKeys::Tab, IE_Pressed, this, &Aproject_1_TLOUPlayerController::ToggleProjectPause).bExecuteWhenPaused = true;
		InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &Aproject_1_TLOUPlayerController::ToggleProjectPause).bExecuteWhenPaused = true;
		InputComponent->BindKey(EKeys::E, IE_Pressed, this, &Aproject_1_TLOUPlayerController::InteractWithObjective);
	}

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Contexts
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}
		}
	}
}

bool Aproject_1_TLOUPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}
