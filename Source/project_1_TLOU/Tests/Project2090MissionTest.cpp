#if WITH_DEV_AUTOMATION_TESTS

#include "AIController.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavMesh/RecastNavMesh.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Project2090HealthComponent.h"
#include "Project2090Mission.h"
#include "Tests/AutomationCommon.h"
#include "project_1_TLOUCharacter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProject2090MissionTest, "Project2090.Gameplay.MissionSmoke",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FProject2090MissionTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GetCurrentPlayWorld();
	AProject2090MissionGameMode* Mission = World ? World->GetAuthGameMode<AProject2090MissionGameMode>() : nullptr;
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	Aproject_1_TLOUCharacter* Player = Controller ? Cast<Aproject_1_TLOUCharacter>(Controller->GetPawn()) : nullptr;
	if (!TestNotNull(TEXT("Generated test mission game mode"), Mission) || !TestNotNull(TEXT("Template player"), Player))
	{
		return false;
	}
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	auto* Mesh = Nav ? Cast<ARecastNavMesh>(Nav->GetDefaultNavDataInstance()) : nullptr;
	if (!TestNotNull(TEXT("Serialized Recast NavMesh exists without a dynamic generation override"), Mesh))
	{
		return false;
	}
	TArray<FNavTileRef> BakedTiles;
	Mesh->GetAllNavMeshTiles(BakedTiles);
	BakedTiles.RemoveAll([Mesh](FNavTileRef Tile) { return !Mesh->GetNavMeshTileBounds(Tile).IsValid; });
	TestTrue(TEXT("Baked NavMesh has populated tiles"), !BakedTiles.IsEmpty());
	AddInfo(FString::Printf(TEXT("The loaded map contains %d baked Recast tiles."), BakedTiles.Num()));
	TestTrue(TEXT("Navigation data has filled visualization enabled"), Mesh->IsDrawingEnabled() && Mesh->bDrawFilledPolys);
	TActorIterator<ANavMeshBoundsVolume> Volume(World);
	TestTrue(TEXT("Editable bounds contain the walkable mission route"), Volume
		&& Volume->GetComponentsBoundingBox(true).IsInside(FVector(-760, 0, 0))
		&& Volume->GetComponentsBoundingBox(true).IsInside(FVector(1060, 0, 0)));
	const UNavigationPath* Detour = UNavigationSystemV1::FindPathToLocationSynchronously(
		World, FVector(635, 0, 10), FVector(-380, 0, 10));
	TestTrue(TEXT("Baked path runs around the blocking wall"), Detour && Detour->IsValid() && !Detour->IsPartial()
		&& Detour->PathPoints.ContainsByPredicate([](const FVector& Point) { return FMath::Abs(Point.Y) > 235.0; }));
	FNavLocation Island;
	TestTrue(TEXT("The isolated test pad itself has navigation"), Nav->ProjectPointToNavigation(
		FVector(0, 1080, 10), Island, FVector(45, 45, 80)));
	const UNavigationPath* Disconnected = UNavigationSystemV1::FindPathToLocationSynchronously(
		World, FVector(635, 0, 10), FVector(0, 1080, 10));
	TestTrue(TEXT("No complete route exists to the isolated pad"),
		!Disconnected || !Disconnected->IsValid() || Disconnected->IsPartial());

	struct FRunState
	{
		TWeakObjectPtr<AProject2090Infected> Enemy;
		TWeakObjectPtr<APawn> FirstPlayer;
		FVector InitialPosition = FVector::ZeroVector;
		FVector PositionWhileBlocked = FVector::ZeroVector;
	};
	const TSharedRef<FRunState> Run = MakeShared<FRunState>();
	Run->FirstPlayer = Player;
	Run->InitialPosition = Player->GetActorLocation();
	const auto Step = [](float Delay, TFunction<void()> Check)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(Delay));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Check = MoveTemp(Check)] { Check(); return true; }));
	};
	if (FParse::Param(FCommandLine::Get(), TEXT("Project2090CaptureNav")))
	{
		if (UGameViewportClient* Viewport = World->GetGameViewport())
		{
			Viewport->EngineShowFlags.SetNavigation(true);
			Mesh->RequestDrawingUpdate(true);
			// In offscreen game mode the editor-only drawing component may be hidden.
			// Use the actual baked Recast polygons for the screenshot as well.
			TArray<FVector> Vertices;
			TArray<int32> Indices;
			for (const FNavTileRef& Tile : BakedTiles)
			{
				TArray<FNavPoly> Polygons;
				Mesh->GetPolysInTile(Tile, Polygons);
				for (const FNavPoly& Polygon : Polygons)
				{
					TArray<FVector> Outline;
					if (!Mesh->GetPolyVerts(Polygon.Ref, Outline) || Outline.Num() < 3)
					{
						continue;
					}
					const int32 Base = Vertices.Num();
					for (FVector Point : Outline)
					{
						Point.Z += 5.0;
						Vertices.Add(Point);
					}
					for (int32 Index = 1; Index + 1 < Outline.Num(); ++Index)
					{
						Indices.Append({ Base, Base + Index, Base + Index + 1 });
					}
				}
			}
			DrawDebugMesh(World, Vertices, Indices, FColor(46, 190, 94, 100), false, 2.0f);
			Step(1.2f, [=, this]
			{
				TestTrue(TEXT("Navigation overlay is enabled in the rendered game viewport"), Viewport->EngineShowFlags.Navigation);
				FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / TEXT("MissionNavMesh.png"), true, false);
			});
			Step(0.5f, [=] { Viewport->EngineShowFlags.SetNavigation(false); });
		}
	}
	const auto MovePlayer = [Controller](const FVector& Location)
	{
		if (APawn* Pawn = Controller->GetPawn())
		{
			Pawn->SetActorLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
		}
	};
	const auto PressEnter = [Controller](bool bPressed)
	{
		Controller->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Enter,
			bPressed ? IE_Pressed : IE_Released, bPressed ? 1.0f : 0.0f));
	};
	const auto FindEnemy = [World]()
	{
		TActorIterator<AProject2090Infected> Enemy(World);
		return Enemy ? *Enemy : nullptr;
	};
	using EResult = EProject2090MissionState;

	Step(0.10f, [=, this]
	{
		TestEqual(TEXT("The mission starts with three objectives"), Mission->GetObjectiveCount(), 3);
		TestEqual(TEXT("The mission starts at the first objective"), Mission->GetCompletedObjectives(), 0);
		MovePlayer(FVector(1060, 0, 100));
	});
	Step(0.11f, [=, this]
	{
		TestEqual(TEXT("Entering the exit early does not skip objectives"), Mission->GetCompletedObjectives(), 0);
		MovePlayer(FVector(-760, 0, 100));
	});
	Step(0.11f, [=, this]
	{
		TestEqual(TEXT("Player overlap completes the checkpoint objective"), Mission->GetCompletedObjectives(), 1);
		MovePlayer(FVector(-380, 0, 100));
	});
	Step(0.18f, [=, this]
	{
		Run->Enemy = FindEnemy();
		if (TestNotNull(TEXT("The encounter triggers and spawns an infected"), Run->Enemy.Get()))
		{
			TestNotNull(TEXT("Spawned infected is possessed by an AI controller"), Run->Enemy->GetController<AAIController>());
			MovePlayer(FVector(0, 1080, 100));
			Run->Enemy->AlertTo(Controller->GetPawn());
		}
	});
	Step(0.83f, [=]
	{
		if (Run->Enemy.IsValid())
		{
			Run->PositionWhileBlocked = Run->Enemy->GetActorLocation();
		}
	});
	Step(0.70f, [=, this]
	{
		if (AProject2090Infected* Enemy = Run->Enemy.Get())
		{
			TestTrue(TEXT("An unreachable destination does not cause sustained forward movement"),
				Enemy->GetActorLocation().Equals(Run->PositionWhileBlocked, 22.0));
			MovePlayer(FVector(-380, 0, 100));
			Enemy->AlertTo(Controller->GetPawn());
		}
	});
	Step(0.85f, [=, this]
	{
		if (AProject2090Infected* Enemy = Run->Enemy.Get())
		{
			const AAIController* AI = Enemy->GetController<AAIController>();
			const FNavPathSharedPtr ActiveRoute = AI && AI->GetPathFollowingComponent()
				? AI->GetPathFollowingComponent()->GetPath() : FNavPathSharedPtr();
			TestTrue(TEXT("The possessed enemy uses a complete path around the wall"),
				ActiveRoute.IsValid() && !ActiveRoute->IsPartial()
				&& ActiveRoute->GetPathPoints().ContainsByPredicate([](const FNavPathPoint& Point)
				{
					return FMath::Abs(Point.Location.Y) > 235.0;
				}));
		}
	});
	Step(2.55f, [=, this]
	{
		if (Run->Enemy.IsValid())
		{
			TestTrue(TEXT("The enemy physically crossed to the player's side of the wall"),
				Run->Enemy->GetActorLocation().X < 240.0);
		}
		UGameplayStatics::ApplyDamage(Controller->GetPawn(), 1000.0f, nullptr, nullptr, nullptr);
		TestEqual(TEXT("Player health depletion shows the mission defeat state"), Mission->GetMissionState(), EResult::Defeat);
		PressEnter(true);
	});
	Step(0.25f, [=, this]
	{
		PressEnter(false);
		auto* Respawned = Cast<Aproject_1_TLOUCharacter>(Controller->GetPawn());
		if (TestNotNull(TEXT("Enter respawns the player"), Respawned))
		{
			TestTrue(TEXT("Retry creates a fresh pawn with full health"),
				Run->FirstPlayer.Get() != Respawned && Respawned->GetHealthComponent()->GetHealth() == 100.0f);
			TestTrue(TEXT("Respawn starts at the saved checkpoint"),
				Respawned->GetActorLocation().Equals(FVector(-665, 0, 101), 20.0));
		}
		TestFalse(TEXT("Restart clears the original encounter"), Run->Enemy.IsValid());
		TestEqual(TEXT("Restart preserves completed checkpoint progress"), Mission->GetCompletedObjectives(), 1);
		TestEqual(TEXT("Restart returns to gameplay"), Mission->GetMissionState(), EResult::Active);
		MovePlayer(FVector(-380, 0, 100));
	});
	Step(0.16f, [=, this]
	{
		Run->Enemy = FindEnemy();
		if (TestNotNull(TEXT("Encounter can be replayed"), Run->Enemy.Get()))
		{
			UGameplayStatics::ApplyDamage(Run->Enemy.Get(), 1000.0f, Controller, Controller->GetPawn(), nullptr);
			UGameplayStatics::ApplyDamage(Run->Enemy.Get(), 1000.0f, Controller, Controller->GetPawn(), nullptr);
			TestEqual(TEXT("Enemy defeat advances only the encounter objective"), Mission->GetCompletedObjectives(), 2);
			TestFalse(TEXT("Defeated enemies lose all collision"), Run->Enemy->GetActorEnableCollision());
			TestTrue(TEXT("Defeat stops enemy velocity"), Run->Enemy->GetVelocity().IsNearlyZero());
		}
	});
	Step(3.6f, [=, this]
	{
		if (AProject2090Infected* Enemy = Run->Enemy.Get())
		{
			const double Floor = Enemy->GetActorLocation().Z - Enemy->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			const double Head = Enemy->GetMesh()->GetSocketLocation(TEXT("head")).Z;
			const double Pelvis = Enemy->GetMesh()->GetSocketLocation(TEXT("pelvis")).Z;
			UAnimSingleNodeInstance* Pose = Enemy->GetMesh()->GetSingleNodeInstance();
			AddInfo(FString::Printf(TEXT("Settled defeat uses %s. Head %.1f cm and pelvis %.1f cm above ground."),
				*GetNameSafe(Pose ? Pose->GetCurrentAsset() : nullptr), Head - Floor, Pelvis - Floor));
			TestTrue(FString::Printf(TEXT("Defeat settles near the floor (head %.1f, pelvis %.1f above ground)"),
				Head - Floor, Pelvis - Floor), Head - Floor < 58.0 && FMath::Abs(Head - Pelvis) < 40.0);
		}
		MovePlayer(FVector(1060, 0, 100));
	});
	Step(0.12f, [=, this]
	{
		TestEqual(TEXT("Reaching the exit after the encounter wins"), Mission->GetMissionState(), EResult::Victory);
		TestEqual(TEXT("All objectives are complete"), Mission->GetCompletedObjectives(), 3);
		PressEnter(true);
	});
	Step(0.25f, [=, this]
	{
		PressEnter(false);
		TestEqual(TEXT("Replay clears mission progress"), Mission->GetCompletedObjectives(), 0);
		TestEqual(TEXT("Replay returns to active gameplay"), Mission->GetMissionState(), EResult::Active);
		if (APawn* Pawn = Controller->GetPawn())
		{
			TestTrue(TEXT("Replay starts at the original spawn"), Pawn->GetActorLocation().Equals(Run->InitialPosition, 20.0));
		}
	});
	return true;
}

#endif
