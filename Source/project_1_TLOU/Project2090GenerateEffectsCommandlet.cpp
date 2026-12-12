#include "Project2090GenerateEffectsCommandlet.h"

#if WITH_EDITOR
#include "Materials/Material.h"
#include "Materials/MaterialExpressionAdd.h"
#include "Materials/MaterialExpressionFresnel.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#endif

UProject2090GenerateEffectsCommandlet::UProject2090GenerateEffectsCommandlet()
{
	IsClient = false;
	IsServer = false;
	IsEditor = true;
	LogToConsole = true;
}

int32 UProject2090GenerateEffectsCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	const TCHAR* PackageName = TEXT("/Game/Project2090/Generated/M_ArcadeDistortion");
	if (FPackageName::DoesPackageExist(PackageName))
	{
		UE_LOG(LogTemp, Display, TEXT("Project-2090 effect material already exists at %s."), PackageName);
		return 0;
	}

	UPackage* Package = CreatePackage(PackageName);
	UMaterial* Material = NewObject<UMaterial>(Package, TEXT("M_ArcadeDistortion"), RF_Public | RF_Standalone);
	Material->BlendMode = BLEND_Translucent;
	Material->SetShadingModel(MSM_Unlit);
	Material->TwoSided = false;
	Material->RefractionMethod = RM_IndexOfRefraction;

	const auto AddExpression = [Material](auto* Expression, int32 X, int32 Y)
	{
		Expression->MaterialExpressionEditorX = X;
		Expression->MaterialExpressionEditorY = Y;
		Material->GetExpressionCollection().AddExpression(Expression);
		return Expression;
	};
	const auto Scalar = [Material, &AddExpression](FName Name, float Value, int32 Y)
	{
		auto* Parameter = AddExpression(NewObject<UMaterialExpressionScalarParameter>(Material), -870, Y);
		Parameter->ParameterName = Name;
		Parameter->DefaultValue = Value;
		return Parameter;
	};
	const auto Multiply = [Material, &AddExpression](UMaterialExpression* A, UMaterialExpression* B, int32 X, int32 Y)
	{
		auto* Product = AddExpression(NewObject<UMaterialExpressionMultiply>(Material), X, Y);
		Product->A.Connect(0, A);
		Product->B.Connect(0, B);
		return Product;
	};
	auto* Fresnel = AddExpression(NewObject<UMaterialExpressionFresnel>(Material), -870, -360);
	Fresnel->Exponent = 2.5f;
	Fresnel->BaseReflectFraction = 0.18f;
	auto* Strength = Scalar(TEXT("Strength"), 1.0f, -150);
	auto* OpacityScale = Scalar(TEXT("OpacityScale"), 0.27f, 65);
	auto* Warp = Scalar(TEXT("Warp"), 0.055f, 255);
	auto* Tint = AddExpression(NewObject<UMaterialExpressionVectorParameter>(Material), -870, 425);
	Tint->ParameterName = TEXT("Tint");
	Tint->DefaultValue = FLinearColor(0.16f, 0.44f, 0.54f);

	auto* Edge = Multiply(Fresnel, Strength, -520, -110);
	auto* Emission = Multiply(Edge, Tint, -240, -245);
	auto* Coverage = Multiply(Edge, OpacityScale, -240, -35);
	auto* RefractionOffset = Multiply(Edge, Warp, -520, 250);
	auto* Refraction = AddExpression(NewObject<UMaterialExpressionAdd>(Material), -240, 250);
	Refraction->A.Connect(0, RefractionOffset);
	Refraction->ConstB = 1.0f;
	UMaterialEditorOnlyData* Inputs = Material->GetEditorOnlyData();
	Inputs->EmissiveColor.Connect(0, Emission);
	Inputs->Opacity.Connect(0, Coverage);
	Inputs->Refraction.Connect(0, Refraction);

	Material->PostEditChange();
	Package->MarkPackageDirty();
	const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	const bool bSaved = UPackage::SavePackage(Package, Material, *Filename, SaveArgs);
	if (bSaved)
	{
		UE_LOG(LogTemp, Display, TEXT("Generated Project-2090 distortion material at %s."), *Filename);
	}
	return bSaved ? 0 : 1;
#else
	return 1;
#endif
}
