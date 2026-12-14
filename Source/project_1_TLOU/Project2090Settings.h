#pragma once

#include "CoreMinimal.h"

class APlayerController;
class SVerticalBox;

namespace Project2090Settings
{
	void AddControls(APlayerController* PC, const TSharedRef<SVerticalBox>& Content);
	void ApplyAudio();
	bool Subtitles();
	float LookSensitivity();
	float CameraFeedback();
}
