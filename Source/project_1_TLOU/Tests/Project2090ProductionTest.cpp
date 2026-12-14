#if WITH_DEV_AUTOMATION_TESTS

#include "Components/SkeletalMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "NavMesh/RecastNavMesh.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Project2090HealthComponent.h"
#include "Project2090Mission.h"
#include "Tests/AutomationCommon.h"
#include "Project2090RenderSample.h"
#include "project_1_TLOUCharacter.h"
#include "project_1_TLOUPlayerController.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProject2090ProductionRoute, "Project2090.Production.Route",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

namespace
{
	constexpr const TCHAR* ProductionCity = TEXT("/Game/Project2090/Generated/Lvl_01_AbandonedCity_Playable");
	constexpr const TCHAR* ProductionDepths = TEXT("/Game/Project2090/Generated/Lvl_2090_Depths");

	bool HasQuantum(APawn* Pawn)
	{
		const auto* Player = Cast<Aproject_1_TLOUCharacter>(Pawn);
		const auto* Visual = Player ? Player->GetProtagonistVisual() : nullptr;
		const auto* Mesh = Visual ? Visual->GetSkeletalMeshAsset() : nullptr;
		return Mesh && Mesh->GetPathName() == TEXT("/Game/QuantumCharacter/Mesh/SKM_QuantumCharacter.SKM_QuantumCharacter")
			&& Visual->IsVisible() && !Player->GetMesh()->IsVisible() && Player->GetMesh()->GetAnimInstance()
			&& Visual->LeaderPoseComponent.Get() == Player->GetMesh();
	}

	bool CheckProductionPaths(UWorld* World, FAutomationTestBase& Test)
	{
		auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		auto* Mesh = Nav ? Cast<ARecastNavMesh>(Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate)) : nullptr;
		if (!Test.TestNotNull(TEXT("Existing city Recast navigation"), Mesh)) { return false; }
		APlayerStart* Start = nullptr;
		for (TActorIterator<APlayerStart> It(World); It; ++It)
		{
			if (It->ActorHasTag(TEXT("Project2090IntroStart"))) { Start = *It; break; }
		}
		if (!Test.TestNotNull(TEXT("Tagged city player start"), Start)) { return false; }
		TArray<FVector> Points{Start->GetActorLocation()};
		for (const TCHAR* Id : {TEXT("IntroCheckpoint"), TEXT("IntroDiscovery"), TEXT("IntroRelay"),
			TEXT("IntroEncounter"), TEXT("IntroEvacuation")})
		{
			AProject2090MissionZone* Zone = nullptr;
			for (TActorIterator<AProject2090MissionZone> It(World); It; ++It)
			{
				if (It->ObjectiveId == FName(Id)) { Zone = *It; break; }
			}
			if (!Test.TestNotNull(Id, Zone)) { return false; }
			Points.Add(Zone->GetActorLocation());
			if (Zone->ObjectiveId == TEXT("IntroEncounter"))
			{
				if (!Test.TestTrue(TEXT("City encounter has a spawn"), !Zone->Encounter.IsEmpty())) { return false; }
				for (const auto& Spawn : Zone->Encounter)
				{
					Points.Add(Zone->GetActorTransform().TransformPositionNoScale(Spawn.Offset));
				}
			}
		}
		FNavLocation Previous;
		for (int32 Index = 0; Index < Points.Num(); ++Index)
		{
			FNavLocation Projected;
			if (!Test.TestTrue(FString::Printf(TEXT("Walkable landmark %d at %s"), Index, *Points[Index].ToString()),
				Nav->ProjectPointToNavigation(Points[Index], Projected, FVector(85, 85, 165), Mesh))) { return false; }
			if (Index > 0)
			{
				const auto* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World, Previous.Location, Projected.Location, Mesh);
				if (!Test.TestTrue(FString::Printf(TEXT("Complete path to landmark %d"), Index),
					Path && Path->IsValid() && !Path->IsPartial())) { return false; }
			}
			Previous = Projected;
		}
		Test.AddInfo(FString::Printf(TEXT("Verified %d production city navigation landmarks."), Points.Num()));
		return true;
	}
}

bool FProject2090ProductionRoute::RunTest(const FString& Parameters)
{
	using EMenu = EProject2090Menu;
	using EChoice = EProject2090MenuChoice;
	FString Profile;
	if (!FParse::Param(FCommandLine::Get(), TEXT("Project2090ProductionCheck"))
		|| FParse::Param(FCommandLine::Get(), TEXT("Project2090UseIntroPreview"))
		|| !FParse::Value(FCommandLine::Get(), TEXT("UserDir="), Profile) || Profile.IsEmpty())
	{
		AddError(TEXT("Use -Project2090ProductionCheck and a disposable -UserDir= without preview mode."));
		return false;
	}
	UWorld* Menu = GEngine->GetCurrentPlayWorld();
	auto* Front = Menu ? Cast<Aproject_1_TLOUPlayerController>(Menu->GetFirstPlayerController()) : nullptr;
	if (!TestTrue(TEXT("Production starts on the main menu"), Front && Front->GetProjectMenu() == EMenu::Main
		&& Menu->GetPackage()->GetName() == TEXT("/Game/Project2090/Generated/Lvl_2090_MainMenu"))
		|| !TestTrue(TEXT("New Game accepted"), Front->ChooseMenuAction(EChoice::Play))) { return false; }

	enum class EStep { City, Street, Checkpoint, Retry, Discovery, Relay, Encounter, Evacuation, Descent, Depths };
	struct FRun
	{
		EStep Step = EStep::City;
		double Deadline = FPlatformTime::Seconds() + 180.;
		TWeakObjectPtr<APawn> Original;
		double StreetReady = 0.;
		uint64 FirstStreetFrame = 0;
		Project2090Test::FRenderSample Sample;
		bool bRequested = false;
	};
	const auto Run = MakeShared<FRun>();
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Run]
	{
		if (HasAnyErrors()) { return true; }
		UWorld* World = GEngine->GetCurrentPlayWorld();
		if (FPlatformTime::Seconds() > Run->Deadline)
		{
			AddError(FString::Printf(TEXT("Production route timed out in %s at step %d"), *GetNameSafe(World), int32(Run->Step)));
			return true;
		}
		auto* PC = World ? Cast<Aproject_1_TLOUPlayerController>(World->GetFirstPlayerController()) : nullptr;
		auto* Mode = World ? World->GetAuthGameMode<AProject2090IntroGameMode>() : nullptr;
		if (PC && PC->GetProjectMenu() == EMenu::ContentError)
		{
			AddError(TEXT("The city or underground character or objective binding failed."));
			return true;
		}
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Mode || !IsValid(Pawn)) { return false; }
		const auto Advance = [Run](EStep Step)
		{
			Run->Step = Step;
			Run->Deadline = FPlatformTime::Seconds() + (Step == EStep::Depths ? 180. : 20.);
		};
		const auto Visit = [&](const TCHAR* Id, EStep Next)
		{
			// The relay can advance synchronously in this same update.
			const auto* Zone = Mode->GetCurrentObjective();
			if (!TestTrue(Id, IsValid(Zone) && Zone->ObjectiveId == FName(Id))) { return; }
			Pawn->SetActorLocation(Zone->GetActorLocation() + FVector(0, 0, 100), false, nullptr, ETeleportType::TeleportPhysics);
			Advance(Next);
		};
		switch (Run->Step)
		{
		case EStep::City:
			if (!TestEqual(TEXT("New Game loaded production city"), World->GetPackage()->GetName(), FString(ProductionCity))) { return true; }
			if (PC->GetProjectMenu() != EMenu::Introduction) { return false; }
			if (!TestTrue(TEXT("Five city objectives and visible Quantum"), Mode->GetObjectiveCount() == 5 && HasQuantum(Pawn))
				|| !CheckProductionPaths(World, *this)) { return true; }
			TestTrue(TEXT("Begin city"), PC->ChooseMenuAction(EChoice::Continue));
			Advance(EStep::Street);
			Run->FirstStreetFrame = GFrameCounter;
			Run->StreetReady = FPlatformTime::Seconds() + 6.;
			Run->Deadline = Run->StreetReady + 90.;
			break;
		case EStep::Street:
			if (FParse::Param(FCommandLine::Get(), TEXT("ProductionCapture")))
			{
				// Cold shader creation can consume several seconds in just one frame.
				if (FPlatformTime::Seconds() < Run->StreetReady || GFrameCounter - Run->FirstStreetFrame < 180) { return false; }
				if (!Run->bRequested)
				{
					Run->bRequested = Run->Sample.Tick(*this, PC, TEXT("ProductionCity.png"));
					return false;
				}
				if (FScreenshotRequest::IsScreenshotRequested()) { return false; }
			}
			Visit(TEXT("IntroCheckpoint"), EStep::Checkpoint);
			break;
		case EStep::Checkpoint:
		{
			if (Mode->GetCompletedObjectives() != 1) { return false; }
			const auto* Save = UProject2090Progress::Read();
			if (!TestTrue(TEXT("City checkpoint saved"), Save && Save->Map == FName(ProductionCity)
				&& Save->Checkpoint == TEXT("IntroCheckpoint"))) { return true; }
			Run->Original = Pawn;
			Mode->RequestRestart(true);
			Advance(EStep::Retry);
			break;
		}
		case EStep::Retry:
			if (Run->Original.Get() == Pawn) { return false; }
			TestTrue(TEXT("Retry preserves Quantum and progress"), HasQuantum(Pawn) && Mode->GetCompletedObjectives() == 1);
			Visit(TEXT("IntroDiscovery"), EStep::Discovery);
			break;
		case EStep::Discovery:
			if (Mode->GetCompletedObjectives() != 2) { return false; }
			Visit(TEXT("IntroRelay"), EStep::Relay);
			break;
		case EStep::Relay:
			if (!TestTrue(TEXT("Use relay"), Mode->TryInteract(Pawn))) { return true; }
			Visit(TEXT("IntroEncounter"), EStep::Encounter);
			break;
		case EStep::Encounter:
			for (TActorIterator<AProject2090Infected> It(World); It; ++It)
			{
				if (It->GetHealthComponent()->IsAlive()) { UGameplayStatics::ApplyDamage(*It, 1000.f, PC, Pawn, nullptr); }
			}
			if (Mode->GetCompletedObjectives() == 4) { Advance(EStep::Evacuation); }
			break;
		case EStep::Evacuation:
			Visit(TEXT("IntroEvacuation"), EStep::Descent);
			break;
		case EStep::Descent:
			if (PC->GetProjectMenu() != EMenu::Descent) { return false; }
			TestTrue(TEXT("City complete, enter metro"), Mode->GetCompletedObjectives() == 5 && PC->ChooseMenuAction(EChoice::Continue));
			Advance(EStep::Depths);
			break;
		case EStep::Depths:
		{
			if (!Mode->IsA<AProject2090DepthsGameMode>() || PC->GetProjectMenu() != EMenu::Introduction) { return false; }
			const auto* Zone = Mode->GetCurrentObjective();
			TestEqual(TEXT("Travel reached Depths"), World->GetPackage()->GetName(), FString(ProductionDepths));
			TestTrue(TEXT("Quantum, mask and seven objectives in Depths"), HasQuantum(Pawn) && Mode->GetObjectiveCount() == 7
				&& Zone && Zone->ObjectiveId == TEXT("DepthMask") && UGameplayStatics::HasOption(Mode->OptionsString, TEXT("Campaign2090")));
			return true;
		}
		}
		return HasAnyErrors();
	}));
	return true;
}

#endif
