#include "Project2090Audio.h"

#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/PackageName.h"
#include "Sound/SoundBase.h"
#include "UObject/Package.h"

namespace
{
	constexpr const TCHAR* AudioRoot = TEXT("/Game/Project2090/Audio/");
	constexpr const TCHAR* RecordedRoot = TEXT("/Game/Project2090/Audio/Recorded/");

	USoundBase* LoadProjectSound(const TCHAR* Folder, const TCHAR* Name)
	{
		const FString Package = FString(Folder) + Name;
		if (!FPackageName::DoesPackageExist(Package))
		{
			return nullptr;
		}
		return LoadObject<USoundBase>(nullptr, *(Package + TEXT(".") + Name), nullptr, LOAD_NoWarn);
	}

	float ReadAudioVolume(const TCHAR* Key)
	{
		float Value = 1.0f;
		if (GConfig)
		{
			GConfig->GetFloat(TEXT("Project2090"), Key, Value, GGameUserSettingsIni);
		}
		return FMath::IsFinite(Value) ? FMath::Clamp(Value, 0.0f, 1.0f) : 1.0f;
	}

	// Keep the legacy synthesized defaults quiet. Do not attenuate authored replacements.
	float PlaceholderTrim(const USoundBase* Cue)
	{
		if (!Cue)
		{
			return 0.0f;
		}
		const FString Package = Cue->GetPackage()->GetName();
		if (!Package.StartsWith(AudioRoot) || Package.StartsWith(RecordedRoot))
		{
			return 1.0f;
		}
		return Cue->GetName().StartsWith(TEXT("Step_")) ? 0.16f : 0.48f;
	}
}

USoundBase* Project2090Audio::Sound(const TCHAR* Name, const TCHAR* FallbackName)
{
	if (USoundBase* Recorded = LoadProjectSound(RecordedRoot, Name))
	{
		return Recorded;
	}
	if (USoundBase* Original = LoadProjectSound(AudioRoot, Name))
	{
		return Original;
	}
	return FallbackName ? Sound(FallbackName) : nullptr;
}

void FProject2090AudioVariants::Load(const TCHAR* Name, USoundBase* Override)
{
	Takes.Reset();
	Previous = INDEX_NONE;
	if (Override)
	{
		Takes.Add(Override);
		return;
	}
	for (int32 Index = 1; Index <= 8; ++Index)
	{
		const FString Variant = FString::Printf(TEXT("%s_%02d"), Name, Index);
		if (USoundBase* Take = LoadProjectSound(RecordedRoot, *Variant))
		{
			Takes.AddUnique(Take);
		}
	}
	if (Takes.IsEmpty())
	{
		if (USoundBase* Single = Project2090Audio::Sound(Name))
		{
			Takes.Add(Single);
		}
	}
}

USoundBase* FProject2090AudioVariants::Next()
{
	if (Takes.Num() < 2)
	{
		return Takes.IsEmpty() ? nullptr : Takes[0].Get();
	}
	// Draw uniformly from all positions except the last one.
	if (Takes.IsValidIndex(Previous))
	{
		Previous = (Previous + FMath::RandRange(1, Takes.Num() - 1)) % Takes.Num();
	}
	else
	{
		Previous = FMath::RandHelper(Takes.Num());
	}
	return Takes[Previous].Get();
}

float Project2090Audio::GameplayGain(const USoundBase* Cue)
{
	return ReadAudioVolume(TEXT("GameplayVolume")) * PlaceholderTrim(Cue);
}

float Project2090Audio::EnvironmentGain(const USoundBase* Cue)
{
	return ReadAudioVolume(TEXT("EnvironmentVolume")) * PlaceholderTrim(Cue);
}

void Project2090Audio::At(const UObject* WorldContext, USoundBase* Cue, const FVector& Location, float Volume, float Pitch)
{
	if (!Cue)
	{
		return;
	}
	Volume *= Cue->GetName().StartsWith(TEXT("World_")) ? EnvironmentGain(Cue) : GameplayGain(Cue);
	if (Volume > 0.0f)
	{
		UGameplayStatics::PlaySoundAtLocation(WorldContext, Cue, Location, Volume, Pitch);
	}
}

void Project2090Audio::UI(const UObject* WorldContext, const TCHAR* Name, bool bPersistThroughTravel)
{
	const bool bMenuFallback = FCString::Strcmp(Name, TEXT("UI_Pause")) == 0 || FCString::Strcmp(Name, TEXT("UI_Transition")) == 0;
	if (USoundBase* Cue = Sound(Name, bMenuFallback ? TEXT("UI_Menu") : nullptr))
	{
		const float Volume = PlaceholderTrim(Cue);
		if (bPersistThroughTravel)
		{
			UGameplayStatics::SpawnSound2D(WorldContext, Cue, Volume, 1.0f, 0.0f, nullptr, true);
		}
		else
		{
			UGameplayStatics::PlaySound2D(WorldContext, Cue, Volume);
		}
	}
}
