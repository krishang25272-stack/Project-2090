#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Project2090HealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FProject2090HealthChanged, float, Health, float, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FProject2090HealthDepleted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FProject2090ShieldChanged, float, Shield, float, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FProject2090DamageReceived,
	float, HealthDamage, float, ShieldDamage, AActor*, Source);

/** Listens for standard Unreal damage events on the owning actor. */
UCLASS(ClassGroup=(Project2090), meta=(BlueprintSpawnableComponent))
class PROJECT_1_TLOU_API UProject2090HealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category="Health")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category="Health")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category="Health")
	bool IsAlive() const { return Health > 0.0f; }

	UFUNCTION(BlueprintPure, Category="Health|Shield")
	float GetShield() const { return Shield; }

	UFUNCTION(BlueprintPure, Category="Health|Shield")
	float GetMaxShield() const { return MaxShield; }

	UFUNCTION(BlueprintCallable, Category="Health")
	void Heal(float Amount);

	UPROPERTY(BlueprintAssignable, Category="Health")
	FProject2090HealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category="Health")
	FProject2090HealthDepleted OnHealthDepleted;

	UPROPERTY(BlueprintAssignable, Category="Health|Shield")
	FProject2090ShieldChanged OnShieldChanged;

	UPROPERTY(BlueprintAssignable, Category="Health")
	FProject2090DamageReceived OnDamageReceived;

	/** Configure spawn-time stats before the owner's components begin play. */
	void ConfigureVitals(float InMaxHealth, float InMaxShield, float InShieldAbsorption);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleOwnerDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
		AController* InstigatedBy, AActor* DamageCauser);

	void ChangeHealth(float Amount);

	UPROPERTY(EditAnywhere, Category="Health", meta=(ClampMin="1"))
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, Category="Health|Shield", meta=(ClampMin="0"))
	float MaxShield = 0.0f;

	UPROPERTY(EditAnywhere, Category="Health|Shield", meta=(ClampMin="0", ClampMax="1"))
	float ShieldAbsorption = 0.5f;

	float Health = 100.0f;
	float Shield = 0.0f;
};
