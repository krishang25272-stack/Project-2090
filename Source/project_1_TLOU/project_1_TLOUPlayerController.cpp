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
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "project_1_TLOUCharacter.h"

namespace
{
	const FName MainMenuMap(TEXT("/Game/Project2090/Generated/Lvl_2090_MainMenu"));
	const FName DepthsMap(Project2090Route::Depths);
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
		Title = TEXT("PROJECT 2090");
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
	const FSlateFontInfo Heading = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 34);
	const FSlateFontInfo Body = FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 16);
	const TSharedRef<SVerticalBox> Content = SNew(SVerticalBox);
	Content->AddSlot().AutoHeight().Padding(0, 0, 0, 16)
	[
		SNew(STextBlock).Font(Heading).ColorAndOpacity(FLinearColor(0.83f, 0.91f, 0.88f))
		.Text(FText::FromString(Title))
	];
	if (!Story.IsEmpty())
	{
		Content->AddSlot().AutoHeight().Padding(0, 0, 0, 22)
		[
			SNew(STextBlock).Font(Body).WrapTextAt(510.0f).ColorAndOpacity(FLinearColor(0.75f, 0.82f, 0.79f))
			.Text(FText::FromString(Story))
		];
	}
	TSharedPtr<SButton> FirstButton;
	const auto Button = [this, &Content, &Body, &FirstButton](const FText& Text, EProject2090MenuChoice Choice)
	{
		TSharedPtr<SButton> Control;
		Content->AddSlot().AutoHeight().Padding(0, 0, 0, 7).HAlign(HAlign_Left)
		[
			SNew(SBox).MinDesiredWidth(205.0f)
			[
				SAssignNew(Control,SButton).ContentPadding(FMargin(16, 8))
				.ButtonColorAndOpacity(FLinearColor(0.20f,0.34f,0.32f))
				.OnClicked_Lambda([this, Choice] { ChooseMenuAction(Choice); return FReply::Handled(); })
				[ SNew(STextBlock).Font(Body).ColorAndOpacity(FLinearColor::White).Text(Text) ]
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
	ProjectMenuWidget = SNew(SBorder)
		.HAlign(HAlign_Center).VAlign(VAlign_Center)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.014f, 0.024f, 0.025f, 0.98f))
		[ SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly)
			[ SNew(SBox).Padding(28).MinDesiredWidth(610)[ Content ] ] ];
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
