#include "Project2090InfectedAppearance.h"
#include "Project2090Infected.h"

#include "AnimationRuntime.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

void AProject2090Infected::ConfigureAppearanceDefaults()
{
	using EStage = EProject2090InfectionStage;
	const auto Add = [this](EStage Key, const TCHAR* ShapePath)
		-> FProject2090InfectedAppearance&
	{
		auto& Look = StageAppearances.Add(Key);
		Look.Surface = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(
			TEXT("/Game/Project2090/Generated/M_InfectedOrganic.M_InfectedOrganic")));
		Look.AdornmentMesh = TSoftObjectPtr<UStaticMesh>(FSoftObjectPath(ShapePath));
		return Look;
	};
	const auto Detail = [](FProject2090InfectedAppearance& Look, const TCHAR* Bone, FVector Location,
		FVector Size, FRotator Rotation = FRotator::ZeroRotator, bool bGlow = false)
	{
		auto& Part = Look.Adornments.AddDefaulted_GetRef();
		Part.Bone = FName(Bone);
		Part.ReferenceOffset = FTransform(Rotation, Location, Size / 100.0);
		Part.bGlow = bGlow;
	};
	const TCHAR* Nodule = TEXT("/Game/Project2090/Generated/SM_InfectedNodule.SM_InfectedNodule");
	auto& Fast = Add(EStage::Stage1, Nodule);
	Fast.BodyDark = FLinearColor(0.015f, 0.020f, 0.019f);
	Fast.BodyLight = FLinearColor(0.092f, 0.115f, 0.092f);
	Detail(Fast, TEXT("head"), FVector(-3.8, 11.5, 12), FVector(2.6, 2.8, 1.4), FRotator::ZeroRotator, true);
	Detail(Fast, TEXT("head"), FVector(3.8, 11.5, 12), FVector(2.6, 2.8, 1.4), FRotator::ZeroRotator, true);

	auto& Growth = Add(EStage::Stage2, Nodule);
	Growth.BodyDark = FLinearColor(0.048f, 0.075f, 0.053f);
	Growth.BodyLight = FLinearColor(0.26f, 0.31f, 0.23f);
	Growth.GrowthDark = FLinearColor(0.09f, 0.13f, 0.064f);
	Growth.GrowthLight = FLinearColor(0.46f, 0.49f, 0.32f);
	Detail(Growth, TEXT("upperarm_l"), FVector(-4, -4, 6), FVector(23, 26, 24), FRotator(18, 12, -28));
	Detail(Growth, TEXT("upperarm_l"), FVector(-9, -4, 11), FVector(13, 16, 24), FRotator(10, -15, -35));
	Detail(Growth, TEXT("spine_05"), FVector(7, -10, 6), FVector(22, 15, 35), FRotator(-22, 12, -28));
	Detail(Growth, TEXT("spine_05"), FVector(0, -11, 15), FVector(16, 17, 23), FRotator(-24, 47, 24));
	Detail(Growth, TEXT("head"), FVector(7, -1, 16), FVector(14, 15, 19), FRotator(25, 17, 25));
	Detail(Growth, TEXT("lowerarm_r"), FVector(5, 1, 1), FVector(18, 17, 25), FRotator(-22, 14, -37));

	auto& Heavy = Add(EStage::Stage3,
		TEXT("/Game/Project2090/Generated/SM_InfectedCarapace.SM_InfectedCarapace"));
	Heavy.BodyDark = FLinearColor(0.030f, 0.021f, 0.017f);
	Heavy.BodyLight = FLinearColor(0.14f, 0.12f, 0.081f);
	Heavy.GrowthDark = FLinearColor(0.036f, 0.028f, 0.023f);
	Heavy.GrowthLight = FLinearColor(0.28f, 0.22f, 0.147f);
	Detail(Heavy, TEXT("spine_05"), FVector(0, 9, -3), FVector(43, 20, 41), FRotator(-6, -2, 5));
	Detail(Heavy, TEXT("spine_05"), FVector(0, -8, -1), FVector(41, 21, 43), FRotator(13, 15, 6));
	Detail(Heavy, TEXT("upperarm_l"), FVector(-4, -1, 2), FVector(30, 34, 32), FRotator(18, 20, -25));
	Detail(Heavy, TEXT("upperarm_r"), FVector(4, -3, 3), FVector(34, 36, 35), FRotator(-15, 5, 20));
	Detail(Heavy, TEXT("lowerarm_l"), FVector(-3, 0, -4), FVector(23, 25, 35), FRotator(14, 15, -18));
	Detail(Heavy, TEXT("lowerarm_r"), FVector(3, 0, -4), FVector(25, 25, 34), FRotator(12, -14, 21));
	Detail(Heavy, TEXT("thigh_r"), FVector(3, 5, -14), FVector(25, 24, 38), FRotator(-12, 5, 17));
	Detail(Heavy, TEXT("head"), FVector(0, -4, 12), FVector(24, 19, 23), FRotator(18, 3, -4));
}

void AProject2090Infected::ApplyStageAppearance()
{
	const FProject2090InfectedAppearance* Look = bUseStageAppearance ? StageAppearances.Find(Stage) : nullptr;
	const USkeletalMesh* DefaultMesh = GetMesh()->GetSkeletalMeshAsset();
	if (!Look || !DefaultMesh)
	{
		return;
	}
	if (Look->BodyMesh && Look->BodyMesh->GetSkeleton() == DefaultMesh->GetSkeleton())
	{
		GetMesh()->SetSkeletalMesh(Look->BodyMesh);
	}
	UMaterialInterface* Surface = Look->Surface.LoadSynchronous();
	if (!Surface)
	{
		return;
	}
	const auto MakeMaterial = [this, Surface](FLinearColor Dark, FLinearColor Light, float Glow)
	{
		auto* Material = UMaterialInstanceDynamic::Create(Surface, this);
		Material->SetVectorParameterValue(TEXT("LowColor"), Dark);
		Material->SetVectorParameterValue(TEXT("HighColor"), Light);
		Material->SetScalarParameterValue(TEXT("Glow"), Glow);
		return Material;
	};
	auto* Body = MakeMaterial(Look->BodyDark, Look->BodyLight, 0);
	for (int32 Slot = 0; Slot < GetMesh()->GetNumMaterials(); ++Slot)
	{
		GetMesh()->SetMaterial(Slot, Body);
	}
	UStaticMesh* Shape = Look->AdornmentMesh.LoadSynchronous();
	if (!Shape || Look->Adornments.IsEmpty())
	{
		return;
	}
	auto* Growth = MakeMaterial(Look->GrowthDark, Look->GrowthLight, 0);
	auto* Eyes = MakeMaterial(Look->EyeColor, Look->EyeColor, Look->EyeGlow);
	const FReferenceSkeleton& Skeleton = GetMesh()->GetSkeletalMeshAsset()->GetRefSkeleton();
	for (const FProject2090InfectedAdornment& Part : Look->Adornments)
	{
		const int32 Index = Skeleton.FindBoneIndex(Part.Bone);
		if (Index == INDEX_NONE)
		{
			continue;
		}
		const FTransform Bone = FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton, Index);
		FTransform Reference = Part.ReferenceOffset;
		Reference.AddToTranslation(Bone.GetTranslation());
		auto* Component = NewObject<UStaticMeshComponent>(this);
		AddInstanceComponent(Component);
		Component->SetupAttachment(GetMesh(), Part.Bone);
		Component->SetRelativeTransform(Reference.GetRelativeTransform(Bone));
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCanEverAffectNavigation(false);
		Component->SetCastShadow(!Part.bGlow);
		Component->SetStaticMesh(Shape);
		Component->SetMaterial(0, Part.bGlow ? Eyes : Growth);
		StageAdornments.Add(Component);
		Component->RegisterComponent();
	}
}

void AProject2090Infected::SetBodyVisible(bool bVisible)
{
	GetMesh()->SetVisibility(bVisible);
	for (UStaticMeshComponent* Part : StageAdornments)
	{
		Part->SetVisibility(bVisible);
	}
}
