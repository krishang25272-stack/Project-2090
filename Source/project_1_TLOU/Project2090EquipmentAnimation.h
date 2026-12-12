#pragma once

#include "Animation/AnimInstance.h"
#include "CoreMinimal.h"
#include "Project2090EquipmentAnimation.generated.h"

USTRUCT(BlueprintType)
struct FProject2090PresentationSettings
{
	GENERATED_BODY()

	/** Wrist offsets from the animated chest, in character forward/right/up axes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation")
	FVector CarryWrist = FVector(16, 30, -49);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation")
	FVector RaisedWrist = FVector(46, 23, -14);

	/** Contact point in the unscaled prop mesh's local space. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation")
	FVector SupportContact = FVector(35, -25, 0);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Presentation")
	bool bSupportHand = false;
};

/** The generated post-process graph feeds the existing locomotion pose into this layer. */
UCLASS()
class PROJECT_1_TLOU_API UProject2090EquipmentAnimation : public UAnimInstance
{
	GENERATED_BODY()

protected:
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
};
