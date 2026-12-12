#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/HitResult.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Project2090ImpactEffect.h"
#include "TimerManager.h"
#include "Project2090CombatComponent.generated.h"

class USoundBase;
class UCameraShakeBase;

UENUM(BlueprintType)
enum class EProject2090WeaponClass : uint8
{
	AssaultRifle UMETA(DisplayName="Assault Rifle"),
	Shotgun,
	Pistol
};

USTRUCT(BlueprintType)
struct FProject2090WeaponSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon", meta=(ClampMin="1"))
	int32 MagazineCapacity = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon", meta=(ClampMin="0"))
	int32 StartingReserve = 30;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon", meta=(ClampMin="0"))
	float Damage = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon", meta=(ClampMin="1", Units="cm"))
	float InteractionDistance = 2500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon", meta=(ClampMin="0.01", Units="s"))
	float ActionInterval = 0.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon", meta=(ClampMin="0", Units="s"))
	float ReloadDuration = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon")
	bool bRepeatWhileHeld = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feedback", meta=(ClampMin="0", ClampMax="8", Units="deg"))
	float CameraPulse = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feedback")
	TObjectPtr<USoundBase> PrimarySound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feedback")
	TObjectPtr<USoundBase> ReloadSound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feedback")
	TObjectPtr<USoundBase> EmptySound;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feedback")
	EProject2090ImpactStyle ImpactStyle = EProject2090ImpactStyle::Light;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feedback")
	TSubclassOf<UCameraShakeBase> ImpactCameraShake;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Feedback", meta=(ClampMin="0"))
	float ImpactCameraShakeScale = 1.0f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FProject2090WeaponStateChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FProject2090PrimaryAction, EProject2090WeaponClass, WeaponClass,
	const FHitResult&, Hit, bool, bAppliedDamage, float, CameraPulse);

/** Shared arcade weapon controls for the three configurable weapon classes. */
UCLASS(ClassGroup=(Project2090), meta=(BlueprintSpawnableComponent))
class PROJECT_1_TLOU_API UProject2090CombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UProject2090CombatComponent();

	UFUNCTION(BlueprintCallable, Category="Combat")
	bool SelectWeapon(EProject2090WeaponClass WeaponClass);

	UFUNCTION(BlueprintCallable, Category="Combat")
	void StartPrimaryAction();

	UFUNCTION(BlueprintCallable, Category="Combat")
	void StopPrimaryAction();

	UFUNCTION(BlueprintCallable, Category="Combat")
	bool StartReload();

	UFUNCTION(BlueprintPure, Category="Combat")
	EProject2090WeaponClass GetSelectedWeapon() const { return SelectedWeapon; }

	UFUNCTION(BlueprintPure, Category="Combat")
	void GetAmmo(EProject2090WeaponClass WeaponClass, int32& Loaded, int32& Reserve) const;

	UFUNCTION(BlueprintPure, Category="Combat")
	bool IsReloading() const { return bReloading; }

	UFUNCTION(BlueprintPure, Category="Combat|Feedback")
	bool HasImpactFeedback() const;

	UFUNCTION(BlueprintPure, Category="Combat|Feedback")
	bool WasDamageImpact() const { return bLastImpactAppliedDamage; }

	UPROPERTY(BlueprintAssignable, Category="Combat")
	FProject2090WeaponStateChanged OnWeaponStateChanged;

	UPROPERTY(BlueprintAssignable, Category="Combat|Feedback")
	FProject2090PrimaryAction OnPrimaryAction;

	void StopActions();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FWeaponState
	{
		int32 Loaded = 0;
		int32 Reserve = 0;
		double NextActionTime = 0.0;
	};

	bool CanUseWeapons() const;
	void PerformPrimaryAction();
	void ScheduleRepeat(float Delay);
	void FinishReload();
	void CancelReload();
	void PlayWeaponSound(USoundBase* Sound) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat", meta=(AllowPrivateAccess="true"))
	TMap<EProject2090WeaponClass, FProject2090WeaponSettings> WeaponSettings;

	UPROPERTY(EditAnywhere, Category="Combat|Feedback", meta=(ClampMin="0", Units="s"))
	float ImpactFeedbackDuration = 0.16f;

	UPROPERTY(EditAnywhere, Category="Combat|Feedback")
	TSubclassOf<AProject2090ImpactEffect> ImpactEffectClass;

	UPROPERTY(EditAnywhere, Category="Combat|Feedback")
	TObjectPtr<USoundBase> DefaultImpactSound;

	UPROPERTY(EditAnywhere, Category="Combat|Feedback")
	TObjectPtr<USoundBase> HeavyCreatureImpactSound;

	UPROPERTY(EditAnywhere, Category="Combat|Feedback")
	TObjectPtr<USoundBase> HeavyEnvironmentImpactSound;

	UPROPERTY(EditAnywhere, Category="Combat|Feedback", meta=(ClampMin="0", ClampMax="8"))
	float HeavyContactCameraPulse = 1.6f;

	UPROPERTY(EditAnywhere, Category="Combat|Feedback")
	TMap<TEnumAsByte<EPhysicalSurface>, TObjectPtr<USoundBase>> SurfaceImpactSounds;

	TMap<EProject2090WeaponClass, FWeaponState> WeaponStates;
	EProject2090WeaponClass SelectedWeapon = EProject2090WeaponClass::AssaultRifle;
	FTimerHandle PrimaryTimer;
	FTimerHandle ReloadTimer;
	double ImpactFeedbackEndTime = 0.0;
	bool bLastImpactAppliedDamage = false;
	bool bPrimaryHeld = false;
	bool bReloading = false;
};
