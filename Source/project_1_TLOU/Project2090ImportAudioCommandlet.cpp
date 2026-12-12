#include "Project2090ImportAudioCommandlet.h"

#if WITH_EDITOR
#include "Factories/SoundFactory.h"
#include "HAL/FileManager.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundWave.h"
#include "UObject/SavePackage.h"

namespace
{
	const TCHAR* AudioFolder = TEXT("/Game/Project2090/Audio/");

	bool SaveAudio(UObject& Asset)
	{
		UPackage* Package = Asset.GetPackage();
		Package->MarkPackageDirty();
		const FString File = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
		FSavePackageArgs Args;
		Args.TopLevelFlags = RF_Public | RF_Standalone;
		return UPackage::SavePackage(Package, &Asset, *File, Args);
	}

	template <typename T>
	T* ConfigAsset(const FString& Name)
	{
		const FString Path = AudioFolder + Name;
		if (FPackageName::DoesPackageExist(Path))
		{
			return LoadObject<T>(nullptr, *(Path + TEXT(".") + Name));
		}
		return NewObject<T>(CreatePackage(*Path), FName(Name), RF_Public | RF_Standalone);
	}

	struct FAudioGroup
	{
		const TCHAR* Name;
		float InnerRadius;
		float Falloff;
		float Volume;
		int32 Limit;
		float Retrigger;
	};
}
#endif

UProject2090ImportAudioCommandlet::UProject2090ImportAudioCommandlet()
{
	IsClient = false;
	IsServer = false;
	IsEditor = true;
	LogToConsole = true;
}

int32 UProject2090ImportAudioCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	const FString Folder = FPaths::ProjectDir() / TEXT("Saved/Project2090AudioWav");
	TArray<FString> Files;
	IFileManager::Get().FindFiles(Files, *(Folder / TEXT("*.wav")), true, false);
	if (Files.Num() != 29)
	{
		UE_LOG(LogTemp, Error, TEXT("Expected 29 project WAVs in %s. Run Scripts/generate_project2090_audio.py first."), *Folder);
		return 1;
	}
	Files.Sort();
	const FAudioGroup Groups[] = {
		{TEXT("Steps"), 65, 700, 0.66f, 2, 0.09f},
		{TEXT("Creature"), 145, 1400, 0.78f, 6, 0.04f},
		{TEXT("CreatureLoop"), 150, 1550, 0.55f, 4, 0.0f},
		{TEXT("World"), 90, 1950, 0.68f, 1, 0.0f},
		{TEXT("Effects"), 120, 1700, 0.78f, 5, 0.0f},
		{TEXT("Interface"), 0, 0, 0.62f, 2, 0.04f},
		{TEXT("Ambience"), 0, 0, 0.74f, 1, 0.0f}
	};
	USoundConcurrency* Limits[UE_ARRAY_COUNT(Groups)] = {};
	USoundAttenuation* Attenuation[UE_ARRAY_COUNT(Groups)] = {};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Groups); ++Index)
	{
		const auto& Group = Groups[Index];
		Limits[Index] = ConfigAsset<USoundConcurrency>(FString(TEXT("SC_")) + Group.Name);
		if (!Limits[Index])
		{
			return 1;
		}
		Limits[Index]->Concurrency.SetMaxCount(Group.Limit);
		Limits[Index]->Concurrency.RetriggerTime = Group.Retrigger;
		Limits[Index]->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopQuietest;
		if (!SaveAudio(*Limits[Index]))
		{
			return 1;
		}
		if (Group.Falloff > 0)
		{
			Attenuation[Index] = ConfigAsset<USoundAttenuation>(FString(TEXT("SA_")) + Group.Name);
			if (!Attenuation[Index])
			{
				return 1;
			}
			auto& Settings = Attenuation[Index]->Attenuation;
			Settings.bSpatialize = true;
			Settings.AttenuationShapeExtents = FVector(Group.InnerRadius, 0, 0);
			Settings.FalloffDistance = Group.Falloff;
			if (!SaveAudio(*Attenuation[Index]))
			{
				return 1;
			}
		}
	}
	auto* Factory = NewObject<USoundFactory>();
	Factory->SuppressImportDialogs();
	Factory->bAutoCreateCue = false;
	for (const FString& File : Files)
	{
		const FString Name = FPaths::GetBaseFilename(File);
		const FString Path = AudioFolder + Name;
		if (FPackageName::DoesPackageExist(Path))
		{
			continue;
		}
		const bool bCreature = Name.StartsWith(TEXT("Creature"));
		const bool bBed = Name.StartsWith(TEXT("Bed_"));
		const bool bLoop = bBed || Name.EndsWith(TEXT("Loop")) || Name.EndsWith(TEXT("Presence"));
		const int32 Profile = bBed ? 6 : bCreature ? (bLoop ? 2 : 1) : Name.StartsWith(TEXT("Step_")) ? 0
			: Name.StartsWith(TEXT("World_")) ? 3 : Name.StartsWith(TEXT("FX_")) ? 4 : 5;
		bool bCancelled = false;
		auto* Sound = Cast<USoundWave>(Factory->FactoryCreateFile(USoundWave::StaticClass(), CreatePackage(*Path),
			FName(Name), RF_Public | RF_Standalone, Folder / File, TEXT(""), GWarn, bCancelled));
		if (!Sound || bCancelled)
		{
			UE_LOG(LogTemp, Error, TEXT("Could not import %s."), *File);
			return 1;
		}
		Sound->bLooping = bLoop;
		Sound->Volume = Groups[Profile].Volume;
		Sound->AttenuationSettings = Attenuation[Profile];
		Sound->ConcurrencySet.Add(Limits[Profile]);
		if (!SaveAudio(*Sound))
		{
			return 1;
		}
	}
	UE_LOG(LogTemp, Display, TEXT("Project 2090 audio ready: %d sound waves and shared playback settings."), Files.Num());
	return 0;
#else
	return 1;
#endif
}
