#include "Project2090BuildPropsCommandlet.h"

#if WITH_EDITOR
#include "Algo/Reverse.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionComponentMask.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionLocalPosition.h"
#include "Materials/MaterialExpressionNoise.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "Materials/MaterialExpressionVertexColor.h"
#include "Misc/PackageName.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "UObject/SavePackage.h"

namespace Project2090Art
{
	constexpr auto Root = TEXT("/Game/Project2090/Generated/");

	bool Save(UObject* Asset)
	{
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		UPackage* Package = Asset->GetPackage();
		const FString File = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
		return UPackage::SavePackage(Package, Asset, *File, Args);
	}

	// One opaque section per prop. Colour/alpha store paint and light, UV0 stores metal and roughness.
	UMaterial* Surface()
	{
		const FString Path = FString(Root) + TEXT("M_2090FieldFinish");
		if (FPackageName::DoesPackageExist(Path))
		{
			return LoadObject<UMaterial>(nullptr, *(Path + TEXT(".M_2090FieldFinish")));
		}
		auto* M = NewObject<UMaterial>(CreatePackage(*Path), TEXT("M_2090FieldFinish"), RF_Public | RF_Standalone);
		const auto Node = [M](auto* Item, int32 X, int32 Y)
		{
			Item->MaterialExpressionEditorX = X;
			Item->MaterialExpressionEditorY = Y;
			M->GetExpressionCollection().AddExpression(Item);
			return Item;
		};
		auto* Paint = Node(NewObject<UMaterialExpressionVertexColor>(M), -820, -300);
		auto* UV = Node(NewObject<UMaterialExpressionTextureCoordinate>(M), -590, 180);
		const auto Channel = [&](bool Red, int32 Y)
		{
			auto* Mask = Node(NewObject<UMaterialExpressionComponentMask>(M), -270, Y);
			Mask->Input.Connect(0, UV);
			Mask->R = Red;
			Mask->G = !Red;
			Mask->B = Mask->A = false;
			return Mask;
		};
		auto* Local = Node(NewObject<UMaterialExpressionLocalPosition>(M), -900, 5);
		auto* Grain = Node(NewObject<UMaterialExpressionNoise>(M), -650, 0);
		Grain->Position.Connect(0, Local);
		Grain->NoiseFunction = NOISEFUNCTION_ValueALU;
		Grain->Scale = 2.5f;
		Grain->Levels = 2;
		Grain->Quality = 1;
		Grain->OutputMin = 0.65f;
		Grain->OutputMax = 1.1f;
		auto* Coat = Node(NewObject<UMaterialExpressionMultiply>(M), -300, -60);
		Coat->A.Connect(0, Paint);
		Coat->B.Connect(0, Grain);
		auto* Strip = Node(NewObject<UMaterialExpressionMultiply>(M), -560, -360);
		Strip->A.Connect(4, Paint);
		Strip->ConstB = 3.4f;
		auto* Light = Node(NewObject<UMaterialExpressionMultiply>(M), -280, -350);
		Light->A.Connect(0, Paint);
		Light->B.Connect(0, Strip);
		auto* Data = M->GetEditorOnlyData();
		Data->BaseColor.Connect(0, Coat);
		Data->EmissiveColor.Connect(0, Light);
		Data->Metallic.Connect(0, Channel(true, 115));
		Data->Roughness.Connect(0, Channel(false, 255));
		M->PostEditChange();
		return Save(M) ? M : nullptr;
	}

	struct FFinish
	{
		FLinearColor Tint;
		float Metal, Rough;
		FFinish(const TCHAR* Hex, float InMetal, float InRough, float InGlow = 0)
			: Tint(FLinearColor::FromSRGBColor(FColor::FromHex(Hex))), Metal(InMetal), Rough(InRough)
		{
			Tint.A = InGlow;
		}
	};

	const FFinish Carbon(TEXT("232831"), .25f, .54f), Rubber(TEXT("16191b"), .02f, .84f),
		Alloy(TEXT("879291"), .87f, .34f), Edge(TEXT("bac4bc"), .72f, .29f),
		Ink(TEXT("404e54"), .58f, .40f), Ivory(TEXT("ddd3b6"), .18f, .45f),
		Jade(TEXT("238d85"), .36f, .45f), Mint(TEXT("4affdc"), .04f, .22f, .94f),
		Ochre(TEXT("df6522"), .3f, .48f), Honey(TEXT("ffad31"), .05f, .26f, .92f),
		Cobalt(TEXT("395180"), .26f, .4f), Blue(TEXT("74bcff"), .14f, .28f, .95f);
	using P = FVector2f;
	using V = FVector3f;

	// A tiny illustration toolkit. Draw layered convex enamel shapes in the side view.
	// Each face gets its own normal, with a narrow polished chamfer for the rim light.
	struct FIllustration
	{
		FMeshDescription Shape;
		FStaticMeshAttributes Attr{Shape};
		FPolygonGroupID Group;
		FIllustration()
		{
			Attr.Register();
			Attr.GetVertexInstanceUVs().SetNumChannels(1);
			Group = Shape.CreatePolygonGroup();
			Attr.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("FieldFinish");
		}

		void Face(TConstArrayView<V> Points, V Out, const FFinish& Finish)
		{
			const V Cross = (Points[1]-Points[0]) ^ (Points[2]-Points[0]);
			const bool bReverse = (Cross | Out) > 0;
			const V Normal = (bReverse ? Cross : -Cross).GetSafeNormal();
			if (Normal.IsNearlyZero()) { return; }
			const V Tangent = (FMath::Abs(Normal.Z) < .98f ? V(0,0,1) ^ Normal : V(0,1,0) ^ Normal).GetSafeNormal();
			TArray<FVertexInstanceID, TInlineAllocator<16>> FaceVerts;
			for (int32 I = 0; I < Points.Num(); ++I)
			{
				const FVertexID Vertex = Shape.CreateVertex();
				Attr.GetVertexPositions()[Vertex] = Points[bReverse ? Points.Num()-1-I : I];
				const FVertexInstanceID Id = Shape.CreateVertexInstance(Vertex);
				Attr.GetVertexInstanceNormals()[Id] = Normal;
				Attr.GetVertexInstanceTangents()[Id] = Tangent;
				Attr.GetVertexInstanceBinormalSigns()[Id] = 1;
				Attr.GetVertexInstanceColors()[Id] = FVector4f(Finish.Tint.R, Finish.Tint.G, Finish.Tint.B, Finish.Tint.A);
				Attr.GetVertexInstanceUVs().Set(Id, 0, P(Finish.Metal, Finish.Rough));
				FaceVerts.Add(Id);
			}
			Shape.CreatePolygon(Group, FaceVerts);
		}

		void Plate(TArray<P> Points, float Half, FFinish Coat, float Bevel=.22f, float Y=0)
		{
			float Area = 0;
			for (int32 I=0; I<Points.Num(); ++I) { Area += Points[I] ^ Points[(I+1)%Points.Num()]; }
			if (Area < 0) { Algo::Reverse(Points); }
			Bevel = FMath::Min(Half * .75f, Bevel);
			const int32 Count = Points.Num();
			TArray<P> Inset;
			for (int32 I=0; I<Count; ++I)
			{
				const P A = (Points[I] - Points[(I+Count-1)%Count]).GetSafeNormal();
				const P B = (Points[(I+1)%Count] - Points[I]).GetSafeNormal();
				const P Join = (A+B) / FMath::Max(.20f, 1.f + (A|B));
				Inset.Add(Points[I] + P(-Join.Y,Join.X) * Bevel);
			}
			FFinish Rim = Coat;
			Rim.Tint = FMath::Lerp(Coat.Tint, Edge.Tint, .12f);
			Rim.Tint.A = Coat.Tint.A;
			Rim.Rough *= .78f;
			const auto XYZ = [Y](P Pos, float Depth){return V(Pos.X,Y+Depth,Pos.Y);};
			const float H = Half-Bevel;
			for (float Side : {-1.f,1.f})
			{
				TArray<V> Cap;
				for (P Pos : Inset) { Cap.Add(XYZ(Pos,Side*Half)); }
				Face(Cap, V(0,Side,0), Coat);
				for (int32 I=0; I<Count; ++I)
				{
					const int32 J = (I+1)%Count;
					const P A = Points[I], B = Points[J];
					const V Wall(B.Y-A.Y,0,A.X-B.X);
					const V Bead[] = {XYZ(A,H*Side),XYZ(B,H*Side),XYZ(Inset[J],Half*Side),XYZ(Inset[I],Half*Side)};
					Face(Bead, Wall, Rim);
					if (Side < 0)
					{
						const V Band[] = {XYZ(A,-H), XYZ(B,-H), XYZ(B,H), XYZ(A,H)};
						Face(Band, Wall, Coat);
					}
				}
			}
		}

		void Stripe(P A, P B, float Width, float Depth, FFinish Coat)
		{
			const P D = (B-A).GetSafeNormal();
			const P Off = P(-D.Y,D.X) * Width * .5f;
			Plate({A-Off, B-Off, B+Off, A+Off}, Depth, Coat, FMath::Min(.12f,Width*.21f));
		}

		void Coin(P At, float Size, int32 Sides, float H, FFinish Coat)
		{
			TArray<P> Disc;
			for (int32 I=0; I<Sides; ++I)
			{
				const float T = I*UE_TWO_PI/Sides;
				Disc.Add(At + P(FMath::Cos(T),FMath::Sin(T))*Size);
			}
			Plate(Disc,H,Coat,FMath::Min(Size*.16f,.17f));
		}

		void Arc(P At, float Radius, float Width, float Start, float End, int32 Steps, float H, FFinish Coat)
		{
			const auto Rad = [&](int32 I)
			{
				const float T = FMath::DegreesToRadians(FMath::Lerp(Start,End,float(I)/Steps));
				return P(FMath::Cos(T), FMath::Sin(T));
			};
			for (int32 I=0; I<Steps; ++I)
			{
				const P A = Rad(I), B = Rad(I+1);
				Plate({At+A*Radius, At+B*Radius, At+B*(Radius-Width), At+A*(Radius-Width)}, H, Coat, .035f);
			}
		}

		// Shared design language: a wrapped dark lower section, faded enamel and stamped inset dots.
		void Wrap()
		{
			Plate({{-3,-6},{1,-6},{4,3},{2,5},{-1,4}},1.7f,Rubber);
			for (int I=0; I<7; ++I)
			{
				const P Anchor(-2.4f + I*.32f, -5.1f + I*1.18f);
				Stripe(Anchor,Anchor+P(3.5f,-.35f),.55f,1.85f,Carbon);
			}
			Stripe({-3,-6},{1,-6},1,2,Ink);
		}
		void Stud(P At, float Depth)
		{
			Coin(At,.48f,8,Depth,Alloy);
			Coin(At,.24f,6,Depth+.04f,Rubber);
		}

		void Vesper()
		{
			Wrap();
			Plate({{-14,3},{-10,1},{15,1},{23,5},{16,9},{-9,9},{-14,7}},2.65f,Carbon,.45f);
			Plate({{-17,2},{-14,1},{-6,3},{-4,8},{-15,10},{-17,9}},3.03f,Ink);
			Stripe({-16,2},{-16,9},1.8f,3.22f,Rubber);
			Stripe({-13,8},{-6,7},1.2f,3.14f,Alloy);
			for (int I=0; I<4; ++I)
			{
				Stripe({-13.f+I*1.46f,3.2f+I*.22f},{-12.f+I*1.46f,6.5f},.65f,3.12f,Rubber);
			}
			// Asymmetric fins with a conspicuous negative space separating the light strips.
			Plate({{8,3},{17,0},{31,0},{39,3.6f},{34,4.8f},{19,4.8f}},2.15f,Jade);
			Plate({{8,7},{16,6.5f},{34,6.5f},{43,10},{19,11},{10,10}},2.3f,Ink);
			Plate({{22,8},{33,8},{41,9.7f},{22,10.1f}},2.54f,Ivory,.15f);
			Stripe({18,7.4f},{33,7.4f},.47f,2.6f,Mint);
			Stripe({19,3.9f},{32,3.9f},.46f,2.53f,Mint);
			Stripe({28,1.3f},{32,2.4f},.68f,2.59f,Alloy);
			Plate({{6,1},{15,-1},{22,1},{21,8},{13,10.5f},{6,8}},3.2f,Ink);
			Plate({{8,4},{15,1},{21,3},{19,8.4f},{13,9}},3.36f,Jade);
			Stripe({8,2.3f},{16,0},1.2f,3.38f,Rubber);
			for (int I=0; I<5; ++I)
			{
				Stripe({11.f+1.5f*I,4.4f},{12.4f+1.5f*I,7.65f},.78f,3.52f,Carbon);
			}
			Plate({{-7,4},{-4,.7f},{5,1},{9,6},{6,10},{-4,10}},3.46f,Alloy);
			Plate({{-6,4},{-3,1},{4,1.5f},{8,6},{5,9.7f},{-3,9.7f}},3.7f,Carbon);
			Plate({{-5,5},{-1,2},{4,3},{7,8},{-2,8}},3.87f,Jade);
			for (int I=0; I<2; ++I) { Stripe({-2.f+I*2,4.5f},{I*2.f,7},.8f,4,Mint); }
			Stud({5,8.4f},4);
			Stud({-3,2.4f},4);
			Stripe({-4,10.1f},{10,10.1f},1.15f,2.18f,Rubber);
			Stripe({-2,10.85f},{4,10.85f},.62f,1.23f,Mint);
		}

		void Cinder()
		{
			Wrap();
			Plate({{-8,3},{-4,1},{13,1},{26,3},{29,9},{20,13},{-3,10}},3.3f,Carbon,.55f);
			Plate({{-10,1},{-6,1},{-2,8},{-4,11},{-9,11}},3.6f,Ochre);
			Stripe({-10,1},{-9,11},1.5f,3.82f,Rubber);
			for (int I=0; I<3; ++I) { Stripe({-8,4.f+I*1.9f},{-5.5f,4.f+I*1.9f},.62f,3.85f,Honey); }
			Plate({{0,2},{8,1},{15,6},{9,11},{0,10},{-3,6}},3.84f,Ink);
			Stripe({0,8.9f},{8,9.9f},1.45f,4.03f,Ivory);
			Stripe({1,7.5f},{7,8.2f},.56f,4.05f,Honey);
			Stud({0,4},4.07f);
			Plate({{11,0},{15,-3},{28,-3},{34,1},{34,11},{28,14},{15,14},{11,10}},4.15f,Ink,.51f);
			Plate({{13,1},{15,-2},{27,-2},{32,2},{32,10},{27,13},{15,13},{13,10}},4.37f,Ochre,.42f);
			Stripe({31,-.6f},{31,12},1.65f,4.74f,Rubber);
			for (int I=0; I<5; ++I) { Stripe({32,1.f+I*2.2f},{34,1.f+I*2.2f},1,4.5f,Alloy); }
			const P Sun(20,5.6f);
			Coin(Sun,8.3f,6,4.65f,Carbon);
			Coin(Sun,7.54f,6,4.99f,Alloy);
			Coin(Sun,6.91f,6,5.24f,Rubber);
			for (int I=0; I<7; ++I)
			{
				const float T=I*UE_TWO_PI/6;
				const P C=I==6 ? Sun : Sun+P(FMath::Cos(T), FMath::Sin(T))*4.06f;
				Coin(C,2.11f,6,5.38f,Ochre);
				Coin(C,1.7f,6,5.45f,Carbon);
				Coin(C,1.09f,6,5.56f,Honey);
			}
			for (int I=0; I<4; ++I) { Stripe({12.f+I*4,13.9f},{13.f+I*4,15.1f},1.63f,3.7f,Rubber); }
			Stripe({16,-2.6f},{27,-2.6f},1.51f,4.62f,Carbon);
			Stud({28,10},4.7f);
			Stud({28,1},4.7f);
		}

		void Halo()
		{
			Wrap();
			Plate({{-4,3},{0,1},{13,1},{17,6},{12,10},{-4,10}},2.72f,Cobalt,.34f);
			Plate({{-6,4},{-2,1},{6,3},{8,10},{-5,11}},2.95f,Ivory);
			Stripe({-5,5},{-4,10},1.9f,3.08f,Ink);
			Stripe({-4,11},{7,10.5f},1.06f,1.65f,Carbon);
			for(int I=0; I<3; ++I) { Stripe({-2.f+I*1.5f,6},{-1.f+I*1.5f,9},.69f,3.19f,Cobalt); }
			Stripe({-1,4},{4,4},.69f,3.17f,Blue);
			const P Moon(10.5f,6.4f);
			Coin(Moon,6.95f,20,3.32f,Carbon);
			Coin(Moon,5.91f,20,3.56f,Alloy);
			Coin(Moon,5.48f,20,3.72f,Cobalt);
			Coin(Moon,4.45f,20,3.85f,Rubber);
			Arc(Moon,7.92f,2.1f,38,322,27,3.98f,Ivory);
			Arc(Moon,5.11f,.89f,38,322,27,4.05f,Blue);
			Coin(Moon,2.71f,12,4.04f,Ink);
			Coin(Moon,1.47f,12,4.19f,Blue);
			Stripe({15,10.5f},{20,8.7f},1.56f,2.5f,Ivory);
			Stripe({15,2.5f},{20,4.3f},1.56f,2.5f,Ivory);
			Stud({-2,3},3.16f);
		}

		bool Write(const TCHAR* Name, UMaterial* Material, bool bRegenerate)
		{
			const FString Path = FString(Root)+Name;
			if (!bRegenerate && FPackageName::DoesPackageExist(Path))
			{
				UE_LOG(LogTemp, Display, TEXT("Keeping existing %s"), *Path);
				return true;
			}
			UPackage* Package = CreatePackage(*Path);
			Package->FullyLoad();
			auto* Mesh = FindObject<UStaticMesh>(Package, Name);
			if (Mesh)
			{
				FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
				Mesh->GetStaticMaterials().Reset();
				Mesh->bDoFastBuild = false;
			}
			else
			{
				Mesh = NewObject<UStaticMesh>(Package, Name, RF_Public|RF_Standalone);
			}
			Mesh->GetStaticMaterials().Add(FStaticMaterial(Material, TEXT("FieldFinish")));
			Mesh->SetNumSourceModels(1);
			auto& Settings = Mesh->GetSourceModel(0).BuildSettings;
			Settings.bGenerateLightmapUVs = false;
			Settings.bRecomputeNormals = false;
			Settings.bRecomputeTangents = false;
			Mesh->SetLightMapCoordinateIndex(0);
			UStaticMesh::FBuildMeshDescriptionsParams Options;
			// Fast build does not reliably restore render bounds when the package is reloaded.
			Options.bFastBuild = false;
			Options.bBuildSimpleCollision = false;
			if (!Mesh->BuildFromMeshDescriptions({&Shape},Options)) { return false; }
			FStaticMeshCompilingManager::Get().FinishCompilation({Mesh});
			if (!FMath::IsNearlyEqual(double(Mesh->GetBounds().SphereRadius),double(Shape.GetBounds().SphereRadius),2.0))
			{
				UE_LOG(LogTemp, Error, TEXT("Mesh bounds mismatch for %s. Mesh %.2f source %.2f"), Name,
					Mesh->GetBounds().SphereRadius,Shape.GetBounds().SphereRadius);
				return false;
			}
			UE_LOG(LogTemp, Display, TEXT("Authored %s with %d triangles"), *Path, Shape.Triangles().Num());
			return Save(Mesh);
		}
	};
}
#endif

UProject2090BuildPropsCommandlet::UProject2090BuildPropsCommandlet()
{
	IsClient=false;
	IsServer=false;
	IsEditor=true;
	LogToConsole=true;
}

int32 UProject2090BuildPropsCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	using namespace Project2090Art;
	UMaterial* Material = Surface();
	if (!Material) { return 1; }
	FIllustration First, Second, Third;
	First.Vesper();
	Second.Cinder();
	Third.Halo();
	const bool bRegenerate = FParse::Param(*Params, TEXT("Regenerate2090Looks"));
	return First.Write(TEXT("SM_2090_Vesper"),Material,bRegenerate) && Second.Write(TEXT("SM_2090_Cinder"),Material,bRegenerate)
		&& Third.Write(TEXT("SM_2090_Halo"),Material,bRegenerate) ? 0 : 1;
#else
	return 1;
#endif
}
