#include "Project2090Mission.h"
#include "Project2090Scenery.h"
#include "Project2090Route.h"
#include "Components/SkeletalMeshComponent.h"
#include "Misc/PackageName.h"
#include "Sound/SoundBase.h"

#include "Components/BoxComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Project2090HealthComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "project_1_TLOUCharacter.h"
#include "project_1_TLOUPlayerController.h"

void AProject2090IntroGameMode::StartPlay()
{
	Super::StartPlay();
	if (bContentError)
	{
		if (auto* PC = Cast<Aproject_1_TLOUPlayerController>(GetWorld()->GetFirstPlayerController()))
		{
			PC->ShowContentError();
		}
		return;
	}
	FProject2090Scenery(*GetWorld()).Build(IsA<AProject2090DepthsGameMode>());
	USoundBase* Bed = AmbientLoop ? AmbientLoop.Get() : Project2090Audio::Sound(
		bUseUndergroundAmbience ? TEXT("Bed_Underground") : TEXT("Bed_City"));
	if (Bed)
	{
		Ambience = UGameplayStatics::CreateSound2D(this, Bed, 1.0f, 1.0f, 0.0f, nullptr, false, false);
		if (Ambience)
		{
			Ambience->bIsUISound = false;
			RefreshAtmosphereVolume();
			Ambience->FadeIn(1.65f, 1.f);
		}
	}
	ScheduleCreak();
	if (auto* Controller = Cast<Aproject_1_TLOUPlayerController>(GetWorld()->GetFirstPlayerController()))
	{
		Controller->ShowIntroduction();
	}
}

void AProject2090IntroGameMode::RefreshAtmosphereVolume()
{
	if (Ambience)
	{
		Ambience->SetVolumeMultiplier(AtmosphereAudio.Volume * Project2090Audio::EnvironmentGain(Ambience->Sound));
	}
}

void AProject2090IntroGameMode::ScheduleCreak()
{
	const float Delay = FMath::FRandRange(FMath::Max(1.0, CreakInterval.GetMin()),
		FMath::Max(1.0, CreakInterval.GetMax()));
	GetWorldTimerManager().SetTimer(CreakTimer, this, &AProject2090IntroGameMode::PlayCreak, Delay, false);
}

void AProject2090IntroGameMode::PlayCreak()
{
	if (const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		const double Angle = FMath::FRandRange(-UE_PI, UE_PI);
		const FVector Offset = FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.1) * FMath::FRandRange(480.0, 1150.0);
		bAlternateCreak = !bAlternateCreak;
		Project2090Audio::At(this, Project2090Audio::Sound(bAlternateCreak ? TEXT("World_CreakA") : TEXT("World_CreakB")),
			Pawn->GetActorLocation() + Offset, AtmosphereAudio.Volume, AtmosphereAudio.RandomPitch());
	}
	ScheduleCreak();
}

void AProject2090IntroGameMode::EndPlay(EEndPlayReason::Type Reason)
{
	GetWorldTimerManager().ClearTimer(CreakTimer);
	if (Ambience)
	{
		Ambience->Stop();
		Ambience->DestroyComponent();
	}
	Super::EndPlay(Reason);
}

AActor* AProject2090IntroGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	for (TActorIterator<APlayerStart> Start(GetWorld()); Start; ++Start)
	{
		if (Start->ActorHasTag(TEXT("Project2090IntroStart")))
		{
			return *Start;
		}
	}
	return Super::ChoosePlayerStart_Implementation(Player);
}

AProject2090MissionGameMode::AProject2090MissionGameMode()
{
	static ConstructorHelpers::FClassFinder<APawn> Pawn(
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	static ConstructorHelpers::FClassFinder<APlayerController> Controller(
		TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonPlayerController"));
	DefaultPawnClass = Pawn.Class;
	PlayerControllerClass = Controller.Class;
}

void AProject2090MissionGameMode::StartPlay()
{
	TSet<FName> ObjectiveIds;
	for (TActorIterator<AProject2090MissionZone> Zone(GetWorld()); Zone; ++Zone)
	{
		if (Zone->ObjectiveId.IsNone() || ObjectiveIds.Contains(Zone->ObjectiveId))
		{
			UE_LOG(LogTemp, Warning, TEXT("Mission zone %s needs a unique objective ID."), *Zone->GetName());
			continue;
		}
		ObjectiveIds.Add(Zone->ObjectiveId);
		Objectives.Add(*Zone);
	}
	Objectives.Sort([](const AProject2090MissionZone& A, const AProject2090MissionZone& B)
	{
		return A.Order == B.Order ? A.ObjectiveId.LexicalLess(B.ObjectiveId) : A.Order < B.Order;
	});
	Super::StartPlay();
	if (IsA<AProject2090IntroGameMode>() && !Project2090Route::IsPreview())
	{
		const auto* Pawn = Cast<Aproject_1_TLOUCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		const auto* Hero = Pawn ? Pawn->GetProtagonistVisual() : nullptr;
		const bool bDepths = IsA<AProject2090DepthsGameMode>();
		if (!Hero || !Hero->GetSkeletalMeshAsset() || !Hero->IsVisible() || !Pawn->GetMesh()->GetAnimInstance()
			|| Hero->LeaderPoseComponent.Get() != Pawn->GetMesh() || Objectives.Num() != (bDepths ? 7 : 5))
		{
			bContentError = true;
			UE_LOG(LogTemp, Error, TEXT("Campaign binding failed in %s. Check Quantum and %d objective actors. Progress preserved."),
				*GetWorld()->GetMapName(), bDepths ? 7 : 5);
			return;
		}
		UE_LOG(LogTemp, Display, TEXT("Production route %s ready with visible Quantum and %d objectives."),
			*GetWorld()->GetMapName(), Objectives.Num());
	}
	bCampaignSave = IsA<AProject2090IntroGameMode>() && UGameplayStatics::HasOption(OptionsString, TEXT("Campaign2090"));
	if (bCampaignSave && UGameplayStatics::HasOption(OptionsString, TEXT("Resume2090")))
	{
		RestoreProgress();
	}
	else if (bCampaignSave)
	{
		WriteProgress(NAME_None);
	}
	GetWorldTimerManager().SetTimerForNextTick(this, &AProject2090MissionGameMode::CheckActiveOverlap);
}

void AProject2090MissionGameMode::FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation)
{
	Super::FinishRestartPlayer(NewPlayer, StartRotation);
	if (Aproject_1_TLOUCharacter* Pawn = Cast<Aproject_1_TLOUCharacter>(NewPlayer->GetPawn()))
	{
		if (!bRecordedStart)
		{
			StartTransform = FTransform(Pawn->GetActorRotation(), Pawn->GetActorLocation());
			bRecordedStart = true;
		}
		Pawn->GetHealthComponent()->OnHealthDepleted.AddUniqueDynamic(this, &AProject2090MissionGameMode::HandlePlayerDefeat);
	}
}

AProject2090MissionZone* AProject2090MissionGameMode::GetCurrentObjective() const
{
	return MissionState == EProject2090MissionState::Active && Objectives.IsValidIndex(CompletedObjectives)
		? Objectives[CompletedObjectives].Get() : nullptr;
}

bool AProject2090MissionGameMode::CompleteObjective(FName ObjectiveId)
{
	const AProject2090MissionZone* Objective = GetCurrentObjective();
	if (bRestartPending || !Objective || Objective->ObjectiveId != ObjectiveId)
	{
		return false;
	}
	++CompletedObjectives;
	if (Objective->ObjectiveSound)
	{
		Project2090Audio::At(this, Objective->ObjectiveSound, Objective->GetActorLocation());
	}
	else if (CompletedObjectives < Objectives.Num())
	{
		const TCHAR* Cue = Objective->bCheckpoint ? TEXT("UI_Checkpoint")
			: Objective->Type == EProject2090ObjectiveType::Interact ? TEXT("UI_Relay") : TEXT("UI_Objective");
		Project2090Audio::UI(this, Cue);
	}
	if (Objective->bCheckpoint)
	{
		CheckpointProgress = CompletedObjectives;
		CheckpointTransform = Objective->GetCheckpointTransform();
		WriteProgress(ObjectiveId);
	}
	if (CompletedObjectives == Objectives.Num())
	{
		FinishMission(EProject2090MissionState::Victory);
	}
	else
	{
		OnMissionUpdated.Broadcast();
		GetWorldTimerManager().SetTimerForNextTick(this, &AProject2090MissionGameMode::CheckActiveOverlap);
	}
	OnRouteAdvanced(*Objective);
	return true;
}

void AProject2090MissionGameMode::HandlePlayerDefeat()
{
	FinishMission(EProject2090MissionState::Defeat);
}

void AProject2090MissionGameMode::FinishMission(EProject2090MissionState Result)
{
	if (MissionState == EProject2090MissionState::Active)
	{
		MissionState = Result;
		Project2090Audio::UI(this, Result == EProject2090MissionState::Victory ? TEXT("UI_MissionComplete") : TEXT("UI_MissionDefeat"));
		if (APlayerController* Controller = GetWorld()->GetFirstPlayerController())
		{
			Controller->SetIgnoreMoveInput(true);
			if (Aproject_1_TLOUCharacter* Pawn = Cast<Aproject_1_TLOUCharacter>(Controller->GetPawn()))
			{
				Pawn->GetCombatComponent()->StopActions();
			}
		}
		OnMissionUpdated.Broadcast();
	}
}

bool AProject2090MissionGameMode::TryInteract(APawn* Player)
{
	const AProject2090MissionZone* Objective = GetCurrentObjective();
	return Objective && Objective->CanInteract(Player) && CompleteObjective(Objective->ObjectiveId);
}

void AProject2090MissionGameMode::RequestRestart(bool bAllowActive)
{
	if (!bRestartPending && (bAllowActive || MissionState != EProject2090MissionState::Active))
	{
		bRestartPending = true;
		GetWorldTimerManager().SetTimerForNextTick(this, &AProject2090MissionGameMode::RestartFromCheckpoint);
	}
}

void AProject2090MissionGameMode::RestartFromCheckpoint()
{
	bRestartPending = false;
	APlayerController* Controller = GetWorld()->GetFirstPlayerController();
	if (!Controller)
	{
		return;
	}
	if (MissionState == EProject2090MissionState::Victory)
	{
		CheckpointProgress = 0;
	}
	CompletedObjectives = CheckpointProgress;
	OnRouteRestored();
	for (int32 Index = 0; Index < Objectives.Num(); ++Index)
	{
		if (IsValid(Objectives[Index]))
		{
			Objectives[Index]->ResetForRestart(Index < CheckpointProgress);
		}
	}
	if (APawn* PreviousPawn = Controller->GetPawn())
	{
		Controller->UnPossess();
		PreviousPawn->Destroy();
	}
	RestartPlayerAtTransform(Controller, CheckpointProgress > 0 ? CheckpointTransform : StartTransform);
	if (!Controller->GetPawn())
	{
		RestartPlayer(Controller);
	}
	if (Controller->GetPawn())
	{
		if (MissionState != EProject2090MissionState::Active)
		{
			Controller->SetIgnoreMoveInput(false);
		}
		MissionState = EProject2090MissionState::Active;
	}
	OnMissionUpdated.Broadcast();
	GetWorldTimerManager().SetTimerForNextTick(this, &AProject2090MissionGameMode::CheckActiveOverlap);
}

void AProject2090MissionGameMode::CheckActiveOverlap()
{
	if (auto* Zone = GetCurrentObjective())
	{
		Zone->CheckPlayerInside();
	}
}

void AProject2090MissionZone::CheckPlayerInside()
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (Player && Trigger->IsOverlappingActor(Player))
	{
		BeginObjectiveOverlap(Trigger, Player, nullptr, 0, false, FHitResult());
	}
}

AProject2090MissionZone::AProject2090MissionZone()
{
	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("ObjectiveTrigger"));
	SetRootComponent(Trigger);
	Trigger->InitBoxExtent(FVector(125, 200, 120));
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Trigger->SetCanEverAffectNavigation(false);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ObjectiveLabel"));
	Label->SetupAttachment(Trigger);
	Label->SetRelativeLocation(FVector(0, 0, 105));
	Label->SetRelativeRotation(FRotator(0, 180, 0));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(32.0f);
	Label->SetTextRenderColor(FColor(170, 235, 223));
}

void AProject2090MissionZone::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Label->SetText(ObjectiveText);
}

void AProject2090MissionZone::BeginPlay()
{
	Super::BeginPlay();
	Trigger->OnComponentBeginOverlap.AddDynamic(this, &AProject2090MissionZone::BeginObjectiveOverlap);
	if (AProject2090MissionGameMode* Mission = GetWorld()->GetAuthGameMode<AProject2090MissionGameMode>())
	{
		Mission->OnMissionUpdated.AddDynamic(this, &AProject2090MissionZone::RefreshObjectiveLabel);
		RefreshObjectiveLabel();
	}
}

void AProject2090MissionZone::RefreshObjectiveLabel()
{
	const AProject2090MissionGameMode* Mission = GetWorld()->GetAuthGameMode<AProject2090MissionGameMode>();
	Label->SetVisibility(Mission && !Mission->IsA<AProject2090IntroGameMode>() && Mission->GetCurrentObjective() == this);
}

void AProject2090MissionZone::EndPlay(EEndPlayReason::Type Reason)
{
	GetWorldTimerManager().ClearTimer(SpawnRetry);
	Super::EndPlay(Reason);
}

void AProject2090MissionZone::SetTriggerExtent(const FVector& Extent)
{
	Trigger->SetBoxExtent(Extent);
}

FTransform AProject2090MissionZone::GetCheckpointTransform() const
{
	return FTransform(GetActorRotation(), GetActorTransform().TransformPositionNoScale(CheckpointOffset));
}

bool AProject2090MissionZone::CanInteract(const APawn* Player) const
{
	return Type == EProject2090ObjectiveType::Interact && IsValid(Player)
		&& GetWorld()->GetFirstPlayerController() && Player == GetWorld()->GetFirstPlayerController()->GetPawn()
		&& FVector::DistSquared(Player->GetActorLocation(), GetActorLocation() + FVector(0, 0, 90))
			<= FMath::Square(InteractionRadius);
}

void AProject2090MissionZone::BeginObjectiveOverlap(UPrimitiveComponent* Component, AActor* OtherActor,
	UPrimitiveComponent* OtherComponent, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep)
{
	AProject2090MissionGameMode* Mission = GetWorld()->GetAuthGameMode<AProject2090MissionGameMode>();
	if (bActivated || !Mission || Mission->GetCurrentObjective() != this || OtherActor != UGameplayStatics::GetPlayerPawn(this, 0))
	{
		return;
	}
	if (Type == EProject2090ObjectiveType::ReachZone)
	{
		bActivated = Mission->CompleteObjective(ObjectiveId);
	}
	else if (Type == EProject2090ObjectiveType::ClearEncounter)
	{
		bActivated = true;
		TrySpawnEncounter();
	}
}

void AProject2090MissionZone::TrySpawnEncounter()
{
	AProject2090MissionGameMode* Mission = GetWorld()->GetAuthGameMode<AProject2090MissionGameMode>();
	if (!Mission || Mission->GetCurrentObjective() != this)
	{
		GetWorldTimerManager().ClearTimer(SpawnRetry);
		return;
	}
	const auto* Defaults = GetDefault<AProject2090Infected>();
	const double CapsuleHeight = Defaults->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	while (Encounter.IsValidIndex(NextSpawn))
	{
		const FProject2090EncounterSpawn& Spawn = Encounter[NextSpawn];
		const FVector Location = GetActorTransform().TransformPositionNoScale(Spawn.Offset) + FVector(0, 0, CapsuleHeight + 2.0);
		AProject2090Infected* Enemy = AProject2090Infected::SpawnInfected(this, Spawn.Stage,
			FTransform(GetActorRotation(), Location));
		if (!Enemy)
		{
			if (!GetWorldTimerManager().IsTimerActive(SpawnRetry))
			{
				UE_LOG(LogTemp, Warning, TEXT("Encounter %s is waiting for an open spawn point."), *GetName());
				GetWorldTimerManager().SetTimer(SpawnRetry, this, &AProject2090MissionZone::TrySpawnEncounter, 1.0f, true);
			}
			return;
		}
		SpawnedEnemies.Add(Enemy);
		Enemy->OnDefeated.AddDynamic(this, &AProject2090MissionZone::HandleEncounterDefeat);
		Enemy->AlertTo(UGameplayStatics::GetPlayerPawn(this, 0));
		++NextSpawn;
	}
	GetWorldTimerManager().ClearTimer(SpawnRetry);
	if (DefeatedCount == Encounter.Num())
	{
		Mission->CompleteObjective(ObjectiveId);
	}
}

void AProject2090MissionZone::HandleEncounterDefeat(AProject2090Infected* Infected)
{
	Infected->OnDefeated.RemoveDynamic(this, &AProject2090MissionZone::HandleEncounterDefeat);
	++DefeatedCount;
	if (AProject2090MissionGameMode* Mission = GetWorld()->GetAuthGameMode<AProject2090MissionGameMode>())
	{
		if (DefeatedCount == Encounter.Num())
		{
			Mission->CompleteObjective(ObjectiveId);
		}
		else
		{
			Mission->OnMissionUpdated.Broadcast();
		}
	}
}

void AProject2090MissionZone::ResetForRestart(bool bCompleted)
{
	GetWorldTimerManager().ClearTimer(SpawnRetry);
	for (AProject2090Infected* Enemy : SpawnedEnemies)
	{
		if (IsValid(Enemy))
		{
			Enemy->OnDefeated.RemoveDynamic(this, &AProject2090MissionZone::HandleEncounterDefeat);
			Enemy->Destroy();
		}
	}
	SpawnedEnemies.Reset();
	NextSpawn = 0;
	DefeatedCount = 0;
	bActivated = bCompleted;
}
