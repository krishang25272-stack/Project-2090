#pragma once

#include "Commandlets/Commandlet.h"
#include "Project2090BuildDepthsCommandlet.generated.h"

/** Generates the connected tunnel and signal hall once. Subsequent runs verify the saved route. */
UCLASS()
class UProject2090BuildDepthsCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	UProject2090BuildDepthsCommandlet();
	virtual int32 Main(const FString& Params) override;
};
