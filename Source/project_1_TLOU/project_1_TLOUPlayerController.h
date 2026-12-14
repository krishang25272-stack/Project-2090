// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameModeBase.h"
#include "project_1_TLOUPlayerController.generated.h"

class UInputMappingContext;
class UUserWidget;
class SWidget;

UENUM(BlueprintType)
enum class EProject2090Menu : uint8
{
	None,
	Main,
	Introduction,
	Pause,
	Descent,
	Ending,
	Completion,
	Settings,
	ContentError
};

UENUM(BlueprintType)
enum class EProject2090MenuChoice : uint8
{
	Play,
	Continue,
	Resume,
	Restart,
	MainMenu,
	Quit,
	Load,
	Settings,
	Back
};

UCLASS()
class AProject2090FrontEndMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	AProject2090FrontEndMode();
};

/**
 *  Basic PlayerController class for a third person game
 *  Manages input mappings
 */
UCLASS(abstract)
class Aproject_1_TLOUPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	UFUNCTION(Exec)
	void Project2090Restart();

	void ShowIntroduction();
	void ShowContentError() { SetProjectMenu(EProject2090Menu::ContentError); }
	void ShowChapterResult(bool bFinal);

	UFUNCTION(BlueprintPure, Category="Project 2090|Menu")
	EProject2090Menu GetProjectMenu() const { return ProjectMenu; }

	UFUNCTION(BlueprintCallable, Category="Project 2090|Menu")
	void ToggleProjectPause();

	UFUNCTION(BlueprintCallable, Category="Project 2090|Menu")
	bool ChooseMenuAction(EProject2090MenuChoice Choice);

protected:
	virtual void EndPlay(EEndPlayReason::Type Reason) override;

private:
	void SetProjectMenu(EProject2090Menu NewMenu);
	void InteractWithObjective();
	TSharedPtr<SWidget> ProjectMenuWidget;
	EProject2090Menu ProjectMenu = EProject2090Menu::None;
	EProject2090Menu SettingsParent = EProject2090Menu::Main;
	
protected:

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category ="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Input mapping context setup */
	virtual void SetupInputComponent() override;

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;

};
