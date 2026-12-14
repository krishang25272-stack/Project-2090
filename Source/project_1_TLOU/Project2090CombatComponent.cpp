#include "Project2090CombatComponent.h"

#include "Camera/CameraShakeBase.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Project2090HealthComponent.h"
#include "Project2090Infected.h"
#include "Project2090Audio.h"
#include "Sound/SoundBase.h"

UProject2090CombatComponent::UProject2090CombatComponent()
{
	ImpactEffectClass = AProject2090ImpactEffect::StaticClass();
	FProject2090WeaponSettings& Rifle = WeaponSettings.Add(EProject2090WeaponClass::AssaultRifle);
	Rifle.MagazineCapacity = 18;
	Rifle.StartingReserve = 54;
	Rifle.Damage = 12.0f;
	Rifle.InteractionDistance = 3000.0f;
	Rifle.ActionInterval = 0.16f;
	Rifle.ReloadDuration = 1.25f;
	Rifle.bRepeatWhileHeld = true;
	Rifle.CameraPulse = 0.55f;

	FProject2090WeaponSettings& Shotgun = WeaponSettings.Add(EProject2090WeaponClass::Shotgun);
	Shotgun.MagazineCapacity = 5;
	Shotgun.StartingReserve = 15;
	Shotgun.Damage = 45.0f;
	Shotgun.InteractionDistance = 1300.0f;
	Shotgun.ActionInterval = 0.75f;
	Shotgun.ReloadDuration = 1.6f;
	Shotgun.CameraPulse = 1.8f;
	Shotgun.ImpactStyle = EProject2090ImpactStyle::Heavy;

	FProject2090WeaponSettings& Pistol = WeaponSettings.Add(EProject2090WeaponClass::Pistol);
	Pistol.MagazineCapacity = 9;
	Pistol.StartingReserve = 27;
	Pistol.Damage = 20.0f;
	Pistol.InteractionDistance = 2200.0f;
	Pistol.ActionInterval = 0.3f;
	Pistol.ReloadDuration = 0.95f;
	Pistol.CameraPulse = 0.8f;
}

void UProject2090CombatComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!DefaultImpactSound) { DefaultImpactSound = Project2090Audio::Sound(TEXT("FX_Impact")); }
	if (!HeavyCreatureImpactSound) { HeavyCreatureImpactSound = Project2090Audio::Sound(TEXT("FX_HeavyCreature")); }
	if (!HeavyEnvironmentImpactSound) { HeavyEnvironmentImpactSound = Project2090Audio::Sound(TEXT("FX_HeavyWorld")); }
	for (auto& Entry : WeaponSettings)
	{
		auto& Sounds = Entry.Value;
		if (!Sounds.PrimarySound)
		{
			const TCHAR* Cue = Entry.Key == EProject2090WeaponClass::AssaultRifle ? TEXT("FX_ActionA")
				: Entry.Key == EProject2090WeaponClass::Shotgun ? TEXT("FX_ActionB") : TEXT("FX_ActionC");
			Sounds.PrimarySound = Project2090Audio::Sound(Cue, TEXT("FX_Action"));
		}
		if (!Sounds.ReloadSound) { Sounds.ReloadSound = Project2090Audio::Sound(TEXT("FX_Reload")); }
		if (!Sounds.EmptySound) { Sounds.EmptySound = Project2090Audio::Sound(TEXT("FX_Empty")); }
		FWeaponState& State = WeaponStates.Add(Entry.Key);
		State.Loaded = Entry.Value.MagazineCapacity;
		State.Reserve = Entry.Value.StartingReserve;
	}
	if (!WeaponStates.Contains(SelectedWeapon))
	{
		for (EProject2090WeaponClass WeaponClass : { EProject2090WeaponClass::Shotgun, EProject2090WeaponClass::Pistol })
		{
			if (WeaponStates.Contains(WeaponClass))
			{
				SelectedWeapon = WeaponClass;
				break;
			}
		}
	}
}

void UProject2090CombatComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopPrimaryAction();
	CancelReload();
	Super::EndPlay(EndPlayReason);
}

bool UProject2090CombatComponent::CanUseWeapons() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !Pawn->GetController())
	{
		return false;
	}
	const UProject2090HealthComponent* Health = Pawn->FindComponentByClass<UProject2090HealthComponent>();
	return !Health || Health->IsAlive();
}

bool UProject2090CombatComponent::SelectWeapon(EProject2090WeaponClass WeaponClass)
{
	if (WeaponClass == SelectedWeapon || !WeaponStates.Contains(WeaponClass) || !CanUseWeapons())
	{
		return false;
	}

	StopPrimaryAction();
	CancelReload();
	SelectedWeapon = WeaponClass;
	OnWeaponStateChanged.Broadcast();
	return true;
}

void UProject2090CombatComponent::GetAmmo(EProject2090WeaponClass WeaponClass, int32& Loaded, int32& Reserve) const
{
	const FWeaponState* State = WeaponStates.Find(WeaponClass);
	Loaded = State ? State->Loaded : 0;
	Reserve = State ? State->Reserve : 0;
}

void UProject2090CombatComponent::StartPrimaryAction()
{
	if (!bPrimaryHeld)
	{
		bPrimaryHeld = true;
		PerformPrimaryAction();
	}
}

void UProject2090CombatComponent::StopPrimaryAction()
{
	bPrimaryHeld = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(PrimaryTimer);
	}
}

void UProject2090CombatComponent::PerformPrimaryAction()
{
	FWeaponState* State = WeaponStates.Find(SelectedWeapon);
	const FProject2090WeaponSettings* Settings = WeaponSettings.Find(SelectedWeapon);
	if (!bPrimaryHeld || bReloading || !State || !Settings || !CanUseWeapons())
	{
		return;
	}
	if (State->Loaded == 0)
	{
		PlayWeaponSound(Settings->EmptySound);
		return;
	}

	UWorld* World = GetWorld();
	const double Time = World->GetTimeSeconds();
	if (State->NextActionTime > Time)
	{
		if (Settings->bRepeatWhileHeld)
		{
			ScheduleRepeat(static_cast<float>(State->NextActionTime - Time));
		}
		return;
	}

	const float ActionInterval = FMath::Max(0.01f, Settings->ActionInterval);
	const EProject2090WeaponClass UsedWeapon = SelectedWeapon;
	float CameraPulse = Settings->CameraPulse;
	--State->Loaded;
	State->NextActionTime = Time + ActionInterval;
	if (Settings->bRepeatWhileHeld && State->Loaded > 0)
	{
		ScheduleRepeat(ActionInterval);
	}
	PlayWeaponSound(Settings->PrimarySound);

	// Select an arcade interaction at the center of the view using world collision.
	APawn* Pawn = CastChecked<APawn>(GetOwner());
	AController* Controller = Pawn->GetController();
	FVector ViewLocation;
	FRotator ViewRotation;
	Controller->GetPlayerViewPoint(ViewLocation, ViewRotation);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(Project2090PrimaryAction), false, Pawn);
	Query.bReturnPhysicalMaterial = true;
	FHitResult Hit;
	World->LineTraceSingleByChannel(Hit, ViewLocation,
		ViewLocation + ViewRotation.Vector() * Settings->InteractionDistance, ECC_Visibility, Query);

	// Respect blocking geometry between the character and the contact selected by the camera.
	FHitResult Obstruction;
	if (Hit.bBlockingHit && World->LineTraceSingleByChannel(Obstruction, Pawn->GetPawnViewLocation(),
		Hit.ImpactPoint, ECC_Visibility, Query) && Obstruction.GetComponent() != Hit.GetComponent())
	{
		Hit = Obstruction;
	}

	AActor* HitActor = Hit.GetActor();
	const UProject2090HealthComponent* HitHealth = IsValid(HitActor)
		? HitActor->FindComponentByClass<UProject2090HealthComponent>() : nullptr;
	const bool bHeavy = Settings->ImpactStyle == EProject2090ImpactStyle::Heavy;
	bool bAppliedDamage = false;
	if (HitHealth && HitHealth->IsAlive() && HitActor->CanBeDamaged())
	{
		if (auto* Creature = Cast<AProject2090Infected>(HitActor))
		{
			bAppliedDamage = Creature->ApplyArcadeImpact(Settings->Damage, Hit.ImpactPoint, bHeavy, Controller, Pawn) > 0.0f;
		}
		else
		{
			bAppliedDamage = UGameplayStatics::ApplyDamage(HitActor, Settings->Damage, Controller, Pawn, nullptr) > 0.0f;
		}
	}
	if (Hit.bBlockingHit)
	{
		ImpactFeedbackEndTime = Time + ImpactFeedbackDuration;
		bLastImpactAppliedDamage = bAppliedDamage;
		const EPhysicalSurface SurfaceType = UPhysicalMaterial::DetermineSurfaceType(Hit.PhysMaterial.Get());
		const TObjectPtr<USoundBase>* SurfaceSound = SurfaceImpactSounds.Find(SurfaceType);
		USoundBase* Sound = SurfaceSound && *SurfaceSound ? SurfaceSound->Get() : DefaultImpactSound.Get();
		if (bHeavy)
		{
			USoundBase* HeavySound = HitHealth ? HeavyCreatureImpactSound.Get() : HeavyEnvironmentImpactSound.Get();
			Sound = HeavySound ? HeavySound : Sound;
			CameraPulse += HeavyContactCameraPulse;
		}
		AProject2090ImpactEffect::SpawnImpact(this, ImpactEffectClass, Hit, Settings->ImpactStyle, !HitHealth, Sound);
		if (APlayerController* Player = Cast<APlayerController>(Controller))
		{
			if (Player->PlayerCameraManager && Settings->ImpactCameraShake && Settings->ImpactCameraShakeScale > 0.0f)
			{
				Player->PlayerCameraManager->StartCameraShake(Settings->ImpactCameraShake, Settings->ImpactCameraShakeScale);
			}
		}
	}
	OnPrimaryAction.Broadcast(UsedWeapon, Hit, bAppliedDamage, CameraPulse);
	OnWeaponStateChanged.Broadcast();
}

void UProject2090CombatComponent::ScheduleRepeat(float Delay)
{
	GetWorld()->GetTimerManager().SetTimer(PrimaryTimer, this,
		&UProject2090CombatComponent::PerformPrimaryAction, FMath::Max(0.01f, Delay), false);
}

bool UProject2090CombatComponent::StartReload()
{
	const FWeaponState* State = WeaponStates.Find(SelectedWeapon);
	const FProject2090WeaponSettings* Settings = WeaponSettings.Find(SelectedWeapon);
	if (bReloading || !State || !Settings || State->Reserve <= 0 || State->Loaded >= Settings->MagazineCapacity
		|| !CanUseWeapons())
	{
		return false;
	}

	StopPrimaryAction();
	bReloading = true;
	PlayWeaponSound(Settings->ReloadSound);
	if (Settings->ReloadDuration <= 0.0f)
	{
		FinishReload();
	}
	else
	{
		GetWorld()->GetTimerManager().SetTimer(ReloadTimer, this,
			&UProject2090CombatComponent::FinishReload, Settings->ReloadDuration, false);
		OnWeaponStateChanged.Broadcast();
	}
	return true;
}

void UProject2090CombatComponent::FinishReload()
{
	bReloading = false;
	FWeaponState* State = WeaponStates.Find(SelectedWeapon);
	const FProject2090WeaponSettings* Settings = WeaponSettings.Find(SelectedWeapon);
	if (State && Settings && CanUseWeapons())
	{
		const int32 Transfer = FMath::Min(State->Reserve, Settings->MagazineCapacity - State->Loaded);
		State->Loaded += Transfer;
		State->Reserve -= Transfer;
	}
	OnWeaponStateChanged.Broadcast();
}

void UProject2090CombatComponent::CancelReload()
{
	bReloading = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ReloadTimer);
	}
}

void UProject2090CombatComponent::StopActions()
{
	StopPrimaryAction();
	if (bReloading)
	{
		CancelReload();
		OnWeaponStateChanged.Broadcast();
	}
}

bool UProject2090CombatComponent::HasImpactFeedback() const
{
	return GetWorld() && GetWorld()->GetTimeSeconds() < ImpactFeedbackEndTime;
}

void UProject2090CombatComponent::PlayWeaponSound(USoundBase* Sound) const
{
	if (Sound)
	{
		Project2090Audio::At(this, Sound, GetOwner()->GetActorLocation(), 0.71f, FMath::FRandRange(0.92f, 1.08f));
	}
}
