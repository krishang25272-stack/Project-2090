#pragma once

#include "Commandlets/Commandlet.h"
#include "Project2090BuildInfectedCommandlet.generated.h"

/** Create the first-party creature surface and adornment meshes with -run=Project2090BuildInfected. */
UCLASS()
class UProject2090BuildInfectedCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UProject2090BuildInfectedCommandlet();
	int32 Main(const FString& Params) override;
};
