#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Project2090TestTarget.generated.h"

class UProject2090HealthComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

/** Placeable practice target using a built-in engine shape. */
UCLASS(Blueprintable)
class PROJECT_1_TLOU_API AProject2090TestTarget : public AActor
{
	GENERATED_BODY()
public:
	AProject2090TestTarget();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void UpdateLabel(float Health, float Delta);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Target", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Target", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UTextRenderComponent> Label;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Target", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UProject2090HealthComponent> HealthComponent;
};
