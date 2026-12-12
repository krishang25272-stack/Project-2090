#pragma once

#include "CoreMinimal.h"
#include "Project2090InfectedAppearance.generated.h"

class UMaterialInterface;
class USkeletalMesh;
class UStaticMesh;

USTRUCT(BlueprintType)
struct FProject2090InfectedAdornment
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Appearance")
	FName Bone;

	/** Offset and rotation in the skeletal mesh's reference axes, relative to the bone origin. */
	UPROPERTY(EditAnywhere, Category="Appearance")
	FTransform ReferenceOffset;

	UPROPERTY(EditAnywhere, Category="Appearance")
	bool bGlow = false;
};

USTRUCT(BlueprintType)
struct FProject2090InfectedAppearance
{
	GENERATED_BODY()

	/** Optional replacement that uses the existing animation skeleton. */
	UPROPERTY(EditAnywhere, Category="Appearance")
	TObjectPtr<USkeletalMesh> BodyMesh;

	UPROPERTY(EditAnywhere, Category="Appearance")
	TSoftObjectPtr<UMaterialInterface> Surface;

	UPROPERTY(EditAnywhere, Category="Appearance")
	TSoftObjectPtr<UStaticMesh> AdornmentMesh;

	UPROPERTY(EditAnywhere, Category="Appearance")
	FLinearColor BodyDark = FLinearColor(0.03f, 0.05f, 0.03f);

	UPROPERTY(EditAnywhere, Category="Appearance")
	FLinearColor BodyLight = FLinearColor(0.20f, 0.24f, 0.16f);

	UPROPERTY(EditAnywhere, Category="Appearance")
	FLinearColor GrowthDark = BodyDark;

	UPROPERTY(EditAnywhere, Category="Appearance")
	FLinearColor GrowthLight = BodyLight;

	UPROPERTY(EditAnywhere, Category="Appearance")
	FLinearColor EyeColor = FLinearColor(0.36f, 0.62f, 0.48f);

	UPROPERTY(EditAnywhere, Category="Appearance", meta=(ClampMin="0.0"))
	float EyeGlow = 0.8f;

	UPROPERTY(EditAnywhere, Category="Appearance")
	TArray<FProject2090InfectedAdornment> Adornments;
};
