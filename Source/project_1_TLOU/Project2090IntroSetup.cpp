#include "Project2090IntroSetup.h"

#include "Components/ArrowComponent.h"

#if WITH_EDITOR
#include "ActorFactories/ActorFactoryBoxVolume.h"
#include "Animation/AnimBlueprint.h"
#include "AnimGraphNode_LinkedInputPose.h"
#include "AnimGraphNode_Root.h"
#include "Components/BrushComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "Editor.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Factories/AnimBlueprintFactory.h"
#include "FileHelpers.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavMesh/RecastNavMesh.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Project2090EquipmentAnimation.h"
#include "Project2090Mission.h"
#include "UObject/SavePackage.h"
#include "project_1_TLOUPlayerController.h"

namespace
{
	const TCHAR* LayerPackage = TEXT("/Game/Project2090/Generated/ABP_2090EquipmentLayer");
	const TCHAR* MenuPackage = TEXT("/Game/Project2090/Generated/Lvl_2090_MainMenu");
	const TCHAR* PreviewPackage = TEXT("/Game/Project2090/Generated/Lvl_2090_Intro");
	const TCHAR* CityPackage = TEXT("/Game/Project2090/Generated/Lvl_01_AbandonedCity_Playable");

	FVector GetDiscoveryLocation(const AProject2090IntroLayout& Route)
	{
		return Route.Relay->GetComponentLocation() - Route.Relay->GetForwardVector() * 310.0;
	}

	bool ValidateRouteNavigation(const AProject2090IntroLayout& Route)
	{
		UWorld* World = Route.GetWorld();
		auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
		auto* Mesh = Nav ? Cast<ARecastNavMesh>(Nav->GetDefaultNavDataInstance()) : nullptr;
		if (!Mesh)
		{
			UE_LOG(LogTemp, Warning, TEXT("No Recast NavMesh exists. Install City Mission and run Build Paths before validating."));
			return false;
		}
		Mesh->SetNavRenderingEnabled(true);
		Mesh->bDrawFilledPolys = true;
		const TPair<const TCHAR*, FVector> Landmarks[] = {
			{TEXT("Start"), Route.GetActorLocation()}, {TEXT("Checkpoint"), Route.Checkpoint->GetComponentLocation()},
			{TEXT("Relay discovery"), GetDiscoveryLocation(Route)}, {TEXT("Relay"), Route.Relay->GetComponentLocation()},
			{TEXT("Encounter"), Route.Encounter->GetComponentLocation()}, {TEXT("First infected"), Route.FirstInfected->GetComponentLocation()},
			{TEXT("Evacuation"), Route.Evacuation->GetComponentLocation()}
		};
		FNavLocation Previous;
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Landmarks); ++Index)
		{
			FNavLocation Point;
			if (!Nav->ProjectPointToNavigation(Landmarks[Index].Value, Point, FVector(85, 85, 165), Mesh))
			{
				UE_LOG(LogTemp, Warning, TEXT("No walkable NavMesh near %s. Place the marker on the floor and rebuild paths."),
					Landmarks[Index].Key);
				return false;
			}
			if (Index > 0)
			{
				const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World, Previous.Location, Point.Location, Mesh);
				if (!Path || !Path->IsValid() || Path->IsPartial())
				{
					UE_LOG(LogTemp, Warning, TEXT("No complete path from %s to %s. Check for obstacles and gaps in the NavMesh."),
						Landmarks[Index - 1].Key, Landmarks[Index].Key);
					return false;
				}
			}
			Previous = Point;
		}
		UE_LOG(LogTemp, Display, TEXT("Project 2090 navigation verified at every route landmark from entry to evacuation."));
		return true;
	}

	template<class T>
	T* FindOrSpawn(UWorld& World, FName Id, const FTransform& Transform)
	{
		for (TActorIterator<T> It(&World); It; ++It)
		{
			if (It->ActorHasTag(Id) && It->GetLevel() == World.PersistentLevel)
			{
				It->Modify();
				It->SetActorTransform(Transform);
				return *It;
			}
		}
		FActorSpawnParameters Spawn;
		Spawn.OverrideLevel = World.PersistentLevel;
		Spawn.ObjectFlags |= RF_Transactional;
		T* Actor = World.SpawnActor<T>(T::StaticClass(), Transform, Spawn);
		if (Actor)
		{
			Actor->Tags.Add(Id);
			Actor->SetActorLabel(Id.ToString());
		}
		return Actor;
	}

	ANavMeshBoundsVolume* InstallRoute(AProject2090IntroLayout& Route)
	{
		UWorld& World = *Route.GetWorld();
		World.GetWorldSettings()->Modify();
		World.GetWorldSettings()->DefaultGameMode = AProject2090IntroGameMode::StaticClass();
		const FRotator Rotation(0, Route.GetActorRotation().Yaw, 0);
		const FVector Start = Route.GetActorLocation();
		FindOrSpawn<APlayerStart>(World, TEXT("Project2090IntroStart"), FTransform(Rotation, Start + FVector(0, 0, 100)));

		const FVector Relay = Route.Relay->GetComponentLocation();
		const FVector Discovery = GetDiscoveryLocation(Route);
		const auto Zone = [&World, Rotation](FName Id, int32 Order, const TCHAR* Text, FVector Location,
			EProject2090ObjectiveType Type, const FVector& Extent)
		{
			auto* Actor = FindOrSpawn<AProject2090MissionZone>(World, Id, FTransform(Rotation, Location));
			Actor->ObjectiveId = Id;
			Actor->Order = Order;
			Actor->ObjectiveText = FText::FromString(Text);
			Actor->Type = Type;
			Actor->SetTriggerExtent(Extent);
			Actor->RerunConstructionScripts();
			return Actor;
		};
		auto* Checkpoint = Zone(TEXT("IntroCheckpoint"), 10, TEXT("Reach the first checkpoint"), Route.Checkpoint->GetComponentLocation(),
			EProject2090ObjectiveType::ReachZone, FVector(120, 245, 165));
		Checkpoint->bCheckpoint = true;
		Checkpoint->CheckpointOffset = FVector(-65, 0, 102);
		Zone(TEXT("IntroDiscovery"), 20, TEXT("Find the emergency communication point"), Discovery,
			EProject2090ObjectiveType::ReachZone, FVector(105, 220, 170));
		auto* RelayZone = Zone(TEXT("IntroRelay"), 30, TEXT("Activate the emergency relay"), Relay,
			EProject2090ObjectiveType::Interact, FVector(110, 135, 155));
		RelayZone->InteractionPrompt = NSLOCTEXT("Project2090", "UseRelay", "Activate relay");
		auto* Encounter = Zone(TEXT("IntroEncounter"), 40, TEXT("Clear the infected encounter"), Route.Encounter->GetComponentLocation(),
			EProject2090ObjectiveType::ClearEncounter, FVector(145, 260, 175));
		Encounter->Encounter.SetNum(1);
		Encounter->Encounter[0].Stage = EProject2090InfectionStage::Stage1;
		Encounter->Encounter[0].Offset = Encounter->GetActorTransform().InverseTransformPositionNoScale(Route.FirstInfected->GetComponentLocation());
		Zone(TEXT("IntroEvacuation"), 50, TEXT("Reach the evacuation point"), Route.Evacuation->GetComponentLocation(),
			EProject2090ObjectiveType::ReachZone, FVector(180, 260, 175));

		FBox Box(ForceInit);
		for (const FVector Point : { Start, Route.Checkpoint->GetComponentLocation(), Discovery, Relay,
			Route.Encounter->GetComponentLocation(), Route.FirstInfected->GetComponentLocation(), Route.Evacuation->GetComponentLocation() })
		{
			Box += Point;
		}
		Box = Box.ExpandBy(FVector(Route.NavigationMargin, Route.NavigationMargin, 260));
		auto* Bounds = FindOrSpawn<ANavMeshBoundsVolume>(World, TEXT("Project2090IntroNavBounds"),
			FTransform(FRotator::ZeroRotator, Box.GetCenter()));
		if (!Bounds)
		{
			return nullptr;
		}
		if (!Bounds->Brush)
		{
			NewObject<UActorFactoryBoxVolume>()->PostSpawnActor(ANavMeshBoundsVolume::StaticClass(), Bounds);
		}
		const FVector Extent = Bounds->GetComponentsBoundingBox(true).GetExtent();
		if (Extent.GetMin() <= 0.0)
		{
			return nullptr;
		}
		Bounds->SetActorScale3D(Box.GetExtent() / Extent);
		Bounds->GetBrushComponent()->UpdateBounds();
		if (auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World))
		{
			Nav->OnNavigationBoundsUpdated(Bounds);
		}
		World.MarkPackageDirty();
		return Bounds;
	}

	bool SaveEquipmentLayer()
	{
		if (FPackageName::DoesPackageExist(LayerPackage))
		{
			return true;
		}
		auto* Mannequin = LoadObject<USkeletalMesh>(nullptr,
			TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
		if (!Mannequin || !Mannequin->GetSkeleton())
		{
			return false;
		}
		UPackage* Package = CreatePackage(LayerPackage);
		auto* Factory = NewObject<UAnimBlueprintFactory>();
		Factory->ParentClass = UProject2090EquipmentAnimation::StaticClass();
		Factory->TargetSkeleton = Mannequin->GetSkeleton();
		Factory->PreviewSkeletalMesh = Mannequin;
		auto* Blueprint = Cast<UAnimBlueprint>(Factory->FactoryCreateNew(UAnimBlueprint::StaticClass(), Package,
			TEXT("ABP_2090EquipmentLayer"), RF_Public | RF_Standalone, nullptr, GWarn));
		if (!Blueprint)
		{
			return false;
		}
		TArray<UEdGraph*> Graphs;
		Blueprint->GetAllGraphs(Graphs);
		for (UEdGraph* Graph : Graphs)
		{
			TArray<UAnimGraphNode_Root*> Roots;
			Graph->GetNodesOfClass(Roots);
			if (Roots.IsEmpty())
			{
				continue;
			}
			FGraphNodeCreator<UAnimGraphNode_LinkedInputPose> Creator(*Graph);
			auto* Input = Creator.CreateNode();
			Input->Node.Name = FAnimNode_LinkedInputPose::DefaultInputPoseName;
			Input->NodePosX = -250;
			Creator.Finalize();
			UEdGraphPin** From = Input->Pins.FindByPredicate([](const UEdGraphPin* Pin) { return Pin->Direction == EGPD_Output; });
			UEdGraphPin** To = Roots[0]->Pins.FindByPredicate([](const UEdGraphPin* Pin) { return Pin->Direction == EGPD_Input; });
			if (!From || !To)
			{
				return false;
			}
			(*From)->MakeLinkTo(*To);
			FKismetEditorUtilities::CompileBlueprint(Blueprint);
			if (Blueprint->Status == BS_Error)
			{
				return false;
			}
			Package->MarkPackageDirty();
			FSavePackageArgs Args;
			Args.TopLevelFlags = RF_Public | RF_Standalone;
			const FString Filename = FPackageName::LongPackageNameToFilename(LayerPackage, FPackageName::GetAssetPackageExtension());
			return UPackage::SavePackage(Package, Blueprint, *Filename, Args);
		}
		return false;
	}
}
#endif

AProject2090IntroLayout::AProject2090IntroLayout()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Start")));
	const auto Marker = [this](FName Name, FVector Location)
	{
		UArrowComponent* Arrow = CreateDefaultSubobject<UArrowComponent>(Name);
		Arrow->SetupAttachment(RootComponent);
		Arrow->SetRelativeLocation(Location);
		Arrow->SetHiddenInGame(true);
		return Arrow;
	};
	Checkpoint = Marker(TEXT("Checkpoint"), FVector(470, 0, 0));
	Relay = Marker(TEXT("Relay"), FVector(1470, 0, 0));
	Encounter = Marker(TEXT("Encounter"), FVector(2190, 0, 0));
	FirstInfected = Marker(TEXT("FirstInfected"), FVector(3060, 0, 0));
	Evacuation = Marker(TEXT("Evacuation"), FVector(4070, 0, 0));
}

void AProject2090IntroLayout::InstallCityMission()
{
#if WITH_EDITOR
	UWorld* World = GetWorld();
	if (!World || World->IsGameWorld() || World->GetPackage()->GetName() != CityPackage)
	{
		UE_LOG(LogTemp, Warning, TEXT("Save the city copy as %s and run Install City Mission there."), CityPackage);
		return;
	}
	if (InstallRoute(*this))
	{
		UE_LOG(LogTemp, Display, TEXT("City mission actors and route bounds are ready. Run Build Paths, then Validate City Navigation and save."));
	}
#endif
}

void AProject2090IntroLayout::ValidateCityNavigation()
{
#if WITH_EDITOR
	if (UWorld* World = GetWorld(); World && !World->IsGameWorld() && World->GetPackage()->GetName() == CityPackage)
	{
		ValidateRouteNavigation(*this);
	}
#endif
}

UProject2090BuildIntroCommandlet::UProject2090BuildIntroCommandlet()
{
	IsClient = false;
	IsServer = false;
	IsEditor = true;
	LogToConsole = true;
}

int32 UProject2090BuildIntroCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	if (!GEditor || !SaveEquipmentLayer())
	{
		UE_LOG(LogTemp, Error, TEXT("Could not generate the equipment animation layer."));
		return 1;
	}
	if (!FPackageName::DoesPackageExist(MenuPackage))
	{
		UWorld* Menu = GEditor->NewMap();
		Menu->GetWorldSettings()->DefaultGameMode = AProject2090FrontEndMode::StaticClass();
		if (!UEditorLoadingAndSavingUtils::SaveMap(Menu, MenuPackage))
		{
			return 1;
		}
	}
	if (FPackageName::DoesPackageExist(PreviewPackage))
	{
		UWorld* Preview = UEditorLoadingAndSavingUtils::LoadMap(PreviewPackage);
		if (!Preview)
		{
			return 1;
		}
		TActorIterator<AProject2090IntroLayout> Route(Preview);
		return Route && ValidateRouteNavigation(**Route) ? 0 : 1;
	}
	UWorld* World = GEditor->NewMap();
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!World || !Cube)
	{
		return 1;
	}
	const auto Block = [World, Cube](const TCHAR* Name, FVector Point, FVector Size)
	{
		auto* Actor = World->SpawnActor<AStaticMeshActor>(Point, FRotator::ZeroRotator);
		Actor->SetActorLabel(Name);
		Actor->SetActorScale3D(Size / 100.0);
		Actor->GetStaticMeshComponent()->SetStaticMesh(Cube);
		Actor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
	};
	Block(TEXT("Intro route pavement"), FVector(0, 0, -25), FVector(5200, 1300, 50));
	Block(TEXT("North boundary"), FVector(0, 640, 110), FVector(5200, 30, 220));
	Block(TEXT("South boundary"), FVector(0, -640, 110), FVector(5200, 30, 220));
	Block(TEXT("Emergency relay cabinet"), FVector(-680, 95, 58), FVector(70, 45, 116));
	Block(TEXT("Encounter barrier"), FVector(490, 0, 120), FVector(105, 320, 240));
	auto* Sun = World->SpawnActor<ADirectionalLight>(FVector(0, 0, 500), FRotator(-49, -26, 0));
	Sun->GetLightComponent()->SetIntensity(4.0f);

	auto* Route = World->SpawnActor<AProject2090IntroLayout>(FVector(-2150, 0, 0), FRotator::ZeroRotator);
	auto* Bounds = InstallRoute(*Route);
	auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	if (!Bounds || !Nav)
	{
		return 1;
	}
	FlushAsyncLoading();
	Nav->RemoveNavigationBuildLock(ENavigationBuildLock::AsyncLoadLock, UNavigationSystemV1::ELockRemovalRebuildAction::NoRebuild);
	World->Tick(LEVELTICK_All, 0.05f);
	Nav->Build();
	return ValidateRouteNavigation(*Route) && UEditorLoadingAndSavingUtils::SaveMap(World, PreviewPackage) ? 0 : 1;
#else
	return 1;
#endif
}
