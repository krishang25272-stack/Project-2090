#include "Project2090ImpactEffect.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AProject2090ImpactEffect::AProject2090ImpactEffect()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("ImpactOrigin")));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ShapeMaterial(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	Debris = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("ImpactParticles"));
	Dust = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Dust"));
	Distortion = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Distortion"));
	for (UStaticMeshComponent* Component : { static_cast<UStaticMeshComponent*>(Debris.Get()),
		static_cast<UStaticMeshComponent*>(Dust.Get()), Distortion.Get() })
	{
		Component->SetupAttachment(RootComponent);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCanEverAffectNavigation(false);
		Component->SetCastShadow(false);
	}
	Debris->SetStaticMesh(Cube.Object);
	Dust->SetStaticMesh(Sphere.Object);
	Distortion->SetStaticMesh(Sphere.Object);
	Debris->SetMaterial(0, ShapeMaterial.Object);
	Dust->SetMaterial(0, ShapeMaterial.Object);
	Distortion->SetVisibility(false);
	DistortionMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(
		TEXT("/Game/Project2090/Generated/M_ArcadeDistortion.M_ArcadeDistortion")));
}

AProject2090ImpactEffect* AProject2090ImpactEffect::SpawnImpact(UObject* WorldContext,
	TSubclassOf<AProject2090ImpactEffect> EffectClass, const FHitResult& Hit, EProject2090ImpactStyle Style,
	bool bEnvironment, USoundBase* SurfaceSound)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World || !EffectClass || !Hit.bBlockingHit)
	{
		return nullptr;
	}
	const FVector Origin = Hit.ImpactPoint + Hit.ImpactNormal * 4.0f;
	const FTransform Transform(FRotationMatrix::MakeFromZ(Hit.ImpactNormal).ToQuat(), Origin);
	AProject2090ImpactEffect* Effect = World->SpawnActorDeferred<AProject2090ImpactEffect>(EffectClass,
		Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Effect)
	{
		Effect->Style = Style;
		Effect->bEnvironment = bEnvironment;
		Effect->FinishSpawning(Transform);
	}
	if (SurfaceSound)
	{
		UGameplayStatics::PlaySoundAtLocation(WorldContext, SurfaceSound, Origin);
	}
	return IsValid(Effect) ? Effect : nullptr;
}

void AProject2090ImpactEffect::BeginPlay()
{
	Super::BeginPlay();
	const bool bHeavy = Style == EProject2090ImpactStyle::Heavy;
	Duration = FMath::Max(0.05f, bHeavy ? HeavyDuration : LightDuration);
	SetLifeSpan(Duration);

	if (UMaterialInstanceDynamic* DebrisColor = Debris->CreateDynamicMaterialInstance(0))
	{
		DebrisColor->SetVectorParameterValue(TEXT("Color"), bHeavy
			? FLinearColor(1.0f, 0.60f, 0.21f) : FLinearColor(0.65f, 0.86f, 1.0f));
	}
	CreateParticles(*Debris, DebrisParticles, bHeavy ? HeavyDebrisCount : 7,
		bHeavy ? HeavyBurstTravel : 36.0f, 0.012f, bHeavy ? 0.065f : 0.027f);
	UMaterialInterface* Material = DistortionMaterial.LoadSynchronous();
	if (Material)
	{
		DistortionInstance = Distortion->CreateDynamicMaterialInstance(0, Material);
		Distortion->SetVisibility(DistortionInstance != nullptr);
	}
	if (bEnvironment)
	{
		if (UMaterialInstanceDynamic* DustColor = Dust->CreateDynamicMaterialInstance(0))
		{
			DustColor->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.37f, 0.32f, 0.26f));
		}
		CreateParticles(*Dust, DustParticles, bHeavy ? 11 : 3, bHeavy ? 78.0f : 26.0f, 0.035f, bHeavy ? 0.10f : 0.065f);
	}
	UpdateVisuals(0.0f);
}

void AProject2090ImpactEffect::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	UpdateVisuals(FMath::Clamp(Age / Duration, 0.0f, 1.0f));
}

void AProject2090ImpactEffect::UpdateVisuals(float Progress)
{
	UpdateParticles(*Debris, DebrisParticles, Progress, false);
	if (!DustParticles.IsEmpty())
	{
		UpdateParticles(*Dust, DustParticles, Progress, true);
	}
	if (DistortionInstance)
	{
		const bool bHeavy = Style == EProject2090ImpactStyle::Heavy;
		const float Spread = bHeavy ? 1.0f - FMath::Square(1.0f - Progress) : Progress;
		const float Size = FMath::Lerp(bHeavy ? 0.32f : 0.12f, bHeavy ? 1.45f : 0.52f, Spread);
		Distortion->SetRelativeScale3D(FVector(Size, Size, Size * (bHeavy ? 0.42f : 0.58f)));
		DistortionInstance->SetScalarParameterValue(TEXT("Strength"), (1.0f - Progress) * (bHeavy ? 1.4f : 0.45f));
		if (bHeavy)
		{
			DistortionInstance->SetScalarParameterValue(TEXT("Warp"), HeavyDistortionWarp);
		}
	}
}

void AProject2090ImpactEffect::CreateParticles(UInstancedStaticMeshComponent& Component, TArray<FParticle>& Particles,
	int32 Count, float Travel, float MinSize, float MaxSize)
{
	Particles.Reserve(Count);
	TArray<FTransform> Transforms;
	Transforms.Init(FTransform::Identity, Count);
	Component.AddInstances(Transforms, false);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector Direction = FMath::VRandCone(FVector::UpVector, 1.32f);
		Particles.Add({ Direction, FMath::FRandRange(Travel * 0.38f, Travel), FMath::FRandRange(MinSize, MaxSize) });
	}
}

void AProject2090ImpactEffect::UpdateParticles(UInstancedStaticMeshComponent& Component,
	const TArray<FParticle>& Particles, float Progress, bool bDust)
{
	TArray<FTransform, TInlineAllocator<32>> Transforms;
	const float Spread = 1.0f - FMath::Square(1.0f - Progress);
	for (const FParticle& Particle : Particles)
	{
		const FVector Location = Particle.Direction * Particle.Travel * Spread;
		const float Size = FMath::Max(0.001f, Particle.Size * (bDust ? (1.0f + Spread) : 1.0f) * (1.0f - Progress));
		const FQuat Rotation = bDust ? FQuat::Identity : FQuat(Particle.Direction, Progress * 3.0f);
		Transforms.Emplace(Rotation, Location, FVector(Size));
	}
	Component.BatchUpdateInstancesTransforms(0, MakeArrayView(Transforms), false, true, true);
}
