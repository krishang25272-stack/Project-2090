#include "Project2090HealthComponent.h"
#include "GameFramework/Controller.h"

void UProject2090HealthComponent::ConfigureVitals(float InMaxHealth, float InMaxShield, float InShieldAbsorption)
{
	if (!HasBegunPlay())
	{
		MaxHealth = FMath::Max(1.0f, InMaxHealth);
		MaxShield = FMath::Max(0.0f, InMaxShield);
		ShieldAbsorption = FMath::Clamp(InShieldAbsorption, 0.0f, 1.0f);
	}
}

void UProject2090HealthComponent::BeginPlay()
{
	Super::BeginPlay();

	Health = MaxHealth;
	Shield = MaxShield;
	GetOwner()->OnTakeAnyDamage.AddDynamic(this, &UProject2090HealthComponent::HandleOwnerDamage);
}

void UProject2090HealthComponent::Heal(float Amount)
{
	if (Amount > 0.0f)
	{
		ChangeHealth(Amount);
	}
}

void UProject2090HealthComponent::HandleOwnerDamage(AActor* DamagedActor, float Damage,
	const UDamageType* DamageType, AController* InstigatedBy, AActor* DamageCauser)
{
	if (!IsAlive() || Damage <= 0.0f || !FMath::IsFinite(Damage) || !DamagedActor->CanBeDamaged())
	{
		return;
	}
	const float ShieldDamage = FMath::Min(Shield, Damage * ShieldAbsorption);
	Shield -= ShieldDamage;
	if (ShieldDamage > 0.0f)
	{
		OnShieldChanged.Broadcast(Shield, -ShieldDamage);
	}

	const float PreviousHealth = Health;
	ChangeHealth(-(Damage - ShieldDamage));
	AActor* Source = DamageCauser ? DamageCauser : (InstigatedBy ? InstigatedBy->GetPawn() : nullptr);
	OnDamageReceived.Broadcast(PreviousHealth - Health, ShieldDamage, Source);
}

void UProject2090HealthComponent::ChangeHealth(float Amount)
{
	if (!IsAlive() || !FMath::IsFinite(Amount))
	{
		return;
	}

	const float PreviousHealth = Health;
	Health = FMath::Clamp(Health + Amount, 0.0f, MaxHealth);
	const bool bDepleted = !IsAlive();
	if (Health != PreviousHealth)
	{
		OnHealthChanged.Broadcast(Health, Health - PreviousHealth);
	}
	if (bDepleted)
	{
		OnHealthDepleted.Broadcast();
	}
}
