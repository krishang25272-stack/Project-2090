#if WITH_DEV_AUTOMATION_TESTS

#include "AIController.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Camera/CameraActor.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "Project2090HealthComponent.h"
#include "Project2090ImpactEffect.h"
#include "Project2090Infected.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"
#include "project_1_TLOUCharacter.h"
#include "project_1_TLOUPlayerController.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProject2090InfectedAppearanceTest, "Project2090.Gameplay.InfectedAppearance",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FProject2090InfectedAppearanceTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GetCurrentPlayWorld();
	auto* Controller = World ? Cast<Aproject_1_TLOUPlayerController>(World->GetFirstPlayerController()) : nullptr;
	if (!TestNotNull(TEXT("Player controller in the first-party intro map"), Controller))
	{
		return false;
	}
	Controller->ChooseMenuAction(EProject2090MenuChoice::Continue);
	TArray<AProject2090Infected*> Creatures;
	TArray<UStaticMeshComponent*> CloakingParts;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const FVector Position = Index == 1 ? FVector(-1590, 37, 97) : FVector(-1690, (Index - 1) * 140, 97);
		auto* Creature = AProject2090Infected::SpawnInfected(World, static_cast<EProject2090InfectionStage>(Index),
			FTransform(FRotator(0, 180, 0), Position));
		if (!TestNotNull(TEXT("Stage creature spawns"), Creature))
		{
			continue;
		}
		Creatures.Add(Creature);
		TestNotNull(TEXT("The existing animation graph supplies the creature pose layer"),
			Cast<UProject2090EquipmentAnimation>(Creature->GetMesh()->GetPostProcessInstance()));
		if (AController* AI = Creature->GetController())
		{
			AI->UnPossess();
		}
		TestTrue(TEXT("The body uses the original procedural surface"), Creature->GetMesh()->GetMaterial(0)
			&& Creature->GetMesh()->GetMaterial(0)->GetMaterial()->GetFName() == TEXT("M_InfectedOrganic"));
		int32 Parts = 0;
		for (USceneComponent* Child : Creature->GetMesh()->GetAttachChildren())
		{
			if (auto* Decoration = Cast<UStaticMeshComponent>(Child))
			{
				++Parts;
				const UStaticMesh* Shape = Decoration->GetStaticMesh();
				TestTrue(TEXT("Adornment uses the stage geometry and cannot affect collision or navigation"),
					Shape && Shape->GetNumTriangles(0) > 0 && Shape->GetFName() ==
						(Index == 2 ? TEXT("SM_InfectedCarapace") : TEXT("SM_InfectedNodule"))
					&& Decoration->GetCollisionEnabled() == ECollisionEnabled::NoCollision
					&& !Decoration->CanEverAffectNavigation());
				if (Index < 2)
				{
					CloakingParts.Add(Decoration);
				}
			}
		}
		TestEqual(TEXT("The stage has its full configured set of adornments"), Parts, Index == 0 ? 2 : (Index == 1 ? 6 : 8));
	}
	if (Creatures.Num() != 3)
	{
		return false;
	}
	const FVector View(-1950, 0, 113);
	const FVector SlideStart = Creatures[0]->GetActorLocation();
	ACameraActor* Camera = World->SpawnActor<ACameraActor>(View, FRotator::ZeroRotator);
	Controller->SetViewTarget(Camera);
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.65f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Creatures]
	{
		for (const auto* Creature : Creatures)
		{
			auto* Idle = Creature->GetMesh()->GetSingleNodeInstance();
			TestTrue(TEXT("Each visible creature evaluates the idle clip under the pose layer"),
				Idle && Idle->IsPlaying() && GetNameSafe(Idle->GetCurrentAsset()) == TEXT("MM_Idle"));
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("CaptureInfected")))
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / TEXT("InfectedStages.png"), true, false);
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.30f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Creatures]
	{
		using EZone = EProject2090ResponseZone;
		auto* Heavy = Creatures[2];
		const FVector Center = Heavy->GetActorLocation();
		const FVector Side = Heavy->GetActorRightVector();
		const FVector Mobility = Center - FVector(0, 0, 48);
		const FVector Exposed = Center - Side * 23 + FVector(0, 0, 33);
		const FVector Armoured = Center + Side * 25 + FVector(0, 0, 33);
		TestEqual(TEXT("Core is the default response"), Heavy->GetResponseZone(Center + FVector(0, 0, 24)), EZone::Core);
		TestEqual(TEXT("Exposed region responds with bonus damage"), Heavy->GetResponseZone(Exposed), EZone::Exposed);
		TestEqual(TEXT("Armoured region responds with reduced damage"), Heavy->GetResponseZone(Armoured), EZone::Armoured);
		TestTrue(TEXT("Exposed damage is amplified"), Heavy->ApplyArcadeImpact(10, Exposed, false, nullptr, nullptr) > 10.0f);
		TestTrue(TEXT("Armoured damage is reduced"), Heavy->ApplyArcadeImpact(10, Armoured, false, nullptr, nullptr) < 10.0f);
		Heavy->ApplyArcadeImpact(10, Mobility, false, nullptr, nullptr);
		TestTrue(TEXT("Mobility response slows the existing movement component"), Heavy->IsMobilityImpaired()
			&& Heavy->GetCharacterMovement()->MaxWalkSpeed < Heavy->GetStageSettings().ChaseSpeed);
		TestTrue(TEXT("Both light stages can cloak"), Creatures[0]->TryBecomeInvisible() && Creatures[1]->TryBecomeInvisible());
		TestFalse(TEXT("The armoured stage cannot cloak"), Creatures[2]->TryBecomeInvisible());
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.6f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Creatures, CloakingParts, Camera]
	{
		for (const auto* Part : CloakingParts)
		{
			TestFalse(TEXT("Cloak hides eyes and growths together with the body"), Part->IsVisible());
		}
		Creatures[0]->ApplyArcadeImpact(1000, Creatures[0]->GetActorLocation(), true, nullptr, nullptr);
		UGameplayStatics::ApplyDamage(Creatures[1], 1000.0f, nullptr, nullptr, nullptr);
		const FVector Inspect(-2090, -16, 218);
		Camera->SetActorLocationAndRotation(Inspect, (FVector(-1680, -12, 62) - Inspect).Rotation());
		for (const auto* Part : CloakingParts)
		{
			TestTrue(TEXT("Defeat restores the full visible body during cloak"), Part->IsVisible());
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.45f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Creatures, SlideStart]
	{
		TestTrue(TEXT("Heavy defeat gives a short backward displacement"),
			FVector::Dist2D(SlideStart, Creatures[0]->GetActorLocation()) > 20.0);
		auto* First = Creatures[0]->GetMesh()->GetSingleNodeInstance();
		auto* Second = Creatures[1]->GetMesh()->GetSingleNodeInstance();
		TestTrue(TEXT("The two variants play different compatible defeat clips"),
			First && Second && GetNameSafe(First->GetCurrentAsset()) == TEXT("MM_Death_Back_01")
			&& GetNameSafe(Second->GetCurrentAsset()) == TEXT("MM_Death_Right_01"));
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(3.1f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Creatures]
	{
		TestFalse(TEXT("Mobility impairment expires"), Creatures[2]->IsMobilityImpaired());
		TestEqual(TEXT("Movement speed recovers"), Creatures[2]->GetCharacterMovement()->MaxWalkSpeed,
			Creatures[2]->GetStageSettings().ChaseSpeed);
		for (int32 Index = 0; Index < 2; ++Index)
		{
			const auto* Enemy = Creatures[Index];
			const double Head = Enemy->GetMesh()->GetSocketLocation(TEXT("head")).Z;
			TestTrue(FString::Printf(TEXT("Defeat variant %d settles on the preview floor (head %.1f)"), Index + 1, Head),
				Head > 2.0 && Head < 66.0 && !Enemy->GetActorEnableCollision());
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("CaptureInfected")))
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / TEXT("DefeatVariations.png"), true, false);
		}
		return true;
	}));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.2f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProject2090InfectedTest, "Project2090.Gameplay.InfectedSmoke",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FProject2090InfectedTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GetCurrentPlayWorld();
	APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	Aproject_1_TLOUCharacter* Player = Controller ? Cast<Aproject_1_TLOUCharacter>(Controller->GetPawn()) : nullptr;
	if (!TestNotNull(TEXT("Template player in the runtime test world"), Player))
	{
		return false;
	}
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!TestNotNull(TEXT("Unreal navigation system"), Nav) || !TestNotNull(TEXT("Engine test floor mesh"), Cube))
	{
		return false;
	}
	TestNotNull(TEXT("Generated material for cloak and impact distortion"), LoadObject<UMaterialInterface>(nullptr,
		TEXT("/Game/Project2090/Generated/M_ArcadeDistortion.M_ArcadeDistortion")));

	const FTransform OriginalTransform = Player->GetActorTransform();
	const FRotator OriginalView = Controller->GetControlRotation();
	const FVector ArenaCenter(10000, 10000, 6000);
	const FVector Start = ArenaCenter + FVector(0, 0, 149);
	const FTransform FloorTransform(FRotator::ZeroRotator, ArenaCenter, FVector(48, 48, 1));
	AStaticMeshActor* Floor = World->SpawnActorDeferred<AStaticMeshActor>(AStaticMeshActor::StaticClass(),
		FloorTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!TestNotNull(TEXT("Transient arena floor"), Floor))
	{
		return false;
	}
	UStaticMeshComponent* FloorMesh = Floor->GetStaticMeshComponent();
	FloorMesh->SetMobility(EComponentMobility::Movable);
	FloorMesh->SetStaticMesh(Cube);
	FloorMesh->SetCollisionProfileName(TEXT("BlockAll"));
	FloorMesh->SetMobility(EComponentMobility::Static);
	Floor->FinishSpawning(FloorTransform);
	if (!TestTrue(TEXT("Transient floor has ground collision"), FloorMesh->GetStaticMesh() == Cube
		&& FloorMesh->IsCollisionEnabled()))
	{
		Floor->Destroy();
		return false;
	}

	ANavMeshBoundsVolume* Volume = World->SpawnActor<ANavMeshBoundsVolume>(ArenaCenter, FRotator::ZeroRotator);
	if (!TestNotNull(TEXT("Transient navigation bounds"), Volume))
	{
		Floor->Destroy();
		return false;
	}
	UBoxComponent* Bounds = NewObject<UBoxComponent>(Volume);
	Volume->AddInstanceComponent(Bounds);
	Bounds->SetupAttachment(Volume->GetRootComponent());
	Bounds->SetBoxExtent(FVector(2300, 2300, 250));
	Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bounds->RegisterComponent();
	Nav->OnNavigationBoundsUpdated(Volume);
	Nav->Build();

	Player->SetActorLocation(Start, false, nullptr, ETeleportType::TeleportPhysics);
	Controller->SetControlRotation(FRotator(-38, 0, 0));
	const auto Step = [](float Delay, TFunction<void()> Check)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(Delay));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Check = MoveTemp(Check)] { Check(); return true; }));
	};
	Step(0.30f, [=]
	{
		Player->GetCombatComponent()->StartPrimaryAction();
		Player->GetCombatComponent()->StopPrimaryAction();
	});
	Step(0.09f, [=, this]
	{
		TActorIterator<AProject2090ImpactEffect> Effect(World);
		if (TestTrue(TEXT("Contact with the arena spawns an environmental impact"), Effect && Effect->IsEnvironmentalImpact()))
		{
			TInlineComponentArray<UInstancedStaticMeshComponent*> ParticleMeshes;
			Effect->GetComponents(ParticleMeshes);
			TestTrue(TEXT("Environmental impact spawns both debris and dust"), ParticleMeshes.Num() == 2
				&& ParticleMeshes[0]->GetInstanceCount() > 0 && ParticleMeshes[1]->GetInstanceCount() > 0);
		}
	});

	struct FScenario
	{
		TWeakObjectPtr<AProject2090Infected> Stage1;
		TWeakObjectPtr<AProject2090Infected> Stage2;
		TWeakObjectPtr<AProject2090Infected> Stage3;
		FVector Stage3Start = FVector::ZeroVector;
		float HealthBeforeInteraction = 0.0f;
	};
	const TSharedRef<FScenario> Scenario = MakeShared<FScenario>();
	using EStage = EProject2090InfectionStage;
	using EState = EProject2090InfectedState;

	const double NavDeadline = FPlatformTime::Seconds() + 8.0;
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([=, this]
	{
		FNavLocation NavPoint;
		if (Nav->ProjectPointToNavigation(Start, NavPoint, FVector(150, 150, 230)))
		{
			return true;
		}
		if (FPlatformTime::Seconds() < NavDeadline)
		{
			return false;
		}
		AddError(TEXT("The ephemeral arena did not produce walkable Unreal navigation."));
		return true;
	}));
	Step(0.01f, [=, this]
	{
		Scenario->Stage3Start = Start + FVector(1850, 0, 0);
		Scenario->Stage3 = AProject2090Infected::SpawnInfected(World, EStage::Stage3,
			FTransform(FRotator(0, 180, 0), Scenario->Stage3Start));
		Controller->SetControlRotation(FRotator(0, 0, 0));
		Controller->ConsoleCommand(TEXT("Project2090SpawnInfected 1"), false);
		Controller->SetControlRotation(FRotator(0, 90, 0));
		Controller->ConsoleCommand(TEXT("Project2090SpawnInfected 2"), false);
		for (TActorIterator<AProject2090Infected> Enemy(World); Enemy; ++Enemy)
		{
			if (Enemy->GetInfectionStage() == EStage::Stage1)
			{
				Scenario->Stage1 = *Enemy;
			}
			else if (Enemy->GetInfectionStage() == EStage::Stage2)
			{
				Scenario->Stage2 = *Enemy;
			}
		}
		TestNotNull(TEXT("Stage 1 console spawn"), Scenario->Stage1.Get());
		TestNotNull(TEXT("Stage 2 console spawn"), Scenario->Stage2.Get());
		if (TestNotNull(TEXT("Stage 3 spawns"), Scenario->Stage3.Get()))
		{
			TestEqual(TEXT("Enemy begins idle"), Scenario->Stage3->GetInfectedState(), EState::Idle);
			TestFalse(TEXT("Stage 3 cannot cloak"), Scenario->Stage3->TryBecomeInvisible());
			TestEqual(TEXT("Stage 3 starts with a strong shield"), Scenario->Stage3->GetHealthComponent()->GetShield(), 115.0f);
		}
	});
	Step(0.41f, [=, this]
	{
		if (Scenario->Stage1.IsValid() && Scenario->Stage2.IsValid() && Scenario->Stage3.IsValid())
		{
			const AProject2090Infected* Fast = Scenario->Stage1.Get();
			AProject2090Infected* Medium = Scenario->Stage2.Get();
			const AAIController* AI = Fast->GetController<AAIController>();
			TestTrue(TEXT("Stage 1 pursues a player along a navigation path"), AI
				&& AI->GetMoveStatus() == EPathFollowingStatus::Moving && Fast->GetInfectedState() == EState::Chase);
			TestTrue(TEXT("Stages have fast, medium, and slow chase speeds"),
				Fast->GetStageSettings().ChaseSpeed > Medium->GetStageSettings().ChaseSpeed
				&& Medium->GetStageSettings().ChaseSpeed > Scenario->Stage3->GetStageSettings().ChaseSpeed);
			TestTrue(TEXT("Stage 1 and Stage 2 cloak on chase"), Fast->IsInvisible() && Medium->IsInvisible());
			TestFalse(TEXT("The cloaked mannequin's base mesh is hidden"), Fast->GetMesh()->IsVisible());
			TestTrue(TEXT("The cloaked mannequin keeps a visible cue component"),
				Fast->FindComponentByClass<UStaticMeshComponent>()->IsVisible());
			FHitResult Hit;
			const FVector FastLocation = Fast->GetActorLocation();
			World->LineTraceSingleByChannel(Hit, FastLocation + FVector(0, 0, 220), FastLocation, ECC_Visibility);
			TestTrue(TEXT("The invisible infected remains targetable"), Hit.GetActor() == Fast);

			UGameplayStatics::ApplyDamage(Medium, 20.0f, Controller, Player, nullptr);
			TestEqual(TEXT("Stage 2 shield partially absorbs damage"), Medium->GetHealthComponent()->GetShield(), 36.0f);
			TestEqual(TEXT("Remaining damage reaches Stage 2 health"), Medium->GetHealthComponent()->GetHealth(), 89.0f);
			TestEqual(TEXT("A hit triggers the stagger state"), Medium->GetInfectedState(), EState::HitReaction);
		}
		Player->SetActorLocation(Start - FVector(1850, 0, 0), false, nullptr, ETeleportType::TeleportPhysics);
	});
	Step(2.95f, [=, this]
	{
		if (Scenario->Stage1.IsValid() && Scenario->Stage2.IsValid() && Scenario->Stage3.IsValid())
		{
			TestTrue(TEXT("Stage 1 cloak lasts longer than Stage 2"), Scenario->Stage1->IsInvisible());
			TestFalse(TEXT("Stage 2 cloak expires after 2–3 seconds"), Scenario->Stage2->IsInvisible());
			TestTrue(TEXT("An idle infected wanders using Unreal navigation"),
				FVector::DistSquared2D(Scenario->Stage3->GetActorLocation(), Scenario->Stage3Start) > FMath::Square(35.0));
		}
	});
	Step(4.25f, [=, this]
	{
		if (Scenario->Stage1.IsValid())
		{
			TestFalse(TEXT("Stage 1 cloak expires after 5–7 seconds"), Scenario->Stage1->IsInvisible());
			TestTrue(TEXT("The normal mesh returns after the fade"), Scenario->Stage1->GetMesh()->IsVisible());
			Scenario->Stage1->Destroy();
		}
		if (Scenario->Stage2.IsValid())
		{
			Scenario->Stage2->Destroy();
		}
		if (Scenario->Stage3.IsValid())
		{
			AProject2090Infected* Slow = Scenario->Stage3.Get();
			UGameplayStatics::ApplyDamage(Slow, 20.0f, Controller, Player, nullptr);
			TestEqual(TEXT("Stage 3 shield absorbs most incoming damage"), Slow->GetHealthComponent()->GetShield(), 99.0f);
			TestEqual(TEXT("Stage 3 loses less health than Stage 2 from the same hit"), Slow->GetHealthComponent()->GetHealth(), 161.0f);
			Scenario->HealthBeforeInteraction = Player->GetHealthComponent()->GetHealth();
			Player->SetActorLocation(Slow->GetActorLocation() - FVector(115, 0, 0), false, nullptr, ETeleportType::TeleportPhysics);
		}
	});
	Step(0.95f, [=, this]
	{
		if (Scenario->Stage3.IsValid())
		{
			AProject2090Infected* Slow = Scenario->Stage3.Get();
			TestEqual(TEXT("Enemy enters close interaction"), Slow->GetInfectedState(), EState::CloseInteraction);
			TestEqual(TEXT("Close interaction applies arcade damage after its windup"),
				Player->GetHealthComponent()->GetHealth(), Scenario->HealthBeforeInteraction - Slow->GetStageSettings().InteractionDamage);
			UGameplayStatics::ApplyDamage(Slow, 1000.0f, Controller, Player, nullptr);
			TestEqual(TEXT("Depleted enemy enters defeated state"), Slow->GetInfectedState(), EState::Defeated);
			TestFalse(TEXT("Defeated enemy becomes non-blocking"), Slow->GetActorEnableCollision()
				&& Slow->GetCapsuleComponent()->GetCollisionEnabled() != ECollisionEnabled::NoCollision);
			Slow->Destroy();
		}
		Player->GetHealthComponent()->Heal(Player->GetHealthComponent()->GetMaxHealth());
		Player->SetActorTransform(OriginalTransform, false, nullptr, ETeleportType::TeleportPhysics);
		Controller->SetControlRotation(OriginalView);
		Volume->Destroy();
		Floor->Destroy();
	});
	return true;
}

#endif
