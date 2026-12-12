#include "Project2090BuildInfectedCommandlet.h"

#if WITH_EDITOR
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionLocalPosition.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionNoise.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Misc/PackageName.h"
#include "StaticMeshAttributes.h"
#include "UObject/SavePackage.h"

namespace
{
	FString AssetPath(const TCHAR* Name)
	{
		return FString(TEXT("/Game/Project2090/Generated/")) + Name;
	}

	bool SaveAsset(UObject& Asset)
	{
		UPackage* Package = Asset.GetPackage();
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		const FString Filename = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
		return UPackage::SavePackage(Package, &Asset, *Filename, Args);
	}

	UMaterial* BuildSurface(bool bRefresh)
	{
		const TCHAR* Name = TEXT("M_InfectedOrganic");
		const FString Path = AssetPath(Name);
		UMaterial* Material = nullptr;
		if (FPackageName::DoesPackageExist(Path))
		{
			Material = LoadObject<UMaterial>(nullptr, *(Path + TEXT(".") + Name));
			if (!Material || !bRefresh)
			{
				return Material;
			}
			Material->GetExpressionCollection().Empty();
		}
		else
		{
			Material = NewObject<UMaterial>(CreatePackage(*Path), Name, RF_Public | RF_Standalone);
		}
		Material->SetUsageByFlag(MATUSAGE_SkeletalMesh, true);
		const auto Add = [Material](auto* Node, int32 X, int32 Y)
		{
			Node->MaterialExpressionEditorX = X;
			Node->MaterialExpressionEditorY = Y;
			Material->GetExpressionCollection().AddExpression(Node);
			return Node;
		};
		auto* Local = Add(NewObject<UMaterialExpressionLocalPosition>(Material), -850, 30);
		auto* Noise = Add(NewObject<UMaterialExpressionNoise>(Material), -610, 30);
		Noise->Position.Connect(0, Local);
		Noise->Scale = 0.09f;
		Noise->Levels = 2;
		Noise->LevelScale = 4;
		Noise->Quality = 1;
		Noise->OutputMin = 0.0f;
		Noise->OutputMax = 1.0f;
		Noise->NoiseFunction = NOISEFUNCTION_ValueALU;
		auto* Low = Add(NewObject<UMaterialExpressionVectorParameter>(Material), -610, -330);
		Low->ParameterName = TEXT("LowColor");
		Low->DefaultValue = FLinearColor(0.033f, 0.052f, 0.031f);
		auto* High = Add(NewObject<UMaterialExpressionVectorParameter>(Material), -610, -150);
		High->ParameterName = TEXT("HighColor");
		High->DefaultValue = FLinearColor(0.20f, 0.24f, 0.16f);
		auto* Color = Add(NewObject<UMaterialExpressionLinearInterpolate>(Material), -300, -190);
		Color->A.Connect(0, Low);
		Color->B.Connect(0, High);
		Color->Alpha.Connect(0, Noise);
		auto* Roughness = Add(NewObject<UMaterialExpressionLinearInterpolate>(Material), -300, 65);
		Roughness->ConstA = 0.62f;
		Roughness->ConstB = 0.94f;
		Roughness->Alpha.Connect(0, Noise);
		auto* Glow = Add(NewObject<UMaterialExpressionScalarParameter>(Material), -300, -410);
		Glow->ParameterName = TEXT("Glow");
		auto* Emission = Add(NewObject<UMaterialExpressionMultiply>(Material), -65, -385);
		Emission->A.Connect(0, High);
		Emission->B.Connect(0, Glow);
		auto* Inputs = Material->GetEditorOnlyData();
		Inputs->BaseColor.Connect(0, Color);
		Inputs->Roughness.Connect(0, Roughness);
		Inputs->EmissiveColor.Connect(0, Emission);
		Material->PostEditChange();
		return SaveAsset(*Material) ? Material : nullptr;
	}

	bool BuildShape(const TCHAR* Name, UMaterial& Material, bool bCarapace)
	{
		const FString Path = AssetPath(Name);
		if (FPackageName::DoesPackageExist(Path))
		{
			return true;
		}
		auto* Mesh = NewObject<UStaticMesh>(CreatePackage(*Path), Name, RF_Public | RF_Standalone);
		Mesh->GetStaticMaterials().Add(FStaticMaterial(&Material, TEXT("Organic")));
		FMeshDescription Description;
		FStaticMeshAttributes Attributes(Description);
		Attributes.Register();
		auto Positions = Attributes.GetVertexPositions();
		auto Normals = Attributes.GetVertexInstanceNormals();
		auto Tangents = Attributes.GetVertexInstanceTangents();
		auto Signs = Attributes.GetVertexInstanceBinormalSigns();
		const FPolygonGroupID Group = Description.CreatePolygonGroup();
		Attributes.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Organic");
		constexpr int32 Rings = 7;
		constexpr int32 Sides = 12;
		FVertexID RingVertices[Rings][Sides];
		for (int32 Ring = 0; Ring < Rings; ++Ring)
		{
			const float Height = static_cast<float>(Ring) / (Rings - 1) * 2.0f - 1.0f;
			const float Profile = FMath::Sqrt(FMath::Max(0.015f, 1 - Height * Height));
			for (int32 Side = 0; Side < Sides; ++Side)
			{
				const float Angle = Side * UE_TWO_PI / Sides;
				const float Flute = bCarapace ? FMath::Cos(Angle * 4 + Height * 0.7f) : FMath::Sin(Angle * 3 + Height * 3);
				const float Radius = 48 * Profile * (1 + Flute * (bCarapace ? 0.23f : 0.14f));
				const FVertexID Vertex = Description.CreateVertex();
				Positions[Vertex] = FVector3f(FMath::Cos(Angle) * Radius + Height * 8,
					FMath::Sin(Angle) * Radius, Height * 50 + Flute * Profile * 6);
				RingVertices[Ring][Side] = Vertex;
			}
		}
		const auto Face = [&](TConstArrayView<FVertexID> Vertices)
		{
			TArray<FVertexInstanceID, TInlineAllocator<16>> Instances;
			for (FVertexID Vertex : Vertices)
			{
				const FVertexInstanceID Instance = Description.CreateVertexInstance(Vertex);
				const FVector3f Position = Positions[Vertex];
				Normals[Instance] = FVector3f(Position.X - Position.Z * 0.16f, Position.Y, Position.Z).GetSafeNormal();
				Tangents[Instance] = FVector3f(-Position.Y, Position.X, 0).GetSafeNormal();
				Signs[Instance] = 1;
				Instances.Add(Instance);
			}
			Description.CreatePolygon(Group, Instances);
		};
		for (int32 Ring = 1; Ring < Rings; ++Ring)
		{
			for (int32 Side = 0; Side < Sides; ++Side)
			{
				const int32 Next = (Side + 1) % Sides;
				const FVertexID Vertices[] = { RingVertices[Ring - 1][Side], RingVertices[Ring][Side],
					RingVertices[Ring][Next], RingVertices[Ring - 1][Next] };
				Face(MakeArrayView(Vertices));
			}
		}
		FVertexID Top[Sides];
		for (int32 Side = 0; Side < Sides; ++Side)
		{
			Top[Side] = RingVertices[Rings - 1][Sides - 1 - Side];
		}
		Face(MakeArrayView(RingVertices[0]));
		Face(MakeArrayView(Top));
		UStaticMesh::FBuildMeshDescriptionsParams Build;
		Build.bFastBuild = true;
		return Mesh->BuildFromMeshDescriptions({ &Description }, Build) && SaveAsset(*Mesh);
	}
}
#endif

UProject2090BuildInfectedCommandlet::UProject2090BuildInfectedCommandlet()
{
	IsClient = false;
	IsServer = false;
	IsEditor = true;
	LogToConsole = true;
}

int32 UProject2090BuildInfectedCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	auto* Surface = BuildSurface(FParse::Param(*Params, TEXT("RefreshSurface")));
	return Surface && BuildShape(TEXT("SM_InfectedNodule"), *Surface, false)
		&& BuildShape(TEXT("SM_InfectedCarapace"), *Surface, true) ? 0 : 1;
#else
	return 1;
#endif
}
