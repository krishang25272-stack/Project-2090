#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Project2090RenderSample.h"
#include "EngineUtils.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Project2090HealthComponent.h"
#include "Project2090Mission.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"
#include "project_1_TLOUCharacter.h"
#include "project_1_TLOUPlayerController.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProject2090CampaignTest, "Project2090.Campaign.Depths",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FProject2090CampaignTest::RunTest(const FString& Parameters)
{
	using EMenu = EProject2090Menu;
	using EChoice = EProject2090MenuChoice;
	using EState = EProject2090MissionState;
	UWorld* World = GEngine->GetCurrentPlayWorld();
	const TWeakObjectPtr<AProject2090DepthsGameMode> Mission = World ? World->GetAuthGameMode<AProject2090DepthsGameMode>() : nullptr;
	const TWeakObjectPtr<Aproject_1_TLOUPlayerController> Controller = World
		? Cast<Aproject_1_TLOUPlayerController>(World->GetFirstPlayerController()) : nullptr;
	if (!TestTrue(TEXT("Start on Lvl_2090_Depths with a possessed pawn"),
		Mission.IsValid() && Controller.IsValid() && IsValid(Controller->GetPawn())))
	{
		return false;
	}
	const bool bCheckSlot = UGameplayStatics::HasOption(Mission->OptionsString, TEXT("Campaign2090"));
	const bool bProductionCheck = FParse::Param(FCommandLine::Get(), TEXT("Project2090ProductionCheck"));
	TestEqual(TEXT("Depths opens on the briefing"), Controller->GetProjectMenu(), EMenu::Introduction);
	TestEqual(TEXT("The connected chapters have seven objectives"), Mission->GetObjectiveCount(), 7);
	TestTrue(TEXT("Start underground"), Controller->ChooseMenuAction(EChoice::Continue));

	// The pawn changes on retry. Resolve it for each command and never retain world actors across travel.
	const auto Step = [=, this](float Delay, TFunction<void()> Check)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(Delay));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]
		{
			if (!HasAnyErrors() && TestTrue(TEXT("Campaign world is still active"),
				Mission.IsValid() && Controller.IsValid() && IsValid(Controller->GetPawn())))
			{
				if (bProductionCheck)
				{
					const auto* Player = Cast<Aproject_1_TLOUCharacter>(Controller->GetPawn());
					const auto* Visual = Player ? Player->GetProtagonistVisual() : nullptr;
					const auto* Mesh = Visual ? Visual->GetSkeletalMeshAsset() : nullptr;
					if (!TestTrue(TEXT("Quantum remains the visible character through recovery and the signal hall"),
						Mesh && Mesh->GetPathName() == TEXT("/Game/QuantumCharacter/Mesh/SKM_QuantumCharacter.SKM_QuantumCharacter")
						&& Visual->IsVisible() && !Player->GetMesh()->IsVisible()
						&& Visual->LeaderPoseComponent.Get() == Player->GetMesh())) { return true; }
				}
				Check();
			}
			return true;
		}));
	};
	const auto Move = [Controller](double X, double Y)
	{
		Controller->GetPawn()->SetActorLocation(FVector(X, Y, 100), false, nullptr, ETeleportType::TeleportPhysics);
	};
	const auto Key = [Controller](FKey Input, bool bDown)
	{
		Controller->InputKey(FInputKeyEventArgs::CreateSimulated(Input, bDown ? IE_Pressed : IE_Released, bDown ? 1.0f : 0.0f));
	};
	const auto Expect = [Mission, this](const TCHAR* Id)
	{
		const auto* Zone = Mission->GetCurrentObjective();
		return TestTrue(FString::Printf(TEXT("Current objective is %s"), Id), IsValid(Zone) && Zone->ObjectiveId == FName(Id));
	};
	const auto Interact = [=, this](const TCHAR* Id, double X, double Y, int32 Progress)
	{
		Step(0.10f, [=, this]
		{
			if (Expect(Id))
			{
				Move(X, Y - FMath::Sign(Y) * 90.0);
				const auto* Zone = Mission->GetCurrentObjective();
				if (TestTrue(TEXT("Objective can be reached from the aisle"), IsValid(Zone) && Zone->CanInteract(Controller->GetPawn())))
				{
					Key(EKeys::E, true);
				}
			}
		});
		Step(0.15f, [=, this]
		{
			Key(EKeys::E, false);
			TestEqual(FString::Printf(TEXT("E completes %s exactly once"), Id), Mission->GetCompletedObjectives(), Progress);
			if (bCheckSlot && (Progress == 1 || Progress == 4 || Progress == 5))
			{
				const auto* Saved = UProject2090Progress::Read();
				TestTrue(FString::Printf(TEXT("%s persists on disk"), Id), Saved && Saved->Checkpoint == FName(Id)
					&& Saved->Map == TEXT("/Game/Project2090/Generated/Lvl_2090_Depths"));
			}
		});
	};
	const auto Encounter = [=, this](const TCHAR* Id, double X, int32 Progress)
	{
		Step(0.10f, [=] { if (Expect(Id)) { Move(X, 0); } });
		Step(0.25f, [=, this]
		{
			if (!Expect(Id))
			{
				return;
			}
			TArray<AProject2090Infected*> Live;
			for (TActorIterator<AProject2090Infected> It(Mission->GetWorld()); It; ++It)
			{
				if (It->GetHealthComponent()->IsAlive())
				{
					Live.Add(*It);
				}
			}
			if (TestEqual(TEXT("Overlap spawns exactly two active creatures"), Live.Num(), 2))
			{
				for (int32 Index = 0; Index < 2; ++Index)
				{
					UGameplayStatics::ApplyDamage(Live[Index], 1000.0f, Controller.Get(), Controller->GetPawn(), nullptr);
					TestEqual(TEXT("Only the final defeat advances the encounter"), Mission->GetCompletedObjectives(), Progress - 1 + Index);
				}
			}
		});
	};
	const auto Capture = [Controller, this](const TCHAR* Filename)
	{
		if (FParse::Param(FCommandLine::Get(), TEXT("CampaignCapture")))
		{
			Project2090Test::SampleView(*this, Controller, Filename);
		}
	};
	Capture(TEXT("CampaignTunnel.png"));
	Interact(TEXT("DepthMask"), 1100, -310, 1);
	Interact(TEXT("DepthPower"), 2700, 1560, 2);
	const auto BeforeExposure = MakeShared<float>(0.0f);
	Step(0.10f, [=]
	{
		*BeforeExposure = Mission->GetContamination();
		Move(3900, 0);
	});
	Step(0.80f, [=, this]
	{
		const float Meter = Mission->GetContamination();
		TestTrue(TEXT("Exposure ticks increase the bounded meter"), Meter > *BeforeExposure && Meter <= 100.0f);
		*BeforeExposure = Meter;
		Move(3240, 0);
	});
	Step(0.6f, [=, this]
	{
		TestTrue(TEXT("Clean air reduces exposure"), Mission->GetContamination() < *BeforeExposure);
		Move(3900, 0);
	});
	Step(0.55f, [=, this]
	{
		TestTrue(TEXT("Re-entry causes exposure before retry"), Mission->GetContamination() > 0.f);
		UGameplayStatics::ApplyDamage(Controller->GetPawn(), 1000.0f, nullptr, nullptr, nullptr);
		TestEqual(TEXT("Depleted health fails the chapter"), Mission->GetMissionState(), EState::Defeat);
		Key(EKeys::Enter, true);
	});
	Step(0.35f, [=, this]
	{
		Key(EKeys::Enter, false);
		const auto* Pawn = Cast<Aproject_1_TLOUCharacter>(Controller->GetPawn());
		TestTrue(TEXT("Retry restores a living player"), Pawn && Pawn->GetHealthComponent()->IsAlive());
		TestEqual(TEXT("Retry resumes play"), Mission->GetMissionState(), EState::Active);
		TestEqual(TEXT("Only the mask checkpoint persists"), Mission->GetCompletedObjectives(), 1);
		TestTrue(TEXT("Checkpoint clears exposure"), FMath::IsNearlyZero(Mission->GetContamination()));
		Move(1100, -220);
		TestFalse(TEXT("The mask cannot be collected twice"), Mission->TryInteract(Controller->GetPawn()));
	});
	Interact(TEXT("DepthPower"), 2700, 1560, 2);
	Encounter(TEXT("DepthPlatform"), 4000, 3);
	Interact(TEXT("DepthLift"), 6450, 310, 4);
	Step(0.10f, [=, this]
	{
		TestEqual(TEXT("The lift opens the final chapter card"), Controller->GetProjectMenu(), EMenu::Introduction);
		TestTrue(TEXT("Resume in the facility"), Controller->ChooseMenuAction(EChoice::Continue));
	});
	if (FParse::Param(FCommandLine::Get(), TEXT("CampaignCapture"))) { Step(0.2f, [Move] { Move(7890,0); }); }
	Capture(TEXT("CampaignHall.png"));
	Interact(TEXT("DepthArchive"), 8270, -990, 5);
	Encounter(TEXT("DepthHall"), 9000, 6);
	Interact(TEXT("DepthSignal"), 11000, 690, 7);
	Step(0.15f, [=, this]
	{
		if (bCheckSlot)
		{
			TestNull(TEXT("A completed slot no longer offers Continue"), UProject2090Progress::Read());
			AddInfo(TEXT("Verified three saved checkpoints and campaign completion on disk."));
		}
		TestEqual(TEXT("Transmission wins the campaign"), Mission->GetMissionState(), EState::Victory);
		TestEqual(TEXT("The ending opens"), Controller->GetProjectMenu(), EMenu::Ending);
		TestTrue(TEXT("Continue closes the ending"), Controller->ChooseMenuAction(EChoice::Continue));
		TestEqual(TEXT("Completion screen follows"), Controller->GetProjectMenu(), EMenu::Completion);
		TestTrue(TEXT("Return to menu is available"), Controller->ChooseMenuAction(EChoice::MainMenu));
	});
	const auto Deadline = MakeShared<double>(0.0);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Deadline]
	{
		if (HasAnyErrors())
		{
			return true;
		}
		if (*Deadline == 0.0)
		{
			*Deadline = FPlatformTime::Seconds() + 10.0;
		}
		const UWorld* Current = GEngine->GetCurrentPlayWorld();
		const auto* Menu = Current ? Cast<Aproject_1_TLOUPlayerController>(Current->GetFirstPlayerController()) : nullptr;
		const bool bReady = IsValid(Menu) && Menu->GetProjectMenu() == EMenu::Main;
		if (!bReady && FPlatformTime::Seconds() < *Deadline)
		{
			return false;
		}
		TestTrue(TEXT("Travel returns to the main menu"), bReady);
		return true;
	}));
	return true;
}

#endif
