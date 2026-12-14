// Copyright Epic Games, Inc. All Rights Reserved.

#include "project_1_TLOU.h"
#include "Modules/ModuleManager.h"
#if WITH_EDITOR
#include "GameDelegates.h"
#include "Project2090Route.h"
#endif

class FProject2090Module : public FDefaultGameModuleImpl
{
#if WITH_EDITOR
public:
	virtual void StartupModule() override
	{
		FDefaultGameModuleImpl::StartupModule();
		FGameDelegates::Get().GetModifyCookDelegate().AddRaw(this, &FProject2090Module::SelectContent);
	}

	virtual void ShutdownModule() override
	{
		FGameDelegates::Get().GetModifyCookDelegate().RemoveAll(this);
		FDefaultGameModuleImpl::ShutdownModule();
	}

private:
	void SelectContent(TConstArrayView<const ITargetPlatform*>, TArray<FName>& Cook, TArray<FName>& Exclude)
	{
		// Runtime-loaded dependencies, without pulling the entire Generated directory
		// (including the two test maps) or the vendor demo levels into production.
		for (const TCHAR* Asset : { TEXT("ABP_2090EquipmentLayer"), TEXT("M_2090Weathered"), TEXT("M_ArcadeDistortion"),
			TEXT("SM_2090_Vesper"), TEXT("SM_2090_Cinder"), TEXT("SM_2090_Halo"), TEXT("M_2090FieldFinish"),
			TEXT("M_InfectedOrganic"), TEXT("SM_InfectedCarapace"), TEXT("SM_InfectedNodule") })
		{
			Cook.AddUnique(FName(*(FString(TEXT("/Game/Project2090/Generated/")) + Asset)));
		}
		if (!Project2090Route::IsPreview())
		{
			Cook.AddUnique(FName(Project2090Route::Hero));
			Exclude.AddUnique(FName(Project2090Route::Preview));
			Exclude.AddUnique(FName(TEXT("/Game/Project2090/Generated/Lvl_2090_TestMission")));
		}
	}
#endif
};

IMPLEMENT_PRIMARY_GAME_MODULE( FProject2090Module, project_1_TLOU, "project_1_TLOU" );

DEFINE_LOG_CATEGORY(Logproject_1_TLOU)
