// Copyright Epic Games, Inc. All Rights Reserved.

#include "project_1_TLOUCharacter.h"
#include "AnimationRuntime.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Project2090HealthComponent.h"
#include "Project2090Infected.h"
#include "Project2090Mission.h"
#include "Project2090Route.h"
#include "Project2090Settings.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "Misc/PackageName.h"
#include "Project2090TestTarget.h"
#include "UObject/ConstructorHelpers.h"
#include "project_1_TLOU.h"
#include "project_1_TLOUPlayerController.h"

#include <initializer_list>

namespace
{
	TOptional<FTransform> FindTemplatePalm(const FReferenceSkeleton& Skeleton, FName HandBone, FName IndexBone, FName PinkyBone)
	{
		const int32 Hand = Skeleton.FindBoneIndex(HandBone);
		const int32 Index = Skeleton.FindBoneIndex(IndexBone);
		const int32 Pinky = Skeleton.FindBoneIndex(PinkyBone);
		if (Hand == INDEX_NONE || Index == INDEX_NONE || Pinky == INDEX_NONE)
		{
			return {};
		}
		const FTransform HandPose = FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton, Hand);
		const FVector IndexPoint = HandPose.InverseTransformPosition(
			FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton, Index).GetLocation());
		const FVector PinkyPoint = HandPose.InverseTransformPosition(
			FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton, Pinky).GetLocation());
		const FVector PalmCenter = (IndexPoint + PinkyPoint) * 0.5;
		return FTransform(FRotationMatrix::MakeFromXY(PalmCenter, IndexPoint - PinkyPoint).ToQuat(), PalmCenter);
	}
}

Aproject_1_TLOUCharacter::Aproject_1_TLOUCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	GetCharacterMovement()->SetCrouchedHalfHeight(60.0f);
	GetCharacterMovement()->MaxWalkSpeedCrouched = 240.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 350.0f;
	CameraBoom->SocketOffset = FVector(0.0, 55.0, 42.0);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 16.0f;
	CameraBoom->CameraLagMaxDistance = 25.0f;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	HealthComponent = CreateDefaultSubobject<UProject2090HealthComponent>(TEXT("Project2090Health"));
	CombatComponent = CreateDefaultSubobject<UProject2090CombatComponent>(TEXT("Project2090Combat"));

	EquipmentProp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EquipmentProp"));
	EquipmentProp->SetupAttachment(GetMesh(), TEXT("hand_r"));
	EquipmentProp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	EquipmentProp->SetGenerateOverlapEvents(false);
	EquipmentProp->SetCanEverAffectNavigation(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	FProject2090EquipmentProp& Rifle = EquipmentProps.Add(EProject2090WeaponClass::AssaultRifle);
	Rifle.Mesh = Cube.Object;
	Rifle.SocketTransform = FTransform(FRotator::ZeroRotator, FVector(13, 0, 4), FVector(0.30, 0.07, 0.08));
	Rifle.Presentation.bSupportHand = true;
	FProject2090EquipmentProp& Shotgun = EquipmentProps.Add(EProject2090WeaponClass::Shotgun);
	Shotgun.Mesh = Cylinder.Object;
	Shotgun.SocketTransform = FTransform(FRotator(90, 0, 0), FVector(13, 0, 5), FVector(0.10, 0.10, 0.29));
	Shotgun.Presentation.bSupportHand = true;
	Shotgun.Presentation.SupportContact = FVector(0, -20, -35);
	FProject2090EquipmentProp& Pistol = EquipmentProps.Add(EProject2090WeaponClass::Pistol);
	Pistol.Mesh = Sphere.Object;
	Pistol.SocketTransform = FTransform(FRotator::ZeroRotator, FVector(8, 0, 4), FVector(0.17, 0.09, 0.10));
	for (auto& Entry : EquipmentProps)
	{
		Entry.Value.bUseTemplatePalm = true;
		Entry.Value.bClearTorso = true;
	}

	static ConstructorHelpers::FObjectFinder<UAnimSequence> TemplateLand(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jump/MM_Land.MM_Land"));
	CrouchFallbackPose = TemplateLand.Object;
	EquipmentPoseLayer = TSoftClassPtr<UAnimInstance>(FSoftObjectPath(
		TEXT("/Game/Project2090/Generated/ABP_2090EquipmentLayer.ABP_2090EquipmentLayer_C")));

	ProtagonistVisual = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ProtagonistVisual"));
	ProtagonistVisual->SetupAttachment(GetMesh());
	ProtagonistVisual->SetCollisionProfileName(TEXT("NoCollision"));
	ProtagonistVisual->SetCanEverAffectNavigation(false);
}

void Aproject_1_TLOUCharacter::BeginPlay()
{
	// Use the current Blueprint component settings as the normal-mode values.
	WalkSpeed = GetCharacterMovement()->MaxWalkSpeed;
	bNormalOrientRotationToMovement = GetCharacterMovement()->bOrientRotationToMovement;
	bNormalUseControllerDesiredRotation = GetCharacterMovement()->bUseControllerDesiredRotation;
	bMovementSettingsInitialized = true;
	NormalCameraDistance = CameraBoom->TargetArmLength;
	NormalShoulderOffset = CameraBoom->SocketOffset;
	NormalFOV = FollowCamera->FieldOfView;
	HealthComponent->OnHealthDepleted.AddDynamic(this, &Aproject_1_TLOUCharacter::HandleHealthDepleted);
	HealthComponent->OnDamageReceived.AddDynamic(this, &Aproject_1_TLOUCharacter::HandlePlayerDamage);
	CombatComponent->OnPrimaryAction.AddDynamic(this, &Aproject_1_TLOUCharacter::HandlePrimaryAction);
	CombatComponent->OnWeaponStateChanged.AddDynamic(this, &Aproject_1_TLOUCharacter::RefreshEquipmentProp);
	Super::BeginPlay();
	RefreshMovementSettings();
	RefreshEquipmentProp();
	LastFootstepLocation = GetActorLocation();
	WalkTakes.Load(TEXT("Step_Walk"), FootstepSound);
	RunTakes.Load(TEXT("Step_Run"), FootstepSound);
	SprintTakes.Load(TEXT("Step_Sprint"), SprintFootstepSound);
	CrouchTakes.Load(TEXT("Step_Crouch"), CrouchFootstepSound);
	LandingTakes.Load(TEXT("Step_Land"), LandingSound);
	JumpTakes.Load(TEXT("Step_Jump"));
	ClothTakes.Load(TEXT("Step_Cloth"));
	if (!StaggerSound) { StaggerSound = Project2090Audio::Sound(TEXT("FX_Stagger")); }
	if (!GetMesh()->GetPostProcessInstance())
	{
		if (UClass* Layer = EquipmentPoseLayer.LoadSynchronous())
		{
			GetMesh()->SetOverridePostProcessAnimBP(Layer, true);
		}
	}
	ApplyProtagonistVisual();
}

void Aproject_1_TLOUCharacter::ApplyProtagonistVisual()
{
	USkeletalMeshComponent* Driver = GetMesh();
	const bool bProduction = !Project2090Route::IsPreview() && GetWorld()->GetAuthGameMode<AProject2090IntroGameMode>();
	if (bProduction)
	{
		// A hidden animation driver supplies the original Blueprint locomotion and IK.
		// Do not expose it if an installation is incomplete or the saved BP override is stale.
		Driver->SetVisibility(false);
		ProtagonistVisual->SetVisibility(false);
	}
	if ((bProduction || !ProtagonistMesh) && FPackageName::DoesPackageExist(Project2090Route::Hero))
	{
		ProtagonistMesh = LoadObject<USkeletalMesh>(nullptr,
			TEXT("/Game/QuantumCharacter/Mesh/SKM_QuantumCharacter.SKM_QuantumCharacter"));
	}
	else if (bProduction)
	{
		ProtagonistMesh = nullptr;
	}
	const USkeletalMesh* DriverAsset = Driver->GetSkeletalMeshAsset();
	if (!ProtagonistMesh || !DriverAsset)
	{
		return;
	}
	const FReferenceSkeleton& Source = DriverAsset->GetRefSkeleton();
	const FReferenceSkeleton& Visual = ProtagonistMesh->GetRefSkeleton();
	// Leader Pose uses component-space bone transforms. The shared body hierarchy also keeps the IK and prop sockets aligned.
	for (const TCHAR* BoneName : { TEXT("root"), TEXT("pelvis"), TEXT("spine_05"), TEXT("head"),
		TEXT("hand_l"), TEXT("hand_r"), TEXT("foot_l"), TEXT("foot_r"), TEXT("ball_l"), TEXT("ball_r") })
	{
		const FName Bone(BoneName);
		int32 SourceIndex = Source.FindBoneIndex(Bone);
		int32 VisualIndex = Visual.FindBoneIndex(Bone);
		if (SourceIndex == INDEX_NONE || VisualIndex == INDEX_NONE)
		{
			UE_LOG(Logproject_1_TLOU, Warning, TEXT("Protagonist mesh is missing shared animation bone %s."), BoneName);
			return;
		}
		while (SourceIndex != INDEX_NONE && VisualIndex != INDEX_NONE && Source.GetBoneName(SourceIndex) == Visual.GetBoneName(VisualIndex))
		{
			SourceIndex = Source.GetParentIndex(SourceIndex);
			VisualIndex = Visual.GetParentIndex(VisualIndex);
		}
		if (SourceIndex != INDEX_NONE || VisualIndex != INDEX_NONE)
		{
			UE_LOG(Logproject_1_TLOU, Warning, TEXT("Protagonist mesh has an incompatible animation chain at %s."), BoneName);
			return;
		}
	}
	ProtagonistVisual->SetSkeletalMesh(ProtagonistMesh);
	ProtagonistVisual->SetLeaderPoseComponent(Driver);
	ProtagonistVisual->SetVisibility(true);
	Driver->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	Driver->SetVisibility(false);
}

void Aproject_1_TLOUCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RemoveProjectInputContext();
	Super::EndPlay(EndPlayReason);
}

void Aproject_1_TLOUCharacter::UnPossessed()
{
	RemoveProjectInputContext();
	CombatComponent->StopActions();
	SetSprintRequested(false);
	SetAimRequested(false);
	SetCrouchRequested(false);
	StopJumping();
	Super::UnPossessed();
}

void Aproject_1_TLOUCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	GestureRemaining = FMath::Max(0.0f, GestureRemaining - DeltaSeconds / FMath::Max(0.04f, PresentationGestureDuration));
	UpdateFootsteps();
	UpdateEquipmentClearance();

	if (bIsCrouched && !Cast<UProject2090EquipmentAnimation>(GetMesh()->GetPostProcessInstance()))
	{
		UpdateCrouchVisual();
	}

	AimBlend = FMath::FInterpTo(AimBlend, bAiming ? 1.0f : 0.0f, DeltaSeconds, AimTransitionSpeed);
	CameraBoom->TargetArmLength = FMath::Lerp(NormalCameraDistance, AimCameraDistance, AimBlend);
	CameraBoom->SocketOffset = FMath::Lerp(NormalShoulderOffset, AimShoulderOffset, AimBlend);
	const float BaseFOV = FMath::Lerp(NormalFOV, AimFOV, AimBlend);
	FollowCamera->SetFieldOfView(FMath::Clamp(BaseFOV + CameraFeedbackFOV * Project2090Settings::CameraFeedback(), 5.0f, 170.0f));
	CameraFeedbackFOV = FMath::FInterpTo(CameraFeedbackFOV, 0.0f, DeltaSeconds, CameraFeedbackRecoverySpeed);
}

void Aproject_1_TLOUCharacter::UpdateFootsteps()
{
	const FVector Location = GetActorLocation();
	const double Travel = FVector::Dist2D(Location, LastFootstepLocation);
	LastFootstepLocation = Location;
	if (!HealthComponent->IsAlive() || !GetCharacterMovement()->IsMovingOnGround() || Travel > 150.0
		|| GetVelocity().SizeSquared2D() < FMath::Square(14.0))
	{
		FootstepTravel = 0.0;
		return;
	}
	const bool bSprinting = bSprintRequested && !bAiming && !bIsCrouched
		&& GetCharacterMovement()->MaxWalkSpeed > WalkSpeed + 0.5f;
	const float Spacing = bIsCrouched ? CrouchFootstepSpacing : bSprinting ? SprintFootstepSpacing : FootstepSpacing;
	FootstepTravel = FMath::Min(FootstepTravel + Travel, static_cast<double>(Spacing));
	const double Now = GetWorld()->GetTimeSeconds();
	if (FootstepTravel < Spacing || Now < NextFootstepAudio)
	{
		return;
	}
	FootstepTravel = 0.0;
	NextFootstepAudio = Now + MovementAudio.MinInterval;
	const FVector Feet = Location - FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	USoundBase* Sound = nullptr;
	if (!FootstepSurfaces.IsEmpty())
	{
		FHitResult Floor;
		FCollisionQueryParams Query(SCENE_QUERY_STAT(Project2090Footsteps), false, this);
		Query.bReturnPhysicalMaterial = true;
		GetWorld()->LineTraceSingleByChannel(Floor, Location, Feet - FVector(0, 0, 35), ECC_Visibility, Query);
		const auto* SurfaceSound = FootstepSurfaces.Find(UPhysicalMaterial::DetermineSurfaceType(Floor.PhysMaterial.Get()));
		if (SurfaceSound && *SurfaceSound)
		{
			Sound = SurfaceSound->Get();
		}
	}
	if (!Sound)
	{
		const bool bRunning = GetVelocity().SizeSquared2D() > FMath::Square(AimWalkSpeed) && !RunTakes.Takes.IsEmpty();
		Sound = bIsCrouched ? CrouchTakes.Next() : bSprinting ? SprintTakes.Next()
			: bRunning ? RunTakes.Next() : WalkTakes.Next();
	}
	const float Volume = bIsCrouched ? 0.43f : bSprinting ? 0.92f : 0.75f;
	Project2090Audio::At(this, Sound, Feet, MovementAudio.Volume * Volume, MovementAudio.RandomPitch());
	if (!ClothTakes.Takes.IsEmpty() && Now >= NextClothAudio)
	{
		NextClothAudio = Now + FMath::FRandRange(1.2f, 2.7f);
		Project2090Audio::At(this, ClothTakes.Next(), Location, MovementAudio.Volume * Volume * 0.28f, MovementAudio.RandomPitch());
	}
}

void Aproject_1_TLOUCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	if (HealthComponent->IsAlive() && !JumpTakes.Takes.IsEmpty())
	{
		Project2090Audio::At(this, JumpTakes.Next(), GetActorLocation(), MovementAudio.Volume * 0.55f, MovementAudio.RandomPitch());
	}
}

void Aproject_1_TLOUCharacter::Landed(const FHitResult& Hit)
{
	const float FallingSpeed = static_cast<float>(-GetVelocity().Z);
	Super::Landed(Hit);
	if (HealthComponent->IsAlive() && FallingSpeed > 180.0f)
	{
		FootstepTravel = 0.0;
		NextFootstepAudio = GetWorld()->GetTimeSeconds() + 0.23;
		const float Strength = FMath::GetMappedRangeValueClamped(FVector2D(180, 900), FVector2D(0.35, 1.0), FallingSpeed);
		Project2090Audio::At(this, LandingTakes.Next(), Hit.ImpactPoint, MovementAudio.Volume * Strength, MovementAudio.RandomPitch());
	}
}

void Aproject_1_TLOUCharacter::SetSprintRequested(bool bRequested)
{
	bSprintRequested = bRequested && HealthComponent->IsAlive();
	RefreshMovementSettings();
}

void Aproject_1_TLOUCharacter::SetCrouchRequested(bool bRequested)
{
	if (bRequested)
	{
		if (HealthComponent->IsAlive())
		{
			Crouch();
		}
	}
	else
	{
		UnCrouch();
	}
	RefreshMovementSettings();
}

void Aproject_1_TLOUCharacter::SetAimRequested(bool bRequested)
{
	bAiming = bRequested && HealthComponent->IsAlive();
	GetCharacterMovement()->bOrientRotationToMovement = !bAiming && bNormalOrientRotationToMovement;
	GetCharacterMovement()->bUseControllerDesiredRotation = bAiming || bNormalUseControllerDesiredRotation;
	RefreshMovementSettings();
}

void Aproject_1_TLOUCharacter::RefreshMovementSettings()
{
	if (!bMovementSettingsInitialized)
	{
		return;
	}

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	const bool bCanSprint = bSprintRequested && !bAiming && !bIsCrouched
		&& !Movement->bWantsToCrouch && Movement->IsMovingOnGround();
	Movement->MaxWalkSpeed = bAiming ? AimWalkSpeed : WalkSpeed;
	if (bCanSprint)
	{
		Movement->MaxWalkSpeed = SprintSpeed;
	}
}

void Aproject_1_TLOUCharacter::OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);
	RefreshMovementSettings();
}

void Aproject_1_TLOUCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	RefreshMovementSettings();
	UpdateCrouchVisual();
}

void Aproject_1_TLOUCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	RefreshMovementSettings();
	UpdateCrouchVisual();
}

void Aproject_1_TLOUCharacter::UpdateCrouchVisual()
{
	USkeletalMeshComponent* CharacterMesh = GetMesh();
	if (Cast<UProject2090EquipmentAnimation>(CharacterMesh->GetPostProcessInstance()))
	{
		return;
	}
	if (!bIsCrouched || !bUseNativeCrouchVisual)
	{
		if (ActiveCrouchAnimation)
		{
			ActiveCrouchAnimation = nullptr;
			CharacterMesh->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		}
		return;
	}

	const USkeletalMesh* MeshAsset = CharacterMesh->GetSkeletalMeshAsset();
	if (!MeshAsset || (!ActiveCrouchAnimation && CharacterMesh->GetAnimationMode() != EAnimationMode::AnimationBlueprint))
	{
		return;
	}

	const auto IsCompatible = [MeshAsset](const UAnimSequence* Animation)
	{
		return Animation && Animation->GetSkeleton() == MeshAsset->GetSkeleton() && !Animation->IsValidAdditive();
	};
	UAnimSequence* DesiredAnimation = CrouchIdleAnimation;
	if (GetVelocity().SizeSquared2D() > FMath::Square(15.0) && IsCompatible(CrouchMoveAnimation))
	{
		DesiredAnimation = CrouchMoveAnimation;
	}
	if (!IsCompatible(DesiredAnimation))
	{
		DesiredAnimation = CrouchFallbackPose;
	}
	if (!IsCompatible(DesiredAnimation) || ActiveCrouchAnimation == DesiredAnimation)
	{
		return;
	}

	ActiveCrouchAnimation = DesiredAnimation;
	const bool bUseHeldPose = DesiredAnimation == CrouchFallbackPose;
	if (bUseHeldPose)
	{
		CharacterMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		CharacterMesh->SetAnimation(DesiredAnimation);
		CharacterMesh->SetPosition(DesiredAnimation->GetPlayLength() * CrouchFallbackPoseTime, false);
	}
	else
	{
		CharacterMesh->PlayAnimation(DesiredAnimation, true);
	}
}

const UAnimSequence* Aproject_1_TLOUCharacter::GetAuthoredCrouchClip(bool bMoving) const
{
	const UAnimSequence* Clip = bMoving ? CrouchMoveAnimation.Get() : CrouchIdleAnimation.Get();
	const USkeletalMesh* Asset = GetMesh()->GetSkeletalMeshAsset();
	return Clip && Asset && Clip->GetSkeleton() == Asset->GetSkeleton() && !Clip->IsValidAdditive() ? Clip : nullptr;
}

void Aproject_1_TLOUCharacter::RefreshEquipmentProp()
{
	const EProject2090WeaponClass Selected = CombatComponent->GetSelectedWeapon();
	if (bHasUpdatedEquipment && VisibleEquipmentClass == Selected)
	{
		return;
	}
	bHasUpdatedEquipment = true;
	VisibleEquipmentClass = Selected;

	const FProject2090EquipmentProp* Visual = EquipmentProps.Find(Selected);
	EquipmentClearanceRadius = 0.0;
	EquipmentPalmRotation = FQuat::Identity;
	EquipmentSupportPalmRotation.Reset();
	if (!Visual || !Visual->Mesh)
	{
		EquipmentProp->SetStaticMesh(nullptr);
		return;
	}
	FName Socket = Visual->Socket;
	if (!GetMesh()->DoesSocketExist(Socket))
	{
		Socket = TEXT("hand_r");
	}

	if (!GetMesh()->DoesSocketExist(Socket))
	{
		EquipmentProp->SetStaticMesh(nullptr);
		return;
	}
	EquipmentGripTransform = Visual->SocketTransform;
	const USkeletalMesh* MeshAsset = GetMesh()->GetSkeletalMeshAsset();
	if (Visual->bUseTemplatePalm && Socket == TEXT("hand_r") && MeshAsset)
	{
		const FReferenceSkeleton& Skeleton = MeshAsset->GetRefSkeleton();
		if (const auto Palm = FindTemplatePalm(Skeleton, Socket, TEXT("index_01_r"), TEXT("pinky_01_r")))
		{
			EquipmentPalmRotation = Palm->GetRotation();
			EquipmentGripTransform = Visual->SocketTransform * *Palm;
		}
		if (const auto Palm = FindTemplatePalm(Skeleton, TEXT("hand_l"), TEXT("index_01_l"), TEXT("pinky_01_l")))
		{
			EquipmentSupportPalmRotation = Palm->GetRotation();
		}
	}

	EquipmentProp->SetStaticMesh(Visual->Mesh);
	EquipmentProp->EmptyOverrideMaterials();
	// Keep a replacement prop's authored materials. Only tint the three basic-shape stand-ins.
	if (Visual->Mesh->GetPathName().StartsWith(TEXT("/Engine/BasicShapes/")))
	{
		const TCHAR* SurfacePath = TEXT("/Game/Project2090/Generated/M_2090Weathered");
		if (FPackageName::DoesPackageExist(SurfacePath))
		{
			auto* Surface = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Project2090/Generated/M_2090Weathered.M_2090Weathered"));
			if (Surface)
			{
				auto* Finish = UMaterialInstanceDynamic::Create(Surface, EquipmentProp);
				const FLinearColor Tint = Selected == EProject2090WeaponClass::AssaultRifle ? FLinearColor(0.10f,0.28f,0.24f)
					: Selected == EProject2090WeaponClass::Shotgun ? FLinearColor(0.47f,0.19f,0.047f) : FLinearColor(0.22f,0.28f,0.39f);
				Finish->SetVectorParameterValue(TEXT("HighColor"), Tint);
				Finish->SetVectorParameterValue(TEXT("LowColor"), Tint * 0.15f);
				EquipmentProp->SetMaterial(0, Finish);
			}
		}
	}
	EquipmentProp->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
	EquipmentProp->SetRelativeTransform(EquipmentGripTransform);
	if (Visual->bClearTorso && GetMesh()->DoesSocketExist(TEXT("pelvis")) && GetMesh()->DoesSocketExist(TEXT("spine_03")))
	{
		const FVector PropExtent = Visual->Mesh->GetBounds().BoxExtent * EquipmentGripTransform.GetScale3D().GetAbs();
		EquipmentClearanceRadius = PropExtent.Size() + 22.0;
		UpdateEquipmentClearance();
	}
}

FProject2090PresentationSettings Aproject_1_TLOUCharacter::GetPresentationSettings() const
{
	const FProject2090EquipmentProp* Prop = EquipmentProps.Find(CombatComponent->GetSelectedWeapon());
	return Prop ? Prop->Presentation : FProject2090PresentationSettings();
}

void Aproject_1_TLOUCharacter::UpdateEquipmentClearance()
{
	if (EquipmentClearanceRadius <= 0.0)
	{
		return;
	}
	const FTransform Socket = GetMesh()->GetSocketTransform(EquipmentProp->GetAttachSocketName());
	const FVector Center = Socket.TransformPosition(EquipmentGripTransform.GetLocation());
	const FVector SpineStart = GetMesh()->GetSocketLocation(TEXT("pelvis"));
	const FVector SpineEnd = GetMesh()->GetSocketLocation(TEXT("spine_03"));
	const FVector Outward = Center - FMath::ClosestPointOnSegment(Center, SpineStart, SpineEnd);
	const double Distance = Outward.Size();
	const FVector ClearCenter = Distance < EquipmentClearanceRadius
		? Center + Outward.GetSafeNormal(UE_SMALL_NUMBER, GetActorRightVector()) * (EquipmentClearanceRadius - Distance) : Center;
	const FVector RelativeLocation = Socket.InverseTransformPosition(ClearCenter);
	if (!EquipmentProp->GetRelativeLocation().Equals(RelativeLocation, 0.05))
	{
		EquipmentProp->SetRelativeLocation(RelativeLocation);
	}
}

void Aproject_1_TLOUCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Canceled, this, &ACharacter::StopJumping);
		}

		// Moving
		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &Aproject_1_TLOUCharacter::Move);
		}

		// Looking
		if (MouseLookAction)
		{
			EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &Aproject_1_TLOUCharacter::Look);
		}
		if (LookAction && LookAction != MouseLookAction)
		{
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &Aproject_1_TLOUCharacter::Look);
		}

		BindProjectInput(*EnhancedInputComponent);
	}
	else
	{
		UE_LOG(Logproject_1_TLOU, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void Aproject_1_TLOUCharacter::BindProjectInput(UEnhancedInputComponent& EnhancedInput)
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	UEnhancedInputLocalPlayerSubsystem* Subsystem = PlayerController
		? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()) : nullptr;
	if (!Subsystem)
	{
		return;
	}

	RemoveProjectInputContext();
	ProjectInputContext = NewObject<UInputMappingContext>(this);
	const auto MapAction = [this](FName Name, std::initializer_list<FKey> Keys)
	{
		UInputAction* Action = NewObject<UInputAction>(ProjectInputContext, Name);
		for (const FKey& Key : Keys)
		{
			ProjectInputContext->MapKey(Action, Key);
		}
		return Action;
	};

	const auto BindHeldAction = [this, &EnhancedInput, &MapAction](FName Name, std::initializer_list<FKey> Keys,
		void (Aproject_1_TLOUCharacter::*Handler)(bool))
	{
		const UInputAction* Action = MapAction(Name, Keys);
		EnhancedInput.BindAction(Action, ETriggerEvent::Started, this, Handler, true);
		EnhancedInput.BindAction(Action, ETriggerEvent::Completed, this, Handler, false);
		EnhancedInput.BindAction(Action, ETriggerEvent::Canceled, this, Handler, false);
	};

	BindHeldAction(TEXT("Sprint"), { EKeys::LeftShift, EKeys::RightShift }, &Aproject_1_TLOUCharacter::SetSprintRequested);
	BindHeldAction(TEXT("Crouch"), { EKeys::LeftControl, EKeys::RightControl }, &Aproject_1_TLOUCharacter::SetCrouchRequested);
	BindHeldAction(TEXT("Aim"), { EKeys::RightMouseButton }, &Aproject_1_TLOUCharacter::SetAimRequested);
	BindHeldAction(TEXT("PrimaryAction"), { EKeys::LeftMouseButton }, &Aproject_1_TLOUCharacter::SetPrimaryRequested);
	EnhancedInput.BindAction(MapAction(TEXT("Reload"), { EKeys::R }), ETriggerEvent::Started,
		this, &Aproject_1_TLOUCharacter::StartWeaponReload);
	EnhancedInput.BindAction(MapAction(TEXT("SelectRifle"), { EKeys::One }), ETriggerEvent::Started,
		this, &Aproject_1_TLOUCharacter::SelectWeaponSlot, EProject2090WeaponClass::AssaultRifle);
	EnhancedInput.BindAction(MapAction(TEXT("SelectShotgun"), { EKeys::Two }), ETriggerEvent::Started,
		this, &Aproject_1_TLOUCharacter::SelectWeaponSlot, EProject2090WeaponClass::Shotgun);
	EnhancedInput.BindAction(MapAction(TEXT("SelectPistol"), { EKeys::Three }), ETriggerEvent::Started,
		this, &Aproject_1_TLOUCharacter::SelectWeaponSlot, EProject2090WeaponClass::Pistol);
	if (GetWorld()->GetAuthGameMode<AProject2090MissionGameMode>())
	{
		if (auto* MissionController = Cast<Aproject_1_TLOUPlayerController>(PlayerController))
		{
			EnhancedInput.BindAction(MapAction(TEXT("RestartMission"), { EKeys::Enter }), ETriggerEvent::Started,
				MissionController, &Aproject_1_TLOUPlayerController::Project2090Restart);
		}
	}

	Subsystem->AddMappingContext(ProjectInputContext, 1);
	ProjectInputSubsystem = Subsystem;
}

void Aproject_1_TLOUCharacter::RemoveProjectInputContext()
{
	if (ProjectInputContext && ProjectInputSubsystem.IsValid())
	{
		ProjectInputSubsystem->RemoveMappingContext(ProjectInputContext);
	}
	ProjectInputSubsystem.Reset();
	ProjectInputContext = nullptr;
}

void Aproject_1_TLOUCharacter::SetPrimaryRequested(bool bRequested)
{
	if (bRequested)
	{
		CombatComponent->StartPrimaryAction();
	}
	else
	{
		CombatComponent->StopPrimaryAction();
	}
}

void Aproject_1_TLOUCharacter::SelectWeaponSlot(EProject2090WeaponClass WeaponClass)
{
	CombatComponent->SelectWeapon(WeaponClass);
}

void Aproject_1_TLOUCharacter::StartWeaponReload()
{
	CombatComponent->StartReload();
}

void Aproject_1_TLOUCharacter::HandleHealthDepleted()
{
	CombatComponent->StopActions();
	SetSprintRequested(false);
	SetAimRequested(false);
	StopJumping();
	GetCharacterMovement()->StopMovementImmediately();
}

void Aproject_1_TLOUCharacter::HandlePlayerDamage(float HealthDamage, float ShieldDamage, AActor* Source)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if ((HealthDamage > 0.0f || ShieldDamage > 0.0f) && Now >= NextStaggerAudio)
	{
		NextStaggerAudio = Now + 0.22;
		Project2090Audio::At(this, StaggerSound, GetActorLocation(), 0.74f, MovementAudio.RandomPitch());
	}
	CameraFeedbackFOV = FMath::Clamp(FMath::Max(CameraFeedbackFOV, IncomingImpactCameraPulse), 0.0f, 8.0f);
	if (HealthComponent->IsAlive())
	{
		if (PlayerStaggerMontage && !bIsCrouched)
		{
			PlayAnimMontage(PlayerStaggerMontage);
		}
		OnPlayerStagger(HealthDamage, ShieldDamage);
	}
}

void Aproject_1_TLOUCharacter::HandlePrimaryAction(EProject2090WeaponClass WeaponClass, const FHitResult& Hit,
	bool bAppliedDamage, float CameraPulse)
{
	GestureRemaining = 1.0f;
	CameraFeedbackFOV = FMath::Clamp(FMath::Max(CameraFeedbackFOV, CameraPulse), 0.0f, 8.0f);
}

bool Aproject_1_TLOUCharacter::CanJumpInternal_Implementation() const
{
	return HealthComponent->IsAlive() && Super::CanJumpInternal_Implementation();
}

void Aproject_1_TLOUCharacter::Project2090SpawnTarget()
{
#if !UE_BUILD_SHIPPING
	if (const AController* OwningController = GetController())
	{
		FVector ViewLocation;
		FRotator ViewRotation;
		OwningController->GetPlayerViewPoint(ViewLocation, ViewRotation);
		const FVector Direction = ViewRotation.Vector();
		float Distance = 800.0f;
		FHitResult Obstruction;
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(Project2090SpawnTarget), false, this);
		if (GetWorld()->LineTraceSingleByChannel(Obstruction, ViewLocation,
			ViewLocation + Direction * Distance, ECC_Visibility, Query))
		{
			Distance = Obstruction.Distance - 100.0f;
		}
		if (Distance > 400.0f)
		{
			const FVector Location = ViewLocation + Direction * Distance;
			const FRotator Rotation(0.0, (-Direction).Rotation().Yaw, 0.0);
			FActorSpawnParameters SpawnParameters;
			SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::DontSpawnIfColliding;
			if (GetWorld()->SpawnActor<AProject2090TestTarget>(Location, Rotation, SpawnParameters))
			{
				return;
			}
		}
		UE_LOG(Logproject_1_TLOU, Display, TEXT("Look toward a clear area to place a practice target."));
	}
#endif
}

void Aproject_1_TLOUCharacter::Project2090TestDamage(float Amount)
{
#if !UE_BUILD_SHIPPING
	if (FMath::IsFinite(Amount) && Amount > 0.0f)
	{
		UGameplayStatics::ApplyDamage(this, Amount, nullptr, nullptr, nullptr);
	}
#endif
}

void Aproject_1_TLOUCharacter::Project2090SpawnInfected(int32 Stage)
{
#if !UE_BUILD_SHIPPING
	if (Stage < 1 || Stage > 3 || !GetController())
	{
		UE_LOG(Logproject_1_TLOU, Display, TEXT("Usage: Project2090SpawnInfected 1, 2, or 3."));
		return;
	}

	const FVector Forward = FRotator(0.0, GetControlRotation().Yaw, 0.0).Vector();
	const FVector Origin = GetActorLocation();
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(Project2090SpawnInfected), false, this);
	FHitResult Obstruction;
	float Distance = 625.0f;
	if (GetWorld()->LineTraceSingleByChannel(Obstruction, Origin, Origin + Forward * Distance, ECC_Visibility, Query))
	{
		Distance = Obstruction.Distance - 95.0f;
	}
	if (Distance >= 220.0f)
	{
		FVector Location = Origin + Forward * Distance;
		FHitResult Floor;
		if (GetWorld()->LineTraceSingleByChannel(Floor, Location + FVector(0, 0, 130),
			Location - FVector(0, 0, 390), ECC_Visibility, Query) && Floor.ImpactNormal.Z > 0.65)
		{
			Location = Floor.ImpactPoint;
			const UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
			FNavLocation NavPoint;
			if (Nav && Nav->ProjectPointToNavigation(Location, NavPoint, FVector(85, 85, 150)))
			{
				Location = NavPoint.Location;
			}
			const AProject2090Infected* Defaults = GetDefault<AProject2090Infected>();
			Location.Z += Defaults->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3.0f;
			if (AProject2090Infected::SpawnInfected(this, static_cast<EProject2090InfectionStage>(Stage - 1),
				FTransform((-Forward).Rotation(), Location)))
			{
				return;
			}
		}
	}
	UE_LOG(Logproject_1_TLOU, Display, TEXT("Face an open area with walkable ground to spawn an infected."));
#endif
}

void Aproject_1_TLOUCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void Aproject_1_TLOUCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void Aproject_1_TLOUCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr && HealthComponent->IsAlive())
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void Aproject_1_TLOUCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		const float Sensitivity = Project2090Settings::LookSensitivity();
		AddControllerYawInput(Yaw * Sensitivity);
		AddControllerPitchInput(Pitch * Sensitivity);
	}
}

void Aproject_1_TLOUCharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void Aproject_1_TLOUCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}
