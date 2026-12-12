#include "Project2090BuildMissionCommandlet.h"

#if WITH_EDITOR
#include "ActorFactories/ActorFactoryBoxVolume.h"
#include "Components/BrushComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/PackageName.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavMesh/RecastNavMesh.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Project2090Mission.h"
#include "UObject/UObjectGlobals.h"

namespace
{
	const TCHAR* MissionPackage = TEXT("/Game/Project2090/Generated/Lvl_2090_TestMission");
	const FVector NavBoundsCenter(0.0, 60.0, 75.0);
	const FVector NavBoundsExtent(1280.0, 1230.0, 210.0);

	bool VerifyMissionNavigation(UWorld& World)
	{
		UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World);
		const ARecastNavMesh* Recast = Nav ? Cast<ARecastNavMesh>(Nav->GetDefaultNavDataInstance()) : nullptr;
		int32 CoveringBounds = 0;
		for (TActorIterator<ANavMeshBoundsVolume> Volume(&World); Volume; ++Volume)
		{
			const FBox Box = Volume->GetComponentsBoundingBox(true);
			if (Box.IsInside(FVector(-1100, 0, 0)) && Box.IsInside(FVector(1050, 0, 0))
				&& Box.IsInside(FVector(320, 290, 0)))
			{
				++CoveringBounds;
			}
		}
		FNavLocation OpenFloor;
		FNavLocation BlockedFloor;
		const bool bFloorCovered = Recast && Nav->ProjectPointToNavigation(FVector(1000, 0, 10), OpenFloor, FVector(45, 45, 80));
		const bool bObstacleExcluded = Recast && !Nav->ProjectPointToNavigation(FVector(320, 0, 10), BlockedFloor, FVector(18, 18, 70));
		const UNavigationPath* Route = Recast ? UNavigationSystemV1::FindPathToLocationSynchronously(
			&World, FVector(635, 0, 10), FVector(-380, 0, 10)) : nullptr;
		const bool bDetours = Route && Route->IsValid() && !Route->IsPartial()
			&& Route->PathPoints.ContainsByPredicate([](const FVector& Point) { return FMath::Abs(Point.Y) > 235.0; });
		const bool bDrawing = Recast && Recast->IsDrawingEnabled() && Recast->bDrawFilledPolys;
		TArray<FNavTileRef> Tiles;
		if (Recast)
		{
			Recast->GetAllNavMeshTiles(Tiles);
			Tiles.RemoveAll([Recast](FNavTileRef Tile) { return !Recast->GetNavMeshTileBounds(Tile).IsValid; });
		}
		const int32 ActiveTiles = Tiles.Num();
		UE_LOG(LogTemp, Display, TEXT("Test mission navigation: covering bounds=%d, populated Recast tiles=%d, "
			"filled navigation drawing=%d, floor coverage=%d, obstacle excluded=%d, complete detour=%d"),
			CoveringBounds, ActiveTiles, bDrawing, bFloorCovered, bObstacleExcluded, bDetours);
		return CoveringBounds > 0 && ActiveTiles > 0 && bDrawing && bFloorCovered && bObstacleExcluded && bDetours;
	}
}
#endif

UProject2090BuildMissionCommandlet::UProject2090BuildMissionCommandlet()
{
	IsClient = false;
	IsServer = false;
	IsEditor = true;
	LogToConsole = true;
}

int32 UProject2090BuildMissionCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	if (!GEditor)
	{
		return 1;
	}
	if (FPackageName::DoesPackageExist(MissionPackage))
	{
		UWorld* Existing = UEditorLoadingAndSavingUtils::LoadMap(MissionPackage);
		if (!Existing || !VerifyMissionNavigation(*Existing))
		{
			return 1;
		}
		if (FParse::Param(*Params, TEXT("UpdateLighting")))
		{
			ADirectionalLight* Key = nullptr;
			for (TActorIterator<ADirectionalLight> Light(Existing); Light; ++Light)
			{
				if (!Key || Light->GetLightComponent()->Intensity > Key->GetLightComponent()->Intensity)
				{
					Key = *Light;
				}
			}
			if (Key)
			{
				Key->GetComponent()->SetForwardShadingPriority(1);
				Existing->MarkPackageDirty();
				return UEditorLoadingAndSavingUtils::SaveMap(Existing, MissionPackage) ? 0 : 1;
			}
		}
		return 0;
	}

	UWorld* World = GEditor->NewMap();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!World || !Cube)
	{
		return 1;
	}
	World->GetWorldSettings()->DefaultGameMode = AProject2090MissionGameMode::StaticClass();

	const auto AddBlock = [World, Cube](const TCHAR* Label, FVector Location, FVector Size)
	{
		AStaticMeshActor* Block = World->SpawnActor<AStaticMeshActor>(Location, FRotator::ZeroRotator);
		Block->SetActorScale3D(Size / 100.0);
		Block->GetStaticMeshComponent()->SetStaticMesh(Cube);
		Block->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
		Block->SetActorLabel(Label);
	};
	AddBlock(TEXT("Arena floor"), FVector(0, 0, -25), FVector(2600, 1400, 50));
	AddBlock(TEXT("Obstacle to route around"), FVector(320, 0, 145), FVector(100, 440, 290));
	AddBlock(TEXT("North boundary"), FVector(0, 685, 90), FVector(2600, 30, 180));
	AddBlock(TEXT("South boundary"), FVector(0, -685, 90), FVector(2600, 30, 180));
	AddBlock(TEXT("West boundary"), FVector(-1285, 0, 90), FVector(30, 1400, 180));
	AddBlock(TEXT("East boundary"), FVector(1285, 0, 90), FVector(30, 1400, 180));
	AddBlock(TEXT("Disconnected nav test platform"), FVector(0, 1080, -25), FVector(330, 330, 50));
	World->SpawnActor<APlayerStart>(FVector(-1100, 0, 100), FRotator::ZeroRotator);

	auto* Key = World->SpawnActor<ADirectionalLight>(FVector(0, 0, 500), FRotator(-52, -32, 0));
	Key->GetLightComponent()->SetIntensity(4.0f);
	Key->GetComponent()->SetForwardShadingPriority(1);
	auto* Fill = World->SpawnActor<ADirectionalLight>(FVector(0, 0, 500), FRotator(-35, 138, 0));
	Fill->GetLightComponent()->SetIntensity(1.5f);
	Fill->GetLightComponent()->SetCastShadows(false);

	const auto AddZone = [World](FName Id, int32 Order, const TCHAR* Text, double Position)
	{
		const FTransform Transform(FRotator::ZeroRotator, FVector(Position, 0, 0));
		auto* Zone = World->SpawnActorDeferred<AProject2090MissionZone>(AProject2090MissionZone::StaticClass(), Transform);
		Zone->ObjectiveId = Id;
		Zone->Order = Order;
		Zone->ObjectiveText = FText::FromString(Text);
		Zone->SetTriggerExtent(FVector(105, 620, 180));
		Zone->FinishSpawning(Transform);
		Zone->SetActorLabel(Id.ToString());
		return Zone;
	};
	AProject2090MissionZone* Checkpoint = AddZone(TEXT("Checkpoint"), 10, TEXT("Reach the checkpoint"), -760.0);
	Checkpoint->bCheckpoint = true;
	Checkpoint->CheckpointOffset = FVector(95, 0, 101);
	AProject2090MissionZone* Encounter = AddZone(TEXT("Encounter"), 20, TEXT("Clear the infected encounter"), -380.0);
	Encounter->Type = EProject2090ObjectiveType::ClearEncounter;
	FProject2090EncounterSpawn& Enemy = Encounter->Encounter.AddDefaulted_GetRef();
	Enemy.Stage = EProject2090InfectionStage::Stage1;
	Enemy.Offset = FVector(1015, 0, 0);
	AddZone(TEXT("Exit"), 30, TEXT("Reach the exit beyond the barrier"), 1060.0);

	auto* Bounds = World->SpawnActor<ANavMeshBoundsVolume>(NavBoundsCenter, FRotator::ZeroRotator);
	NewObject<UActorFactoryBoxVolume>()->PostSpawnActor(nullptr, Bounds);
	const FVector BrushExtent = Bounds->GetComponentsBoundingBox(true).GetExtent();
	if (BrushExtent.GetMin() <= 0.0)
	{
		UE_LOG(LogTemp, Error, TEXT("The test mission navigation volume did not produce a brush."));
		return 1;
	}
	Bounds->SetActorScale3D(NavBoundsExtent / BrushExtent);
	Bounds->SetActorLabel(TEXT("Test mission navigation bounds"));
	Bounds->GetBrushComponent()->UpdateBounds();

	if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
	{
		// A commandlet does not run the editor tick that normally releases this lock after map loading.
		FlushAsyncLoading();
		Nav->RemoveNavigationBuildLock(ENavigationBuildLock::AsyncLoadLock, UNavigationSystemV1::ELockRemovalRebuildAction::NoRebuild);
		Nav->OnNavigationBoundsUpdated(Bounds);
		World->Tick(LEVELTICK_All, 0.05f);
		Nav->Build();
		if (ARecastNavMesh* Mesh = Cast<ARecastNavMesh>(Nav->GetDefaultNavDataInstance()))
		{
			Mesh->SetNavRenderingEnabled(true);
			Mesh->bDrawFilledPolys = true;
			Mesh->MarkPackageDirty();
		}
	}
	if (!VerifyMissionNavigation(*World))
	{
		UE_LOG(LogTemp, Error, TEXT("The test mission did not pass its navigation checks."));
		return 1;
	}

	World->EditorViews.SetNum(4);
	World->EditorViews[0] = FLevelViewportInfo(FVector(-2200, -1550, 1550), FRotator(-27, 38, 0), 2048.0f);
	return UEditorLoadingAndSavingUtils::SaveMap(World, MissionPackage) ? 0 : 1;
#else
	return 1;
#endif
}
