#if WITH_DEV_AUTOMATION_TESTS

#include "ActiveSound.h"
#include "AudioDevice.h"
#include "AudioThread.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "Project2090Audio.h"
#include "Project2090Mission.h"
#include "Sound/SoundWave.h"
#include "Tests/AutomationCommon.h"
#include "project_1_TLOUPlayerController.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProject2090AudioVariantsTest, "Project2090.Audio.Variants",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::EditorContext
	| EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FProject2090AudioVariantsTest::RunTest(const FString& Parameters)
{
	FProject2090AudioVariants Variants;
	TestNull(TEXT("Absent optional recordings stay silent"), Variants.Next());
	USoundWave* First = NewObject<USoundWave>();
	Variants.Load(TEXT("Step_Walk"), First);
	TestTrue(TEXT("Explicit Blueprint assignment wins"), Variants.Next() == First && Variants.Next() == First);
	Variants.Takes.Add(NewObject<USoundWave>());
	Variants.Takes.Add(NewObject<USoundWave>());
	USoundBase* Last = Variants.Next();
	for (int32 Index = 0; Index < 128; ++Index)
	{
		USoundBase* Next = Variants.Next();
		if (!TestTrue(TEXT("With alternatives, adjacent steps use different takes"), Next && Next != Last))
		{
			return false;
		}
		Last = Next;
	}
	TestTrue(TEXT("Missing optional cues fall back to the original"),
		Project2090Audio::Sound(TEXT("AbsentOptionalTestCue"), TEXT("UI_Menu")) == Project2090Audio::Sound(TEXT("UI_Menu"))
		&& Project2090Audio::Sound(TEXT("UI_Menu")) != nullptr);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProject2090AudioTest, "Project2090.Audio.Smoke",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FProject2090AudioTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GetCurrentPlayWorld();
	auto* Mission = World ? World->GetAuthGameMode<AProject2090IntroGameMode>() : nullptr;
	auto* Controller = World ? Cast<Aproject_1_TLOUPlayerController>(World->GetFirstPlayerController()) : nullptr;
	const FAudioDeviceHandle Device = World ? World->GetAudioDevice() : FAudioDeviceHandle();
	if (!TestNotNull(TEXT("First-party intro"), Mission) || !TestNotNull(TEXT("Player controller"), Controller)
		|| !TestTrue(TEXT("The world has an audio output device"), Device.IsValid()))
	{
		return false;
	}
	const TCHAR* Loops[] = { TEXT("Bed_City"), TEXT("Bed_Underground"), TEXT("Creature1_CloakLoop"),
		TEXT("Creature2_CloakLoop"), TEXT("Creature3_Presence") };
	for (const TCHAR* Name : Loops)
	{
		const auto* Wave = Cast<USoundWave>(Project2090Audio::Sound(Name));
		TestTrue(FString::Printf(TEXT("%s is a looping wave with shared voice limits"), Name),
			Wave && Wave->bLooping && Wave->Duration > 5.0f && !Wave->ConcurrencySet.IsEmpty());
	}
	const TCHAR* Spatial[] = { TEXT("Creature1_Step"), TEXT("Creature2_Step"), TEXT("Creature3_Step"), TEXT("FX_HeavyWorld"), TEXT("World_CreakA") };
	for (const TCHAR* Name : Spatial)
	{
		const auto* Wave = Cast<USoundWave>(Project2090Audio::Sound(Name));
		TestTrue(FString::Printf(TEXT("%s is a spatial one-shot"), Name),
			Wave && !Wave->bLooping && Wave->AttenuationSettings && !Wave->ConcurrencySet.IsEmpty());
	}
	TArray<FName> FootstepNames;
	const TCHAR* Movement[] = { TEXT("Step_Walk"), TEXT("Step_Sprint"), TEXT("Step_Crouch"), TEXT("Step_Land"),
		TEXT("Step_Run"), TEXT("Step_Cloth"), TEXT("Step_Jump") };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Movement); ++Index)
	{
		FProject2090AudioVariants Variants;
		Variants.Load(Movement[Index]);
		if (Index < 4)
		{
			TestFalse(FString::Printf(TEXT("%s has a fallback"), Movement[Index]), Variants.Takes.IsEmpty());
		}
		for (USoundBase* Take : Variants.Takes)
		{
			const auto* Wave = Cast<USoundWave>(Take);
			TestTrue(FString::Printf(TEXT("%s is a spatial one-shot"), *Take->GetName()),
				Wave && !Wave->bLooping && Wave->AttenuationSettings && !Wave->ConcurrencySet.IsEmpty());
			if (Index == 0 || Index == 4)
			{
				FootstepNames.Add(Take->GetFName());
			}
		}
	}
	TestTrue(TEXT("Continue closes the briefing"), Controller->ChooseMenuAction(EProject2090MenuChoice::Continue));
	TestTrue(TEXT("City ambience has started"), Mission->GetAmbienceComponent() && Mission->GetAmbienceComponent()->IsPlaying());
	TArray<AProject2090Infected*> Creatures;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		auto* Creature = AProject2090Infected::SpawnInfected(World, static_cast<EProject2090InfectionStage>(Index),
			FTransform(FRotator::ZeroRotator, FVector(-2200, 150.0 + Index * 136.0, 100)));
		if (!TestNotNull(TEXT("Creature for spatial audio check"), Creature))
		{
			return false;
		}
		if (AController* AI = Creature->GetController())
		{
			AI->UnPossess();
		}
		Creatures.Add(Creature);
		if (Index < 2)
		{
			TestTrue(TEXT("Cloak starts its attached sound"), Creature->TryBecomeInvisible());
		}
	}
	const auto Seen = MakeShared<TAtomic<uint32>, ESPMode::ThreadSafe>(0);
	const double Deadline = FPlatformTime::Seconds() + 1.15;
	const FName Expected[] = { TEXT("Bed_City"), TEXT("Creature1_CloakLoop"), TEXT("Creature2_CloakLoop"),
		TEXT("Creature3_Presence"), TEXT("Step_Walk") };
	const TArray<FName> Names(Expected, UE_ARRAY_COUNT(Expected));
	Controller->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, IE_Pressed, 1.0f));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Seen, Deadline, Device, Names, FootstepNames, Controller, Creatures]
	{
		FAudioThread::RunCommandOnAudioThread([Seen, Device, Names, FootstepNames]
		{
			uint32 Bits = Seen->Load();
			for (const FActiveSound* Active : Device->GetActiveSounds())
			{
				if (const USoundBase* Cue = Active->GetSound())
				{
					const FName Name = Cue->GetFName();
					const int32 Index = FootstepNames.Contains(Name) ? Names.Num() - 1 : Names.IndexOfByKey(Name);
					if (Index != INDEX_NONE)
					{
						Bits |= 1u << Index;
					}
				}
			}
			Seen->Store(Bits);
		});
		if (FPlatformTime::Seconds() < Deadline && Seen->Load() != (1u << Names.Num()) - 1)
		{
			return false;
		}
		for (int32 Index = 0; Index < Names.Num(); ++Index)
		{
			TestTrue(FString::Printf(TEXT("Audio mixer received %s from its gameplay hook"), *Names[Index].ToString()),
				(Seen->Load() & (1u << Index)) != 0);
		}
		Controller->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::W, IE_Released, 0.0f));
		for (auto* Creature : Creatures)
		{
			Creature->Destroy();
		}
		return true;
	}));
	return true;
}

#endif
