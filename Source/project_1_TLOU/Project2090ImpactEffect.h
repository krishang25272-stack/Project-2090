#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"
#include "Project2090ImpactEffect.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USoundBase;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EProject2090ImpactStyle : uint8
{
	Light,
	Heavy
};

/** A short-lived, non-physical effect that can be spawned by any arcade interaction. */
UCLASS(Blueprintable)
class PROJECT_1_TLOU_API AProject2090ImpactEffect : public AActor
{
	GENERATED_BODY()

public:
	AProject2090ImpactEffect();

	UFUNCTION(BlueprintCallable, Category="Project 2090|Impact", meta=(WorldContext="WorldContext"))
	static AProject2090ImpactEffect* SpawnImpact(UObject* WorldContext, TSubclassOf<AProject2090ImpactEffect> EffectClass,
		const FHitResult& Hit, EProject2090ImpactStyle Style, bool bEnvironment, USoundBase* SurfaceSound);

	EProject2090ImpactStyle GetImpactStyle() const { return Style; }
	bool IsEnvironmentalImpact() const { return bEnvironment; }

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	struct FParticle
	{
		FVector Direction;
		float Travel;
		float Size;
	};

	void CreateParticles(UInstancedStaticMeshComponent& Component, TArray<FParticle>& Particles,
		int32 Count, float Travel, float MinSize, float MaxSize);
	void UpdateParticles(UInstancedStaticMeshComponent& Component, const TArray<FParticle>& Particles,
		float Progress, bool bDust);
	void UpdateVisuals(float Progress);

	UPROPERTY(VisibleAnywhere, Category="Impact")
	TObjectPtr<UInstancedStaticMeshComponent> Debris;

	UPROPERTY(VisibleAnywhere, Category="Impact")
	TObjectPtr<UInstancedStaticMeshComponent> Dust;

	UPROPERTY(VisibleAnywhere, Category="Impact")
	TObjectPtr<UStaticMeshComponent> Distortion;

	UPROPERTY(EditDefaultsOnly, Category="Impact")
	TSoftObjectPtr<UMaterialInterface> DistortionMaterial;

	UPROPERTY(EditDefaultsOnly, Category="Impact", meta=(ClampMin="0.05", Units="s"))
	float LightDuration = 0.26f;

	UPROPERTY(EditDefaultsOnly, Category="Impact", meta=(ClampMin="0.05", Units="s"))
	float HeavyDuration = 0.52f;

	UPROPERTY(EditDefaultsOnly, Category="Impact", meta=(ClampMin="1", ClampMax="48"))
	int32 HeavyDebrisCount = 27;

	UPROPERTY(EditDefaultsOnly, Category="Impact", meta=(ClampMin="1", Units="cm"))
	float HeavyBurstTravel = 112.0f;

	UPROPERTY(EditDefaultsOnly, Category="Impact", meta=(ClampMin="0", ClampMax="0.16"))
	float HeavyDistortionWarp = 0.092f;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DistortionInstance;

	TArray<FParticle> DebrisParticles;
	TArray<FParticle> DustParticles;
	EProject2090ImpactStyle Style = EProject2090ImpactStyle::Light;
	float Age = 0.0f;
	float Duration = 0.26f;
	bool bEnvironment = false;
};
