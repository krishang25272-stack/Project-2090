#include "Project2090Audio.h"

#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

USoundBase* Project2090Audio::Sound(const TCHAR* Name)
{
	const FString Path = FString::Printf(TEXT("/Game/Project2090/Audio/%s.%s"), Name, Name);
	return LoadObject<USoundBase>(nullptr, *Path, nullptr, LOAD_NoWarn);
}

void Project2090Audio::At(const UObject* WorldContext, USoundBase* Cue, const FVector& Location, float Volume, float Pitch)
{
	if (Cue && Volume > 0.0f)
	{
		UGameplayStatics::PlaySoundAtLocation(WorldContext, Cue, Location, Volume, Pitch);
	}
}

void Project2090Audio::UI(const UObject* WorldContext, const TCHAR* Name, bool bPersistThroughTravel)
{
	if (USoundBase* Cue = Sound(Name))
	{
		if (bPersistThroughTravel)
		{
			UGameplayStatics::SpawnSound2D(WorldContext, Cue, 1.0f, 1.0f, 0.0f, nullptr, true);
		}
		else
		{
			UGameplayStatics::PlaySound2D(WorldContext, Cue);
		}
	}
}
