#if WITH_DEV_AUTOMATION_TESTS

#include "Animation/Skeleton.h"
#include "Camera/CameraActor.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/PackageName.h"
#include "Project2090EquipmentAnimation.h"
#include "Project2090HealthComponent.h"
#include "Project2090Mission.h"
#include "Project2090Settings.h"
#include "Project2090RenderSample.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SBoxPanel.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"
#include "project_1_TLOUCharacter.h"
#include "project_1_TLOUPlayerController.h"

namespace
{
	// Only used in disposable profiles. Exercise the actual Settings button callbacks.
	bool VerifyPreferences(FAutomationTestBase& Test, APlayerController* Controller, bool bWrite)
	{
		if (!FParse::Param(FCommandLine::Get(), bWrite ? TEXT("Write2090Prefs") : TEXT("Check2090Prefs"))) { return true; }
		FString Profile;
		if ((!FParse::Param(FCommandLine::Get(), TEXT("Project2090UseIntroPreview"))
			&& !FParse::Param(FCommandLine::Get(), TEXT("Project2090ProductionCheck")))
			|| !FParse::Value(FCommandLine::Get(), TEXT("UserDir="), Profile) || Profile.IsEmpty())
		{
			Test.AddError(TEXT("Preferences checks need an isolated test profile."));
			return false;
		}
		if (bWrite)
		{
			const auto Rows = SNew(SVerticalBox);
			Project2090Settings::AddControls(Controller, Rows);
			FChildren* Controls = Rows->GetChildren();
			if (!Test.TestTrue(TEXT("Settings has the six preference rows"), Controls->Num() >= 6)) { return false; }
			for (int32 Index = 0; Index < 6; ++Index)
			{
				const auto Row = Controls->GetChildAt(Index);
				FChildren* Columns = Row->GetChildren();
				if (!Columns || Columns->Num() < 2 || Columns->GetChildAt(1)->GetType() != TEXT("SButton"))
				{
					Test.AddError(TEXT("Settings is missing a left arrow."));
					return false;
				}
				StaticCastSharedRef<SButton>(Columns->GetChildAt(1))->SimulateClick();
			}
		}
		const auto& Values = Project2090Settings::Preferences();
		Test.TestEqual(TEXT("Master volume changed"), Values.MasterVolume, 0.9f);
		Test.TestEqual(TEXT("Environment volume changed"), Values.EnvironmentVolume, 0.9f);
		Test.TestEqual(TEXT("Gameplay volume changed"), Values.GameplayVolume, 0.9f);
		Test.TestEqual(TEXT("Look sensitivity changed"), Project2090Settings::LookSensitivity(), 0.9f);
		Test.TestEqual(TEXT("Camera feedback changed"), Project2090Settings::CameraFeedback(), 0.9f);
		Test.TestFalse(TEXT("Subtitles toggled off"), Project2090Settings::Subtitles());
		Test.AddInfo(bWrite ? TEXT("Exercised six settings controls.") : TEXT("Checked six settings after restarting the application."));
		return !Test.HasAnyErrors();
	}

	void IntroStep(float Delay, TFunction<void()> Check)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(Delay));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Check = MoveTemp(Check)] { Check(); return true; }));
	}

	Aproject_1_TLOUPlayerController* CurrentProjectController()
	{
		const UWorld* World = GEngine->GetCurrentPlayWorld();
		return World ? Cast<Aproject_1_TLOUPlayerController>(World->GetFirstPlayerController()) : nullptr;
	}
}

// Run on two independent launches in the same disposable profile. This also catches a
// regression where the old prototype save could route Continue into a development map.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProject2090ProductionResume, "Project2090.Production.Resume",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FProject2090ProductionResume::RunTest(const FString& Parameters)
{
	using EChoice = EProject2090MenuChoice;
	const bool bWrite = FParse::Param(FCommandLine::Get(), TEXT("Write2090Prefs"));
	FString Profile;
	if (!FParse::Param(FCommandLine::Get(), TEXT("Project2090ProductionCheck"))
		|| FParse::Param(FCommandLine::Get(), TEXT("Project2090UseIntroPreview"))
		|| bWrite == FParse::Param(FCommandLine::Get(), TEXT("Check2090Prefs"))
		|| !FParse::Value(FCommandLine::Get(), TEXT("UserDir="), Profile)
		|| !FPaths::GetCleanFilename(Profile).StartsWith(TEXT("ProductionCheck-"))
		|| !FPaths::IsSamePath(FPaths::ProjectSavedDir() / TEXT("SaveGames"), Profile / TEXT("Saved/SaveGames")))
	{
		AddError(TEXT("Use Production2090.ps1 TestResume with a disposable production profile."));
		return false;
	}
	auto* Controller = CurrentProjectController();
	if (!TestTrue(TEXT("Opened the main menu"), Controller && Controller->GetProjectMenu() == EProject2090Menu::Main)) { return false; }
	if (bWrite)
	{
		if (UGameplayStatics::DoesSaveGameExist(TEXT("Project2090Route_v1"), 0)
			|| UGameplayStatics::DoesSaveGameExist(TEXT("Project2090Settings_v1"), 0))
		{
			AddError(TEXT("Refusing to overwrite an existing profile."));
			return false;
		}
		auto* Legacy = NewObject<UProject2090Progress>();
		Legacy->Map = TEXT("/Game/Project2090/Generated/Lvl_2090_Intro");
		Legacy->Checkpoint = TEXT("IntroCheckpoint");
		if (!TestTrue(TEXT("Created old preview save"), UGameplayStatics::SaveGameToSlot(Legacy, TEXT("Project2090Route_v1"), 0))
			|| !TestFalse(TEXT("Continue rejects preview save"), Controller->ChooseMenuAction(EChoice::Load))) { return false; }
	}
	if (!TestTrue(TEXT("Open settings"), Controller->ChooseMenuAction(EChoice::Settings))
		|| !VerifyPreferences(*this, Controller, bWrite)
		|| !TestTrue(TEXT("Return to menu"), Controller->ChooseMenuAction(EChoice::Back))
		|| !TestTrue(TEXT("Production settings persisted"), UGameplayStatics::DoesSaveGameExist(TEXT("Project2090Settings_v1"), 0))
		|| !TestTrue(TEXT("Start or resume city"), Controller->ChooseMenuAction(bWrite ? EChoice::Play : EChoice::Load))) { return false; }

	IntroStep(1.f, [this, bWrite]
	{
		auto* PC = CurrentProjectController();
		auto* Mode = PC ? PC->GetWorld()->GetAuthGameMode<AProject2090IntroGameMode>() : nullptr;
		if (!TestTrue(TEXT("Original city pawn and objective"), Mode && PC->GetPawn() && Mode->GetCurrentObjective()
			&& PC->GetWorld()->GetPackage()->GetName() == TEXT("/Game/Project2090/Generated/Lvl_01_AbandonedCity_Playable"))) { return; }
		if (bWrite)
		{
			if (!TestTrue(TEXT("New game starts at checkpoint objective"), Mode->GetCurrentObjective()->ObjectiveId == TEXT("IntroCheckpoint")
				&& PC->ChooseMenuAction(EChoice::Continue))) { return; }
			PC->GetPawn()->SetActorLocation(Mode->GetCurrentObjective()->GetActorLocation() + FVector(0,0,100), false, nullptr, ETeleportType::TeleportPhysics);
		}
		const auto* Progress = UProject2090Progress::Read();
		TestTrue(TEXT("Original city persisted"), Progress && Progress->Checkpoint == TEXT("IntroCheckpoint")
			&& Progress->Map == FName(*PC->GetWorld()->GetPackage()->GetName()));
		TestTrue(TEXT("Discovery follows checkpoint"), Mode->GetCompletedObjectives() == 1 && Mode->GetCurrentObjective()
			&& Mode->GetCurrentObjective()->ObjectiveId == TEXT("IntroDiscovery"));
		TestFalse(TEXT("No development progress written"), UGameplayStatics::DoesSaveGameExist(TEXT("Project2090Preview_v1"), 0));
		TestFalse(TEXT("No development settings written"), UGameplayStatics::DoesSaveGameExist(TEXT("Project2090PreviewSettings_v1"), 0));
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProject2090IntroTest, "Project2090.Batch4.IntroSmoke",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FProject2090IntroTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GetCurrentPlayWorld();
	auto* Mission = World ? World->GetAuthGameMode<AProject2090IntroGameMode>() : nullptr;
	auto* Controller = CurrentProjectController();
	auto* Player = Controller ? Cast<Aproject_1_TLOUCharacter>(Controller->GetPawn()) : nullptr;
	if (!TestNotNull(TEXT("First-party intro mode"), Mission) || !TestNotNull(TEXT("Existing player pawn"), Player))
	{
		return false;
	}
	const auto Move = [Controller](double X)
	{
		if (APawn* Pawn = Controller->GetPawn())
		{
			Pawn->SetActorLocation(FVector(X, 0, 100), false, nullptr, ETeleportType::TeleportPhysics);
		}
	};
	const auto Key = [Controller](const FKey& Input, bool bDown)
	{
		Controller->InputKey(FInputKeyEventArgs::CreateSimulated(Input, bDown ? IE_Pressed : IE_Released, bDown ? 1.0f : 0.0f));
	};
	using EMenu = EProject2090Menu;
	using EChoice = EProject2090MenuChoice;
	using EResult = EProject2090MissionState;

	if (!VerifyPreferences(*this, Controller, false)) { return false; }
	TestEqual(TEXT("Briefing is the initial screen"), Controller->GetProjectMenu(), EMenu::Introduction);
	TestTrue(TEXT("The briefing pauses the world"), UGameplayStatics::IsGamePaused(World));
	TestTrue(TEXT("Continue dismisses the briefing"), Controller->ChooseMenuAction(EChoice::Continue));
	TestFalse(TEXT("Continue resumes simulation"), UGameplayStatics::IsGamePaused(World));
	TestEqual(TEXT("The intro has five objectives"), Mission->GetObjectiveCount(), 5);
	TestNotNull(TEXT("The post-process equipment layer is active"),
		Cast<UProject2090EquipmentAnimation>(Player->GetMesh()->GetPostProcessInstance()));
	const USkeletalMeshComponent* Visual = Player->GetProtagonistVisual();
	const USkeletalMesh* DressedMesh = Visual ? Visual->GetSkeletalMeshAsset() : nullptr;
	if (!FPackageName::DoesPackageExist(TEXT("/Game/QuantumCharacter/Mesh/SKM_QuantumCharacter")))
	{
		TestTrue(TEXT("The template driver remains visible and animated without the optional outfit"),
			!DressedMesh && Player->GetMesh()->IsVisible() && Player->GetMesh()->GetSkeletalMeshAsset()
			&& Player->GetMesh()->GetAnimInstance());
	}
	else if (TestNotNull(TEXT("The dressed protagonist has an active visual mesh"), DressedMesh))
	{
		TestEqual(TEXT("The assembled Quantum preset is selected"), DressedMesh->GetFName(), FName(TEXT("SKM_QuantumCharacter")));
		TestTrue(TEXT("The visible mesh follows the existing locomotion instance"), Visual->IsVisible()
			&& !Player->GetMesh()->IsVisible() && Visual->LeaderPoseComponent.Get() == Player->GetMesh()
			&& Player->GetMesh()->GetAnimInstance());
		AddInfo(FString::Printf(TEXT("Protagonist skeleton %s, %d material slots."),
			*GetNameSafe(DressedMesh->GetSkeleton()), DressedMesh->GetMaterials().Num()));
	}
	Player->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	const TSharedRef<double> CarryHeight = MakeShared<double>(0.0);
	const TSharedRef<double> RaisedWristHeight = MakeShared<double>(0.0);
	const TSharedRef<double> GestureDeadline = MakeShared<double>(0.0);
	IntroStep(0.30f, [=, this]
	{
		if (DressedMesh)
		{
			const FVector Toe = Visual->GetSocketLocation(TEXT("ball_l"));
			const FVector Foot = Visual->GetSocketLocation(TEXT("foot_l"));
			const double Floor = Player->GetActorLocation().Z - Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			TestTrue(FString::Printf(TEXT("The visible foot stays at capsule floor height (toe %.1f, floor %.1f)"), Toe.Z, Floor),
				FMath::Abs(Toe.Z - Floor) < 16.0);
			TestTrue(TEXT("Visible feet point forward"), FVector::DotProduct(Toe - Foot, Player->GetActorForwardVector()) > 0.0);
		}
		*CarryHeight = Player->GetMesh()->GetSocketLocation(TEXT("hand_r")).Z;
		Key(EKeys::RightMouseButton, true);
	});
	IntroStep(0.57f, [=, this]
	{
		*RaisedWristHeight = Player->GetMesh()->GetSocketLocation(TEXT("hand_r")).Z;
		if (DressedMesh)
		{
			TestTrue(TEXT("The visible wrist follows the posed equipment attachment"), FVector::Dist(
				Visual->GetSocketLocation(TEXT("hand_r")), Player->GetMesh()->GetSocketLocation(TEXT("hand_r"))) < 1.0);
		}
		TestTrue(FString::Printf(TEXT("Aim raises the evaluated wrist from %.1f to %.1f"), *CarryHeight, *RaisedWristHeight),
			*RaisedWristHeight > *CarryHeight + 14.0);
		const FVector Support = Player->GetEquipmentProp()->GetComponentTransform().TransformPosition(
			Player->GetPresentationSettings().SupportContact);
		const double SupportGap = FVector::Dist(Player->GetMesh()->GetSocketLocation(TEXT("hand_l")), Support);
		AddInfo(FString::Printf(TEXT("Two-hand preset %d. Support gap %.1f cm."),
			Player->GetPresentationSettings().bSupportHand, SupportGap));
		TestTrue(FString::Printf(TEXT("The support wrist reaches the equipment contact within %.1f cm"), SupportGap), SupportGap < 17.0);
		*GestureDeadline = FPlatformTime::Seconds() + 1.5;
		Key(EKeys::LeftMouseButton, true);
	});
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]
	{
		const double WristHeight = Player->GetMesh()->GetSocketLocation(TEXT("hand_r")).Z;
		const bool bActiveGesture = Player->GetPresentationGesture() > 0.25f && WristHeight > *RaisedWristHeight + 2.0;
		if (!bActiveGesture && FPlatformTime::Seconds() < *GestureDeadline)
		{
			return false;
		}
		TestTrue(TEXT("Primary action lifts the evaluated wrist during the presentation gesture"), bActiveGesture);
		Key(EKeys::LeftMouseButton, false);
		return true;
	}));
	if (FParse::Param(FCommandLine::Get(), TEXT("Batch4Capture")))
	{
		const auto InspectionCamera = MakeShared<TWeakObjectPtr<ACameraActor>>();
		Project2090Test::SampleView(*this, Controller, TEXT("IntroPresentation.png"));
		IntroStep(0.23f, [=]
		{
			const FVector Chest = Player->GetActorLocation() + FVector(0, 0, 40);
			const FVector Position = Chest + Player->GetActorForwardVector() * 240 + Player->GetActorRightVector() * 140;
			if (auto* Camera = World->SpawnActor<ACameraActor>(Position, (Chest - Position).Rotation()))
			{
				*InspectionCamera = Camera;
				Controller->SetViewTarget(Camera);
			}
		});
		IntroStep(0.23f, [=]
		{
			if (InspectionCamera->IsValid())
			{
				FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / TEXT("IntroSupportHand.png"), true, false);
			}
		});
		IntroStep(0.23f, [=]
		{
			if (auto* Camera = InspectionCamera->Get())
			{
				Controller->SetViewTarget(Player);
				Camera->Destroy();
			}
		});
	}
	IntroStep(0.15f, [=]
	{
		Key(EKeys::RightMouseButton, false);
		Move(-1680);
	});
	IntroStep(0.13f, [=, this]
	{
		TestEqual(TEXT("Reach trigger records the checkpoint"), Mission->GetCompletedObjectives(), 1);
		Key(EKeys::Tab, true);
	});
	IntroStep(0.14f, [=, this]
	{
		Key(EKeys::Tab, false);
		TestEqual(TEXT("Tab opens the pause menu"), Controller->GetProjectMenu(), EMenu::Pause);
		TestTrue(TEXT("Pause stops world simulation"), UGameplayStatics::IsGamePaused(World));
		TestTrue(TEXT("Resume returns to the route"), Controller->ChooseMenuAction(EChoice::Resume));
		Move(-990);
	});
	IntroStep(0.14f, [=, this]
	{
		TestEqual(TEXT("Discovery unlocks the relay"), Mission->GetCompletedObjectives(), 2);
		TestFalse(TEXT("Player cannot activate the relay from the discovery trigger"), Mission->TryInteract(Controller->GetPawn()));
		Move(-680);
		Key(EKeys::E, true);
	});
	IntroStep(0.13f, [=, this]
	{
		Key(EKeys::E, false);
		TestEqual(TEXT("Interact input activates the relay"), Mission->GetCompletedObjectives(), 3);
		Controller->ToggleProjectPause();
		TestTrue(TEXT("Restart is available while paused"), Controller->ChooseMenuAction(EChoice::Restart));
	});
	IntroStep(0.25f, [=, this]
	{
		TestEqual(TEXT("Restart restores checkpoint progress"), Mission->GetCompletedObjectives(), 1);
		const auto* Respawned = Cast<Aproject_1_TLOUCharacter>(Controller->GetPawn());
		TestTrue(TEXT("Checkpoint retry restores the protagonist appearance"), Respawned && (DressedMesh
			? Respawned->GetProtagonistVisual()->GetSkeletalMeshAsset() == DressedMesh
			: Respawned->GetMesh()->IsVisible() && Respawned->GetMesh()->GetAnimInstance()));
		TestTrue(TEXT("Restart restores full health at the checkpoint"), Respawned
			&& Respawned->GetHealthComponent()->GetHealth() == 100.0f
			&& FMath::Abs(Respawned->GetActorLocation().X + 1745.0) < 25.0);
		Move(-990);
	});
	IntroStep(0.13f, [=] { Move(-680); Key(EKeys::E, true); });
	IntroStep(0.13f, [=] { Key(EKeys::E, false); Move(40); });
	IntroStep(0.17f, [=, this]
	{
		TActorIterator<AProject2090Infected> Enemy(World);
		if (TestTrue(TEXT("Entering the encounter spawns the configured enemy"), static_cast<bool>(Enemy)))
		{
			UGameplayStatics::ApplyDamage(*Enemy, 1000.0f, Controller, Controller->GetPawn(), nullptr);
		}
		TestEqual(TEXT("Encounter completion unlocks evacuation"), Mission->GetCompletedObjectives(), 4);
		Move(1920);
	});
	IntroStep(0.14f, [=, this]
	{
		TestEqual(TEXT("Evacuation completes the intro"), Mission->GetMissionState(), EResult::Victory);
		TestEqual(TEXT("All five objectives completed"), Mission->GetCompletedObjectives(), 5);
		TestEqual(TEXT("The descent replaces the old replay screen"), Controller->GetProjectMenu(), EMenu::Descent);
		TestTrue(TEXT("Continue enters the metro"), Controller->ChooseMenuAction(EChoice::Continue));
	});
	IntroStep(1.f, [this]
	{
		const auto* Underground = CurrentProjectController();
		TestTrue(TEXT("City travel loads the underground chapter and briefing"), Underground
			&& Underground->GetWorld()->GetAuthGameMode<AProject2090DepthsGameMode>()
			&& Underground->GetProjectMenu() == EProject2090Menu::Introduction);
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProject2090FrontEndTest, "Project2090.Batch4.FrontEndSmoke",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FProject2090FrontEndTest::RunTest(const FString& Parameters)
{
	auto* Controller = CurrentProjectController();
	if (!TestNotNull(TEXT("Project front-end controller"), Controller))
	{
		return false;
	}
	TestEqual(TEXT("Generated front-end opens the main menu"), Controller->GetProjectMenu(), EProject2090Menu::Main);
	if (!FParse::Param(FCommandLine::Get(), TEXT("Project2090UseIntroPreview")))
	{
		AddError(TEXT("Run the front-end smoke test with -Project2090UseIntroPreview."));
		return false;
	}
	TestTrue(TEXT("Settings open from menu"), Controller->ChooseMenuAction(EProject2090MenuChoice::Settings));
	if (!VerifyPreferences(*this, Controller, true)) { return false; }
	TestTrue(TEXT("Back restores menu"), Controller->ChooseMenuAction(EProject2090MenuChoice::Back));
	TestTrue(TEXT("Play starts the intro"), Controller->ChooseMenuAction(EProject2090MenuChoice::Play));
	IntroStep(1.0f, [this]
	{
		auto* NewController = CurrentProjectController();
		if (TestTrue(TEXT("Play traveled to the generated intro"), NewController
			&& NewController->GetPawn() && NewController->GetWorld()->GetAuthGameMode<AProject2090IntroGameMode>()))
		{
			TestEqual(TEXT("Travel opens the mission briefing"), NewController->GetProjectMenu(), EProject2090Menu::Introduction);
			NewController->ChooseMenuAction(EProject2090MenuChoice::Continue);
			NewController->GetPawn()->SetActorLocation(FVector(-1680,0,100), false, nullptr, ETeleportType::TeleportPhysics);
			const auto* Save = UProject2090Progress::Read();
			TestTrue(TEXT("The city checkpoint is persisted"), Save && Save->Checkpoint == TEXT("IntroCheckpoint"));
			NewController->ToggleProjectPause();
			TestTrue(TEXT("Settings open from pause"), NewController->ChooseMenuAction(EProject2090MenuChoice::Settings));
			TestTrue(TEXT("Back restores pause"), NewController->ChooseMenuAction(EProject2090MenuChoice::Back));
			TestTrue(TEXT("Main Menu action travels back"), NewController->ChooseMenuAction(EProject2090MenuChoice::MainMenu));
		}
	});
	IntroStep(1.0f, [this]
	{
		auto* MenuController = CurrentProjectController();
		if (TestTrue(TEXT("Main Menu is restored after travel"), MenuController && MenuController->GetProjectMenu() == EProject2090Menu::Main))
		{
			TestTrue(TEXT("Continue loads the saved city"), MenuController->ChooseMenuAction(EProject2090MenuChoice::Load));
		}
	});
	IntroStep(1.f, [this]
	{
		auto* Resumed = CurrentProjectController();
		auto* Mode = Resumed ? Resumed->GetWorld()->GetAuthGameMode<AProject2090IntroGameMode>() : nullptr;
		TestTrue(TEXT("Continue resumes the checkpoint with its next objective"), Mode && Resumed->GetPawn()
			&& Mode->GetCompletedObjectives() == 1 && Mode->GetCurrentObjective()
			&& Mode->GetCurrentObjective()->ObjectiveId == TEXT("IntroDiscovery")
			&& FMath::Abs(Resumed->GetPawn()->GetActorLocation().X + 1745.) < 25.);
	});
	return true;
}

#endif
