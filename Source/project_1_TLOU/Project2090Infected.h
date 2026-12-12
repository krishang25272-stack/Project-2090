#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "Project2090InfectedAppearance.h"
#include "Project2090Audio.h"
#include "Project2090Infected.generated.h"

class AAIController;
class UAnimSequence;
class UAudioComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UProject2090HealthComponent;
class USoundBase;
class UStaticMeshComponent;
class AProject2090Infected;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FProject2090InfectedDefeated, AProject2090Infected*, Infected);

UENUM(BlueprintType)
enum class EProject2090InfectionStage : uint8
{
	Stage1,
	Stage2,
	Stage3
};

UENUM(BlueprintType)
enum class EProject2090InfectedState : uint8
{
	Idle,
	Wander,
	Chase,
	CloseInteraction,
	HitReaction,
	Defeated
};

UENUM(BlueprintType)
enum class EProject2090ResponseZone : uint8
{
	Mobility,
	Core,
	Exposed,
	Armoured
};

USTRUCT(BlueprintType)
struct FProject2090ResponseZone
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Response")
	EProject2090ResponseZone Zone = EProject2090ResponseZone::Core;

	/** Lateral and vertical coordinates relative to the arcade capsule. Height runs from zero to one. */
	UPROPERTY(EditAnywhere, Category="Response")
	FVector2D Center = FVector2D(0.0, 0.5);

	UPROPERTY(EditAnywhere, Category="Response")
	FVector2D HalfExtent = FVector2D(0.2, 0.2);

	UPROPERTY(EditAnywhere, Category="Response", meta=(ClampMin="0"))
	float DamageMultiplier = 1.0f;
};

USTRUCT(BlueprintType)
struct FProject2090InfectedStageSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stage", meta=(ClampMin="1"))
	float Health = 60.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stage", meta=(ClampMin="0"))
	float Shield = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stage", meta=(ClampMin="0", ClampMax="1"))
	float ShieldAbsorption = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stage", meta=(ClampMin="0", Units="cm/s"))
	float ChaseSpeed = 520.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stage", meta=(ClampMin="0", Units="cm/s"))
	float WanderSpeed = 180.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stage", meta=(ClampMin="0"))
	float InteractionDamage = 12.0f;

	/** Zero duration disables invisibility. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stage", meta=(ClampMin="0", Units="s"))
	FVector2D InvisibilityDuration = FVector2D(5, 7);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stage", meta=(ClampMin="0", Units="s"))
	float InvisibilityCooldown = 12.0f;

	UPROPERTY(EditAnywhere, Category="Stage|Audio", meta=(ClampMin="25", Units="cm"))
	float StepSpacing = 138.0f;

	UPROPERTY(EditAnywhere, Category="Stage|Audio")
	TObjectPtr<USoundBase> MovementSound;

	UPROPERTY(EditAnywhere, Category="Stage|Audio")
	TObjectPtr<USoundBase> CloakTransitionSound;

	UPROPERTY(EditAnywhere, Category="Stage|Audio")
	TObjectPtr<USoundBase> CloakLoopSound;

	UPROPERTY(EditAnywhere, Category="Stage|Audio")
	TObjectPtr<USoundBase> PresenceSound;
};

UCLASS(Blueprintable)
class PROJECT_1_TLOU_API AProject2090Infected : public ACharacter
{
	GENERATED_BODY()

public:
	AProject2090Infected();

	UFUNCTION(BlueprintCallable, Category="Project 2090|Infected", meta=(WorldContext="WorldContext"))
	static AProject2090Infected* SpawnInfected(UObject* WorldContext, EProject2090InfectionStage InStage,
		const FTransform& SpawnTransform);

	UFUNCTION(BlueprintPure, Category="Project 2090|Infected")
	EProject2090InfectedState GetInfectedState() const { return State; }

	UFUNCTION(BlueprintPure, Category="Project 2090|Infected")
	EProject2090InfectionStage GetInfectionStage() const { return Stage; }

	UFUNCTION(BlueprintPure, Category="Project 2090|Infected")
	FProject2090InfectedStageSettings GetStageSettings() const;

	UFUNCTION(BlueprintPure, Category="Project 2090|Infected")
	bool IsInvisible() const { return bInvisible; }

	UFUNCTION(BlueprintPure, Category="Project 2090|Infected")
	float GetInvisibilityBlend() const { return InvisibilityBlend; }

	UFUNCTION(BlueprintCallable, Category="Project 2090|Infected")
	bool TryBecomeInvisible();

	UFUNCTION(BlueprintPure, Category="Project 2090|Response")
	bool IsMobilityImpaired() const;

	UFUNCTION(BlueprintPure, Category="Project 2090|Response")
	EProject2090ResponseZone GetResponseZone(FVector Contact) const;

	float ApplyArcadeImpact(float Damage, const FVector& Contact, bool bHeavy, AController* InstigatorController, APawn* Source);

	UFUNCTION(BlueprintCallable, Category="Project 2090|Infected")
	void AlertTo(APawn* Target);

	UPROPERTY(BlueprintAssignable, Category="Project 2090|Infected")
	FProject2090InfectedDefeated OnDefeated;

	UProject2090HealthComponent* GetHealthComponent() const { return HealthComponent; }

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintImplementableEvent, Category="Project 2090|Infected")
	void OnInfectedStateChanged(EProject2090InfectedState NewState);

	UFUNCTION(BlueprintImplementableEvent, Category="Project 2090|Infected")
	void OnInfectedStagger(float HealthDamage, float ShieldDamage);

	UFUNCTION(BlueprintImplementableEvent, Category="Project 2090|Infected")
	void OnInfectedInteractionStarted(AActor* TargetActor);

	UFUNCTION(BlueprintImplementableEvent, Category="Project 2090|Infected")
	void OnInvisibilityChanged(bool bActive);

	UFUNCTION(BlueprintImplementableEvent, Category="Project 2090|Response")
	void OnArcadeResponse(EProject2090ResponseZone Zone, bool bHeavy);

private:
	void ConfigureAppearanceDefaults();
	void ApplyStageAppearance();
	void SetBodyVisible(bool bVisible);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> StageAdornments;

	UPROPERTY(EditAnywhere, Category="Project 2090|Appearance")
	bool bUseStageAppearance = true;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Appearance")
	TMap<EProject2090InfectionStage, FProject2090InfectedAppearance> StageAppearances;

	void Think();
	void ChangeState(EProject2090InfectedState NewState);
	void UpdateWander(AAIController& AI, double Now);
	void UpdateChase(AAIController& AI, APawn& Player, bool bCanSeePlayer, double Now);
	bool HasClearDirectRoute(const APawn& Player) const;
	void SetChaseAnimation(bool bMoving);
	void RefreshArcadeMoveSpeed();
	const FProject2090ResponseZone* FindResponseZone(const FVector& Contact) const;
	void BeginDefeatAnimation();
	void UpdateDefeatVisual(float DeltaSeconds);
	double GroundHeightAt(const FVector& Position, bool* bHasGround = nullptr) const;
	void SettleDefeatOnGround();
	void UpdateInteraction(AAIController& AI, APawn& Player, double Now);
	void SetInvisible(bool bNewInvisible);
	void InitializeCreatureAudio();
	void UpdateCreatureSteps();
	void UpdateInvisibilityVisual(float DeltaSeconds);
	bool PlayStateAnimation(UAnimSequence* Animation, bool bLoop);
	void CheckSettledDefeatPose();
	void StartFallbackDefeat();

	UFUNCTION()
	void HandleDamage(float HealthDamage, float ShieldDamage, AActor* Source);

	UFUNCTION()
	void HandleDefeated();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Project 2090|Infected", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UProject2090HealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, Category="Project 2090|Invisibility")
	TObjectPtr<UStaticMeshComponent> Shimmer;

	UPROPERTY(VisibleAnywhere, Category="Project 2090|Invisibility")
	TObjectPtr<UAudioComponent> CloakAudio;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Project 2090|Infected", meta=(AllowPrivateAccess="true"))
	EProject2090InfectionStage Stage = EProject2090InfectionStage::Stage1;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Infected")
	TMap<EProject2090InfectionStage, FProject2090InfectedStageSettings> Stages;

	UPROPERTY(EditAnywhere, Category="Project 2090|AI", meta=(ClampMin="0", Units="cm"))
	float DetectionRadius = 1200.0f;

	UPROPERTY(EditAnywhere, Category="Project 2090|AI", meta=(ClampMin="0", Units="cm"))
	float LoseTargetRadius = 1550.0f;

	UPROPERTY(EditAnywhere, Category="Project 2090|AI", meta=(ClampMin="0", Units="cm"))
	float WanderRadius = 475.0f;

	UPROPERTY(EditAnywhere, Category="Project 2090|AI", meta=(ClampMin="0", Units="s"))
	float IdleDuration = 1.4f;

	UPROPERTY(EditAnywhere, Category="Project 2090|AI", meta=(ClampMin="0.02", Units="s"))
	float ThinkInterval = 0.1f;

	UPROPERTY(EditAnywhere, Category="Project 2090|AI", meta=(ClampMin="0", Units="s"))
	float PursuitMemory = 4.0f;

	UPROPERTY(EditAnywhere, Category="Project 2090|AI", meta=(ClampMin="0.1", Units="s"))
	float PathRetryInterval = 0.6f;

	UPROPERTY(EditAnywhere, Category="Project 2090|AI", meta=(ClampMin="0", Units="cm"))
	float InteractionRange = 150.0f;

	UPROPERTY(EditAnywhere, Category="Project 2090|AI", meta=(ClampMin="0", Units="s"))
	float InteractionWindup = 0.4f;

	UPROPERTY(EditAnywhere, Category="Project 2090|AI", meta=(ClampMin="0", Units="s"))
	float InteractionCooldown = 1.3f;

	UPROPERTY(EditAnywhere, Category="Project 2090|AI", meta=(ClampMin="0", Units="s"))
	float StaggerDuration = 0.3f;

	UPROPERTY(EditAnywhere, Category="Project 2090|Response")
	TArray<FProject2090ResponseZone> ResponseZones;

	UPROPERTY(EditAnywhere, Category="Project 2090|Response", meta=(ClampMin="0", Units="s"))
	float MobilityDuration = 2.5f;

	UPROPERTY(EditAnywhere, Category="Project 2090|Response", meta=(ClampMin="0.1", ClampMax="1"))
	float MobilitySpeedScale = 0.60f;

	UPROPERTY(EditAnywhere, Category="Project 2090|Response", meta=(ClampMin="1"))
	float HeavyStaggerScale = 1.65f;

	UPROPERTY(EditAnywhere, Category="Project 2090|Response", meta=(ClampMin="0", Units="cm"))
	float HeavyDefeatSlideDistance = 55.0f;

	UPROPERTY(EditAnywhere, Category="Project 2090|Invisibility")
	bool bCloakOnChase = true;

	UPROPERTY(EditAnywhere, Category="Project 2090|Invisibility", meta=(ClampMin="0.01", Units="s"))
	float InvisibilityFadeTime = 0.24f;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Invisibility")
	TSoftObjectPtr<UMaterialInterface> ShimmerMaterial;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Invisibility")
	TObjectPtr<USoundBase> InvisibilityLoop;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Audio")
	FProject2090AudioPlayback CreatureAudio;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Audio")
	TObjectPtr<USoundBase> CreatureStaggerSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> ActiveMovementSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> ActiveCloakTransition;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> ActiveCloakLoop;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> PresenceAudio;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Animation")
	TObjectPtr<UAnimSequence> IdleAnimation;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Animation")
	TObjectPtr<UAnimSequence> WalkAnimation;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Animation")
	TObjectPtr<UAnimSequence> RunAnimation;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Animation")
	TObjectPtr<UAnimSequence> InteractionAnimation;

	/** Optional full-body sequence. Additive template clips need an Animation Blueprint. */
	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Animation")
	TObjectPtr<UAnimSequence> StaggerAnimation;

	/** Full-body defeat sequences, with a grounded fallback for incompatible meshes. */
	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Animation")
	TObjectPtr<UAnimSequence> DefeatedAnimation;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Animation")
	TObjectPtr<UAnimSequence> AlternateDefeatedAnimation;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Animation")
	TSoftClassPtr<UAnimInstance> LocomotionPoseLayer;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Animation")
	bool bUsePlaceholderAnimations = true;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Animation")
	FRotator StaggerMeshTilt = FRotator(-8.0, 0.0, 11.0);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ShimmerInstance;

	TWeakObjectPtr<APawn> ChaseTarget;
	FVector HomeLocation = FVector::ZeroVector;
	FVector LastKnownTargetLocation = FVector::ZeroVector;
	FVector RequestedDestination = FVector::ZeroVector;
	FVector LastPathLocation = FVector::ZeroVector;
	FVector DefaultMeshLocation = FVector::ZeroVector;
	FTransform FallbackDefeatStart;
	FVector DefeatSlideStart = FVector::ZeroVector;
	FVector DefeatSlideDelta = FVector::ZeroVector;
	FVector HeavyImpactDirection = FVector::ZeroVector;
	FRotator DefaultMeshRotation = FRotator::ZeroRotator;
	FTimerHandle ThinkTimer;
	FTimerHandle CloakTimer;
	FTimerHandle DefeatPoseTimer;
	FTimerHandle CreatureStepTimer;
	FVector LastCreatureAudioLocation = FVector::ZeroVector;
	double CreatureStepTravel = 0.0;
	double NextCreatureStep = 0.0;
	double NextCreatureStagger = 0.0;
	float CreatureStepSpacing = 138.0f;
	bool bShortCreatureStep = false;
	EProject2090InfectedState State = EProject2090InfectedState::Idle;
	double WanderAfter = 0.0;
	double StaggerUntil = 0.0;
	double MobilityUntil = 0.0;
	double InteractionAt = 0.0;
	double NextInteraction = 0.0;
	double CloakReadyAt = 0.0;
	double RememberTargetUntil = 0.0;
	double NextPathRequest = 0.0;
	double NextStallCheck = 0.0;
	float DefeatFallTime = 0.0f;
	float DefeatSlideTime = 0.0f;
	float ActiveStaggerDuration = 0.3f;
	float ActiveStaggerScale = 1.0f;
	float InvisibilityBlend = 0.0f;
	bool bInvisible = false;
	bool bDirectChase = false;
	bool bInteractionPending = false;
	bool bStaggerLeanActive = false;
	bool bChaseAnimationMoving = false;
	bool bDefeatHandled = false;
	bool bFallbackDefeatActive = false;
	bool bSlidingOnDefeat = false;
	bool bHeavyArcadeImpact = false;
	bool bWasMobilityImpaired = false;
	bool bAlternateDefeat = false;
};
