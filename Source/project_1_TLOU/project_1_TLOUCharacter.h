// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "Project2090CombatComponent.h"
#include "Project2090Audio.h"
#include "Project2090EquipmentAnimation.h"
#include "project_1_TLOUCharacter.generated.h"

class USpringArmComponent;
class UAnimSequence;
class UAnimMontage;
class UCameraComponent;
class UEnhancedInputComponent;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;
class UProject2090HealthComponent;
class USkeletalMesh;
class USkeletalMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
class USoundBase;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

USTRUCT(BlueprintType)
struct FProject2090EquipmentProp
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Equipment")
	TObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Equipment")
	FName Socket = TEXT("hand_r");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Equipment")
	FTransform SocketTransform;

	/** Interpret the offset in the template mannequin's palm axes when using hand_r. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Equipment")
	bool bUseTemplatePalm = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Equipment")
	bool bClearTorso = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Equipment")
	FProject2090PresentationSettings Presentation;
};

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class Aproject_1_TLOUCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;
	
protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

public:

	/** Constructor */
	Aproject_1_TLOUCharacter();	

protected:

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void UnPossessed() override;
	virtual bool CanJumpInternal_Implementation() const override;
	virtual void OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode) override;
	virtual void OnJumped_Implementation() override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	UFUNCTION(BlueprintImplementableEvent, Category="Project 2090|Feedback")
	void OnPlayerStagger(float HealthDamage, float ShieldDamage);

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

	UFUNCTION(BlueprintCallable, Category="Project 2090|Movement")
	void SetSprintRequested(bool bRequested);

	UFUNCTION(BlueprintCallable, Category="Project 2090|Movement")
	void SetCrouchRequested(bool bRequested);

	UFUNCTION(BlueprintCallable, Category="Project 2090|Camera")
	void SetAimRequested(bool bRequested);

	UFUNCTION(BlueprintPure, Category="Project 2090|Camera")
	bool IsAiming() const { return bAiming; }

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
	const USkeletalMeshComponent* GetProtagonistVisual() const { return ProtagonistVisual; }
	UProject2090HealthComponent* GetHealthComponent() const { return HealthComponent; }
	UProject2090CombatComponent* GetCombatComponent() const { return CombatComponent; }
	UStaticMeshComponent* GetEquipmentProp() const { return EquipmentProp; }
	FProject2090PresentationSettings GetPresentationSettings() const;
	FQuat GetEquipmentPalmRotation() const { return EquipmentPalmRotation; }
	const TOptional<FQuat>& GetEquipmentSupportPalmRotation() const { return EquipmentSupportPalmRotation; }
	float GetPresentationBlendSpeed() const { return PresentationBlendSpeed; }
	float GetPresentationGesture() const { return FMath::Sin(GestureRemaining * UE_PI); }
	bool UsesCrouchPoseLayer() const { return bUseNativeCrouchVisual; }
	const UAnimSequence* GetAuthoredCrouchClip(bool bMoving) const;

	UFUNCTION(Exec)
	void Project2090SpawnTarget();

	UFUNCTION(Exec)
	void Project2090TestDamage(float Amount);

	UFUNCTION(Exec)
	void Project2090SpawnInfected(int32 Stage);

private:
	void ApplyProtagonistVisual();

	UPROPERTY(VisibleAnywhere, Category="Project 2090|Appearance")
	TObjectPtr<USkeletalMeshComponent> ProtagonistVisual;

	/** Dressed mesh that shares the mannequin body bone names and hierarchy. */
	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Appearance")
	TObjectPtr<USkeletalMesh> ProtagonistMesh;

	void RefreshMovementSettings();
	void UpdateCrouchVisual();
	void BindProjectInput(UEnhancedInputComponent& EnhancedInput);
	void RemoveProjectInputContext();
	void SetPrimaryRequested(bool bRequested);
	void SelectWeaponSlot(EProject2090WeaponClass WeaponClass);
	void StartWeaponReload();

	UFUNCTION()
	void RefreshEquipmentProp();
	void UpdateEquipmentClearance();
	void UpdateFootsteps();

	UFUNCTION()
	void HandleHealthDepleted();

	UFUNCTION()
	void HandlePlayerDamage(float HealthDamage, float ShieldDamage, AActor* Source);

	UFUNCTION()
	void HandlePrimaryAction(EProject2090WeaponClass WeaponClass, const FHitResult& Hit, bool bAppliedDamage, float CameraPulse);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Project 2090", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UProject2090HealthComponent> HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Project 2090", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UProject2090CombatComponent> CombatComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Project 2090|Equipment", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UStaticMeshComponent> EquipmentProp;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Project 2090|Equipment", meta=(AllowPrivateAccess="true"))
	TMap<EProject2090WeaponClass, FProject2090EquipmentProp> EquipmentProps;

	FTransform EquipmentGripTransform;
	FQuat EquipmentPalmRotation = FQuat::Identity;
	TOptional<FQuat> EquipmentSupportPalmRotation;
	double EquipmentClearanceRadius = 0.0;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Equipment")
	TSoftClassPtr<UAnimInstance> EquipmentPoseLayer;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Equipment", meta=(ClampMin="0.1"))
	float PresentationBlendSpeed = 8.0f;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Equipment", meta=(ClampMin="0.04"))
	float PresentationGestureDuration = 0.22f;

	float GestureRemaining = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Audio")
	TObjectPtr<USoundBase> FootstepSound;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Audio")
	TObjectPtr<USoundBase> SprintFootstepSound;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Audio")
	TObjectPtr<USoundBase> CrouchFootstepSound;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Audio")
	TObjectPtr<USoundBase> LandingSound;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Audio")
	TObjectPtr<USoundBase> StaggerSound;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Audio")
	FProject2090AudioPlayback MovementAudio;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Audio", meta=(ClampMin="25"))
	float CrouchFootstepSpacing = 62.0f;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Audio", meta=(ClampMin="25"))
	float SprintFootstepSpacing = 190.0f;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Audio")
	TMap<TEnumAsByte<EPhysicalSurface>, TObjectPtr<USoundBase>> FootstepSurfaces;

	UPROPERTY(Transient)
	FProject2090AudioVariants WalkTakes;

	UPROPERTY(Transient)
	FProject2090AudioVariants RunTakes;

	UPROPERTY(Transient)
	FProject2090AudioVariants SprintTakes;

	UPROPERTY(Transient)
	FProject2090AudioVariants CrouchTakes;

	UPROPERTY(Transient)
	FProject2090AudioVariants LandingTakes;

	UPROPERTY(Transient)
	FProject2090AudioVariants JumpTakes;

	UPROPERTY(Transient)
	FProject2090AudioVariants ClothTakes;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Audio", meta=(ClampMin="25"))
	float FootstepSpacing = 145.0f;

	double FootstepTravel = 0.0;
	double NextFootstepAudio = 0.0;
	double NextClothAudio = 0.0;
	double NextStaggerAudio = 0.0;
	FVector LastFootstepLocation = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Crouch")
	bool bUseNativeCrouchVisual = true;

	/** Optional authored clips. The native template uses a sampled landing pose while crouched. */
	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Crouch")
	TObjectPtr<UAnimSequence> CrouchIdleAnimation;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Crouch")
	TObjectPtr<UAnimSequence> CrouchMoveAnimation;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Crouch")
	TObjectPtr<UAnimSequence> CrouchFallbackPose;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Crouch", meta=(ClampMin="0", ClampMax="1"))
	float CrouchFallbackPoseTime = 0.18f;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> ActiveCrouchAnimation;

	EProject2090WeaponClass VisibleEquipmentClass = EProject2090WeaponClass::AssaultRifle;
	bool bHasUpdatedEquipment = false;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> ProjectInputContext;

	TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> ProjectInputSubsystem;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Project 2090|Movement", meta=(AllowPrivateAccess="true", ClampMin="0", Units="cm/s"))
	float SprintSpeed = 700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Project 2090|Movement", meta=(AllowPrivateAccess="true", ClampMin="0", Units="cm/s"))
	float AimWalkSpeed = 340.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Project 2090|Camera", meta=(AllowPrivateAccess="true", ClampMin="0", Units="cm"))
	float AimCameraDistance = 220.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Project 2090|Camera", meta=(AllowPrivateAccess="true", Units="cm"))
	FVector AimShoulderOffset = FVector(0.0, 62.0, 48.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Project 2090|Camera", meta=(AllowPrivateAccess="true", ClampMin="5", ClampMax="170", Units="deg"))
	float AimFOV = 72.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Project 2090|Camera", meta=(AllowPrivateAccess="true", ClampMin="0.1"))
	float AimTransitionSpeed = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Project 2090|Camera", meta=(AllowPrivateAccess="true", ClampMin="0.1"))
	float CameraFeedbackRecoverySpeed = 16.0f;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Feedback", meta=(ClampMin="0", ClampMax="8", Units="deg"))
	float IncomingImpactCameraPulse = 1.2f;

	UPROPERTY(EditDefaultsOnly, Category="Project 2090|Feedback")
	TObjectPtr<UAnimMontage> PlayerStaggerMontage;

	float WalkSpeed = 500.0f;
	float NormalCameraDistance = 350.0f;
	FVector NormalShoulderOffset = FVector::ZeroVector;
	float NormalFOV = 90.0f;
	float AimBlend = 0.0f;
	float CameraFeedbackFOV = 0.0f;
	bool bMovementSettingsInitialized = false;
	bool bNormalOrientRotationToMovement = true;
	bool bNormalUseControllerDesiredRotation = false;
	bool bSprintRequested = false;
	bool bAiming = false;
};

