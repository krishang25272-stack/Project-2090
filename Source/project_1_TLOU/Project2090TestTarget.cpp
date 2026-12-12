#include "Project2090TestTarget.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Project2090HealthComponent.h"
#include "UObject/ConstructorHelpers.h"

AProject2090TestTarget::AProject2090TestTarget()
{
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TargetMesh"));
	SetRootComponent(Mesh);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Mesh->SetStaticMesh(Sphere.Object);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Mesh->SetCanEverAffectNavigation(false);

	Label = CreateDefaultSubobject<UTextRenderComponent>(TEXT("TargetLabel"));
	Label->SetupAttachment(Mesh);
	Label->SetRelativeLocation(FVector(0.0, 0.0, 75.0));
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetWorldSize(20.0f);
	Label->SetText(NSLOCTEXT("Project2090", "PracticeTarget", "Practice Target"));

	HealthComponent = CreateDefaultSubobject<UProject2090HealthComponent>(TEXT("Health"));
}

void AProject2090TestTarget::BeginPlay()
{
	Super::BeginPlay();
	HealthComponent->OnHealthChanged.AddDynamic(this, &AProject2090TestTarget::UpdateLabel);
	UpdateLabel(HealthComponent->GetHealth(), 0.0f);
}

void AProject2090TestTarget::UpdateLabel(float Health, float Delta)
{
	if (Health <= 0.0f)
	{
		Label->SetText(NSLOCTEXT("Project2090", "TargetDisabled", "Target Disabled"));
		Label->SetTextRenderColor(FColor(165, 165, 165));
		SetCanBeDamaged(false);
		return;
	}
	Label->SetText(FText::Format(NSLOCTEXT("Project2090", "TargetHealth", "Target  {0} / {1}"),
		FMath::CeilToInt(Health), FMath::CeilToInt(HealthComponent->GetMaxHealth())));
	Label->SetTextRenderColor(Delta < 0.0f ? FColor(255, 194, 84) : FColor::White);
}
