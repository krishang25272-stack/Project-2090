#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Project2090Settings.generated.h"

// Separate from route progress so New Game and the ending preserve preferences.
USTRUCT()
struct FProject2090Preferences
{
	GENERATED_BODY()

	UPROPERTY(SaveGame)
	float MasterVolume = 1.f;
	UPROPERTY(SaveGame)
	float EnvironmentVolume = 1.f;
	UPROPERTY(SaveGame)
	float GameplayVolume = 1.f;
	UPROPERTY(SaveGame)
	float LookSensitivity = 1.f;
	UPROPERTY(SaveGame)
	float CameraFeedback = 1.f;
	UPROPERTY(SaveGame)
	bool bSubtitles = true;
};

UCLASS()
class UProject2090PreferenceSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(SaveGame)
	FProject2090Preferences Values;
};

class APlayerController;
class SVerticalBox;

namespace Project2090Settings
{
	void AddControls(APlayerController* PC, const TSharedRef<SVerticalBox>& Content);
	void ApplyAudio();
	const FProject2090Preferences& Preferences();
	bool Subtitles();
	float LookSensitivity();
	float CameraFeedback();
}
