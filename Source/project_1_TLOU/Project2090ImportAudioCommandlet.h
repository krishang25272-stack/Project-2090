#pragma once

#include "Commandlets/Commandlet.h"
#include "Project2090ImportAudioCommandlet.generated.h"

/** Imports the procedural WAVs from Saved/Project2090AudioWav. */
UCLASS()
class UProject2090ImportAudioCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UProject2090ImportAudioCommandlet();
	int32 Main(const FString& Params) override;
};
