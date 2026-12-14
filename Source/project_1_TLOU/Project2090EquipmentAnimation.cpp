#include "Project2090EquipmentAnimation.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNode_LinkedInputPose.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Project2090Infected.h"
#include "TwoBoneIK.h"
#include "project_1_TLOUCharacter.h"

namespace
{
	class FProject2090EquipmentProxy final : public FAnimInstanceProxy
	{
	public:
		explicit FProject2090EquipmentProxy(UAnimInstance* Instance) : FAnimInstanceProxy(Instance) {}

		void PreUpdate(UAnimInstance* Instance, float DeltaSeconds) override
		{
			FAnimInstanceProxy::PreUpdate(Instance, DeltaSeconds);
			const Aproject_1_TLOUCharacter* Player = Cast<Aproject_1_TLOUCharacter>(Instance->TryGetPawnOwner());
			const USkeletalMeshComponent* Mesh = Instance->GetSkelMeshComponent();
			const APawn* Owner = Instance->TryGetPawnOwner();
			if (!Owner || !Mesh)
			{
				return;
			}
			const FQuat Axes = Mesh->GetComponentQuat().Inverse() * Owner->GetActorQuat();
			Forward = Axes.GetForwardVector();
			Right = Axes.GetRightVector();
			Up = Axes.GetUpVector();
			if (const auto* Creature = Cast<AProject2090Infected>(Owner))
			{
				bInfected = true;
				const auto State = Creature->GetInfectedState();
				const bool bLocomotion = State == EProject2090InfectedState::Idle || State == EProject2090InfectedState::Wander
					|| State == EProject2090InfectedState::Chase;
				StyleWeight = State == EProject2090InfectedState::Defeated ? 0.0f
					: FMath::FInterpTo(StyleWeight, bLocomotion ? 1.0f : 0.0f, DeltaSeconds, 10.0f);
				Stage = Creature->GetInfectionStage();
				const float Speed = Owner->GetVelocity().Size2D();
				GaitWeight = FMath::FInterpTo(GaitWeight, FMath::Clamp(Speed / 120.0f, 0.0f, 1.0f), DeltaSeconds, 8.0f);
				Phase = FMath::Frac(Phase + Speed * DeltaSeconds / 165.0f);
				ImpairedWeight = FMath::FInterpTo(ImpairedWeight, Creature->IsMobilityImpaired() ? 1.0f : 0.0f, DeltaSeconds, 12.0f);
				return;
			}
			if (Player)
			{
				const FVector Velocity = Player->GetVelocity().GetSafeNormal2D();
				const float Speed = Player->GetVelocity().Size2D();
				const bool bCrouching = Player->bIsCrouched && Player->UsesCrouchPoseLayer()
					&& Player->GetCharacterMovement()->IsMovingOnGround();
				CrouchWeight = FMath::FInterpTo(CrouchWeight, bCrouching ? 1.0f : 0.0f, DeltaSeconds, 11.0f);
				GaitWeight = FMath::FInterpTo(GaitWeight, bCrouching ? FMath::SmoothStep(7.0f, 95.0f, Speed) : 0.0f,
					DeltaSeconds, 12.0f);
				IdleTime += DeltaSeconds;
				if (Speed > 7.0f && bCrouching)
				{
					const FVector Direction = Mesh->GetComponentQuat().UnrotateVector(Velocity);
					// A reversal must cross zero. Renormalizing each frame locks the old direction.
					GaitDirection = FMath::VInterpTo(GaitDirection, Direction, DeltaSeconds, 20.0f);
					// Track travel during stance even when taking short, slow steps.
					Phase = FMath::Frac(Phase + Speed * DeltaSeconds * StanceFraction / (StepTravel * FMath::Max(GaitWeight, 0.35f)));
					CrouchTime += DeltaSeconds * Speed / 160.0f;
				}
				IdleClip = Player->GetAuthoredCrouchClip(false);
				MoveClip = Player->GetAuthoredCrouchClip(true);
			}
			const UStaticMeshComponent* Prop = Player ? Player->GetEquipmentProp() : nullptr;
			bHasProp = Mesh && Prop && Prop->GetStaticMesh() && Prop->GetAttachSocketName() == TEXT("hand_r");
			if (!bHasProp)
			{
				return;
			}
			Settings = Player->GetPresentationSettings();
			const FName Look = Prop->GetStaticMesh()->GetFName();
			if (!LastLook.IsNone() && LastLook != Look) { SwitchProgress = 0.f; }
			LastLook = Look;
			SwitchProgress = FMath::Min(1.f, SwitchProgress + DeltaSeconds / .32f);
			Grip = Prop->GetRelativeTransform();
			Palm = Player->GetEquipmentPalmRotation();
			SupportPalm = Player->GetEquipmentSupportPalmRotation();
			Raised = FMath::FInterpTo(Raised, Player->IsAiming() ? 1.0f : 0.0f, DeltaSeconds, Player->GetPresentationBlendSpeed());
			const bool bFastMovement = Player->GetCharacterMovement()->IsFalling() || Player->GetVelocity().Size2D() > 540.0;
			Weight = FMath::FInterpTo(Weight, bFastMovement ? 0.15f : 1.0f, DeltaSeconds, 8.0f);
			Support = FMath::FInterpTo(Support, Settings.bSupportHand ? 1.0f : 0.0f, DeltaSeconds, 12.0f);
			Gesture = Player->GetPresentationGesture();
		}

		bool Evaluate(FPoseContext& Output) override
		{
			UAnimInstance* Instance = CastChecked<UAnimInstance>(GetAnimInstanceObject());
			FAnimNode_LinkedInputPose* Input = Instance->GetLinkedInputPoseNode();
			if (!Input)
			{
				return false;
			}
			Input->Evaluate_AnyThread(Output);
			if (!bHasProp && CrouchWeight < 0.001f && StyleWeight < 0.001f)
			{
				return true;
			}

			const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
			const FReferenceSkeleton& ReferenceSkeleton = Bones.GetReferenceSkeleton();
			const auto Index = [&Bones, &ReferenceSkeleton](FName Name)
			{
				const int32 MeshIndex = ReferenceSkeleton.FindBoneIndex(Name);
				return MeshIndex == INDEX_NONE ? FCompactPoseBoneIndex(INDEX_NONE)
					: Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(MeshIndex));
			};
			FCSPose<FCompactPose> Pose;
			Pose.InitPose(Output.Pose);
			if (bInfected)
			{
				ApplyCreaturePose(Pose, Index);
				FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(Pose), Output.Pose);
				return true;
			}
			if (CrouchWeight >= 0.001f)
			{
				if (!IdleClip || !MoveClip)
				{
					ApplyCrouchPose(Pose, ReferenceSkeleton, Index);
				}
				if (IdleClip || MoveClip)
				{
					FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(Pose), Output.Pose);
					// The second blend attenuates the first. Keep their total weight equal to the stance blend.
					const float MoveAlpha = MoveClip ? CrouchWeight * GaitWeight : 0.0f;
					const float IdleAlpha = CrouchWeight * (1.0f - GaitWeight) / FMath::Max(1.0f - MoveAlpha, 0.001f);
					BlendAuthoredCrouch(Output, IdleClip, IdleTime, IdleAlpha);
					BlendAuthoredCrouch(Output, MoveClip, CrouchTime, MoveAlpha);
					Pose.InitPose(Output.Pose);
				}
			}
			const FCompactPoseBoneIndex ChestIndex = Index(TEXT("spine_05"));
			const FCompactPoseBoneIndex RightWrist = Index(TEXT("hand_r"));
			if (!bHasProp || Weight < UE_KINDA_SMALL_NUMBER || !ChestIndex.IsValid() || !RightWrist.IsValid())
			{
				FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(Pose), Output.Pose);
				return true;
			}

			const FVector Chest = Pose.GetComponentSpaceTransform(ChestIndex).GetTranslation();
			// Ease through an inventory change using the existing animated arm chain.
			// Keep the cosmetic anchored to the hand throughout the motion.
			const float Ease = FMath::Sin(UE_PI * SwitchProgress);
			const float Dip = Ease * Ease;
			const FVector Offset = FMath::Lerp(Settings.CarryWrist, Settings.RaisedWrist, Raised)
				+ FVector(-5 * Dip, 3 * Dip, -12 * Dip);
			FVector WristGoal = Chest + Forward * Offset.X + Right * (Offset.Y + Gesture * 4.0)
				+ Up * (Offset.Z + Gesture * 9.0);
			const FVector PalmForward = FMath::Lerp(-Up, Forward + Up * 0.12, Raised).GetSafeNormal();
			const FQuat WristRotation = FRotationMatrix::MakeFromXY(PalmForward, -Right).ToQuat() * Palm.Inverse();
			const FCompactPoseBoneIndex LeftUpper = Index(TEXT("upperarm_l"));
			const FCompactPoseBoneIndex LeftLower = Index(TEXT("lowerarm_l"));
			const FCompactPoseBoneIndex LeftWrist = Index(TEXT("hand_l"));
			const FVector SupportClearance = -Right * 5.0 - Up * 3.0;
			const float TwoHandWeight = Raised * Weight * Support;
			const bool bUseSupport = TwoHandWeight > UE_KINDA_SMALL_NUMBER && LeftUpper.IsValid()
				&& LeftLower.IsValid() && LeftWrist.IsValid();
			if (bUseSupport)
			{
				const FVector Shoulder = Pose.GetComponentSpaceTransform(LeftUpper).GetTranslation();
				const FVector Elbow = Pose.GetComponentSpaceTransform(LeftLower).GetTranslation();
				const FVector Wrist = Pose.GetComponentSpaceTransform(LeftWrist).GetTranslation();
				const double ArmReach = FMath::Max(1.0, FVector::Dist(Shoulder, Elbow) + FVector::Dist(Elbow, Wrist) - 6.0);
				const FVector DesiredSupport = WristGoal + WristRotation.RotateVector(Grip.TransformPosition(Settings.SupportContact))
					+ SupportClearance;
				const FVector ReachableSupport = Shoulder + (DesiredSupport - Shoulder).GetClampedToMaxSize(ArmReach);
				WristGoal += (ReachableSupport - DesiredSupport) * TwoHandWeight;
			}
			SolveLimb(Pose, Index(TEXT("upperarm_r")), Index(TEXT("lowerarm_r")), RightWrist,
				WristGoal, Chest + Right * 62.0 - Up * 37.0, WristRotation, Weight * FMath::Lerp(0.42f, 0.96f, Raised));

			if (bUseSupport)
			{
				const FTransform PropTransform = Grip * Pose.GetComponentSpaceTransform(RightWrist);
				const FVector SupportGoal = PropTransform.TransformPosition(Settings.SupportContact) + SupportClearance;
				const FQuat SupportRotation = SupportPalm
					? FRotationMatrix::MakeFromXY(-SupportClearance, Forward).ToQuat() * SupportPalm->Inverse()
					: Pose.GetComponentSpaceTransform(LeftWrist).GetRotation();
				SolveLimb(Pose, LeftUpper, LeftLower, LeftWrist, SupportGoal, Chest - Right * 60.0 - Up * 34.0,
					SupportRotation, TwoHandWeight);
			}
			// The IK blend can leave edited bones in local space. Copy those bones along with the converted ones.
			FCSPose<FCompactPose>::ConvertComponentPosesToLocalPoses(MoveTemp(Pose), Output.Pose);
			return true;
		}

	private:
		static constexpr float StanceFraction = 0.58f;
		static constexpr float StepTravel = 66.0f;

		static void OffsetBone(FCSPose<FCompactPose>& Pose, FCompactPoseBoneIndex Bone, const FQuat& Rotation,
			const FVector& Translation, float Alpha)
		{
			if (Bone.IsValid() && Alpha > 0.001f)
			{
				FTransform Transform = Pose.GetComponentSpaceTransform(Bone);
				Transform.SetRotation(Rotation * Transform.GetRotation());
				Transform.NormalizeRotation();
				Transform.AddToTranslation(Translation);
				const FBoneTransform Change[] = { FBoneTransform(Bone, Transform) };
				Pose.LocalBlendCSBoneTransforms(MakeArrayView(Change), Alpha);
			}
		}

		template <typename FBoneLookup>
		void ApplyCrouchPose(FCSPose<FCompactPose>& Pose, const FReferenceSkeleton& Reference, FBoneLookup Index) const
		{
			const double Transfer = FMath::Sin((Phase - 0.04) * UE_TWO_PI);
			OffsetBone(Pose, Index(TEXT("pelvis")), FQuat::Identity,
				-Up * (31.0 + GaitWeight * 2.0 * FMath::Square(Transfer)) - Right * (2.2 * Transfer * GaitWeight), CrouchWeight);
			OffsetBone(Pose, Index(TEXT("spine_02")), FQuat(Right, FMath::DegreesToRadians(15.0)), FVector::ZeroVector, CrouchWeight);
			const auto PlaceFoot = [&](FName Hip, FName Knee, FName Foot, float Side, float Offset)
			{
				const int32 RefIndex = Reference.FindBoneIndex(Foot);
				if (RefIndex == INDEX_NONE)
				{
					return;
				}
				const float Step = FMath::Frac(Phase + Offset);
				const float Swing = FMath::Clamp((Step - StanceFraction) / (1.0f - StanceFraction), 0.0f, 1.0f);
				const float Travel = Step < StanceFraction ? 0.5f - Step / StanceFraction
					: FMath::SmoothStep(0.0f, 1.0f, Swing) - 0.5f;
				const FTransform Rest = FAnimationRuntime::GetComponentSpaceTransformRefPose(Reference, RefIndex);
				const FVector Anchor = Rest.GetLocation() + Right * (3.0 * Side) + Forward * (5.0 * Side);
				const FVector Goal = Anchor + GaitDirection * (Travel * StepTravel * GaitWeight)
					+ Up * (FMath::Square(FMath::Sin(Swing * UE_PI)) * 7.0 * GaitWeight);
				SolveLimb(Pose, Index(Hip), Index(Knee), Index(Foot), Goal,
					Anchor + Forward * 65.0 + Right * (Side * 12.0) + Up * 36.0, Rest.GetRotation(), CrouchWeight);
			};
			PlaceFoot(TEXT("thigh_l"), TEXT("calf_l"), TEXT("foot_l"), -1.0f, 0.0f);
			PlaceFoot(TEXT("thigh_r"), TEXT("calf_r"), TEXT("foot_r"), 1.0f, 0.5f);
		}

		static void BlendAuthoredCrouch(FPoseContext& Output, const UAnimSequence* Clip, double Time, float Alpha)
		{
			if (!Clip || Alpha < 0.001f)
			{
				return;
			}
			FPoseContext Sample(Output);
			FAnimationPoseData Data(Sample);
			Clip->GetAnimationPose(Data, FAnimExtractContext(FMath::Fmod(Time, FMath::Max(0.01, static_cast<double>(Clip->GetPlayLength()))), false));
			for (const FCompactPoseBoneIndex Bone : Output.Pose.ForEachBoneIndex())
			{
				Output.Pose[Bone].BlendWith(Sample.Pose[Bone], Alpha);
			}
		}

		template <typename FBoneLookup>
		void ApplyCreaturePose(FCSPose<FCompactPose>& Pose, FBoneLookup Index) const
		{
			const bool bFast = Stage == EProject2090InfectionStage::Stage1;
			const bool bHeavy = Stage == EProject2090InfectionStage::Stage3;
			const double Cycle = Phase * UE_TWO_PI;
			const double Sway = (FMath::Sin(Cycle) + (bFast ? FMath::Sin(Cycle * 2.0 + 0.9) * 0.34 : 0.0)) * GaitWeight;
			const double Uneven = (0.45 + 0.55 * FMath::Sin(Cycle)) * ImpairedWeight * GaitWeight;
			const double Bob = bHeavy ? -4.5 * FMath::Square(FMath::Sin(Cycle)) : -2.0 * FMath::Abs(Sway);
			const double Hunch = bFast ? 27.0 : (bHeavy ? 17.0 : 10.0);
			const auto Bend = [this](double Pitch, double Roll, double Yaw)
			{
				return FQuat(Up, FMath::DegreesToRadians(Yaw)) * FQuat(Forward, FMath::DegreesToRadians(Roll))
					* FQuat(Right, FMath::DegreesToRadians(Pitch));
			};
			OffsetBone(Pose, Index(TEXT("pelvis")), Bend(0, Uneven * 9.0, Sway * 3.0),
				Up * (Bob * GaitWeight - Uneven * 3.0), StyleWeight);
			OffsetBone(Pose, Index(TEXT("spine_02")), Bend(Hunch, Sway * (bFast ? 8.0 : 4.0) + Uneven * 13.0, Sway * 5.0),
				FVector::ZeroVector, StyleWeight);
			OffsetBone(Pose, Index(TEXT("upperarm_l")), Bend(-8.0 + Sway * (bFast ? 28.0 : 10.0), bHeavy ? -16.0 : -8.0, 0),
				FVector::ZeroVector, StyleWeight);
			OffsetBone(Pose, Index(TEXT("upperarm_r")), Bend((bFast ? 17.0 : 6.0) - Sway * 5.0 - Uneven * 16.0,
				bHeavy ? 18.0 : 10.0, 0), FVector::ZeroVector, StyleWeight);
			OffsetBone(Pose, Index(TEXT("thigh_l")), Bend(Uneven * 13.0, 0, 0), FVector::ZeroVector, StyleWeight);
		}

		static void SolveLimb(FCSPose<FCompactPose>& Pose, FCompactPoseBoneIndex Upper, FCompactPoseBoneIndex Lower,
			FCompactPoseBoneIndex Wrist, const FVector& Goal, const FVector& Elbow, const FQuat& Rotation, float Alpha)
		{
			if (!Upper.IsValid() || !Lower.IsValid() || !Wrist.IsValid())
			{
				return;
			}
			FTransform Shoulder = Pose.GetComponentSpaceTransform(Upper);
			FTransform Forearm = Pose.GetComponentSpaceTransform(Lower);
			FTransform Hand = Pose.GetComponentSpaceTransform(Wrist);
			AnimationCore::SolveTwoBoneIK(Shoulder, Forearm, Hand, Elbow, Goal, false, 1.0, 1.0);
			Hand.SetRotation(Rotation.GetNormalized());
			const FBoneTransform Transforms[] = { FBoneTransform(Upper, Shoulder), FBoneTransform(Lower, Forearm),
				FBoneTransform(Wrist, Hand) };
			Pose.LocalBlendCSBoneTransforms(MakeArrayView(Transforms), Alpha);
		}

		FProject2090PresentationSettings Settings;
		FTransform Grip;
		FQuat Palm = FQuat::Identity;
		TOptional<FQuat> SupportPalm;
		FVector Forward = FVector::ForwardVector;
		FVector Right = FVector::RightVector;
		FVector Up = FVector::UpVector;
		float Raised = 0.0f;
		float Weight = 0.0f;
		float Support = 0.0f;
		FName LastLook;
		float SwitchProgress = 1.0f;
		float Gesture = 0.0f;
		float Phase = 0.0f;
		float CrouchWeight = 0.0f;
		float GaitWeight = 0.0f;
		float StyleWeight = 0.0f;
		float ImpairedWeight = 0.0f;
		double CrouchTime = 0.0;
		double IdleTime = 0.0;
		FVector GaitDirection = FVector::ZeroVector;
		const UAnimSequence* IdleClip = nullptr;
		const UAnimSequence* MoveClip = nullptr;
		EProject2090InfectionStage Stage = EProject2090InfectionStage::Stage1;
		bool bHasProp = false;
		bool bInfected = false;
	};
}

FAnimInstanceProxy* UProject2090EquipmentAnimation::CreateAnimInstanceProxy()
{
	return new FProject2090EquipmentProxy(this);
}

void UProject2090EquipmentAnimation::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete InProxy;
}
