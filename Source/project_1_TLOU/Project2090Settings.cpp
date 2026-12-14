#include "Project2090Settings.h"

#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Project2090Infected.h"
#include "Project2090Mission.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace Project2090Settings
{
	namespace
	{
		constexpr const TCHAR* Section = TEXT("Project2090");
		FProject2090Preferences Current;
		bool bLoaded = false;

		const TCHAR* PreferenceSlot()
		{
			return FParse::Param(FCommandLine::Get(), TEXT("Project2090UseIntroPreview"))
				? TEXT("Project2090PreviewSettings_v1") : TEXT("Project2090Settings_v1");
		}

		void LoadPreferences()
		{
			if (bLoaded) { return; }
			bLoaded = true;
			const auto* Saved = UGameplayStatics::DoesSaveGameExist(PreferenceSlot(), 0)
				? Cast<UProject2090PreferenceSave>(UGameplayStatics::LoadGameFromSlot(PreferenceSlot(), 0)) : nullptr;
			if (Saved) { Current = Saved->Values; }
			else if (GConfig)
			{
				// Retain values written by earlier editor builds on the first run.
				GConfig->GetFloat(Section, TEXT("MasterVolume"), Current.MasterVolume, GGameUserSettingsIni);
				GConfig->GetFloat(Section, TEXT("EnvironmentVolume"), Current.EnvironmentVolume, GGameUserSettingsIni);
				GConfig->GetFloat(Section, TEXT("GameplayVolume"), Current.GameplayVolume, GGameUserSettingsIni);
				GConfig->GetFloat(Section, TEXT("LookSensitivity"), Current.LookSensitivity, GGameUserSettingsIni);
				GConfig->GetFloat(Section, TEXT("CameraFeedback"), Current.CameraFeedback, GGameUserSettingsIni);
				GConfig->GetBool(Section, TEXT("Subtitles"), Current.bSubtitles, GGameUserSettingsIni);
			}
			const auto Bound = [](float Value, float Min = 0.f, float Max = 1.f)
			{
				return FMath::IsFinite(Value) ? FMath::Clamp(Value, Min, Max) : 1.f;
			};
			Current.MasterVolume = Bound(Current.MasterVolume);
			Current.EnvironmentVolume = Bound(Current.EnvironmentVolume);
			Current.GameplayVolume = Bound(Current.GameplayVolume);
			Current.LookSensitivity = Bound(Current.LookSensitivity, 0.2f, 2.f);
			Current.CameraFeedback = Bound(Current.CameraFeedback);
		}

		void StorePreferences()
		{
			auto* Save = NewObject<UProject2090PreferenceSave>();
			Save->Values = Current;
			if (!UGameplayStatics::SaveGameToSlot(Save, PreferenceSlot(), 0))
			{
				UE_LOG(LogTemp, Warning, TEXT("Project 2090 preferences apply this session only. Could not save settings."));
			}
		}

		void RefreshAudio(UWorld* World)
		{
			if (!World)
			{
				return;
			}
			FAudioDeviceHandle Device = World->GetAudioDevice();
			if (Device.IsValid())
			{
				Device->SetTransientPrimaryVolume(Current.MasterVolume);
			}
			if (auto* Mission = World->GetAuthGameMode<AProject2090IntroGameMode>())
			{
				Mission->RefreshAtmosphereVolume();
			}
			for (TActorIterator<AProject2090Infected> It(World); It; ++It)
			{
				It->RefreshAudioVolumes();
			}
		}

		// Own pending display selections in the menu. Back discards them without touching engine settings.
		struct FDisplayChoices
		{
			EWindowMode::Type Mode;
			FIntPoint Desktop;
			FIntPoint Size;
			int32 Quality;
			TArray<FIntPoint> Fullscreen;
			TArray<FIntPoint> Windowed;
			bool bApplied = false;

			explicit FDisplayChoices(UGameUserSettings& Settings)
				: Mode(Settings.GetFullscreenMode()), Desktop(Settings.GetDesktopResolution()),
				Size(Settings.GetScreenResolution()), Quality(Settings.GetOverallScalabilityLevel())
			{
				if (FApp::CanEverRender())
				{
					UKismetSystemLibrary::GetSupportedFullscreenResolutions(Fullscreen);
					UKismetSystemLibrary::GetConvenientWindowedResolutions(Windowed);
				}
				if (Desktop.X <= 0 || Desktop.Y <= 0)
				{
					Desktop = Size;
				}
				Fullscreen.AddUnique(Desktop);
				if (Mode == EWindowMode::Windowed && Size.X > 0 && Size.Y > 0 && Size.X <= Desktop.X && Size.Y <= Desktop.Y)
				{
					Windowed.AddUnique(Size);
				}
				if (Windowed.IsEmpty())
				{
					Windowed.Add(Desktop);
				}
				MatchMode();
			}

			const TArray<FIntPoint>& Options() const
			{
				return Mode == EWindowMode::Windowed ? Windowed : Fullscreen;
			}

			void MatchMode()
			{
				if (Mode == EWindowMode::WindowedFullscreen)
				{
					Size = Desktop;
				}
				else if (!Options().Contains(Size))
				{
					Size = Mode == EWindowMode::Windowed ? Windowed.Last() : Desktop;
				}
			}

			void StepSize(int32 Direction)
			{
				if (Mode != EWindowMode::WindowedFullscreen)
				{
					const auto& Sizes = Options();
					Size = Sizes[(Sizes.IndexOfByKey(Size) + Direction + Sizes.Num()) % Sizes.Num()];
					bApplied = false;
				}
			}

			void Apply()
			{
				UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
				if (!Settings || Size.X <= 0 || Size.Y <= 0)
				{
					return;
				}
				Settings->SetFullscreenMode(Mode);
				Settings->SetScreenResolution(Size);
				if (Quality >= 0 && Quality <= 2 && Quality != Settings->GetOverallScalabilityLevel())
				{
					Settings->SetOverallScalabilityLevel(Quality);
				}
				Settings->ConfirmVideoMode();
				Settings->ApplySettings(false);
				bApplied = true;
			}
		};

		void AddRow(const TSharedRef<SVerticalBox>& Content, const TCHAR* Title, TFunction<FString()> Read,
			TFunction<void(int32)> Change, TAttribute<bool> Enabled = true)
		{
			const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 13);
			const auto Arrow = [Change, Enabled, Font](int32 Direction)
			{
				return SNew(SButton).IsEnabled(Enabled).ContentPadding(FMargin(11, 2))
					.ButtonColorAndOpacity(FLinearColor(0.20f, 0.34f, 0.32f))
					.OnClicked_Lambda([Change, Direction] { Change(Direction); return FReply::Handled(); })
					[ SNew(STextBlock).Font(Font).ColorAndOpacity(FLinearColor::White).Text(FText::FromString(Direction > 0 ? TEXT(">") : TEXT("<"))) ];
			};
			Content->AddSlot().AutoHeight().Padding(0, 1)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1).VAlign(VAlign_Center)
				[ SNew(STextBlock).Font(Font).ColorAndOpacity(FLinearColor(0.75f, 0.82f, 0.79f)).Text(FText::FromString(Title)) ]
				+ SHorizontalBox::Slot().AutoWidth()[ Arrow(-1) ]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(158.f).HAlign(HAlign_Center)
					[ SNew(STextBlock).Font(Font).ColorAndOpacity(FLinearColor::White).Text_Lambda([Read] { return FText::FromString(Read()); }) ]
				]
				+ SHorizontalBox::Slot().AutoWidth()[ Arrow(1) ]
			];
		}
	}

	const FProject2090Preferences& Preferences()
	{
		LoadPreferences();
		return Current;
	}

	void ApplyAudio()
	{
		LoadPreferences();
		RefreshAudio(GEngine ? GEngine->GetCurrentPlayWorld() : nullptr);
	}

	float LookSensitivity() { return Preferences().LookSensitivity; }
	float CameraFeedback() { return Preferences().CameraFeedback; }
	bool Subtitles() { return Preferences().bSubtitles; }

	void AddControls(APlayerController* PC, const TSharedRef<SVerticalBox>& Content)
	{
		LoadPreferences();
		const TWeakObjectPtr<APlayerController> Owner(PC);
		const auto Percent = [Owner, Content](const TCHAR* Title, float* Value, bool bAudio,
			float Minimum = 0.f, float Maximum = 1.f)
		{
			AddRow(Content, Title, [Value] { return FString::Printf(TEXT("%d%%"), FMath::RoundToInt(*Value * 100.f)); },
				[Owner, bAudio, Value, Minimum, Maximum](int32 Direction)
				{
					*Value = FMath::Clamp(FMath::RoundToFloat(*Value * 10.f + Direction) / 10.f, Minimum, Maximum);
					StorePreferences();
					if (bAudio && Owner.IsValid()) { RefreshAudio(Owner->GetWorld()); }
				});
		};
		Percent(TEXT("Master volume"), &Current.MasterVolume, true);
		Percent(TEXT("Environment"), &Current.EnvironmentVolume, true);
		Percent(TEXT("Gameplay"), &Current.GameplayVolume, true);
		Percent(TEXT("Look sensitivity"), &Current.LookSensitivity, false, 0.2f, 2.f);
		Percent(TEXT("Camera feedback"), &Current.CameraFeedback, false);
		AddRow(Content, TEXT("Subtitles"), [] { return FString(Current.bSubtitles ? TEXT("On") : TEXT("Off")); },
			[](int32)
			{
				Current.bSubtitles = !Current.bSubtitles;
				StorePreferences();
			});

		if (UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
		{
			const auto Display = MakeShared<FDisplayChoices>(*Settings);
			AddRow(Content, TEXT("Window mode"), [Display]
			{
				return FString(Display->Mode == EWindowMode::Windowed ? TEXT("Windowed")
					: Display->Mode == EWindowMode::WindowedFullscreen ? TEXT("Borderless") : TEXT("Fullscreen"));
			}, [Display](int32 Direction)
			{
				Display->Mode = static_cast<EWindowMode::Type>((static_cast<int32>(Display->Mode) + Direction + 3) % 3);
				Display->MatchMode();
				Display->bApplied = false;
			});
			AddRow(Content, TEXT("Resolution"), [Display]
			{
				return FString::Printf(TEXT("%d x %d"), Display->Size.X, Display->Size.Y);
			}, [Display](int32 Direction) { Display->StepSize(Direction); },
			TAttribute<bool>::CreateLambda([Display] { return Display->Mode != EWindowMode::WindowedFullscreen && Display->Options().Num() > 1; }));
			AddRow(Content, TEXT("Graphics"), [Display]
			{
				return FString(Display->Quality == 0 ? TEXT("Low") : Display->Quality == 1 ? TEXT("Medium")
					: Display->Quality == 2 ? TEXT("High") : Display->Quality == 3 ? TEXT("Epic")
					: Display->Quality == 4 ? TEXT("Cinematic") : TEXT("Custom"));
			}, [Display](int32 Direction)
			{
				const int32 Previous = Display->Quality;
				Display->Quality = Previous < 0 || Previous > 2 ? (Direction < 0 ? 2 : 0) : (Previous + Direction + 3) % 3;
				Display->bApplied = false;
			});
			Content->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0, 8)
			[
				SNew(SButton).ContentPadding(FMargin(12, 5)).ButtonColorAndOpacity(FLinearColor(0.20f, 0.34f, 0.32f))
				.OnClicked_Lambda([Display] { Display->Apply(); return FReply::Handled(); })
				[
					SNew(STextBlock).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Regular"), 13)).ColorAndOpacity(FLinearColor::White)
					.Text_Lambda([Display] { return FText::FromString(Display->bApplied ? TEXT("Display applied") : TEXT("Apply display and graphics")); })
				]
			];
		}
	}
}
