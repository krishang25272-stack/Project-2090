#pragma once

#include "Commandlets/Commandlet.h"
#include "Project2090BuildMissionCommandlet.generated.h"

UCLASS()
class UProject2090BuildMissionCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UProject2090BuildMissionCommandlet();
	virtual int32 Main(const FString& Params) override;
};
