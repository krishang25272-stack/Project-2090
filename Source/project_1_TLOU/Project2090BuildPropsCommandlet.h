#pragma once

#include "Commandlets/Commandlet.h"
#include "Project2090BuildPropsCommandlet.generated.h"

/** Create the project's cosmetic inventory meshes with -run=Project2090BuildProps. */
UCLASS()
class UProject2090BuildPropsCommandlet : public UCommandlet
{
	GENERATED_BODY()
public:
	UProject2090BuildPropsCommandlet();
	int32 Main(const FString& Params) override;
};
