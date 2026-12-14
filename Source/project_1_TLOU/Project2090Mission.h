#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SaveGame.h"
#include "Project2090Infected.h"
#include "TimerManager.h"
#include "project_1_TLOUGameMode.h"
#include "Project2090Audio.h"
#include "Project2090Mission.generated.h"

class AProject2090MissionZone;
class UBoxComponent;
class UTextRenderComponent;
class USoundBase;
class UAudioComponent;

UENUM(BlueprintType)
enum class EProject2090MissionState : uint8
{
	Active,
	Victory,
	Defeat
};

UENUM(BlueprintType)
enum class EProject2090ObjectiveType : uint8
{
	ReachZone,
	ClearEncounter,
	Blueprint,
	Interact
};

USTRUCT(BlueprintType)
struct FProject2090EncounterSpawn
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter")
	EProject2090InfectionStage Stage = EProject2090InfectionStage::Stage1;

	/** Position at floor level relative to the zone actor, independent of the trigger size. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Encounter")
	FVector Offset = FVector(400, 0, 0);
};

/** Only trusted map and checkpoint IDs are resolved, never a serialized transform. */
UCLASS()
class UProject2090Progress : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY(SaveGame)
	int32 Version = 1;

	UPROPERTY(SaveGame)
	FName Map;

	UPROPERTY(SaveGame)
	FName Checkpoint;

	UPROPERTY(SaveGame)
	bool bFinished = false;

	static UProject2090Progress* Read();
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FProject2090MissionUpdated);

UCLASS(Blueprintable)
class PROJECT_1_TLOU_API AProject2090MissionGameMode : public Aproject_1_TLOUGameMode
{
	GENERATED_BODY()

public:
	AProject2090MissionGameMode();
	virtual void StartPlay() override;

	UFUNCTION(BlueprintPure, Category="Mission")
	EProject2090MissionState GetMissionState() const { return MissionState; }

	UFUNCTION(BlueprintPure, Category="Mission")
	AProject2090MissionZone* GetCurrentObjective() const;

	UFUNCTION(BlueprintPure, Category="Mission")
	int32 GetCompletedObjectives() const { return CompletedObjectives; }

	UFUNCTION(BlueprintPure, Category="Mission")
	int32 GetObjectiveCount() const { return Objectives.Num(); }

	UFUNCTION(BlueprintCallable, Category="Mission")
	bool CompleteObjective(FName ObjectiveId);

	UFUNCTION(BlueprintCallable, Category="Mission")
	void RequestRestart(bool bAllowActive = false);

	UFUNCTION(BlueprintCallable, Category="Mission")
	bool TryInteract(APawn* Player);

	UPROPERTY(BlueprintAssignable, Category="Mission")
	FProject2090MissionUpdated OnMissionUpdated;

protected:
	virtual void OnRouteAdvanced(const AProject2090MissionZone& Zone) {}
	virtual void OnRouteRestored() {}
	void WriteProgress(FName Checkpoint, bool bFinished = false);
	virtual void FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation) override;

private:
	UFUNCTION()
	void HandlePlayerDefeat();

	void FinishMission(EProject2090MissionState Result);
	void RestartFromCheckpoint();
	void CheckActiveOverlap();
	void RestoreProgress();
	bool bCampaignSave = false;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AProject2090MissionZone>> Objectives;

	EProject2090MissionState MissionState = EProject2090MissionState::Active;
	FTransform StartTransform;
	FTransform CheckpointTransform;
	int32 CompletedObjectives = 0;
	int32 CheckpointProgress = 0;
	bool bRecordedStart = false;
	bool bRestartPending = false;

protected:
	bool bContentError = false;
};

UCLASS()
class PROJECT_1_TLOU_API AProject2090IntroGameMode : public AProject2090MissionGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Mission|Audio")
	TObjectPtr<USoundBase> AmbientLoop;

	UPROPERTY(EditDefaultsOnly, Category="Mission|Audio")
	bool bUseUndergroundAmbience = false;

	UPROPERTY(EditDefaultsOnly, Category="Mission|Audio")
	FProject2090AudioPlayback AtmosphereAudio;

	UPROPERTY(EditDefaultsOnly, Category="Mission|Audio", meta=(ClampMin="1", Units="s"))
	FVector2D CreakInterval = FVector2D(11.0, 29.0);

	void RefreshAtmosphereVolume();
	FString ChapterName() const;
	FString RouteHint() const;
	bool IsFinalChapter() const;
	virtual void OnRouteAdvanced(const AProject2090MissionZone& Zone) override;

	const UAudioComponent* GetAmbienceComponent() const { return Ambience; }

protected:
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void EndPlay(EEndPlayReason::Type Reason) override;

private:
	void ScheduleCreak();
	void PlayCreak();

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Ambience;

	FTimerHandle CreakTimer;
	bool bAlternateCreak = false;
};

UCLASS()
class PROJECT_1_TLOU_API AProject2090DepthsGameMode : public AProject2090IntroGameMode
{
	GENERATED_BODY()

public:
	virtual void StartPlay() override;

	UFUNCTION(BlueprintPure, Category="Mission")
	float GetContamination() const { return Contamination; }

	UFUNCTION(BlueprintPure, Category="Mission")
	bool IsInMist() const;

protected:
	virtual void OnRouteRestored() override { Contamination = 0; }
	virtual void OnRouteAdvanced(const AProject2090MissionZone& Zone) override;

private:
	void UpdateMist();
	float Contamination = 0;
	FTimerHandle MistTimer;
};

/** Placeable objective trigger with optional encounter and checkpoint settings. */
UCLASS(Blueprintable)
class PROJECT_1_TLOU_API AProject2090MissionZone : public AActor
{
	GENERATED_BODY()

public:
	AProject2090MissionZone();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective")
	FName ObjectiveId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective")
	int32 Order = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective")
	FText ObjectiveText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective")
	EProject2090ObjectiveType Type = EProject2090ObjectiveType::ReachZone;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective")
	bool bCheckpoint = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective")
	FText InteractionPrompt;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective", meta=(ClampMin="1"))
	float InteractionRadius = 175.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective|Audio")
	TObjectPtr<USoundBase> ObjectiveSound;

	/** Player capsule center, relative to the zone actor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Objective", meta=(EditCondition="bCheckpoint"))
	FVector CheckpointOffset = FVector(0, 0, 100);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Encounter", meta=(EditCondition="Type == EProject2090ObjectiveType::ClearEncounter"))
	TArray<FProject2090EncounterSpawn> Encounter;

	UFUNCTION(BlueprintPure, Category="Encounter")
	int32 GetDefeatedCount() const { return DefeatedCount; }

	UFUNCTION(BlueprintPure, Category="Encounter")
	int32 GetEncounterCount() const { return Encounter.Num(); }

	FTransform GetCheckpointTransform() const;
	bool CanInteract(const APawn* Player) const;
	void SetTriggerExtent(const FVector& Extent);
	void ResetForRestart(bool bCompleted);
	void CheckPlayerInside();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type Reason) override;

private:
	UFUNCTION()
	void BeginObjectiveOverlap(UPrimitiveComponent* Component, AActor* OtherActor, UPrimitiveComponent* OtherComponent,
		int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);

	UFUNCTION()
	void HandleEncounterDefeat(AProject2090Infected* Infected);

	UFUNCTION()
	void RefreshObjectiveLabel();

	void TrySpawnEncounter();

	UPROPERTY(VisibleAnywhere, Category="Objective")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(VisibleAnywhere, Category="Objective")
	TObjectPtr<UTextRenderComponent> Label;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AProject2090Infected>> SpawnedEnemies;

	FTimerHandle SpawnRetry;
	int32 NextSpawn = 0;
	int32 DefeatedCount = 0;
	bool bActivated = false;
};
