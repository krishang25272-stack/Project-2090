// Copyright Epic Games, Inc. All Rights Reserved.


#include "project_1_TLOUPlayerController.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "Project2090Mission.h"
#include "Project2090CombatComponent.h"
#include "Project2090Audio.h"
#include "UObject/ConstructorHelpers.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Text/STextBlock.h"
#include "project_1_TLOUCharacter.h"

namespace
{
	const FName MainMenuMap(TEXT("/Game/Project2090/Generated/Lvl_2090_MainMenu"));
	const FName IntroPreviewMap(TEXT("/Game/Project2090/Generated/Lvl_2090_Intro"));
	const FName CityMap(TEXT("/Game/Project2090/Generated/Lvl_01_AbandonedCity_Playable"));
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

void Aproject_1_TLOUPlayerController::ToggleProjectPause()
{
	if (ProjectMenu == EProject2090Menu::Pause)
	{
		SetProjectMenu(EProject2090Menu::None);
	}
	else if (ProjectMenu == EProject2090Menu::None && GetWorld()->GetAuthGameMode<AProject2090MissionGameMode>())
	{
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
			const bool bCityReady = !FParse::Param(FCommandLine::Get(), TEXT("Project2090UseIntroPreview"))
				&& FPackageName::DoesPackageExist(CityMap.ToString());
			Project2090Audio::UI(this, TEXT("UI_Menu"), true);
			UGameplayStatics::OpenLevel(this, bCityReady ? CityMap : IntroPreviewMap);
			return true;
		}
		break;
	case EProject2090MenuChoice::Continue:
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
		if (ProjectMenu == EProject2090Menu::Pause)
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
	if (NewMenu != EProject2090Menu::Main)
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
	const FSlateFontInfo Heading = FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 39);
	const FSlateFontInfo Body = FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 16);
	const TSharedRef<SVerticalBox> Content = SNew(SVerticalBox);
	Content->AddSlot().AutoHeight().Padding(0, 0, 0, 16)
	[
		SNew(STextBlock).Font(Heading).ColorAndOpacity(FLinearColor(0.83f, 0.91f, 0.88f))
		.Text(bMain ? NSLOCTEXT("Project2090", "MainTitle", "PROJECT 2090")
			: bIntro ? NSLOCTEXT("Project2090", "IntroTitle", "2090 | City approach")
			: NSLOCTEXT("Project2090", "Paused", "Paused"))
	];
	if (bIntro)
	{
		Content->AddSlot().AutoHeight().Padding(0, 0, 0, 22)
		[
			SNew(STextBlock).Font(Body).WrapTextAt(510.0f).ColorAndOpacity(FLinearColor(0.75f, 0.82f, 0.79f))
			.Text(NSLOCTEXT("Project2090", "CityBriefing",
				"Sixty-four years after the impact, the city has gone quiet. An abandoned emergency relay may still reach evacuation. Find it, send the signal, then follow the marked route out."))
		];
	}
	const auto Button = [this, &Content, &Body](const FText& Text, EProject2090MenuChoice Choice)
	{
		Content->AddSlot().AutoHeight().Padding(0, 0, 0, 7).HAlign(HAlign_Left)
		[
			SNew(SBox).MinDesiredWidth(205.0f)
			[
				SNew(SButton).ContentPadding(FMargin(16, 8))
				.OnClicked_Lambda([this, Choice] { ChooseMenuAction(Choice); return FReply::Handled(); })
				[ SNew(STextBlock).Font(Body).Text(Text) ]
			]
		];
	};
	if (bMain)
	{
		Button(NSLOCTEXT("Project2090", "Play", "Play"), EProject2090MenuChoice::Play);
		Button(NSLOCTEXT("Project2090", "Quit", "Quit"), EProject2090MenuChoice::Quit);
	}
	else if (bIntro)
	{
		Button(NSLOCTEXT("Project2090", "Continue", "Continue"), EProject2090MenuChoice::Continue);
	}
	else
	{
		Button(NSLOCTEXT("Project2090", "Resume", "Resume"), EProject2090MenuChoice::Resume);
		Button(NSLOCTEXT("Project2090", "Restart", "Restart"), EProject2090MenuChoice::Restart);
		Button(NSLOCTEXT("Project2090", "MainMenu", "Main Menu"), EProject2090MenuChoice::MainMenu);
	}
	ProjectMenuWidget = SNew(SBorder)
		.HAlign(HAlign_Center).VAlign(VAlign_Center)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.014f, 0.024f, 0.025f, 0.98f))
		[ Content ];
	Viewport->AddViewportWidgetContent(ProjectMenuWidget.ToSharedRef(), 100);
	bShowMouseCursor = true;
	FInputModeGameAndUI MenuInput;
	MenuInput.SetWidgetToFocus(ProjectMenuWidget);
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
