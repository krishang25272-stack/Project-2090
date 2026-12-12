#pragma once

#include "Commandlets/Commandlet.h"
#include "GameFramework/Actor.h"
#include "Project2090IntroSetup.generated.h"

/** Position the named route handles in the project-owned city copy, then install once. */
UCLASS()
class PROJECT_1_TLOU_API AProject2090IntroLayout : public AActor
{
	GENERATED_BODY()

public:
	AProject2090IntroLayout();

	UFUNCTION(CallInEditor, Category="Project 2090|Setup")
	void InstallCityMission();

	UFUNCTION(CallInEditor, Category="Project 2090|Setup")
	void ValidateCityNavigation();

	UPROPERTY(VisibleAnywhere, Category="Route")
	TObjectPtr<USceneComponent> Checkpoint;

	UPROPERTY(VisibleAnywhere, Category="Route")
	TObjectPtr<USceneComponent> Relay;

	UPROPERTY(VisibleAnywhere, Category="Route")
	TObjectPtr<USceneComponent> Encounter;

	UPROPERTY(VisibleAnywhere, Category="Route")
	TObjectPtr<USceneComponent> FirstInfected;

	UPROPERTY(VisibleAnywhere, Category="Route")
	TObjectPtr<USceneComponent> Evacuation;

	UPROPERTY(EditAnywhere, Category="Route", meta=(ClampMin="100"))
	float NavigationMargin = 425.0f;
};

UCLASS()
class UProject2090BuildIntroCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UProject2090BuildIntroCommandlet();
	virtual int32 Main(const FString& Params) override;
};
