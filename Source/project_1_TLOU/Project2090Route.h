#pragma once

#include "CoreMinimal.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"

// Only Verify2090.ps1 changes this value, in its isolated staged copy.
#ifndef PROJECT2090_STAGED_PREVIEW
#define PROJECT2090_STAGED_PREVIEW 0
#endif

namespace Project2090Route
{
	inline constexpr TCHAR City[] = TEXT("/Game/Project2090/Generated/Lvl_01_AbandonedCity_Playable");
	inline constexpr TCHAR Preview[] = TEXT("/Game/Project2090/Generated/Lvl_2090_Intro");
	inline constexpr TCHAR Depths[] = TEXT("/Game/Project2090/Generated/Lvl_2090_Depths");
	inline constexpr TCHAR Hero[] = TEXT("/Game/QuantumCharacter/Mesh/SKM_QuantumCharacter");

	inline bool IsPreview()
	{
#if UE_BUILD_SHIPPING
		return false;
#elif PROJECT2090_STAGED_PREVIEW
		return true;
#else
		return FParse::Param(FCommandLine::Get(), TEXT("Project2090UseIntroPreview"));
#endif
	}

	inline const TCHAR* FirstChapter()
	{
		return IsPreview() ? Preview : City;
	}

	inline FString MissingContent()
	{
		if (!FPackageName::DoesPackageExist(FirstChapter()))
		{
			return FString::Printf(TEXT("Chapter 1 is missing. Restore %s and rebuild the game."), FirstChapter());
		}
		if (!IsPreview() && !FPackageName::DoesPackageExist(Hero))
		{
			return TEXT("The Quantum protagonist is missing. Restore SKM_QuantumCharacter and rebuild the game.");
		}
		if (!FPackageName::DoesPackageExist(Depths))
		{
			return TEXT("The underground and signal hall are missing. Restore Lvl_2090_Depths and rebuild the game.");
		}
		return {};
	}
}
