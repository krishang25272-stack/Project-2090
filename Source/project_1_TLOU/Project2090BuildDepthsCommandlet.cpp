#include "Project2090BuildDepthsCommandlet.h"

#if WITH_EDITOR
#include "ActorFactories/ActorFactoryBoxVolume.h"
#include "Components/BrushComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionNoise.h"
#include "Materials/MaterialExpressionPixelNormalWS.h"
#include "Materials/MaterialExpressionSaturate.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Materials/MaterialExpressionWorldPosition.h"
#include "Misc/PackageName.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavMesh/RecastNavMesh.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "Project2090Mission.h"
#include "UObject/SavePackage.h"

namespace Project2090Depths
{
	constexpr TCHAR MapPath[] = TEXT("/Game/Project2090/Generated/Lvl_2090_Depths");
	constexpr TCHAR SurfacePath[] = TEXT("/Game/Project2090/Generated/M_2090Weathered");
	constexpr TCHAR StartTag[] = TEXT("Project2090IntroStart");

	UMaterial* WeatheredSurface()
	{
		if (FPackageName::DoesPackageExist(SurfacePath))
		{
			auto* Saved = LoadObject<UMaterial>(nullptr, *(FString(SurfacePath) + TEXT(".M_2090Weathered")));
			return Saved && Saved->GetUsageByFlag(MATUSAGE_InstancedStaticMeshes) ? Saved : nullptr;
		}

		auto* Material = NewObject<UMaterial>(CreatePackage(SurfacePath), TEXT("M_2090Weathered"), RF_Public | RF_Standalone);
		Material->SetUsageByFlag(MATUSAGE_InstancedStaticMeshes, true);
		const auto Add = [Material](auto* Node, int32 X, int32 Y)
		{
			Node->MaterialExpressionEditorX = X;
			Node->MaterialExpressionEditorY = Y;
			Material->GetExpressionCollection().AddExpression(Node);
			return Node;
		};

		// A continuous world-space pattern keeps the grain the same size across scaled modules.
		auto* Position = Add(NewObject<UMaterialExpressionWorldPosition>(Material), -1120, 180);
		auto* Noise = Add(NewObject<UMaterialExpressionNoise>(Material), -860, 180);
		Noise->Position.Connect(0, Position);
		Noise->NoiseFunction = NOISEFUNCTION_ValueALU;
		Noise->Scale = 0.014f;
		Noise->Levels = 2;
		Noise->LevelScale = 5.0f;
		Noise->OutputMin = 0.0f;
		Noise->OutputMax = 1.0f;
		auto* Low = Add(NewObject<UMaterialExpressionVectorParameter>(Material), -850, -265);
		Low->ParameterName = TEXT("LowColor");
		Low->DefaultValue = FLinearColor(0.032f, 0.044f, 0.047f);
		auto* High = Add(NewObject<UMaterialExpressionVectorParameter>(Material), -850, -80);
		High->ParameterName = TEXT("HighColor");
		High->DefaultValue = FLinearColor(0.20f, 0.22f, 0.21f);
		auto* Tint = Add(NewObject<UMaterialExpressionLinearInterpolate>(Material), -320, -130);
		Tint->A.Connect(0, Low);
		Tint->B.Connect(0, High);
		Tint->Alpha.Connect(0, Noise);

		// Brighter patches reflect the emergency lights more strongly on upward-facing surfaces.
		auto* Normal = Add(NewObject<UMaterialExpressionPixelNormalWS>(Material), -1130, 520);
		auto* Z = Add(NewObject<UMaterialExpressionComponentMask>(Material), -890, 520);
		Z->Input.Connect(0, Normal);
		Z->R = Z->G = Z->A = false;
		Z->B = true;
		auto* Up = Add(NewObject<UMaterialExpressionSaturate>(Material), -675, 520);
		Up->Input.Connect(0, Z);
		auto* Wet = Add(NewObject<UMaterialExpressionMultiply>(Material), -460, 365);
		Wet->A.Connect(0, Up);
		Wet->B.Connect(0, Noise);
		auto* Rough = Add(NewObject<UMaterialExpressionLinearInterpolate>(Material), -240, 260);
		Rough->ConstA = 0.64f;
		Rough->ConstB = 0.10f;
		Rough->Alpha.Connect(0, Wet);
		auto* Glow = Add(NewObject<UMaterialExpressionScalarParameter>(Material), -540, -420);
		Glow->ParameterName = TEXT("Glow");
		Glow->DefaultValue = 0.0f;
		auto* Light = Add(NewObject<UMaterialExpressionMultiply>(Material), -250, -355);
		Light->A.Connect(0, High);
		Light->B.Connect(0, Glow);
		auto* Inputs = Material->GetEditorOnlyData();
		Inputs->BaseColor.Connect(0, Tint);
		Inputs->Roughness.Connect(0, Rough);
		Inputs->EmissiveColor.Connect(0, Light);
		Material->PostEditChange();
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		const FString File = FPackageName::LongPackageNameToFilename(SurfacePath, FPackageName::GetAssetPackageExtension());
		return UPackage::SavePackage(Material->GetPackage(), Material, *File, Args) ? Material : nullptr;
	}

	bool CreateShell(UWorld& World, UMaterial& Material)
	{
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (!Cube)
		{
			return false;
		}
		struct FBlock
		{
			const TCHAR* Name;
			FVector Center;
			FVector Size;
		};
		const FBlock Blocks[] = {
			{TEXT("Platform deck"), {3500, 0, -25}, {8000, 1100, 50}},
			{TEXT("Utility deck"), {2850, 1275, -25}, {1700, 1450, 50}},
			{TEXT("Signal hall deck"), {9500, 0, -25}, {4000, 3200, 50}},
			{TEXT("Platform roof"), {3500, 0, 540}, {8000, 1100, 40}},
			{TEXT("Utility roof"), {2850, 1275, 540}, {1700, 1450, 40}},
			{TEXT("Signal hall roof"), {9500, 0, 1120}, {4000, 3200, 40}},
			{TEXT("Entry bulkhead"), {-520, 0, 260}, {40, 1100, 520}},
			{TEXT("Tunnel wall"), {3500, -570, 260}, {8000, 40, 520}},
			{TEXT("Intake wall"), {750, 570, 260}, {2500, 40, 520}},
			{TEXT("Platform wall"), {5600, 570, 260}, {3800, 40, 520}},
			{TEXT("Utility west"), {1980, 1275, 260}, {40, 1450, 520}},
			{TEXT("Utility east"), {3720, 1275, 260}, {40, 1450, 520}},
			{TEXT("Utility back"), {2850, 2020, 260}, {1700, 40, 520}},
			{TEXT("Archive wall"), {9500, -1620, 550}, {4000, 40, 1100}},
			{TEXT("Signal wall"), {9500, 1620, 550}, {4000, 40, 1100}},
			{TEXT("Transmitter wall"), {11520, 0, 550}, {40, 3200, 1100}},
			{TEXT("West return A"), {7480, -1075, 550}, {40, 1050, 1100}},
			{TEXT("West return B"), {7480, 1075, 550}, {40, 1050, 1100}},
			{TEXT("Hall lintel"), {7480, 0, 830}, {40, 1100, 540}},
			{TEXT("Air handler"), {1670, 370, 125}, {270, 340, 250}},
			{TEXT("Switch bank"), {2330, 990, 140}, {270, 480, 280}},
			{TEXT("Battery enclosure"), {3410, 1410, 127.5}, {360, 580, 255}},
			{TEXT("Platform plinth"), {4610, 407, 77.5}, {425, 225, 155}},
			{TEXT("Service trunk"), {5730, -410, 120}, {510, 260, 240}},
			{TEXT("Lift column"), {7000, -385, 165}, {220, 310, 330}},
			{TEXT("Compressor bed"), {8550, 840, 180}, {540, 700, 360}},
			{TEXT("Archive bank"), {9750, -930, 230}, {440, 770, 460}},
			{TEXT("Relay plinth"), {10310, 1110, 112.5}, {430, 650, 225}}
		};
		for (const FBlock& Block : Blocks)
		{
			auto* Actor = World.SpawnActor<AStaticMeshActor>(Block.Center, FRotator::ZeroRotator);
			if (!Actor)
			{
				return false;
			}
			Actor->SetActorLabel(Block.Name);
			Actor->SetActorScale3D(Block.Size / 100.0);
			auto* Mesh = Actor->GetStaticMeshComponent();
			Mesh->SetStaticMesh(Cube);
			Mesh->SetMaterial(0, &Material);
			Mesh->SetCollisionProfileName(TEXT("BlockAll"));
		}
		return true;
	}

	struct FStop
	{
		const TCHAR* Id;
		FVector Location;
		const TCHAR* Objective;
		const TCHAR* Prompt;
		FVector CheckpointOffset = FVector::ZeroVector;
	};
	const FStop Route[] = {
		{TEXT("DepthMask"), {1100,-310,0}, TEXT("Collect the mist mask"), TEXT("Equip mist mask"), {80,120,100}},
		{TEXT("DepthPower"), {2700,1560,0}, TEXT("Restore power in the maintenance bay"), TEXT("Reconnect emergency power")},
		{TEXT("DepthPlatform"), {4000,0,0}, TEXT("Clear the platform"), nullptr},
		{TEXT("DepthLift"), {6450,310,0}, TEXT("Restart the lift and replace the filter"), TEXT("Restart lift and refit filter"), {80,-120,100}},
		{TEXT("DepthArchive"), {8270,-990,0}, TEXT("Recover the research log"), TEXT("Read archive"), {80,120,100}},
		{TEXT("DepthHall"), {9000,0,0}, TEXT("Clear the signal hall"), nullptr},
		{TEXT("DepthSignal"), {11000,690,0}, TEXT("Transmit the research log"), TEXT("Send the last signal")}
	};

	bool CreateRoute(UWorld& World)
	{
		auto* Start = World.SpawnActor<APlayerStart>(FVector(0,0,100), FRotator::ZeroRotator);
		if (!Start)
		{
			return false;
		}
		Start->Tags.Add(StartTag);
		Start->SetActorLabel(StartTag);
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Route); ++Index)
		{
			const FStop& Stop = Route[Index];
			const FTransform Transform(Stop.Location);
			auto* Zone = World.SpawnActorDeferred<AProject2090MissionZone>(AProject2090MissionZone::StaticClass(), Transform);
			if (!Zone)
			{
				return false;
			}
			Zone->ObjectiveId = Stop.Id;
			Zone->Tags.Add(Zone->ObjectiveId);
			Zone->Order = 10 * (Index + 1);
			Zone->ObjectiveText = FText::FromString(Stop.Objective);
			Zone->bCheckpoint = !Stop.CheckpointOffset.IsZero();
			if (Zone->bCheckpoint)
			{
				Zone->CheckpointOffset = Stop.CheckpointOffset;
			}
			if (Stop.Prompt)
			{
				Zone->Type = EProject2090ObjectiveType::Interact;
				Zone->InteractionPrompt = FText::FromString(Stop.Prompt);
			}
			else
			{
				const bool bHall = Zone->ObjectiveId == TEXT("DepthHall");
				Zone->Type = EProject2090ObjectiveType::ClearEncounter;
				Zone->SetTriggerExtent(FVector(150, bHall ? 1600 : 550, 220));
				Zone->Encounter.SetNum(2);
				Zone->Encounter[0].Stage = bHall ? EProject2090InfectionStage::Stage2 : EProject2090InfectionStage::Stage1;
				Zone->Encounter[0].Offset = bHall ? FVector(1000,-225,0) : FVector(900,-135,0);
				Zone->Encounter[1].Stage = bHall ? EProject2090InfectionStage::Stage3 : EProject2090InfectionStage::Stage2;
				Zone->Encounter[1].Offset = bHall ? FVector(1700,230,0) : FVector(1500,155,0);
			}
			Zone->FinishSpawning(Transform);
			Zone->SetActorLabel(Stop.Id);
		}
		return true;
	}

	bool BakePaths(UWorld& World)
	{
		auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World);
		auto* Bounds = World.SpawnActor<ANavMeshBoundsVolume>(FVector(5500,200,55), FRotator::ZeroRotator);
		if (!Bounds || !Nav)
		{
			return false;
		}
		NewObject<UActorFactoryBoxVolume>()->PostSpawnActor(ANavMeshBoundsVolume::StaticClass(), Bounds);
		const FVector Extent = Bounds->GetComponentsBoundingBox(true).GetExtent();
		if (Extent.GetMin() <= 0)
		{
			return false;
		}
		Bounds->SetActorScale3D(FVector(6250, 2050, 230) / Extent);
		Bounds->SetActorLabel(TEXT("Depths walkable area"));
		Bounds->GetBrushComponent()->UpdateBounds();
		FlushAsyncLoading();
		Nav->RemoveNavigationBuildLock(ENavigationBuildLock::AsyncLoadLock, UNavigationSystemV1::ELockRemovalRebuildAction::NoRebuild);
		Nav->OnNavigationBoundsUpdated(Bounds);
		World.Tick(LEVELTICK_All, 0.05f);
		Nav->Build();
		return true;
	}

	bool Verify(UWorld& World)
	{
		auto* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(&World);
		auto* Mesh = Nav ? Cast<ARecastNavMesh>(Nav->GetDefaultNavDataInstance()) : nullptr;
		if (!Mesh || World.GetWorldSettings()->DefaultGameMode != AProject2090DepthsGameMode::StaticClass())
		{
			return false;
		}
		TActorIterator<APlayerStart> Start(&World);
		FNavLocation Previous;
		const FVector SearchExtent(48,48,85);
		if (!Start || !Start->ActorHasTag(StartTag) || !Nav->ProjectPointToNavigation(
			Start->GetActorLocation() - FVector(0,0,100), Previous, SearchExtent, Mesh))
		{
			return false;
		}
		const auto Connected = [&](const FNavLocation& From, FVector Point, FNavLocation& To)
		{
			if (!Nav->ProjectPointToNavigation(Point, To, SearchExtent, Mesh))
			{
				return false;
			}
			const auto* Path = UNavigationSystemV1::FindPathToLocationSynchronously(&World, From.Location, To.Location, Mesh);
			return Path && Path->IsValid() && !Path->IsPartial();
		};
		TArray<AProject2090MissionZone*> Zones;
		for (TActorIterator<AProject2090MissionZone> It(&World); It; ++It)
		{
			Zones.Add(*It);
		}
		Zones.Sort([](const AProject2090MissionZone& A, const AProject2090MissionZone& B) { return A.Order < B.Order; });
		if (Zones.Num() != UE_ARRAY_COUNT(Route))
		{
			return false;
		}
		for (int32 Index = 0; Index < Zones.Num(); ++Index)
		{
			const auto* Zone = Zones[Index];
			const FStop& Stop = Route[Index];
			FNavLocation Current;
			if (Zone->ObjectiveId != Stop.Id || Zone->bCheckpoint != !Stop.CheckpointOffset.IsZero()
				|| Zone->Type != (Stop.Prompt ? EProject2090ObjectiveType::Interact : EProject2090ObjectiveType::ClearEncounter)
				|| Zone->Encounter.Num() != (Stop.Prompt ? 0 : 2) || !Connected(Previous, Zone->GetActorLocation(), Current))
			{
				UE_LOG(LogTemp, Error, TEXT("Invalid or unreachable objective %s"), Stop.Id);
				return false;
			}
			for (const auto& Spawn : Zone->Encounter)
			{
				FNavLocation SpawnPoint;
				if (!Connected(Current, Zone->GetActorTransform().TransformPositionNoScale(Spawn.Offset), SpawnPoint))
				{
					UE_LOG(LogTemp, Error, TEXT("Unreachable encounter spawn at %s"), Stop.Id);
					return false;
				}
			}
			Previous = Current;
			if (Zone->bCheckpoint && !Connected(Current, Zone->GetCheckpointTransform().GetLocation() - FVector(0,0,100), Previous))
			{
				UE_LOG(LogTemp, Error, TEXT("Unreachable restart point at %s"), Stop.Id);
				return false;
			}
		}
		UE_LOG(LogTemp, Display, TEXT("Depths navigation verified for seven objectives, three checkpoints and four encounter spawns."));
		return true;
	}
}
#endif

UProject2090BuildDepthsCommandlet::UProject2090BuildDepthsCommandlet()
{
	IsClient = false;
	IsServer = false;
	IsEditor = true;
	LogToConsole = true;
}

int32 UProject2090BuildDepthsCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	using namespace Project2090Depths;
	UMaterial* Surface = GEditor ? WeatheredSurface() : nullptr;
	if (!Surface)
	{
		UE_LOG(LogTemp, Error, TEXT("Could not create or validate %s"), SurfacePath);
		return 1;
	}
	const bool bExisting = FPackageName::DoesPackageExist(MapPath);
	UWorld* World = bExisting ? UEditorLoadingAndSavingUtils::LoadMap(MapPath) : GEditor->NewMap();
	if (!World)
	{
		return 1;
	}
	if (!bExisting)
	{
		World->GetWorldSettings()->DefaultGameMode = AProject2090DepthsGameMode::StaticClass();
		if (!CreateShell(*World, *Surface) || !CreateRoute(*World) || !BakePaths(*World))
		{
			UE_LOG(LogTemp, Error, TEXT("Could not build the tunnel and signal hall."));
			return 1;
		}
	}
	if (!Verify(*World))
	{
		UE_LOG(LogTemp, Error, TEXT("Depths failed route validation."));
		return 1;
	}
	return bExisting || UEditorLoadingAndSavingUtils::SaveMap(World, MapPath) ? 0 : 1;
#else
	return 1;
#endif
}
