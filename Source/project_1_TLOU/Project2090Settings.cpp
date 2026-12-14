#include "Project2090Settings.h"

#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameUserSettings.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/App.h"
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
		float Sensitivity = 1.0f;
		float Feedback = 1.0f;
		bool bShowSubtitles = true;

		float ReadValue(const TCHAR* Key, float Minimum = 0.f, float Maximum = 1.f)
		{
			float Value = 1.f;
			if (GConfig)
			{
				GConfig->GetFloat(Section, Key, Value, GGameUserSettingsIni);
			}
			return FMath::IsFinite(Value) ? FMath::Clamp(Value, Minimum, Maximum) : 1.f;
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
				Device->SetTransientPrimaryVolume(ReadValue(TEXT("MasterVolume")));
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

	void ApplyAudio()
	{
		Sensitivity = ReadValue(TEXT("LookSensitivity"), 0.2f, 2.f);
		Feedback = ReadValue(TEXT("CameraFeedback"));
		if (GConfig)
		{
			GConfig->GetBool(Section, TEXT("Subtitles"), bShowSubtitles, GGameUserSettingsIni);
		}
		RefreshAudio(GEngine ? GEngine->GetCurrentPlayWorld() : nullptr);
	}

	float LookSensitivity() { return Sensitivity; }
	float CameraFeedback() { return Feedback; }
	bool Subtitles() { return bShowSubtitles; }

	void AddControls(APlayerController* PC, const TSharedRef<SVerticalBox>& Content)
	{
		const TWeakObjectPtr<APlayerController> Owner(PC);
		const auto Percent = [Owner, Content](const TCHAR* Title, const TCHAR* Key, float* Cached = nullptr,
			float Minimum = 0.f, float Maximum = 1.f)
		{
			const auto Value = MakeShared<float>(ReadValue(Key, Minimum, Maximum));
			AddRow(Content, Title, [Value] { return FString::Printf(TEXT("%d%%"), FMath::RoundToInt(*Value * 100.f)); },
				[Owner, Key, Cached, Value, Minimum, Maximum](int32 Direction)
				{
					*Value = FMath::Clamp(FMath::RoundToFloat(*Value * 10.f + Direction) / 10.f, Minimum, Maximum);
					GConfig->SetFloat(Section, Key, *Value, GGameUserSettingsIni);
					GConfig->Flush(false, GGameUserSettingsIni);
					if (Cached)
					{
						*Cached = *Value;
					}
					else if (Owner.IsValid())
					{
						RefreshAudio(Owner->GetWorld());
					}
				});
		};
		Percent(TEXT("Master volume"), TEXT("MasterVolume"));
		Percent(TEXT("Environment"), TEXT("EnvironmentVolume"));
		Percent(TEXT("Gameplay"), TEXT("GameplayVolume"));
		Percent(TEXT("Look sensitivity"), TEXT("LookSensitivity"), &Sensitivity, 0.2f, 2.f);
		Percent(TEXT("Camera feedback"), TEXT("CameraFeedback"), &Feedback);
		AddRow(Content, TEXT("Subtitles"), [] { return FString(bShowSubtitles ? TEXT("On") : TEXT("Off")); },
			[](int32)
			{
				bShowSubtitles = !bShowSubtitles;
				GConfig->SetBool(Section, TEXT("Subtitles"), bShowSubtitles, GGameUserSettingsIni);
				GConfig->Flush(false, GGameUserSettingsIni);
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
