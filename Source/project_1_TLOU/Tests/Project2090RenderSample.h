#pragma once

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"
#include "project_1_TLOUPlayerController.h"

namespace Project2090Test
{
	// Exclude map travel, warm-up and screenshot readback. These are stationary engine
	// frames in an offscreen viewport, not hardware presentation times or a playthrough.
	inline void SampleView(FAutomationTestBase& Test, TWeakObjectPtr<Aproject_1_TLOUPlayerController> Controller,
		const TCHAR* Filename)
	{
		struct FWindow
		{
			double Start = 0.;
			double Last = 0.;
			uint64 FirstFrame = 0;
			uint64 PreviousFrame = 0;
			TArray<double> Times;
		};
		const auto Window = MakeShared<FWindow>();
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(2.f));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([&Test, Controller, Window, Filename]
		{
			if (Test.HasAnyErrors()) { return true; }
			if (!Controller.IsValid())
			{
				Test.AddError(TEXT("Player controller lost during render capture."));
				return true;
			}
			const double Now = FPlatformTime::Seconds();
			if (Window->Start == 0.)
			{
				Window->Start = Window->Last = Now;
				Window->FirstFrame = Window->PreviousFrame = GFrameCounter;
				Window->Times.Reserve(1200);
				return false;
			}
			if (Window->PreviousFrame == GFrameCounter) { return false; }
			Window->Times.Add((Now - Window->Last) * 1000.);
			Window->PreviousFrame = GFrameCounter;
			Window->Last = Now;
			const double Duration = Now - Window->Start;
			if (Duration < 5.) { return false; }
			FVector2D Size = FVector2D::ZeroVector;
			if (auto* Viewport = Controller->GetWorld()->GetGameViewport()) { Viewport->GetViewportSize(Size); }
			const auto* Settings = UGameUserSettings::GetGameUserSettings();
			const uint64 Frames = GFrameCounter - Window->FirstFrame;
			Window->Times.Sort();
			Test.AddInfo(FString::Printf(TEXT("Stationary view %s %.0fx%.0f quality %d resolution setting %.1f, %llu frames in %.3fs, %.1f FPS, %d ticks, p99 interval %.2f ms"),
				Filename, Size.X, Size.Y, Settings ? Settings->GetOverallScalabilityLevel() : -1,
				Settings ? Settings->ScalabilityQuality.ResolutionQuality : -1.f,
				static_cast<unsigned long long>(Frames), Duration, double(Frames) / Duration, Window->Times.Num(),
				Window->Times[FMath::CeilToInt(0.99 * Window->Times.Num()) - 1]));
			FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / Filename, true, false);
			return true;
		}));
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(0.35f));
	}
}

#endif
