#pragma once

#include "CoreMinimal.h"
#include "Project2090Audio.generated.h"

class USoundBase;

/** Per-actor takes, loaded once so movement never does disk lookups. */
USTRUCT()
struct FProject2090AudioVariants
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TArray<TObjectPtr<USoundBase>> Takes;

	void Load(const TCHAR* Name, USoundBase* Override = nullptr);
	USoundBase* Next();

private:
	int32 Previous = INDEX_NONE;
};

/** Playback tuning shared by movement, creature and atmosphere hooks. */
USTRUCT(BlueprintType)
struct FProject2090AudioPlayback
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Audio", meta=(ClampMin="0", ClampMax="2"))
	float Volume = 1.0f;

	UPROPERTY(EditAnywhere, Category="Audio", meta=(ClampMin="0", ClampMax="0.4"))
	float PitchVariation = 0.09f;

	UPROPERTY(EditAnywhere, Category="Audio", meta=(ClampMin="0", Units="s"))
	float MinInterval = 0.14f;

	float RandomPitch() const { return 1.0f + FMath::FRandRange(-PitchVariation, PitchVariation); }
};

namespace Project2090Audio
{
	USoundBase* Sound(const TCHAR* Name, const TCHAR* FallbackName = nullptr);
	float GameplayGain(const USoundBase* Cue);
	float EnvironmentGain(const USoundBase* Cue);
	void At(const UObject* WorldContext, USoundBase* Cue, const FVector& Location,
		float Volume = 1.0f, float Pitch = 1.0f);
	void UI(const UObject* WorldContext, const TCHAR* Name, bool bPersistThroughTravel = false);
}
