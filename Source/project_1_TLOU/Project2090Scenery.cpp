#include "Project2090Scenery.h"

#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Project2090Mission.h"

FProject2090Scenery::FProject2090Scenery(UWorld& InWorld) : World(InWorld) {}

void FProject2090Scenery::Build(bool bDepths)
{
	Surface = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Project2090/Generated/M_2090Weathered.M_2090Weathered"));
	Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	Pipe = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	Growth = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Project2090/Generated/SM_InfectedNodule.SM_InfectedNodule"));
	if (!Surface || !Cube || !Pipe || !Growth)
	{
		UE_LOG(LogTemp, Warning, TEXT("Missing 2090 scenery dependencies. Run Project2090BuildDepths."));
		return;
	}
	Owner = World.SpawnActor<AActor>();
	if (!Owner) { return; }
	auto* Root = NewObject<USceneComponent>(Owner);
	Owner->SetRootComponent(Root);
	Root->RegisterComponent();
	const bool bPreview = UGameplayStatics::GetCurrentLevelName(&World) == TEXT("Lvl_2090_Intro");
	if ((bDepths || bPreview) && !TActorIterator<AExponentialHeightFog>(&World))
	{
		auto* Fog = NewObject<UExponentialHeightFogComponent>(Owner);
		Fog->SetFogDensity(bDepths ? 0.029f : 0.046f);
		Fog->SetFogInscatteringColor(bDepths ? FLinearColor(0.009f,0.016f,0.021f) : FLinearColor(0.33f,0.40f,0.41f));
		Fog->SetFogMaxOpacity(bDepths ? 0.55f : 0.94f);
		Fog->SetStartDistance(420);
		Fog->RegisterComponent();
	}
	// Only the two generated shells share the deck convention (top at ground zero).
	if (bDepths || bPreview)
	{
		// Keep auto-adaptation between pools of light, with headroom for the wet floor.
		auto* Grade = NewObject<UPostProcessComponent>(Owner);
		Grade->bUnbound = true;
		Grade->Settings.bOverride_AutoExposureBias = true;
		Grade->Settings.AutoExposureBias = bDepths ? -1.45f : -0.45f;
		Grade->Settings.bOverride_VignetteIntensity = true;
		Grade->Settings.VignetteIntensity = bDepths ? 0.48f : 0.32f;
		Grade->RegisterComponent();
		auto* Deck = UMaterialInstanceDynamic::Create(Surface, Owner);
		Deck->SetVectorParameterValue(TEXT("LowColor"), FLinearColor(0.009f,0.014f,0.016f));
		Deck->SetVectorParameterValue(TEXT("HighColor"), FLinearColor(0.045f,0.060f,0.057f));
		for (TActorIterator<AStaticMeshActor> It(&World); It; ++It)
		{
			auto* Mesh = It->GetStaticMeshComponent();
			if (Mesh->GetStaticMesh() != Cube) { continue; }
			if (FMath::IsNearlyEqual(It->GetActorLocation().Z, -25.0, 0.1))
			{
				Mesh->SetMaterial(0, Deck);
			}
			else if (bPreview)
			{
				Mesh->SetMaterial(0, Surface);
				if (FMath::IsNearlyEqual(FMath::Abs(It->GetActorLocation().Y), 640.0, 0.1))
				{
					// Preserve the baked boundary. Open railings below mark its full height.
					Mesh->SetVisibility(false);
				}
			}
		}
	}
	if (bDepths) { DressDepths(); }
	else { DressCity(); }

	for (const auto& Batch : Batches)
	{
		auto* ISM = NewObject<UInstancedStaticMeshComponent>(Owner);
		ISM->SetupAttachment(Root);
		ISM->SetStaticMesh(Batch.Mesh);
		ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ISM->SetGenerateOverlapEvents(false);
		ISM->SetCanEverAffectNavigation(false);
		ISM->SetCastShadow(!bDepths && Batch.Emission == 0 && Batch.Instances.Num() < 250);
		auto* Finish = UMaterialInstanceDynamic::Create(Surface, ISM);
		Finish->SetVectorParameterValue(TEXT("LowColor"), Batch.Tint * 0.32f);
		Finish->SetVectorParameterValue(TEXT("HighColor"), Batch.Tint);
		Finish->SetScalarParameterValue(TEXT("Glow"), Batch.Emission);
		ISM->SetMaterial(0, Finish);
		ISM->AddInstances(Batch.Instances, false, false, false);
		ISM->RegisterComponent();
	}
}

void FProject2090Scenery::Add(UStaticMesh* Mesh, const FTransform& Transform, FLinearColor Color, float Glow)
{
	auto* Group = Batches.FindByPredicate([=](const FBatch& Item)
	{
		return Item.Mesh == Mesh && Item.Tint == Color && Item.Emission == Glow;
	});
	if (!Group) { Group = &Batches.Add_GetRef(FBatch{Mesh, Color, Glow, {}}); }
	Group->Instances.Add(Transform);
}

void FProject2090Scenery::Box(FVector Center, FVector Size, FLinearColor Color, FRotator Rot, float Glow)
{
	Add(Cube, FTransform(Rot, Center, Size / 100), Color, Glow);
}

void FProject2090Scenery::Rock(FVector Center, FVector Size, FLinearColor Color, FRotator Rot)
{
	Add(Growth, FTransform(Rot, Center, Size / 100), Color);
}

void FProject2090Scenery::Tube(FVector A, FVector B, double Diameter, FLinearColor Color)
{
	const FVector Axis = B - A;
	if (Axis.IsNearlyZero()) { return; }
	Add(Pipe, FTransform(FRotationMatrix::MakeFromZ(Axis).ToQuat(), (A+B)*0.5,
		FVector(Diameter, Diameter, Axis.Size()) / 100), Color);
}

void FProject2090Scenery::Light(FVector Center, FLinearColor Color, float Radius, float Intensity)
{
	auto* Point = NewObject<UPointLightComponent>(Owner);
	Point->SetMobility(EComponentMobility::Movable);
	Point->SetWorldLocation(Center);
	Point->SetUseInverseSquaredFalloff(false);
	Point->SetLightFalloffExponent(2);
	Point->SetLightColor(Color);
	Point->SetIntensity(Intensity);
	Point->SetAttenuationRadius(Radius);
	Point->SetCastShadows(false);
	Point->RegisterComponent();
}

void FProject2090Scenery::Sign(FVector Center, float Yaw, const TCHAR* Text, float Size, FColor Color)
{
	auto* Label = NewObject<UTextRenderComponent>(Owner);
	Label->SetWorldLocationAndRotation(Center, FRotator(0,Yaw,0));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetVerticalAlignment(EVRTA_TextCenter);
	Label->SetTextRenderColor(Color);
	Label->SetWorldSize(Size);
	Label->SetText(FText::FromString(Text));
	Label->SetCastShadow(false);
	Label->RegisterComponent();
}

void FProject2090Scenery::Verge(FVector Base, bool bTree)
{
	const FLinearColor Moss(0.13f,0.19f,0.065f), Leaf(0.20f,0.28f,0.085f), Bark(0.12f,0.083f,0.05f);
	Rock(Base, {180,90,14}, Moss);
	for (int i = 0; i < 26; ++i)
	{
		const FVector Clump = Base + FVector(Random.FRandRange(-87,87),Random.FRandRange(-52,52),0);
		const double H = Random.FRandRange(11,53);
		Rock(Clump + FVector(0,0,H*0.35), {4,9,H}, i%3 ? Moss : Leaf,
			FRotator(Random.FRandRange(-50,50),Random.FRandRange(-180,180),19));
	}
	if (!bTree)
	{
		Tube(Base, Base+FVector(98,-35,6), 7, Bark);
		Tube(Base+FVector(49,-17,4), Base+FVector(100,8,14), 4, Bark);
		return;
	}
	const FVector Fork = Base+FVector(28,12,210);
	Tube(Base,Fork,29,Bark);
	for (int i = 0; i < 6; ++i)
	{
		const FVector Branch = Fork + FRotator(0,i*60,0).RotateVector(FVector(116,0,Random.FRandRange(64,228)));
		Tube(Fork,Branch,10,Bark);
		for (int Tip = 0; Tip < 5; ++Tip)
		{
			const FRotator Spread(0,Tip*72+i*51,0);
			const FVector Crown = Branch + Spread.RotateVector(FVector(73,0,(Tip%3)*25-17));
			Tube(Branch,Crown,4,Bark);
			Rock(Crown, {142,105,86}, (Tip+i)%3 ? Moss : Leaf, FRotator(14,Spread.Yaw,12));
		}
	}
}

void FProject2090Scenery::DressCity()
{
	const bool bPreview = UGameplayStatics::GetCurrentLevelName(&World) == TEXT("Lvl_2090_Intro");
	const FLinearColor Steel(0.115f,0.15f,0.145f), Rust(0.34f,0.135f,0.045f), Glass(0.025f,0.046f,0.048f);
	const FLinearColor Chalk(0.58f,0.54f,0.41f), Signal(0.42f,0.95f,0.8f);
	// Use only project mission anchors on the local city. Never change a shared map or light.
	for (TActorIterator<AProject2090MissionZone> It(&World); It; ++It)
	{
		const FVector Origin = It->GetActorLocation();
		const FVector Side = It->GetActorRightVector();
		const FRotator Facing = It->GetActorRotation();
		if (!bPreview)
		{
			// Keep the authored street, vegetation and lighting. These small notices
			// follow the real route markers and have no collision or navigation influence.
			const bool bRelay = It->ObjectiveId == TEXT("IntroRelay");
			const bool bMetro = It->ObjectiveId == TEXT("IntroEvacuation");
			if (!bRelay && !bMetro && It->ObjectiveId != TEXT("IntroCheckpoint")) { continue; }
			const FVector Offset = Origin - Side * (bRelay ? 95.0 : 205.0);
			FHitResult Ground;
			if (!World.LineTraceSingleByChannel(Ground, Offset+FVector(0,0,90), Offset-FVector(0,0,140), ECC_Visibility)
				|| Ground.ImpactNormal.Z < 0.75) { continue; }
			const FVector Post = Ground.ImpactPoint;
			const FVector Face = It->GetActorForwardVector();
			const FVector Panel = Post + FVector(0,0,bRelay ? 116.0 : 165.0);
			const TCHAR* Notice = bRelay ? TEXT("RELAY   /   2090") :
				bMetro ? TEXT("METRO   /   02") : TEXT("LAST TRAIN   /   2026");
			Box((Post+Panel)*0.5, {7,7,Panel.Z-Post.Z}, Steel, Facing);
			Box(Panel, {12,148,43}, Glass, Facing);
			Box(Panel+FVector(0,0,22), {13,149,3}, bRelay ? Signal : Chalk, Facing);
			Sign(Panel-Face*7, Facing.Yaw+180, Notice, 11, FColor(204,231,212));
			continue;
		}
		for (double SignSide : {-1.0, 1.0})
		{
			const FVector Edge = Origin + Side * (SignSide * 455);
			FHitResult Ground;
			if (World.LineTraceSingleByChannel(Ground, Edge+FVector(0,0,85), Edge-FVector(0,0,125), ECC_Visibility)
				&& Ground.ImpactNormal.Z > 0.85)
			{
				Verge(Ground.ImpactPoint, SignSide > 0 && It->Order % 20 == 0);
			}
		}
		if (It->ObjectiveId == TEXT("IntroEvacuation"))
		{
			const FVector Post = Origin - Side * 202;
			Box(Post+FVector(0,0,119), {13,12,238}, Steel, Facing);
			Box(Post+FVector(0,0,213), {15,196,51}, Glass, Facing);
			Sign(Post - It->GetActorForwardVector()*9 + FVector(0,0,213), Facing.Yaw+180, TEXT("METRO   /   02"), 18, FColor(176,228,203));
			Box(Post+FVector(0,0,241), {14,194,4}, Signal, Facing, 2);
		}
	}
	if (!bPreview) { return; }

	// A weathered transit barrier lets the stalled queue read from the pavement.
	for (double Y : {-640.0,640.0})
	{
		Box({0,Y,32},{5200,30,64},Steel);
		Box({0,Y,65},{5200,33,5},Chalk);
		Tube({-2600,Y,110},{2600,Y,110},6,Rust);
		Tube({-2600,Y,217},{2600,Y,217},5,Steel);
		for (double X = -2600; X <= 2600; X += 260)
		{
			Box({X,Y,140},{7,7,159},Steel);
			Box({X,Y,95},{9,9,12},Chalk);
		}
	}
	// The preview pavement was open at both ends. Keep the player on its baked walkable area.
	for (double X : {-2575.0,2575.0})
	{
		auto* Stop = NewObject<UStaticMeshComponent>(Owner);
		Stop->SetWorldTransform(FTransform(FRotator::ZeroRotator,FVector(X,0,205),FVector(0.45,13,4.1)));
		Stop->SetStaticMesh(Cube);
		Stop->SetMaterial(0,Surface);
		Stop->SetCollisionProfileName(TEXT("BlockAll"));
		Stop->SetCanEverAffectNavigation(false);
		Stop->RegisterComponent();
	}
	for (int Side : {-1,1})
	{
		for (int i = 0; i < 7; ++i)
		{
			const double X = i*850-2600, Y = Side*Random.FRandRange(1200,1710);
			const int Floors = Random.RandRange(4,11);
			const double H = Floors*316;
			Box({X,Y,H*0.5},{810,830,H},i%2 ? Steel : Chalk);
			for (int Floor = 0; Floor < Floors; ++Floor)
			{
				const double Z = Floor*316+186;
				Box({X,Y-Side*419,Z},{745,15,174},Glass);
				Box({X,Y-Side*440,Z-92},{816,94,18},Steel);
				if (Floor < 5 && (i + Floor) % 3 == 0)
				{
					const FLinearColor Ivy(0.083f,0.145f,0.039f);
					for (int Strand = 0; Strand < 7; ++Strand)
					{
						const FVector Top(X+Strand*24-160,Y-Side*490,Z-80);
						const int Length = 2 + ((Strand*5+i*3+Floor)%7);
						for (int K=0; K<Length; ++K)
						{
							Rock(Top+FVector(7*FMath::Sin(K+Strand*1.3),0,-25*K),
								{40.0-2*K,28,49}, Ivy, FRotator(12,Strand*58,9));
						}
					}
				}
				for (int J=-2; J<=2; ++J)
				{
					Box({X+J*135,Y-Side*434,Z},{18,34,176},Steel);
				}
			}
		}
		for (int i=0; i<12; ++i)
		{
			const double X = -2400 + i*435;
			Box({X,Side*255.0,0.6},{214,9,1},Chalk);
			if (i%3) { Verge({X,Side*551.0,0},i%4 == 1); }
			for (int j=0; j<6; ++j)
			{
				Rock({X+Random.FRandRange(-200,200),Side*Random.FRandRange(290,545),3},
					{Random.FRandRange(11,53),29,Random.FRandRange(5,18)}, Steel, FRotator(0,33*j,0));
			}
		}
	}
	// Break up the white horizon beyond the metro with staggered towers and the old
	// overhead tram line. Keep the centre of the street readable at player height.
	for (int Tower = 0; Tower < 6; ++Tower)
	{
		const double X = 4400 + (Tower % 3) * 900;
		const double Y = (Tower - 2.5) * 880;
		const double H = 1700 + ((Tower * 7) % 5) * 510;
		Box({X,Y,H*0.5},{790,812,H}, Tower%2 ? Steel : Chalk);
		for (double Z = 460; Z < H - 100; Z += 285)
		{
			Box({X-402,Y,Z},{18,734,138},Glass);
			Box({X-416,Y,Z-81},{46,810,18},Steel);
		}
		Box({X,Y,H+95},{575,372,190},Steel);
	}
	for (double Side : {-1.,1.})
	{
		const double Y = Side * 607.;
		for (double X = -2410; X <= 2150; X += 1140)
		{
			Tube({X,Y,0},{X,Y,524},15,Steel);
			Box({X,Side*495,492},{12,251,15},Steel);
			Box({X,Side*410,476},{95,28,12},Glass);
			if (X >= 2150) { continue; }
			FVector Last(X,Side*483,495);
			for (int Span = 1; Span <= 12; ++Span)
			{
				const double T = Span / 12.;
				const FVector Next(X+1140*T, Side*483, 495-327*T*(1-T));
				Tube(Last,Next,3.2,Glass);
				Last = Next;
			}
		}
	}
	// A stranded transit queue outside the playable lane.
	for (int i=0; i<4; ++i)
	{
		const FVector Base(-1750+i*1090,(i%2 ? -1:1)*797,0);
		Box(Base+FVector(0,0,77),{440,186,78},i%2 ? Rust : Chalk);
		Box(Base+FVector(-22,0,151),{230,172,79},Glass);
		Box(Base+FVector(-22,0,189),{225,174,10},Steel);
		for (int Side : {-1,1})
		{
			for (int End : {-1,1})
			{
				const FVector Hub = Base+FVector(End*138,Side*92,41);
				Tube(Hub,Hub+FVector(0,Side*16,0),82,Glass);
			}
		}
	}
	Box({-723,95,92},{5,38,16},Signal,FRotator::ZeroRotator,2);
	Light({-768,95,135},Signal,380,1.6f);
	Sign({434,0,165},180,TEXT("LAST DEPARTURE   /   2026"),20,FColor(235,190,110));
	Box({2550,0,200},{12,484,405},Glass);
	for (int i=0;i<6;++i) { Box({2539,0,28.0+57*i},{10,480,8},Steel); }
}
