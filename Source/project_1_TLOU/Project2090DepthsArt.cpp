#include "Project2090Scenery.h"

#include "Components/LocalFogVolumeComponent.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/Actor.h"

void FProject2090Scenery::DressDepths()
{
	const FLinearColor Iron(0.064f, 0.082f, 0.087f);
	const FLinearColor Zinc(0.27f, 0.31f, 0.30f);
	const FLinearColor Oxide(0.27f, 0.106f, 0.046f);
	const FLinearColor Rubber(0.017f, 0.022f, 0.025f);
	const FLinearColor Ochre(0.59f, 0.29f, 0.055f);
	const FLinearColor Amber(1.0f, 0.245f, 0.048f);
	const FLinearColor Cool(0.46f, 0.74f, 0.96f);
	const FLinearColor Daylight(0.81f, 0.90f, 1.0f);
	const FLinearColor Moss(0.108f, 0.16f, 0.061f);
	const FLinearColor Film(0.029f, 0.087f, 0.072f);
	const FLinearColor Mist(0.12f, 0.57f, 0.47f);
	const FColor Lettering(236, 221, 179);

	// Recessed tramway. All dressing is visual so the baked route remains traversable.
	for (double Y : {-88., 88.})
	{
		Box({3090,Y,0.8}, {7060,20,1.5}, Rubber);
		Box({3090,Y,2.2}, {7060,7,2}, Zinc);
	}
	for (double X = -400; X < 6640; X += 100)
	{
		Box({X,0,0.4}, {18,238,0.9}, Iron);
		for (double Side : {-1., 1.})
		{
			Box({X,102*Side,1.3}, {11,7,2.6}, Oxide);
		}
		if (Random.FRand() < 0.74f)
		{
			Box({X,-222,0.3}, {64,8,0.7}, Ochre);
		}
	}

	// Open one side of the tunnel ribs at the maintenance bay.
	for (double X = -270; X < 7500; X += 640)
	{
		Box({X,0,499}, {42,806,41}, Iron);
		Box({X,0,477}, {54,816,6}, Oxide);
		for (double Side : {-1., 1.})
		{
			const double Y = Side * 523;
			if (Side < 0 || X < 2000 || X > 3700)
			{
				Box({X,Y,185}, {44,46,370}, Iron);
				Box({X,Y,36}, {69,54,72}, Oxide);
				Box({X,Side*499,203}, {51,7,298}, Zinc);
				Box({X,Side*461,430}, {45,199,39}, Iron, FRotator(0,0,Side*45));
				Box({X,Side*448,416}, {55,205,7}, Oxide, FRotator(0,0,Side*45));
			}
			Tube({X,Side*250,518}, {X,Side*250,403}, 5, Zinc);
		}
		Box({X,0,404}, {15,532,10}, Iron);
	}
	for (double Y : {-223., -179., 194.})
	{
		Tube({-492,Y,431}, {7490,Y,431}, Y < -200 ? 37 : 23, Y > 0 ? Iron : Oxide);
	}
	for (double Z : {54., 112., 280.})
	{
		Tube({-499,-476,Z}, {7490,-476,Z}, Z > 260 ? 13 : 37, Z > 100 ? Iron : Oxide);
	}
	for (double X = -270; X < 7000; X += 640)
	{
		Box({X,-482,86}, {15,76,118}, Iron);
		const double Sag = Random.FRandRange(34, 129);
		FVector Last(X,-95,408);
		for (int32 Part = 1; Part <= 8; ++Part)
		{
			const double T = Part / 8.0;
			const FVector End(X + T*640, -95 - 26*FMath::Sin(T*UE_PI), 408 - Sag*4*T*(1-T));
			Tube(Last, End, 4.5, Rubber);
			Last = End;
		}
	}

	// One direct light per working run of strips. Broken strips retain their dark housings.
	for (int32 Index = 0; Index < 13; ++Index)
	{
		const double X = 48 + Index*595.;
		const bool bWarm = Index % 4 != 0;
		const double Y = bWarm ? -385 : 236;
		const double Z = bWarm ? 297 : 375;
		Box({X,Y,Z}, {181,31,18}, Iron);
		if (bWarm)
		{
			Box({X,-460,Z}, {13,161,9}, Zinc);
		}
		else
		{
			Tube({X,Y,Z}, {X,Y,510}, 8, Iron);
		}
		if (Index % 2 == 0)
		{
			const FLinearColor Tint = bWarm ? Amber : Cool;
			Box({X,Y,Z-11}, {153,19,7}, Tint, FRotator::ZeroRotator, 5.0f);
			Light({X,Y*0.57,Z-65}, Tint, 1020, bWarm ? 3.0f : 3.8f);
		}
		else
		{
			Box({X,Y,Z-11}, {153,19,7}, Rubber);
		}
	}

	// Cable trays, vent faces and identification panels follow the collision shell.
	const auto Louvres = [&](double X, double Y, double Z, double Width, double Side)
	{
		Box({X,Y,Z}, {Width,10,97}, Rubber);
		for (int32 Row = -3; Row <= 3; ++Row)
		{
			Box({X,Y+Side*7,Z+Row*12.}, {Width-12,9,5}, Iron, FRotator(0,0,Side*23));
		}
		Box({X,Y+Side*7,Z+66}, {Width,4,13}, Ochre);
	};
	Louvres(1670,196,144,218,-1);
	Louvres(2330,745,156,210,-1);
	Louvres(3410,1116,139,292,-1);
	Louvres(4610,290,78,303,-1);
	Louvres(5730,-276,128,386,1);
	Louvres(8550,486,214,470,-1);
	Louvres(9750,-541,235,351,1);
	Louvres(10310,781,130,364,-1);
	Box({2730,531,329}, {8,471,91}, Iron);
	Sign({2724,531,329}, 180, TEXT("POWER  >"), 42, Lettering);
	Tube({2730,379,370}, {2730,379,515}, 6, Iron);
	Tube({2730,692,370}, {2730,692,515}, 6, Iron);
	for (double X : {2160., 2990., 3580.})
	{
		Tube({X,1990,52}, {X,1990,491}, 26, Oxide);
		Tube({X,1990,467}, {X,581,467}, 24, Iron);
	}
	Box({2860,1440,484}, {550,128,32}, Iron);
	Box({2860,1440,466}, {518,81,8}, Cool, FRotator::ZeroRotator, 3.2f);
	Light({2800,1260,306}, Cool, 984, 4.4f);

	const auto Station = [&](double X, double Y, const TCHAR* Label)
	{
		const double Front = Y > 0 ? -1.0 : 1.0;
		Box({X,Y,5}, {78,69,10}, Iron);
		Box({X,Y,65}, {60,53,119}, Oxide);
		Box({X,Y,115}, {74,62,45}, Iron);
		Box({X,Y+Front*32,116}, {51,4,27}, Rubber);
		Box({X,Y+Front*35,120}, {42,3,6}, Cool, FRotator::ZeroRotator, 2.8f);
		Box({X-13,Y+Front*35,109}, {16,3,3}, Amber, FRotator::ZeroRotator, 2.0f);
		Box({X,Y+Front*27,52}, {52,4,12}, Ochre);
		Tube({X,Y,137}, {X,Y,166}, 6, Zinc);
		Box({X,Y,179}, {109,9,34}, Iron);
		Sign({X,Y+Front*6,179}, Front > 0 ? 90.f : -90.f, Label, 17.f, Lettering);
	};
	Station(1100,-400,TEXT("MASK"));
	Station(2700,1650,TEXT("GRID"));
	Station(6450,400,TEXT("LIFT"));
	Station(8270,-1080,TEXT("ARCHIVE"));
	Station(11000,780,TEXT("UPLINK"));

	// Tall steel galleries frame the former research floor, above the playable route.
	Box({7496,0,336}, {18,1095,72}, Iron);
	Box({7482,0,298}, {8,1090,6}, Amber, FRotator::ZeroRotator, 2.f);
	Sign({7485,0,336},180,TEXT("03     SIGNAL HALL"),39,Lettering);
	for (double Side : {-1., 1.})
	{
		Box({9500,Side*1398,536}, {3970,389,35}, Iron);
		Box({9500,Side*1203,538}, {3966,9,21}, Oxide);
		for (double Z : {601., 664.})
		{
			Tube({7514,Side*1211,Z}, {11485,Side*1211,Z}, 7, Ochre);
		}
		for (double X = 7530; X <= 11480; X += 245)
		{
			Tube({X,Side*1211,550}, {X,Side*1211,664}, 7, Zinc);
		}
		for (double X : {7710., 8760., 9750., 11174.})
		{
			Box({X,Side*1520,550}, {100,131,1100}, Iron);
			Tube({X,Side*1500,248}, {X,Side*1220,515}, 41, Oxide);
		}
		for (double Y : {1320., 1410.})
		{
			Tube({7505,Side*Y,460}, {11495,Side*Y,460}, 59, Oxide);
		}
	}
	for (double X : {7820., 9190., 10560., 11380.})
	{
		Box({X,0,948}, {73,3194,136}, Iron);
		Box({X,0,878}, {132,3194,13}, Oxide);
	}
	// Angle the two pools of daylight across the floor. The broad fills remain on low settings.
	for (double X : {8480., 9870.})
	{
		const double Y = X < 9000 ? 520 : -350;
		Box({X,Y,1080}, {900,1510,36}, Zinc);
		for (double Offset : {-510., -170., 170., 510.})
		{
			Box({X,Y+Offset,1057}, {796,292,11}, Daylight, FRotator::ZeroRotator, 5.f);
		}
		auto* Lamp = NewObject<USpotLightComponent>(Owner);
		Lamp->SetMobility(EComponentMobility::Movable);
		Lamp->SetWorldLocationAndRotation(FVector(X,Y,1037), FRotator(-70, Y > 0 ? -65 : 64, 0));
		Lamp->SetCastShadows(false);
		Lamp->SetUseInverseSquaredFalloff(false);
		Lamp->SetLightFalloffExponent(2.f);
		Lamp->SetAttenuationRadius(1870.f);
		Lamp->SetOuterConeAngle(27.f);
		Lamp->SetInnerConeAngle(16.f);
		Lamp->SetLightColor(Daylight);
		Lamp->SetIntensity(12.f);
		Lamp->SetVolumetricScatteringIntensity(2.2f);
		Lamp->RegisterComponent();
	}
	Light({8180,-710,338}, Cool, 1340, 3.7f);
	Light({9700,280,503}, Cool, 1560, 3.0f);
	Light({10920,461,335}, Amber, 1220, 3.6f);
	Box({11460,600,301}, {64,860,597}, Iron);
	for (int32 Row = 0; Row < 5; ++Row)
	{
		Box({11424,600,94+Row*81.}, {12,727,57}, Rubber);
		Box({11416,309,94+Row*81.}, {5,87,6}, Amber, FRotator::ZeroRotator, 2.f);
	}
	Sign({11421,600,521},180,TEXT("TRANSMISSION   03"),49,Lettering);

	// Concentrate residue at wet boundaries. Teal growth and floor mist indicate exposure zones.
	for (int32 Patch = 0; Patch < 44; ++Patch)
	{
		const bool bHall = Patch >= 26;
		const double X = bHall ? Random.FRandRange(7570,11340) : Random.FRandRange(-290,7240);
		const double Side = Patch % 2 ? -1.0 : 1.0;
		const double Y = Side * (bHall ? Random.FRandRange(1050,1465) : Random.FRandRange(372,492));
		const bool bAffected = (X > 3600 && X < 6100) || (X > 8950 && X < 10750);
		Rock({X,Y,0}, {Random.FRandRange(85,229),93,8}, bAffected ? Film : Rubber);
		for (int32 Stem = 0; Stem < 5; ++Stem)
		{
			const FVector Base(X+Random.FRandRange(-36,36),Y+Random.FRandRange(-27,27),2);
			const FVector Tip = Base + FVector(Random.FRandRange(-23,23),Random.FRandRange(-15,15),Random.FRandRange(18,65));
			if (bAffected)
			{
				Tube(Base, Tip, 7, Film);
				Rock(Tip, {17,17,26}, Mist, FRotator(Random.FRandRange(-27,27),0,0));
			}
			else
			{
				Tube(Base, Tip, 2.2, Moss);
			}
		}
	}
	const auto FogBank = [&](FVector Center, float Radius)
	{
		auto* Layer = NewObject<ULocalFogVolumeComponent>(Owner);
		Layer->SetWorldLocation(Center);
		Layer->SetWorldScale3D(FVector(Radius / ULocalFogVolumeComponent::GetBaseVolumeSize()));
		Layer->SetFogAlbedo(Mist);
		Layer->SetFogEmissive(Mist * 0.11f);
		Layer->SetRadialFogExtinction(0.14f);
		Layer->SetHeightFogExtinction(0.96f);
		Layer->SetHeightFogFalloff(9.0f);
		Layer->RegisterComponent();
	};
	FogBank({4330,-133,32}, 728);
	FogBank({5530,121,21}, 580);
	FogBank({9840,-58,30}, 890);
}
