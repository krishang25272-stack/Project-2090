#if WITH_DEV_AUTOMATION_TESTS

#include "Camera/CameraComponent.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Project2090HUD.h"
#include "Project2090HealthComponent.h"
#include "Project2090TestTarget.h"
#include "Tests/AutomationCommon.h"
#include "UnrealClient.h"
#include "project_1_TLOUCharacter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FProject2090GameplayTest, "Project2090.Gameplay.ThirdPersonSmoke",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FProject2090GameplayTest::RunTest(const FString& Parameters)
{
	UWorld* World = GEngine->GetCurrentPlayWorld();
	if (!TestNotNull(TEXT("Standalone game world"), World))
	{
		return false;
	}
	APlayerController* Controller = World->GetFirstPlayerController();
	Aproject_1_TLOUCharacter* Player = Controller ? Cast<Aproject_1_TLOUCharacter>(Controller->GetPawn()) : nullptr;
	if (!TestNotNull(TEXT("Existing third-person Blueprint pawn"), Player))
	{
		return false;
	}
	TestNotNull(TEXT("Project HUD on the default game mode"), Cast<AProject2090HUD>(Controller->GetHUD()));

	UCharacterMovementComponent* Movement = Player->GetCharacterMovement();
	UProject2090CombatComponent* Combat = Player->GetCombatComponent();
	UStaticMeshComponent* Equipment = Player->GetEquipmentProp();
	UStaticMesh* RifleProp = Equipment->GetStaticMesh();
	TestNotNull(TEXT("Default rifle placeholder exists"), RifleProp);
	TestEqual(TEXT("Prop is attached to the character mesh"), Equipment->GetAttachParent(),
		static_cast<USceneComponent*>(Player->GetMesh()));
	TestEqual(TEXT("Equipment uses the right hand attachment"), Equipment->GetAttachSocketName(), FName(TEXT("hand_r")));
	TestEqual(TEXT("Equipment prop has no collision"), Equipment->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
	const auto CheckPropClearance = [this, Player, Equipment]()
	{
		const FVector Center = Equipment->GetComponentLocation();
		const FVector Wrist = Player->GetMesh()->GetSocketLocation(TEXT("hand_r"));
		const FVector SpineBase = Player->GetMesh()->GetSocketLocation(TEXT("pelvis"));
		const FVector SpineTop = Player->GetMesh()->GetSocketLocation(TEXT("spine_03"));
		const FVector ClosestTorso = FMath::ClosestPointOnSegment(Center, SpineBase, SpineTop);
		TestTrue(TEXT("Prop stays near the hand"), FVector::DistSquared(Center, Wrist) < FMath::Square(64.0));
		TestTrue(TEXT("Prop center clears the torso"), FVector::DistSquared(Center, ClosestTorso) > FMath::Square(25.0));
	};
	const TSharedRef<double> StandingPelvis = MakeShared<double>(0.0);
	const TSharedRef<FVector> CrouchIdleFoot = MakeShared<FVector>(FVector::ZeroVector);
	Player->GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	const float WalkSpeed = Movement->MaxWalkSpeed;
	const auto Key = [Controller](const FKey& Input, bool bDown)
	{
		Controller->InputKey(FInputKeyEventArgs::CreateSimulated(Input, bDown ? IE_Pressed : IE_Released, bDown ? 1.0f : 0.0f));
	};
	const auto Step = [](float Delay, TFunction<void()> Check)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FWaitLatentCommand(Delay));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Check = MoveTemp(Check)] { Check(); return true; }));
	};
	const auto CheckAmmo = [this, Combat](EProject2090WeaponClass Weapon, int32 ExpectedLoaded, int32 ExpectedReserve)
	{
		int32 Loaded, Reserve;
		Combat->GetAmmo(Weapon, Loaded, Reserve);
		TestEqual(TEXT("Loaded ammo"), Loaded, ExpectedLoaded);
		TestEqual(TEXT("Reserve ammo"), Reserve, ExpectedReserve);
	};
	const auto CheckTargetHealth = [this, World](const TCHAR* What, float ExpectedHealth)
	{
		TActorIterator<AProject2090TestTarget> Target(World);
		if (TestTrue(TEXT("Console spawned a test target"), static_cast<bool>(Target)))
		{
			const UProject2090HealthComponent* TargetHealth = Target->FindComponentByClass<UProject2090HealthComponent>();
			TestEqual(What, TargetHealth->GetHealth(), ExpectedHealth);
		}
	};
	using EWeapon = EProject2090WeaponClass;

	Step(0.1f, [=, this]
	{
		TestTrue(TEXT("Player starts on the ground"), Movement->IsMovingOnGround());
		CheckPropClearance();
		Key(EKeys::W, true);
	});
	Step(0.25f, [=, this]
	{
		TestTrue(TEXT("Original W mapping moves the template character"), Player->GetVelocity().Size2D() > 100.0);
		Key(EKeys::LeftShift, true);
	});
	Step(0.22f, [=, this]
	{
		TestTrue(TEXT("Shift raises walk speed"), Movement->MaxWalkSpeed > WalkSpeed);
		Key(EKeys::LeftShift, false);
		Key(EKeys::W, false);
		Key(EKeys::SpaceBar, true);
	});
	Step(0.12f, [=, this]
	{
		TestTrue(TEXT("Original spacebar mapping jumps"), Movement->IsFalling() && Player->GetVelocity().Z > 0.0);
		TestEqual(TEXT("Releasing sprint restores walk speed"), Movement->MaxWalkSpeed, WalkSpeed);
		Key(EKeys::SpaceBar, false);
	});
	Step(0.85f, [=]
	{
		*StandingPelvis = Player->GetMesh()->GetSocketTransform(TEXT("pelvis"), RTS_Component).GetLocation().Z;
		Key(EKeys::LeftControl, true);
		Key(EKeys::RightMouseButton, true);
	});
	const float NormalFOV = Player->GetFollowCamera()->FieldOfView;
	const float NormalArmLength = Player->GetCameraBoom()->TargetArmLength;
	Step(0.25f, [=, this]
	{
		TestTrue(TEXT("Ctrl crouches through Character Movement"), Player->bIsCrouched);
		TestEqual(TEXT("Crouching keeps the locomotion blueprint active"), Player->GetMesh()->GetAnimationMode(),
			EAnimationMode::AnimationBlueprint);
		const double CrouchedPelvis = Player->GetMesh()->GetSocketTransform(TEXT("pelvis"), RTS_Component).GetLocation().Z;
		TestTrue(FString::Printf(TEXT("Crouch lowers the pelvis in the evaluated mesh (standing %.1f, crouched %.1f)"),
			*StandingPelvis, CrouchedPelvis), CrouchedPelvis + 4.0 < *StandingPelvis);
		TestTrue(TEXT("Right mouse blends to a closer aim view"), Player->IsAiming()
			&& Player->GetFollowCamera()->FieldOfView < NormalFOV && Player->GetCameraBoom()->TargetArmLength < NormalArmLength);
		*CrouchIdleFoot = Player->GetMesh()->GetSocketTransform(TEXT("foot_l"), RTS_Component).GetLocation();
		Key(EKeys::W, true);
	});
	Step(0.22f, [=, this]
	{
		const FVector Foot = Player->GetMesh()->GetSocketTransform(TEXT("foot_l"), RTS_Component).GetLocation();
		const FVector OtherFoot = Player->GetMesh()->GetSocketTransform(TEXT("foot_r"), RTS_Component).GetLocation();
		TestTrue(TEXT("A moving crouch evaluates alternating leg motion"), Player->bIsCrouched && Player->GetVelocity().Size2D() > 90.0
			&& FVector::Dist(Foot, *CrouchIdleFoot) > 5.0 && FMath::Abs(Foot.Z - OtherFoot.Z) < 23.0);
		if (FParse::Param(FCommandLine::Get(), TEXT("CaptureBatch7Crouch")))
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ScreenShotDir() / TEXT("CrouchStride.png"), true, false);
		}
	});
	Step(0.10f, [=]
	{
		Key(EKeys::W, false);
		Key(EKeys::LeftControl, false);
		Key(EKeys::RightMouseButton, false);
		Key(EKeys::Three, true);
	});
	Step(0.45f, [=, this]
	{
		TestFalse(TEXT("Releasing Ctrl stands up"), Player->bIsCrouched);
		TestEqual(TEXT("Standing restores the original animation blueprint"), Player->GetMesh()->GetAnimationMode(),
			EAnimationMode::AnimationBlueprint);
		TestTrue(TEXT("Releasing aim restores the original FOV"),
			FMath::IsNearlyEqual(Player->GetFollowCamera()->FieldOfView, NormalFOV, 0.5f));
		TestEqual(TEXT("3 selects pistol"), Combat->GetSelectedWeapon(), EWeapon::Pistol);
		TestTrue(TEXT("Pistol swaps the hand prop"), Equipment->GetStaticMesh() && Equipment->GetStaticMesh() != RifleProp);
		CheckPropClearance();
		Key(EKeys::Three, false);
		Controller->ConsoleCommand(TEXT("Project2090SpawnTarget"), false);
		Key(EKeys::LeftMouseButton, true);
	});
	Step(0.08f, [=, this]
	{
		TActorIterator<AProject2090ImpactEffect> Effect(World);
		TestTrue(TEXT("Pistol contact spawns the light impact"),
			Effect && Effect->GetImpactStyle() == EProject2090ImpactStyle::Light && !Effect->IsEnvironmentalImpact());
	});
	Step(0.37f, [=, this]
	{
		CheckAmmo(EWeapon::Pistol, 8, 27);
		CheckTargetHealth(TEXT("A held pistol action damages the target once"), 80.0f);
		Key(EKeys::LeftMouseButton, false);
		Key(EKeys::R, true);
	});
	Step(0.10f, [=, this]
	{
		TestTrue(TEXT("R starts a timed reload"), Combat->IsReloading());
		Key(EKeys::R, false);
		Key(EKeys::Two, true);
	});
	Step(0.10f, [=, this]
	{
		TestEqual(TEXT("2 selects shotgun"), Combat->GetSelectedWeapon(), EWeapon::Shotgun);
		TestTrue(TEXT("Shotgun swaps the hand prop"), Equipment->GetStaticMesh() && Equipment->GetStaticMesh() != RifleProp);
		CheckPropClearance();
		TestFalse(TEXT("Switching cancels the reload"), Combat->IsReloading());
		CheckAmmo(EWeapon::Pistol, 8, 27);
		CheckAmmo(EWeapon::Shotgun, 5, 15);
		Key(EKeys::Two, false);
		Key(EKeys::LeftMouseButton, true);
	});
	Step(0.1f, [=, this]
	{
		CheckAmmo(EWeapon::Shotgun, 4, 15);
		CheckTargetHealth(TEXT("The shotgun applies its arcade damage"), 35.0f);
		TActorIterator<AProject2090ImpactEffect> Effect(World);
		TestTrue(TEXT("Shotgun contact spawns the heavy impact"), Effect && Effect->GetImpactStyle() == EProject2090ImpactStyle::Heavy);
		Key(EKeys::LeftMouseButton, false);
		Key(EKeys::One, true);
	});
	Step(0.1f, [=, this]
	{
		TestEqual(TEXT("1 selects rifle"), Combat->GetSelectedWeapon(), EWeapon::AssaultRifle);
		TestTrue(TEXT("Rifle selection restores its original prop"), Equipment->GetStaticMesh() == RifleProp);
		Key(EKeys::One, false);
		Key(EKeys::LeftMouseButton, true);
	});
	Step(0.45f, [=, this]
	{
		int32 Loaded, Reserve;
		Combat->GetAmmo(EWeapon::AssaultRifle, Loaded, Reserve);
		TestTrue(TEXT("Held rifle uses multiple rounds"), Loaded < 17);
		CheckTargetHealth(TEXT("The rifle applies damage on each repeat"), FMath::Max(0.0f, 35.0f - (18 - Loaded) * 12.0f));
		Key(EKeys::LeftMouseButton, false);
		Key(EKeys::Three, true);
	});
	Step(0.1f, [=]
	{
		Key(EKeys::Three, false);
		Key(EKeys::R, true);
	});
	Step(1.15f, [=, this]
	{
		Key(EKeys::R, false);
		TestFalse(TEXT("Reload completes"), Combat->IsReloading());
		CheckAmmo(EWeapon::Pistol, 9, 26);
		Controller->InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::MouseX, IE_Axis, 15.0f, 1));
	});
	const double OriginalYaw = Controller->GetControlRotation().Yaw;
	Step(0.15f, [=, this]
	{
		TestTrue(TEXT("Original mouse input rotates the view"),
			FMath::Abs(FMath::FindDeltaAngleDegrees(OriginalYaw, Controller->GetControlRotation().Yaw)) > 0.1f);
		Controller->ConsoleCommand(TEXT("Project2090TestDamage 25"), false);
		TestEqual(TEXT("Unreal damage reaches the player health component"), Player->GetHealthComponent()->GetHealth(), 75.0f);
		Controller->ConsoleCommand(TEXT("Project2090TestDamage 75"), false);
		TestFalse(TEXT("Health depletion is detected"), Player->GetHealthComponent()->IsAlive());
		TestFalse(TEXT("A downed player cannot jump"), Player->CanJump());
		Key(EKeys::LeftMouseButton, true);
	});
	Step(0.1f, [=]
	{
		Key(EKeys::LeftMouseButton, false);
		CheckAmmo(EWeapon::Pistol, 9, 26);
	});
	return true;
}

#endif
