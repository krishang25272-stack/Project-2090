#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Project2090HUD.generated.h"

/** Small, asset-free gameplay HUD for the existing template map. */
UCLASS()
class PROJECT_1_TLOU_API AProject2090HUD : public AHUD
{
	GENERATED_BODY()
public:
	virtual void DrawHUD() override;
};
