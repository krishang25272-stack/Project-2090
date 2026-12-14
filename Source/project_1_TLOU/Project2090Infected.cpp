#include "Project2090Infected.h"

#include "AIController.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "Project2090HealthComponent.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AProject2090Infected::AProject2090Infected()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();
	bUseControllerRotationYaw = false;

	GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetCapsuleComponent()->SetCanEverAffectNavigation(false);
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->bCanWalkOffLedges = false;
	GetCharacterMovement()->RotationRate = FRotator(0, 420, 0);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCanEverAffectNavigation(false);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -96), FRotator(0, -90, 0));

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Manny(
		TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	GetMesh()->SetSkeletalMeshAsset(Manny.Object);
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Idle(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Walk(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Run(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd.MF_Unarmed_Jog_Fwd"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> Interact(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Attack/MM_Attack_01.MM_Attack_01"));
	IdleAnimation = Idle.Object;
	WalkAnimation = Walk.Object;
	RunAnimation = Run.Object;
	InteractionAnimation = Interact.Object;
	static ConstructorHelpers::FObjectFinder<UAnimSequence> DefeatBack(
		TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Back_01.MM_Death_Back_01"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> DefeatSide(
		TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Right_01.MM_Death_Right_01"));
	DefeatedAnimation = DefeatBack.Object;
	AlternateDefeatedAnimation = DefeatSide.Object;
	LocomotionPoseLayer = TSoftClassPtr<UAnimInstance>(FSoftObjectPath(
		TEXT("/Game/Project2090/Generated/ABP_2090EquipmentLayer.ABP_2090EquipmentLayer_C")));

	HealthComponent = CreateDefaultSubobject<UProject2090HealthComponent>(TEXT("Health"));
	const auto Zone = [this](EProject2090ResponseZone Kind, FVector2D Center, FVector2D HalfExtent, float Scale)
	{
		auto& Entry = ResponseZones.AddDefaulted_GetRef();
		Entry.Zone = Kind;
		Entry.Center = Center;
		Entry.HalfExtent = HalfExtent;
		Entry.DamageMultiplier = Scale;
	};
	Zone(EProject2090ResponseZone::Mobility, FVector2D(0, 0.27), FVector2D(1.1, 0.27), 0.85f);
	Zone(EProject2090ResponseZone::Exposed, FVector2D(-0.56, 0.69), FVector2D(0.37, 0.15), 1.55f);
	Zone(EProject2090ResponseZone::Armoured, FVector2D(0.61, 0.68), FVector2D(0.48, 0.21), 0.55f);
	Stages.Add(EProject2090InfectionStage::Stage1);
	FProject2090InfectedStageSettings& Stage2 = Stages.Add(EProject2090InfectionStage::Stage2);
	Stage2.Health = 100.0f;
	Stage2.Shield = 45.0f;
	Stage2.ShieldAbsorption = 0.45f;
	Stage2.ChaseSpeed = 365.0f;
	Stage2.WanderSpeed = 135.0f;
	Stage2.InteractionDamage = 16.0f;
	Stage2.InvisibilityDuration = FVector2D(2, 3);
	Stage2.StepSpacing = 122.0f;
	FProject2090InfectedStageSettings& Stage3 = Stages.Add(EProject2090InfectionStage::Stage3);
	Stage3.Health = 165.0f;
	Stage3.Shield = 115.0f;
	Stage3.ShieldAbsorption = 0.8f;
	Stage3.ChaseSpeed = 240.0f;
	Stage3.WanderSpeed = 95.0f;
	Stage3.InteractionDamage = 22.0f;
	Stage3.InvisibilityDuration = FVector2D::ZeroVector;
	Stage3.StepSpacing = 158.0f;
	ConfigureAppearanceDefaults();

	Shimmer = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CloakShimmer"));
	Shimmer->SetupAttachment(RootComponent);
	Shimmer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Shimmer->SetCanEverAffectNavigation(false);
	Shimmer->SetCastShadow(false);
	Shimmer->SetVisibility(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Shimmer->SetStaticMesh(Sphere.Object);
	ShimmerMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(
		TEXT("/Game/Project2090/Generated/M_ArcadeDistortion.M_ArcadeDistortion")));

	CloakAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("CloakAudio"));
	CloakAudio->SetupAttachment(RootComponent);
	CloakAudio->bAutoActivate = false;
	CloakAudio->bAllowSpatialization = true;
	CloakAudio->bOverrideAttenuation = true;
	CloakAudio->AttenuationOverrides.bAttenuate = true;
	CloakAudio->AttenuationOverrides.AttenuationShapeExtents.X = 160.0f;
	CloakAudio->AttenuationOverrides.FalloffDistance = 1250.0f;
}

AProject2090Infected* AProject2090Infected::SpawnInfected(UObject* WorldContext, EProject2090InfectionStage InStage,
	const FTransform& SpawnTransform)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	AProject2090Infected* Enemy = World->SpawnActorDeferred<AProject2090Infected>(StaticClass(), SpawnTransform,
		nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
	if (Enemy)
	{
		Enemy->Stage = InStage;
		Enemy->FinishSpawning(SpawnTransform);
	}
	return IsValid(Enemy) ? Enemy : nullptr;
}

FProject2090InfectedStageSettings AProject2090Infected::GetStageSettings() const
{
	if (const FProject2090InfectedStageSettings* Settings = Stages.Find(Stage))
	{
		return *Settings;
	}
	return FProject2090InfectedStageSettings();
}

void AProject2090Infected::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	const FProject2090InfectedStageSettings Settings = GetStageSettings();
	HealthComponent->ConfigureVitals(Settings.Health, Settings.Shield, Settings.ShieldAbsorption);
}

void AProject2090Infected::BeginPlay()
{
	ApplyStageAppearance();
	HomeLocation = GetActorLocation();
	DefaultMeshRotation = GetMesh()->GetRelativeRotation();
	WanderAfter = GetWorld()->GetTimeSeconds() + IdleDuration;
	HealthComponent->OnDamageReceived.AddDynamic(this, &AProject2090Infected::HandleDamage);
	HealthComponent->OnHealthDepleted.AddDynamic(this, &AProject2090Infected::HandleDefeated);
	Super::BeginPlay();

	if (bUsePlaceholderAnimations && !GetMesh()->GetPostProcessInstance() && IdleAnimation
		&& GetMesh()->GetSkeletalMeshAsset() && GetMesh()->GetSkeletalMeshAsset()->GetSkeleton() == IdleAnimation->GetSkeleton())
	{
		if (UClass* Layer = LocomotionPoseLayer.LoadSynchronous())
		{
			GetMesh()->SetOverridePostProcessAnimBP(Layer, true);
		}
	}
	PlayStateAnimation(IdleAnimation, true);
	InitializeCreatureAudio();
	GetWorldTimerManager().SetTimer(ThinkTimer, this, &AProject2090Infected::Think, ThinkInterval, true);
}

void AProject2090Infected::EndPlay(EEndPlayReason::Type Reason)
{
	GetWorldTimerManager().ClearTimer(ThinkTimer);
	GetWorldTimerManager().ClearTimer(CloakTimer);
	GetWorldTimerManager().ClearTimer(DefeatPoseTimer);
	GetWorldTimerManager().ClearTimer(CreatureStepTimer);
	Super::EndPlay(Reason);
}

void AProject2090Infected::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bDefeatHandled)
	{
		UpdateDefeatVisual(DeltaSeconds);
		return;
	}
	if (bWasMobilityImpaired != IsMobilityImpaired())
	{
		bWasMobilityImpaired = IsMobilityImpaired();
		RefreshArcadeMoveSpeed();
	}
	if (bUsePlaceholderAnimations && (State == EProject2090InfectedState::Wander
		|| (State == EProject2090InfectedState::Chase && bChaseAnimationMoving)))
	{
		const float StrideSpeed = State == EProject2090InfectedState::Chase && Stage == EProject2090InfectionStage::Stage1
			? 410.0f : (Stage == EProject2090InfectionStage::Stage2 ? 175.0f : 200.0f);
		if (UAnimSingleNodeInstance* Instance = GetMesh()->GetSingleNodeInstance(); Instance
			&& (Instance->GetCurrentAsset() == WalkAnimation || Instance->GetCurrentAsset() == RunAnimation))
		{
			Instance->SetPlayRate(FMath::Clamp(static_cast<float>(GetVelocity().Size2D()) / StrideSpeed, 0.15f, 2.1f));
		}
	}
	if (bDirectChase && ChaseTarget.IsValid())
	{
		AddMovementInput((ChaseTarget->GetActorLocation() - GetActorLocation()).GetSafeNormal2D());
	}
	if (bInvisible || InvisibilityBlend > 0.0f)
	{
		UpdateInvisibilityVisual(DeltaSeconds);
	}
	if (bStaggerLeanActive)
	{
		const double Remaining = StaggerUntil - GetWorld()->GetTimeSeconds();
		const double Amount = FMath::Clamp(Remaining / FMath::Max(0.01f, ActiveStaggerDuration), 0.0, 1.0);
		GetMesh()->SetRelativeRotation(DefaultMeshRotation + StaggerMeshTilt * (Amount * ActiveStaggerScale));
		bStaggerLeanActive = Amount > 0.0;
	}
}

bool AProject2090Infected::IsMobilityImpaired() const
{
	return GetWorld() && !bDefeatHandled && GetWorld()->GetTimeSeconds() < MobilityUntil;
}

const FProject2090ResponseZone* AProject2090Infected::FindResponseZone(const FVector& Contact) const
{
	const FVector Offset = Contact - GetActorLocation();
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const FVector2D Point(FVector::DotProduct(Offset, GetActorRightVector()) / Capsule->GetScaledCapsuleRadius(),
		0.5 + Offset.Z / (2.0 * Capsule->GetScaledCapsuleHalfHeight()));
	return ResponseZones.FindByPredicate([Point](const FProject2090ResponseZone& Entry)
	{
		const FVector2D Distance = (Point - Entry.Center).GetAbs();
		return Distance.X <= Entry.HalfExtent.X && Distance.Y <= Entry.HalfExtent.Y;
	});
}

EProject2090ResponseZone AProject2090Infected::GetResponseZone(FVector Contact) const
{
	const auto* Zone = FindResponseZone(Contact);
	return Zone ? Zone->Zone : EProject2090ResponseZone::Core;
}

float AProject2090Infected::ApplyArcadeImpact(float Damage, const FVector& Contact, bool bHeavy,
	AController* InstigatorController, APawn* Source)
{
	if (!HealthComponent->IsAlive() || !CanBeDamaged() || !FMath::IsFinite(Damage) || Damage <= 0.0f)
	{
		return 0.0f;
	}
	const auto* Zone = FindResponseZone(Contact);
	const EProject2090ResponseZone Kind = Zone ? Zone->Zone : EProject2090ResponseZone::Core;
	const float AdjustedDamage = Zone ? Damage * FMath::Max(0.0f, Zone->DamageMultiplier) : Damage;
	const FVector Direction = Source ? (GetActorLocation() - Source->GetActorLocation()).GetSafeNormal2D()
		: -GetActorForwardVector();
	TGuardValue<bool> HeavyGuard(bHeavyArcadeImpact, bHeavy);
	TGuardValue<FVector> DirectionGuard(HeavyImpactDirection, Direction);
	const float Applied = UGameplayStatics::ApplyDamage(this, AdjustedDamage, InstigatorController, Source, nullptr);
	if (Applied > 0.0f)
	{
		if (Kind == EProject2090ResponseZone::Mobility && HealthComponent->IsAlive() && MobilityDuration > 0.0f)
		{
			MobilityUntil = GetWorld()->GetTimeSeconds() + MobilityDuration;
			bWasMobilityImpaired = true;
			RefreshArcadeMoveSpeed();
		}
		OnArcadeResponse(Kind, bHeavy);
	}
	return Applied;
}

void AProject2090Infected::RefreshArcadeMoveSpeed()
{
	const auto Settings = GetStageSettings();
	const float Base = State == EProject2090InfectedState::Wander ? Settings.WanderSpeed : Settings.ChaseSpeed;
	GetCharacterMovement()->MaxWalkSpeed = Base * (IsMobilityImpaired() ? MobilitySpeedScale : 1.0f);
}

void AProject2090Infected::AlertTo(APawn* Target)
{
	if (IsValid(Target) && !bDefeatHandled)
	{
		ChaseTarget = Target;
		LastKnownTargetLocation = Target->GetActorLocation();
		RememberTargetUntil = GetWorld()->GetTimeSeconds() + PursuitMemory;
	}
}

void AProject2090Infected::Think()
{
	AAIController* AI = GetController<AAIController>();
	const double Now = GetWorld()->GetTimeSeconds();
	if (!AI || !HealthComponent->IsAlive() || Now < StaggerUntil)
	{
		return;
	}

	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const UProject2090HealthComponent* PlayerHealth = Player
		? Player->FindComponentByClass<UProject2090HealthComponent>() : nullptr;
	const bool bHasTarget = Player && ChaseTarget.Get() == Player;
	const float SightRadius = bHasTarget ? LoseTargetRadius : DetectionRadius;
	const double DistanceSquared = Player ? FVector::DistSquared(GetActorLocation(), Player->GetActorLocation()) : 0.0;
	const bool bValidTarget = Player && (!PlayerHealth || PlayerHealth->IsAlive())
		&& DistanceSquared <= FMath::Square(SightRadius);
	const bool bCanSeePlayer = bValidTarget && AI->LineOfSightTo(Player);
	if (bCanSeePlayer)
	{
		AlertTo(Player);
	}
	if (!bCanSeePlayer && !(bValidTarget && bHasTarget && Now < RememberTargetUntil))
	{
		if (ChaseTarget.IsValid() || State == EProject2090InfectedState::HitReaction)
		{
			ChaseTarget.Reset();
			AI->StopMovement();
			ChangeState(EProject2090InfectedState::Idle);
		}
		UpdateWander(*AI, Now);
		return;
	}

	if (bCanSeePlayer && DistanceSquared <= FMath::Square(InteractionRange) && !bInvisible && InvisibilityBlend == 0.0f)
	{
		UpdateInteraction(*AI, *Player, Now);
		return;
	}

	UpdateChase(*AI, *Player, bCanSeePlayer, Now);
	if (bCanSeePlayer && bCloakOnChase && DistanceSquared > FMath::Square(InteractionRange))
	{
		TryBecomeInvisible();
	}
}

void AProject2090Infected::UpdateWander(AAIController& AI, double Now)
{
	if (State == EProject2090InfectedState::Wander && AI.GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		return;
	}
	ChangeState(EProject2090InfectedState::Idle);
	if (Now < WanderAfter || WanderRadius <= 0.0f)
	{
		return;
	}
	WanderAfter = Now + IdleDuration;
	const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Destination;
	if (Nav && Nav->GetRandomReachablePointInRadius(GetActorLocation(), WanderRadius, Destination)
		&& FVector::DistSquared2D(Destination.Location, HomeLocation) <= FMath::Square(WanderRadius * 1.5f)
		&& AI.MoveToLocation(Destination.Location, 25.0f, false) == EPathFollowingRequestResult::RequestSuccessful)
	{
		ChangeState(EProject2090InfectedState::Wander);
	}
}

void AProject2090Infected::UpdateChase(AAIController& AI, APawn& Player, bool bCanSeePlayer, double Now)
{
	const bool bStartedChase = State != EProject2090InfectedState::Chase;
	ChangeState(EProject2090InfectedState::Chase);
	const FVector Destination = LastKnownTargetLocation;
	const bool bInRange = bCanSeePlayer
		? FVector::DistSquared(GetActorLocation(), Destination) <= FMath::Square(InteractionRange)
		: FVector::DistSquared(GetActorLocation(), Destination) <= FMath::Square(75.0);
	if (bInRange)
	{
		bDirectChase = false;
		if (AI.GetMoveStatus() != EPathFollowingStatus::Idle)
		{
			AI.StopMovement();
		}
		SetChaseAnimation(false);
		return;
	}

	if (bDirectChase && (!bCanSeePlayer || !HasClearDirectRoute(Player)))
	{
		bDirectChase = false;
		GetCharacterMovement()->StopMovementImmediately();
	}
	if (AI.GetMoveStatus() == EPathFollowingStatus::Moving && Now >= NextStallCheck)
	{
		if (!bStartedChase && FVector::DistSquared2D(GetActorLocation(), LastPathLocation) < FMath::Square(12.0))
		{
			AI.StopMovement();
			GetCharacterMovement()->StopMovementImmediately();
			NextPathRequest = Now + PathRetryInterval;
		}
		NextStallCheck = Now + 1.0;
		LastPathLocation = GetActorLocation();
	}

	const bool bDestinationMoved = FVector::DistSquared2D(Destination, RequestedDestination) > FMath::Square(95.0);
	if (bStartedChase || (Now >= NextPathRequest && (AI.GetMoveStatus() == EPathFollowingStatus::Idle || bDestinationMoved)))
	{
		RequestedDestination = Destination;
		NextPathRequest = Now + PathRetryInterval;
		const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		const ANavigationData* Data = Nav ? Nav->GetNavDataForProps(GetCharacterMovement()->GetNavAgentPropertiesRef(),
			GetNavAgentLocation()) : nullptr;
		FNavLocation NavStart;
		const bool bOnNav = Data && Nav->ProjectPointToNavigation(GetNavAgentLocation(), NavStart, FVector(85, 85, 110), Data);
		FNavLocation Goal;
		bDirectChase = false;
		if (bOnNav && Nav->ProjectPointToNavigation(Destination, Goal, FVector(110, 110, 180), Data))
		{
			FAIMoveRequest Request(Goal.Location);
			Request.SetAcceptanceRadius(bCanSeePlayer ? InteractionRange * 0.72f : 45.0f);
			Request.SetReachTestIncludesAgentRadius(false);
			Request.SetReachTestIncludesGoalRadius(false);
			Request.SetAllowPartialPath(false);
			Request.SetProjectGoalLocation(false);
			const EPathFollowingRequestResult::Type Result = AI.MoveTo(Request).Code;
			if (Result == EPathFollowingRequestResult::RequestSuccessful)
			{
				LastPathLocation = GetActorLocation();
				NextStallCheck = Now + 1.0;
			}
			else if (Result == EPathFollowingRequestResult::Failed)
			{
				AI.StopMovement();
				GetCharacterMovement()->StopMovementImmediately();
			}
		}
		else
		{
			AI.StopMovement();
			// An unbaked level can support a straight approach only while a pawn-sized sweep is clear.
			bDirectChase = !bOnNav && bCanSeePlayer && HasClearDirectRoute(Player);
		}
	}
	SetChaseAnimation(bDirectChase || AI.GetMoveStatus() == EPathFollowingStatus::Moving);
}

bool AProject2090Infected::HasClearDirectRoute(const APawn& Player) const
{
	const FVector Start = GetActorLocation();
	const FVector End = Player.GetActorLocation();
	if (FMath::Abs(End.Z - Start.Z) > 55.0 || !GetCharacterMovement()->IsMovingOnGround())
	{
		return false;
	}
	FCollisionQueryParams Query(SCENE_QUERY_STAT(Project2090ClearApproach), false, this);
	Query.AddIgnoredActor(&Player);
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius() - 2.0f,
		Capsule->GetScaledCapsuleHalfHeight() - 8.0f);
	return !GetWorld()->SweepTestByProfile(Start, FVector(End.X, End.Y, Start.Z), FQuat::Identity,
		Capsule->GetCollisionProfileName(), Shape, Query);
}

void AProject2090Infected::SetChaseAnimation(bool bMoving)
{
	if (bChaseAnimationMoving != bMoving)
	{
		bChaseAnimationMoving = bMoving;
		UAnimSequence* MoveAnimation = Stage == EProject2090InfectionStage::Stage1 ? RunAnimation : WalkAnimation;
		PlayStateAnimation(bMoving ? MoveAnimation : IdleAnimation.Get(), true);
	}
}

void AProject2090Infected::UpdateInteraction(AAIController& AI, APawn& Player, double Now)
{
	AI.StopMovement();
	ChangeState(EProject2090InfectedState::CloseInteraction);
	const FVector Direction = (Player.GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(Direction.Rotation());
	}
	if (!bInteractionPending)
	{
		if (Now >= NextInteraction)
		{
			bInteractionPending = true;
			InteractionAt = Now + InteractionWindup;
			PlayStateAnimation(InteractionAnimation, false);
			OnInfectedInteractionStarted(&Player);
		}
		return;
	}
	if (Now >= InteractionAt)
	{
		bInteractionPending = false;
		NextInteraction = Now + InteractionCooldown;
		UGameplayStatics::ApplyDamage(&Player, GetStageSettings().InteractionDamage, &AI, this, nullptr);
	}
}

void AProject2090Infected::ChangeState(EProject2090InfectedState NewState)
{
	if (State == NewState)
	{
		return;
	}
	State = NewState;
	bDirectChase = false;
	bInteractionPending = false;
	switch (State)
	{
	case EProject2090InfectedState::Idle:
		WanderAfter = GetWorld()->GetTimeSeconds() + IdleDuration;
		PlayStateAnimation(IdleAnimation, true);
		break;
	case EProject2090InfectedState::Wander:
		RefreshArcadeMoveSpeed();
		PlayStateAnimation(WalkAnimation, true);
		break;
	case EProject2090InfectedState::Chase:
	{
		RefreshArcadeMoveSpeed();
		PlayStateAnimation(IdleAnimation, true);
		bChaseAnimationMoving = false;
		break;
	}
	case EProject2090InfectedState::CloseInteraction:
		PlayStateAnimation(IdleAnimation, true);
		break;
	case EProject2090InfectedState::HitReaction:
		PlayStateAnimation(StaggerAnimation ? StaggerAnimation.Get() : IdleAnimation.Get(), !StaggerAnimation);
		break;
	case EProject2090InfectedState::Defeated:
		break;
	}
	OnInfectedStateChanged(State);
}

void AProject2090Infected::HandleDamage(float HealthDamage, float ShieldDamage, AActor* Source)
{
	if (!HealthComponent->IsAlive())
	{
		return;
	}
	if (AAIController* AI = GetController<AAIController>())
	{
		AI->StopMovement();
	}
	GetCharacterMovement()->StopMovementImmediately();
	if (APawn* Attacker = Cast<APawn>(Source))
	{
		AlertTo(Attacker);
	}
	ActiveStaggerScale = bHeavyArcadeImpact ? HeavyStaggerScale : 1.0f;
	ActiveStaggerDuration = StaggerDuration * ActiveStaggerScale;
	StaggerUntil = GetWorld()->GetTimeSeconds() + ActiveStaggerDuration;
	bStaggerLeanActive = bUsePlaceholderAnimations && (bHeavyArcadeImpact || !StaggerAnimation || StaggerAnimation->IsValidAdditive());
	const double Now = GetWorld()->GetTimeSeconds();
	if (!bHeavyArcadeImpact && Now >= NextCreatureStagger)
	{
		NextCreatureStagger = Now + 0.28;
		Project2090Audio::At(this, CreatureStaggerSound, GetActorLocation(), CreatureAudio.Volume * 0.65f, CreatureAudio.RandomPitch());
	}
	ChangeState(EProject2090InfectedState::HitReaction);
	OnInfectedStagger(HealthDamage, ShieldDamage);
}

void AProject2090Infected::HandleDefeated()
{
	if (bDefeatHandled)
	{
		return;
	}
	bDefeatHandled = true;
	GetWorldTimerManager().ClearTimer(ThinkTimer);
	GetWorldTimerManager().ClearTimer(CloakTimer);
	GetWorldTimerManager().ClearTimer(CreatureStepTimer);
	if (PresenceAudio)
	{
		PresenceAudio->FadeOut(0.28f, 0.0f);
	}
	SetInvisible(false);
	InvisibilityBlend = 0.0f;
	SetBodyVisible(true);
	Shimmer->SetVisibility(false);
	ChaseTarget.Reset();
	if (AAIController* AI = GetController<AAIController>())
	{
		AI->StopMovement();
	}
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	if (bStaggerLeanActive)
	{
		GetMesh()->SetRelativeRotation(DefaultMeshRotation);
		bStaggerLeanActive = false;
	}
	SetActorEnableCollision(false);
	SetCanBeDamaged(false);
	ChangeState(EProject2090InfectedState::Defeated);
	if (bUsePlaceholderAnimations)
	{
		GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		bAlternateDefeat = Stage == EProject2090InfectionStage::Stage2;
		if (bHeavyArcadeImpact && HeavyDefeatSlideDistance > 0.0f && !HeavyImpactDirection.IsNearlyZero())
		{
			DefeatSlideStart = GetActorLocation();
			const FVector End = DefeatSlideStart + HeavyImpactDirection * HeavyDefeatSlideDistance;
			FHitResult Wall;
			const FCollisionQueryParams Query(SCENE_QUERY_STAT(Project2090DefeatSlide), false, this);
			const auto* Capsule = GetCapsuleComponent();
			const FCollisionShape Shape = FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(),
				Capsule->GetScaledCapsuleHalfHeight() - 8.0f);
			const FCollisionObjectQueryParams Objects(FCollisionObjectQueryParams::AllStaticObjects);
			const bool bBlocked = GetWorld()->SweepSingleByObjectType(Wall, DefeatSlideStart, End, FQuat::Identity, Objects, Shape, Query);
			const float Clearance = bBlocked ? FMath::Max(0.0f, Wall.Time - 0.08f) : 1.0f;
			DefeatSlideDelta = (End - DefeatSlideStart) * Clearance;
			const FVector Base = DefeatSlideStart - FVector(0, 0, Capsule->GetScaledCapsuleHalfHeight());
			FHitResult StartFloor;
			FHitResult EndFloor;
			if (DefeatSlideDelta.SizeSquared() >= FMath::Square(6.0) && FindRestSurface(Base, StartFloor)
				&& FindRestSurface(Base + DefeatSlideDelta, EndFloor)
				&& FMath::Abs(EndFloor.ImpactPoint.Z - StartFloor.ImpactPoint.Z) <= 25.0)
			{
				DefeatSlideDelta.Z = EndFloor.ImpactPoint.Z - StartFloor.ImpactPoint.Z;
				bSlidingOnDefeat = true;
				PlayStateAnimation(IdleAnimation, true);
			}
		}
		if (!bSlidingOnDefeat)
		{
			BeginDefeatAnimation();
		}
	}
	OnDefeated.Broadcast(this);
}

void AProject2090Infected::BeginDefeatAnimation()
{
	UAnimSequence* Preferred = bAlternateDefeat ? AlternateDefeatedAnimation.Get() : DefeatedAnimation.Get();
	UAnimSequence* Alternate = bAlternateDefeat ? DefeatedAnimation.Get() : AlternateDefeatedAnimation.Get();
	for (UAnimSequence* Clip : { Preferred, Alternate })
	{
		if (PlayStateAnimation(Clip, false))
		{
			GetWorldTimerManager().SetTimer(DefeatPoseTimer, this, &AProject2090Infected::SettleDefeatOnGround,
				FMath::Max(0.1f, Clip->GetPlayLength() + 0.06f), false);
			return;
		}
	}
	// Retain the current asymmetry if neither authored sequence matches a replacement skeleton.
	SettleDefeatOnGround();
}

void AProject2090Infected::UpdateDefeatVisual(float DeltaSeconds)
{
	if (bSlidingOnDefeat)
	{
		DefeatSlideTime += DeltaSeconds;
		const float Alpha = FMath::Clamp(DefeatSlideTime / 0.19f, 0.0f, 1.0f);
		SetActorLocation(DefeatSlideStart + DefeatSlideDelta * (1.0f - FMath::Square(1.0f - Alpha)));
		GetMesh()->SetRelativeRotation(DefaultMeshRotation + FRotator(-12.0 * FMath::Sin(Alpha * UE_PI), 0, 0));
		if (Alpha >= 1.0f)
		{
			bSlidingOnDefeat = false;
			GetMesh()->SetRelativeRotation(DefaultMeshRotation);
			BeginDefeatAnimation();
		}
	}
	if (SettleDuration > 0.0f)
	{
		SettleElapsed += DeltaSeconds;
		const float Alpha = FMath::SmoothStep(0.0f, SettleDuration, SettleElapsed);
		GetMesh()->SetWorldLocationAndRotation(
			FMath::Lerp(SettleStart.GetLocation(), SettleTarget.GetLocation(), Alpha),
			FQuat::Slerp(SettleStart.GetRotation(), SettleTarget.GetRotation(), Alpha));
		if (SettleElapsed >= SettleDuration)
		{
			SettleDuration = 0.0f;
			SetActorTickEnabled(false);
		}
	}
}

bool AProject2090Infected::FindRestSurface(const FVector& Position, FHitResult& Hit) const
{
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(Project2090DefeatGround), false, this);
	return GetWorld()->LineTraceSingleByObjectType(Hit, Position + FVector(0, 0, 40), Position - FVector(0, 0, 72),
		FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllStaticObjects), Query)
		&& GetCharacterMovement()->IsWalkable(Hit);
}

void AProject2090Infected::SettleDefeatOnGround()
{
	// Keep the authored terminal pose, including bent limbs. Only the mesh follows the floor.
	USkeletalMeshComponent* Body = GetMesh();
	Body->bPauseAnims = true;
	Body->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	const FVector Floor = GetActorLocation() - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	FHitResult Center;
	if (!FindRestSurface(Floor, Center))
	{
		SetActorTickEnabled(false);
		return;
	}

	SettleStart = Body->GetComponentTransform();
	const FVector Pivot = SettleStart.GetLocation();
	const FVector Normal = Center.ImpactNormal;
	const FVector Head = Body->GetSocketLocation(TEXT("head"));
	const FVector Feet = (Body->GetSocketLocation(TEXT("foot_l")) + Body->GetSocketLocation(TEXT("foot_r"))) * 0.5;
	const FVector Axis = (Head - Feet).GetSafeNormal();
	const FVector Across = bAlternateDefeat ? GetActorRightVector() : -GetActorForwardVector();
	// A bent torso alone does not describe the orientation of the full pose. Project the
	// head-to-ankle axis onto the floor, preserving the authored heading unless vertical.
	const FVector Horizontal(Axis.X, Axis.Y, 0);
	const FVector Direction = Horizontal.SizeSquared() < 0.06 ? Across : Horizontal;
	const FVector AlongFloor = FVector::VectorPlaneProject(Direction, Normal).GetSafeNormal();
	const FQuat Level = Axis.IsNearlyZero() ? FQuat::FindBetweenNormals(FVector::UpVector, Normal)
		: FQuat::FindBetweenNormals(Axis, AlongFloor);

	struct FSupport { const TCHAR* Name; double Radius; };
	const bool bHeavy = Stage == EProject2090InfectionStage::Stage3;
	const FSupport Supports[] = {
		{ TEXT("head"), 9.0 }, { TEXT("pelvis"), 10.0 }, { TEXT("spine_05"), bHeavy ? 19.0 : 11.0 },
		{ TEXT("calf_l"), 5.0 }, { TEXT("calf_r"), 5.0 }, { TEXT("foot_l"), 4.0 }, { TEXT("foot_r"), 4.0 },
		{ TEXT("lowerarm_l"), 5.0 }, { TEXT("lowerarm_r"), 5.0 }, { TEXT("hand_l"), 3.0 }, { TEXT("hand_r"), 3.0 }
	};
	// Estimate a stable resting orientation from the whole pose. Minimizing head
	// clearance alone can balance a curled pose on its hands with the hips in the air.
	struct FContact { FVector Offset; double Radius; };
	TArray<FContact, TInlineAllocator<UE_ARRAY_COUNT(Supports)>> Contacts;
	for (const FSupport& Support : Supports)
	{
		const FName Bone(Support.Name);
		if (Body->DoesSocketExist(Bone))
		{
			Contacts.Add(FContact{ Body->GetSocketLocation(Bone) - Pivot, Support.Radius });
		}
	}
	if (Contacts.IsEmpty())
	{
		SetActorTickEnabled(false);
		return;
	}
	const FVector Pelvis = Body->GetSocketLocation(TEXT("pelvis"));
	const FVector Chest = Body->GetSocketLocation(TEXT("spine_05"));
	const FVector CenterOfMass = Pelvis * 0.45 + Chest * 0.35 + (Head + Feet) * 0.10 - Pivot;
	FQuat Tilt = Level;
	double BestCost = TNumericLimits<double>::Max();
	for (int32 Degrees = -110; Degrees <= 110; Degrees += 10)
	{
		const FQuat Candidate = FQuat(AlongFloor, FMath::DegreesToRadians(double(Degrees))) * Level;
		const FVector LocalUp = Candidate.UnrotateVector(Normal);
		double Lowest = TNumericLimits<double>::Max();
		for (const FContact& Contact : Contacts)
		{
			Lowest = FMath::Min(Lowest, FVector::DotProduct(Contact.Offset, LocalUp) - Contact.Radius);
		}
		const double Cost = FVector::DotProduct(CenterOfMass, LocalUp) - Lowest + FMath::Abs(Degrees) * 0.035;
		if (Cost < BestCost)
		{
			BestCost = Cost;
			Tilt = Candidate;
		}
	}
	double Lift = -TNumericLimits<double>::Max();
	for (const FContact& Contact : Contacts)
	{
		const FVector Point = Pivot + Tilt.RotateVector(Contact.Offset);
		// Sample around the predicted floor plane, ignoring unrelated ledges or overhead geometry.
		const double Height = Point.Z - FVector::DotProduct(Point - Center.ImpactPoint, Normal) / Normal.Z;
		FHitResult Hit;
		if (FindRestSurface(FVector(Point.X, Point.Y, Height), Hit) && FMath::Abs(Hit.ImpactPoint.Z - Height) <= 18.0)
		{
			Lift = FMath::Max(Lift, Hit.ImpactPoint.Z + Contact.Radius / Normal.Z - Point.Z);
		}
	}
	if (Lift == -TNumericLimits<double>::Max())
	{
		SetActorTickEnabled(false);
		return;
	}
	SettleTarget = FTransform(Tilt * SettleStart.GetRotation(), Pivot + FVector(0, 0, Lift));
	SettleDuration = FMath::Clamp(float(Tilt.GetAngle()) * 0.36f, 0.24f, 0.58f);
	UE_LOG(LogTemp, Verbose, TEXT("2090 rest stage %d, initial head %.1f, floor %.1f, correction %.1f, target head %.1f"),
		int32(Stage), Head.Z, Center.ImpactPoint.Z, Lift, (Pivot + Tilt.RotateVector(Head - Pivot)).Z + Lift);
}

bool AProject2090Infected::TryBecomeInvisible()
{
	const FProject2090InfectedStageSettings Settings = GetStageSettings();
	const double Now = GetWorld()->GetTimeSeconds();
	const float MaxDuration = static_cast<float>(Settings.InvisibilityDuration.GetMax());
	if (Stage == EProject2090InfectionStage::Stage3 || !HealthComponent->IsAlive()
		|| bInvisible || Now < CloakReadyAt || MaxDuration <= 0.0f)
	{
		return false;
	}
	const float MinDuration = FMath::Max(0.01f, static_cast<float>(Settings.InvisibilityDuration.GetMin()));
	const float Duration = FMath::FRandRange(MinDuration, FMath::Max(MinDuration, MaxDuration));
	CloakReadyAt = Now + Duration + Settings.InvisibilityCooldown;
	SetInvisible(true);
	GetWorldTimerManager().SetTimer(CloakTimer, FTimerDelegate::CreateUObject(this,
		&AProject2090Infected::SetInvisible, false), Duration, false);
	return true;
}

void AProject2090Infected::SetInvisible(bool bNewInvisible)
{
	if (bInvisible == bNewInvisible)
	{
		return;
	}
	bInvisible = bNewInvisible;
	if (bInvisible)
	{
		if (!ShimmerInstance)
		{
			if (UMaterialInterface* Material = ShimmerMaterial.LoadSynchronous())
			{
				ShimmerInstance = Shimmer->CreateDynamicMaterialInstance(0, Material);
			}
		}
		if (ActiveCloakLoop)
		{
			CloakAudio->SetSound(ActiveCloakLoop);
			CloakAudio->SetPitchMultiplier(CreatureAudio.RandomPitch());
			RefreshAudioVolumes();
			CloakAudio->FadeIn(0.20f, 1.0f);
		}
	}
	else
	{
		CloakAudio->FadeOut(0.23f, 0.0f);
	}
	if (!bDefeatHandled)
	{
		Project2090Audio::At(this, ActiveCloakTransition, GetActorLocation(),
			CreatureAudio.Volume * (bInvisible ? 0.85f : 0.53f), bInvisible ? 1.0f : 0.84f);
	}
	OnInvisibilityChanged(bInvisible);
}

void AProject2090Infected::InitializeCreatureAudio()
{
	const auto Settings = GetStageSettings();
	const int32 Index = FMath::Clamp(static_cast<int32>(Stage), 0, 2);
	const TCHAR* Steps[] = { TEXT("Creature1_Step"), TEXT("Creature2_Step"), TEXT("Creature3_Step") };
	const TCHAR* Shifts[] = { TEXT("Creature1_Shift"), TEXT("Creature2_Shift") };
	const TCHAR* Loops[] = { TEXT("Creature1_CloakLoop"), TEXT("Creature2_CloakLoop") };
	CreatureStepSpacing = Settings.StepSpacing;
	ActiveMovementSound = Settings.MovementSound ? Settings.MovementSound.Get() : Project2090Audio::Sound(Steps[Index]);
	if (!CreatureStaggerSound)
	{
		CreatureStaggerSound = Project2090Audio::Sound(TEXT("FX_Stagger"));
	}
	if (Index < UE_ARRAY_COUNT(Loops))
	{
		ActiveCloakLoop = InvisibilityLoop ? InvisibilityLoop.Get()
			: Settings.CloakLoopSound ? Settings.CloakLoopSound.Get() : Project2090Audio::Sound(Loops[Index]);
		ActiveCloakTransition = Settings.CloakTransitionSound ? Settings.CloakTransitionSound.Get() : Project2090Audio::Sound(Shifts[Index]);
		if (!InvisibilityLoop && ActiveCloakLoop)
		{
			CloakAudio->bOverrideAttenuation = false;
		}
	}
	USoundBase* Presence = Settings.PresenceSound.Get();
	if (!Presence && Stage == EProject2090InfectionStage::Stage3)
	{
		Presence = Project2090Audio::Sound(TEXT("Creature3_Presence"));
	}
	if (Presence)
	{
		PresenceAudio = UGameplayStatics::SpawnSoundAttached(Presence, GetRootComponent(), NAME_None, FVector::ZeroVector,
			EAttachLocation::KeepRelativeOffset, true, CreatureAudio.Volume * 0.66f * Project2090Audio::GameplayGain(Presence),
			CreatureAudio.RandomPitch());
	}
	LastCreatureAudioLocation = GetActorLocation();
	if (ActiveMovementSound)
	{
		GetWorldTimerManager().SetTimer(CreatureStepTimer, this, &AProject2090Infected::UpdateCreatureSteps, 0.095f, true);
	}
}

void AProject2090Infected::RefreshAudioVolumes()
{
	if (ActiveCloakLoop)
	{
		CloakAudio->SetVolumeMultiplier(CreatureAudio.Volume * Project2090Audio::GameplayGain(ActiveCloakLoop));
	}
	if (IsValid(PresenceAudio))
	{
		PresenceAudio->SetVolumeMultiplier(CreatureAudio.Volume * 0.66f * Project2090Audio::GameplayGain(PresenceAudio->Sound));
	}
}

void AProject2090Infected::UpdateCreatureSteps()
{
	const FVector Location = GetActorLocation();
	const double Travel = FVector::Dist2D(Location, LastCreatureAudioLocation);
	LastCreatureAudioLocation = Location;
	if (bDefeatHandled || Travel > 150.0 || !GetCharacterMovement()->IsMovingOnGround()
		|| GetVelocity().SizeSquared2D() < FMath::Square(17.0))
	{
		CreatureStepTravel = 0.0;
		return;
	}
	const float Spacing = Stage == EProject2090InfectionStage::Stage2
		? CreatureStepSpacing * (bShortCreatureStep ? 0.76f : 1.18f) : CreatureStepSpacing;
	CreatureStepTravel = FMath::Min(CreatureStepTravel + Travel, static_cast<double>(Spacing));
	const double Now = GetWorld()->GetTimeSeconds();
	if (CreatureStepTravel >= Spacing && Now >= NextCreatureStep)
	{
		CreatureStepTravel = 0.0;
		NextCreatureStep = Now + FMath::Max(0.15f, CreatureAudio.MinInterval);
		bShortCreatureStep = !bShortCreatureStep;
		const FVector Feet = Location - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		Project2090Audio::At(this, ActiveMovementSound, Feet, CreatureAudio.Volume * (bInvisible ? 0.48f : 0.82f),
			CreatureAudio.RandomPitch());
	}
}

void AProject2090Infected::UpdateInvisibilityVisual(float DeltaSeconds)
{
	InvisibilityBlend = FMath::FInterpConstantTo(InvisibilityBlend, bInvisible ? 1.0f : 0.0f,
		DeltaSeconds, 1.0f / FMath::Max(InvisibilityFadeTime, 0.01f));
	SetBodyVisible(InvisibilityBlend < 0.45f);
	Shimmer->SetVisibility(InvisibilityBlend > 0.02f);
	const float Pulse = 0.82f + 0.18f * FMath::Sin(GetWorld()->GetTimeSeconds() * 8.0f);
	if (ShimmerInstance)
	{
		Shimmer->SetRelativeLocation(FVector(0, 0, -4));
		Shimmer->SetRelativeScale3D(FVector(0.86, 0.75, 1.78));
		ShimmerInstance->SetScalarParameterValue(TEXT("Strength"), InvisibilityBlend * Pulse);
	}
	else
	{
		// A small moving marker still communicates the character's location when the material is unavailable.
		Shimmer->SetRelativeLocation(FVector(0, 0, -74 + 9 * Pulse));
		Shimmer->SetRelativeScale3D(FVector(0.15 * Pulse * InvisibilityBlend));
	}
}

bool AProject2090Infected::PlayStateAnimation(UAnimSequence* Animation, bool bLoop)
{
	const USkeletalMesh* MeshAsset = GetMesh()->GetSkeletalMeshAsset();
	if (bUsePlaceholderAnimations && Animation && !Animation->IsValidAdditive() && MeshAsset
		&& Animation->GetSkeleton() == MeshAsset->GetSkeleton())
	{
		GetMesh()->PlayAnimation(Animation, bLoop);
		return true;
	}
	return false;
}
