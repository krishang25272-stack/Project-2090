#pragma once

#include "Commandlets/Commandlet.h"
#include "Project2090GenerateEffectsCommandlet.generated.h"

/** Run once with -run=Project2090GenerateEffects to create the project's shared effect material. */
UCLASS()
class UProject2090GenerateEffectsCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UProject2090GenerateEffectsCommandlet();
	virtual int32 Main(const FString& Params) override;
};
