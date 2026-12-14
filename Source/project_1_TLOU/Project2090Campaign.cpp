#include "Project2090Mission.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "Project2090HealthComponent.h"
#include "project_1_TLOUCharacter.h"
#include "project_1_TLOUPlayerController.h"

namespace
{
	const TCHAR* ProgressSlot()
	{
		// Keep automation and forced preview saves separate even if launched from the editor.
		return FParse::Param(FCommandLine::Get(), TEXT("Project2090UseIntroPreview"))
			? TEXT("Project2090Preview_v1") : TEXT("Project2090Route_v1");
	}

	FName CurrentRouteMap(const UObject* Context)
	{
		return FName(*(FString(TEXT("/Game/Project2090/Generated/")) + UGameplayStatics::GetCurrentLevelName(Context)));
	}
}

UProject2090Progress* UProject2090Progress::Read()
{
	if (!UGameplayStatics::DoesSaveGameExist(ProgressSlot(), 0)) { return nullptr; }
	auto* Save = Cast<UProject2090Progress>(UGameplayStatics::LoadGameFromSlot(ProgressSlot(), 0));
	if (!Save || Save->Version != 1 || Save->bFinished) { return nullptr; }
	const bool bKnown = Save->Map == TEXT("/Game/Project2090/Generated/Lvl_2090_Intro")
		|| Save->Map == TEXT("/Game/Project2090/Generated/Lvl_01_AbandonedCity_Playable")
		|| Save->Map == TEXT("/Game/Project2090/Generated/Lvl_2090_Depths");
	return bKnown && FPackageName::DoesPackageExist(Save->Map.ToString()) ? Save : nullptr;
}

void AProject2090MissionGameMode::WriteProgress(FName Checkpoint, bool bFinished)
{
	// Direct map tests and ordinary editor previews must never replace a campaign slot.
	if (!bCampaignSave) { return; }
	auto* Save = NewObject<UProject2090Progress>();
	Save->Map = CurrentRouteMap(this);
	Save->Checkpoint = Checkpoint;
	Save->bFinished = bFinished;
	if (!UGameplayStatics::SaveGameToSlot(Save, ProgressSlot(), 0))
	{
		UE_LOG(LogTemp, Warning, TEXT("Project 2090 could not persist progress. Session checkpoints remain available."));
	}
}

void AProject2090MissionGameMode::RestoreProgress()
{
	const auto* Save = UProject2090Progress::Read();
	if (!Save || Save->Map != CurrentRouteMap(this) || Save->Checkpoint.IsNone()) { return; }
	for (int32 Index = 0; Index + 1 < Objectives.Num(); ++Index)
	{
		const auto* Zone = Objectives[Index].Get();
		if (Zone->bCheckpoint && Zone->ObjectiveId == Save->Checkpoint)
		{
			CheckpointProgress = Index + 1;
			CheckpointTransform = Zone->GetCheckpointTransform();
			RestartFromCheckpoint();
			return;
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("Stale checkpoint. Starting this chapter from the entrance."));
}

bool AProject2090IntroGameMode::IsFinalChapter() const
{
	return IsA<AProject2090DepthsGameMode>() && GetCompletedObjectives() >= 4;
}

FString AProject2090IntroGameMode::ChapterName() const
{
	if (!IsA<AProject2090DepthsGameMode>()) { return TEXT("01   The Forgotten City"); }
	return IsFinalChapter() ? TEXT("03   The Last Signal") : TEXT("02   Beneath the Surface");
}

FString AProject2090IntroGameMode::RouteHint() const
{
	if (!IsA<AProject2090DepthsGameMode>())
	{
		if (GetCompletedObjectives() >= 3) { return TEXT("Relay reply   /   Follow the metro signs to the archive."); }
		if (GetCompletedObjectives() == 1) { return TEXT("Checkpoint   /   The last train left in 2026."); }
		return {};
	}
	switch (GetCompletedObjectives())
	{
	case 0: return TEXT("Supply locker   /   Take the mask before entering the mist.");
	case 1: return TEXT("Mask online   /   Checkpoint reached. Find the switch bay.");
	case 2: return TEXT("Power restored   /   Step out of the mist to clear the meter.");
	case 3: return TEXT("Platform clear   /   The service lift has a spare filter.");
	case 4: return TEXT("Filter replaced   /   Checkpoint reached. Follow the cold lights.");
	case 5: return TEXT("Archive   /   One colony stopped growing. The record survived.");
	case 6: return TEXT("Link open   /   Send the log to the evacuation network.");
	default: return {};
	}
}

void AProject2090IntroGameMode::OnRouteAdvanced(const AProject2090MissionZone& Zone)
{
	if (GetMissionState() == EProject2090MissionState::Victory)
	{
		const bool bFinal = IsA<AProject2090DepthsGameMode>();
		if (bFinal) { WriteProgress(NAME_None, true); }
		if (auto* PC = Cast<Aproject_1_TLOUPlayerController>(GetWorld()->GetFirstPlayerController()))
		{
			PC->ShowChapterResult(bFinal);
		}
	}
}

void AProject2090DepthsGameMode::StartPlay()
{
	bUseUndergroundAmbience = true;
	Super::StartPlay();
	GetWorldTimerManager().SetTimer(MistTimer, this, &AProject2090DepthsGameMode::UpdateMist, 0.25f, true);
}

void AProject2090DepthsGameMode::OnRouteAdvanced(const AProject2090MissionZone& Zone)
{
	Super::OnRouteAdvanced(Zone);
	if (Zone.bCheckpoint)
	{
		Contamination = 0;
		if (auto* Player = Cast<Aproject_1_TLOUCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			Player->GetHealthComponent()->Heal(Player->GetHealthComponent()->GetMaxHealth());
		}
	}
	if (Zone.ObjectiveId == TEXT("DepthLift"))
	{
		if (auto* PC = Cast<Aproject_1_TLOUPlayerController>(GetWorld()->GetFirstPlayerController()))
		{
			Project2090Audio::UI(this, TEXT("UI_Transition"));
			PC->ShowIntroduction();
		}
	}
}

bool AProject2090DepthsGameMode::IsInMist() const
{
	const APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Pawn) { return false; }
	const double X = Pawn->GetActorLocation().X;
	return (X >= 3600 && X <= 6100) || (X >= 8950 && X <= 10750);
}

void AProject2090DepthsGameMode::UpdateMist()
{
	if (GetMissionState() != EProject2090MissionState::Active) { return; }
	const float Gain = GetCompletedObjectives() > 0 ? 0.9f : 3.f;
	Contamination = FMath::Clamp(Contamination + (IsInMist() ? Gain : -2.5f), 0.f, 100.f);
	if (Contamination >= 100)
	{
		if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
		{
			UGameplayStatics::ApplyDamage(Pawn, 2.f, nullptr, this, nullptr);
		}
	}
}
