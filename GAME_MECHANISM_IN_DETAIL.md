# Game Mechanism in Detail — Project-2090

> Technical documentation of the archived Unreal Engine 5.8.4 project. Source baseline: [`b980179`](https://github.com/krishang25272-stack/Project-2090/commit/b9801790e693c90c60faafd6c722912636854034). This document describes the software as archived, not a newly compiled or played release. All creature and equipment interactions are fictional game abstractions.

## Contents

1. [Game concept and actual scope](#1-game-concept-and-actual-scope)
2. [Project structure and engine architecture](#2-project-structure-and-engine-architecture)
3. [Game startup and menu flow](#3-game-startup-and-menu-flow)
4. [Player character, input and movement](#4-player-character-input-and-movement)
5. [Camera, character presentation and animation](#5-camera-character-presentation-and-animation)
6. [Reusable gameplay components and inventory](#6-reusable-gameplay-components-and-inventory)
7. [Infected AI and appearance](#7-infected-ai-and-appearance)
8. [Mission system and full campaign](#8-mission-system-and-full-campaign)
9. [Contamination and environmental mechanics](#9-contamination-and-environmental-mechanics)
10. [Checkpoint, retry and persistence](#10-checkpoint-retry-and-persistence)
11. [HUD, menus and settings](#11-hud-menus-and-settings)
12. [Audio system](#12-audio-system)
13. [Maps, navigation and environment art](#13-maps-navigation-and-environment-art)
14. [Editor generators and asset pipeline](#14-editor-generators-and-asset-pipeline)
15. [Build, cook, configuration and packaging](#15-build-cook-configuration-and-packaging)
16. [Testing and performance evidence](#16-testing-and-performance-evidence)
17. [File-by-file reference](#17-file-by-file-reference)
18. [Limitations, restoration and reading order](#18-limitations-restoration-and-reading-order)

---

## 1. Game concept and actual scope

Project-2090 is a single-player, third-person, post-apocalyptic action-horror prototype. Its fictional premise is that an asteroid brings an alien infection to Earth in 2026. The player explores the remains of civilization in 2090, when civilian infrastructure largely resembles the modern world but survival technology has changed. The original art direction emphasizes abandoned streets, vegetation, moisture and atmospheric lighting rather than an entirely futuristic city.

The initial design called for four gameplay levels, introduction and ending sequences, three creature stages, limited equipment and a 15–30 minute experience. The later implementation reorganized that idea into three narrative chapters and twelve ordered objectives. The second and third chapters share one map. The original ambition and the actual implementation are not interchangeable.

| Aspect | Archived implementation or status |
| --- | --- |
| Engine | Unreal Engine 5.8.4, C++ and Blueprints |
| Perspective | Third person, single player |
| Campaign | Three chapters; five city objectives and seven underground/hall objectives |
| Player systems | Movement, sprint, crouch, jump, camera transition, inventory and reusable health |
| Creature systems | Three fictional stages, autonomous state logic, distinct presentation and audio |
| Progress | Ordered objectives, checkpoint retry, disk saves, settings and ending |
| Environment | Original production city (excluded from archive), generated preview, underground and signal hall |
| Release | Historical local Windows Shipping package existed; no executable in the repository |
| Original duration target | 15–30 minutes; not demonstrated by a timed natural playthrough |
| Original performance target | 60 FPS on the development laptop; city target not established |

**Sources:** [Game design](Docs/GAME_DESIGN.md), [implementation record](Docs/MASTER_IMPLEMENTATION_PLAN.md), [restoration README](README.md).

## 2. Project structure and engine architecture

### 2.1 Directory layout

| Directory/file | Role |
| --- | --- |
| [project_1_TLOU.uproject](project_1_TLOU.uproject) | Unreal project descriptor |
| [Source/project_1_TLOU](Source/project_1_TLOU) | Main C++ runtime, editor generators and template variants |
| [Source/project_1_TLOU/Tests](Source/project_1_TLOU/Tests) | Unreal automation test code |
| [Content/Project2090/Generated](Content/Project2090/Generated) | Generated levels, meshes, materials and animation package |
| [Content/Project2090/Audio](Content/Project2090/Audio) | Audio waves, sound classes, attenuation and concurrency assets |
| [Content/ThirdPerson](Content/ThirdPerson) | Third-person template assets and Blueprint integration |
| [Content/Input](Content/Input) | Template input assets |
| [Config](Config) | Engine, game, graphics, packaging and input configuration |
| [Scripts](Scripts) | Editor tooling, validation and packaging |
| [Docs](Docs) | Design goals and historical development evidence |
| [.gitattributes](.gitattributes), [.gitignore](.gitignore) | Git LFS and ignored output policy |

### 2.2 Architectural responsibilities

```mermaid
flowchart TD
    Engine[Unreal Engine runtime] --> GM[GameMode]
    Engine --> PC[PlayerController]
    PC --> P[Third-person Character]
    PC --> UI[Slate menus and settings]
    P --> H[Health component]
    P --> C[Inventory and combat component]
    P --> A[Camera and animation]
    GM --> M[Ordered mission state]
    M --> Z[Mission zone actors]
    Z --> I[Creature actors]
    I --> H
    M --> S[SaveGame progress]
    M --> HUD[Canvas HUD]
    H --> HUD
    C --> HUD
    PC --> AU[Audio helpers]
    P --> AU
    I --> AU
```

The controller is the player-facing coordinator. The character owns locomotion and presentation. The GameMode owns mission rules, ordering and restart. Components encapsulate reusable state rather than placing everything in a monolithic character. Mission zones are configurable actors in the world. The HUD reads state and does not maintain independent copies of the mission counters.

| Unreal concept | Application in this project |
| --- | --- |
| `AActor` | World objects, mission zones, short-lived presentation effects |
| `ACharacter` | Player and creature actors; movement, mesh and capsule support |
| `APlayerController` | Player input coordination, menus and level travel |
| `AGameModeBase` | World-specific rules and pawn lifecycle |
| `UActorComponent` | Shared health and inventory state |
| `USaveGame` | Persistent mission progress and preferences |
| Dynamic multicast delegates | State changes notify UI, character and mission listeners |
| `FTimerManager` | Repeated simulation updates and delayed transitions |
| Blueprint reflection | Editable defaults, event hooks and asset references exposed from C++ |

### 2.3 Class hierarchy

```mermaid
classDiagram
    ACharacter <|-- Aproject_1_TLOUCharacter
    ACharacter <|-- AProject2090Infected
    APlayerController <|-- Aproject_1_TLOUPlayerController
    AGameModeBase <|-- Aproject_1_TLOUGameMode
    AGameModeBase <|-- AProject2090FrontEndMode
    Aproject_1_TLOUGameMode <|-- AProject2090MissionGameMode
    AProject2090MissionGameMode <|-- AProject2090IntroGameMode
    AProject2090IntroGameMode <|-- AProject2090DepthsGameMode
    UActorComponent <|-- UProject2090HealthComponent
    UActorComponent <|-- UProject2090CombatComponent
    USaveGame <|-- UProject2090Progress
    USaveGame <|-- UProject2090PreferenceSave
    AActor <|-- AProject2090MissionZone
    Aproject_1_TLOUCharacter --> UProject2090HealthComponent
    Aproject_1_TLOUCharacter --> UProject2090CombatComponent
    AProject2090Infected --> UProject2090HealthComponent
    AProject2090MissionGameMode --> AProject2090MissionZone
```

The diagram is a conceptual dependency and inheritance view, not a complete UML representation of every member.

The module rules are in [project_1_TLOU.Build.cs](Source/project_1_TLOU/project_1_TLOU.Build.cs). Public dependencies include Core, CoreUObject, Engine, InputCore, EnhancedInput, AIModule, StateTreeModule, GameplayStateTreeModule, UMG and Slate. Private dependencies include NavigationSystem, PhysicsCore, AnimationCore and SlateCore. Editor builds add UnrealEd, AnimGraph, MeshDescription, StaticMeshDescription and AudioEditor. A game target and editor target are defined separately. StateTree dependencies and template AI files exist, but the campaign's creature logic is implemented in its own C++ actor; do not infer that every AI uses StateTree.

## 3. Game startup and menu flow

**Primary files:** [DefaultEngine.ini](Config/DefaultEngine.ini), [PlayerController.h](Source/project_1_TLOU/project_1_TLOUPlayerController.h), [PlayerController.cpp](Source/project_1_TLOU/project_1_TLOUPlayerController.cpp), [Project2090Route.h](Source/project_1_TLOU/Project2090Route.h).

`DefaultEngine.ini` sets both the game and editor startup map to `/Game/Project2090/Generated/Lvl_2090_MainMenu`. The front-end mode is `AProject2090FrontEndMode`. The player controller implements `ChooseMenuAction`, `SetProjectMenu`, `ShowIntroduction`, `ShowChapterResult` and `ToggleProjectPause`.

New Game first validates the required route packages. When present, `UGameplayStatics::OpenLevel` opens the route with the `Campaign2090` option. Continue checks the persistent progress object and travels to its map with `Campaign2090?Resume2090`. Missing production assets lead to the content-error path, not an automatic switch to the preview.

```mermaid
flowchart TD
    Start([Game startup]) --> Main[Main menu]
    Main --> New[New Game]
    Main --> Continue[Continue saved campaign]
    Main --> Settings[Settings]
    Settings --> Main
    New --> Check{Required content available?}
    Continue --> Check
    Check -->|No| Error[Content error]
    Check -->|Yes| City[01 The Forgotten City]
    Check -->|Valid later checkpoint| Depths[02 Beneath the Surface]
    City --> Descent[Descent / metro screen]
    Descent --> Depths
    Depths --> Hall[03 The Last Signal]
    Hall --> Ending[Ending]
    Ending --> Main
```

The same Depths map hosts chapters 02 and 03. `AProject2090IntroGameMode::IsFinalChapter()` tests whether the mode is Depths and at least four objectives have been completed. `ChapterName()` returns the appropriate heading. The lift objective triggers a new briefing without requiring another map.

### Production and preview

`Project2090Route.h` stores the route names and checks required packages. The original city path is `/Game/Project2090/Generated/Lvl_01_AbandonedCity_Playable`; the tracked preview is `Lvl_2090_Intro`. `IsPreview()` recognizes `Project2090UseIntroPreview` only outside Shipping; Shipping always returns false for the preview flag. This distinction matters because the original city and Quantum mesh are absent from the GitHub archive.

## 4. Player character, input and movement

**Primary files:** [Character.h](Source/project_1_TLOU/project_1_TLOUCharacter.h), [Character.cpp](Source/project_1_TLOU/project_1_TLOUCharacter.cpp), [DefaultInput.ini](Config/DefaultInput.ini).

`Aproject_1_TLOUCharacter` extends `ACharacter`. It combines the native movement component with a camera spring arm, follow camera, health component, inventory component and presentation meshes. Unreal handles collision and walking/falling movement; project code supplies requests and mode-specific rules.

### 4.1 Input routing

`SetupPlayerInputComponent()` binds the original template actions for movement, look and jump. `BindProjectInput()` creates an additional `UInputMappingContext`, registers it at priority 1, and binds project-specific actions. Held actions are bound on Started, Completed and Canceled, preventing a canceled input from leaving a held request active. `RemoveProjectInputContext()` removes the project context on lifecycle transitions.

| Input | Handler or responsibility |
| --- | --- |
| Movement axes | `Move()` → `DoMove()` |
| Look axes | `Look()` → `DoLook()` |
| Jump | Template character jump and stop-jump actions |
| Shift | `SetSprintRequested()` |
| Ctrl | `SetCrouchRequested()` |
| Right mouse | `SetAimRequested()` camera mode |
| Left mouse | `SetPrimaryRequested()` fictional primary action |
| R and 1–3 | Inventory reload and selection requests |
| E | Controller `InteractWithObjective()` |
| Escape / Tab | Controller `ToggleProjectPause()` |
| Enter | `Project2090Restart()` when mission state permits |

### 4.2 Camera-relative movement

`DoMove()` reads the controller's rotation, retains yaw but discards pitch and roll, then obtains the forward and right unit axes from a rotation matrix. It passes each axis and its input value to `AddMovementInput`. Thus movement direction follows the horizontal camera orientation, not the world's fixed X/Y directions.

`DoLook()` scales yaw and pitch input with `Project2090Settings::LookSensitivity()`, keeping sensitivity a preference rather than hard-coding it into the input assets.

```mermaid
flowchart LR
    Keys[Input axes] --> EI[Enhanced Input]
    EI --> Move[Move / Look]
    Move --> Rotate[Controller yaw basis]
    Rotate --> CM[CharacterMovementComponent]
    EI --> Req[Held movement requests]
    Req --> Rules[RefreshMovementSettings]
    Rules --> CM
```

### 4.3 Movement-state coordination

`RefreshMovementSettings()` is the shared decision point. It permits sprint only when requested, on the ground, not aiming, not crouching and not requesting crouch. It chooses normal or aiming movement speed and then applies sprint if eligible. This avoids conflicting movement modes competing independently. `OnMovementModeChanged`, `OnStartCrouch` and `OnEndCrouch` refresh state when the engine changes the character's actual movement mode. Crouch uses the engine's `Crouch()` / `UnCrouch()` calls, not a purely cosmetic camera adjustment. Living-state checks prevent movement requests from acting on a depleted character.

## 5. Camera, character presentation and animation

### 5.1 Camera interpolation

In `Character.cpp::Tick()`, an aim blend moves toward zero or one using `FMath::FInterpTo`. The code uses `FMath::Lerp` between normal and selected camera distances, shoulder offsets and fields of view. This produces a smooth transition instead of snapping the camera. A temporary camera-feedback term decays toward zero and is multiplied by the user's camera-feedback preference. The code bounds the final FOV.

The math is interpolation between two presentation states; it is not a physical equipment simulation. The movement component also changes character orientation behavior during the selected camera mode.

### 5.2 Character mesh and pose driver

`ApplyProtagonistVisual()` resolves the optional production Quantum skeletal mesh. The template mesh continues to drive the animation pose, while `ProtagonistVisual` follows it through a leader-pose relationship. Production startup validates visibility and the leader-pose binding. Keeping the pose driver separate from the visible mesh permits an appearance change without rewriting the complete input and movement system.

The archived preview can use the template character. The licensed Quantum mesh is not included in GitHub. Consequently the archive cannot independently reproduce the exact production character.

### 5.3 Crouch and equipment presentation

[Project2090EquipmentAnimation.cpp](Source/project_1_TLOU/Project2090EquipmentAnimation.cpp) defines an animation instance proxy. In `PreUpdate`, it samples the player's current state and smoothly blends crouch, movement and equipment presentation parameters. The pose processing combines authored crouch clips when available with a procedural fallback. It uses pose/bone transformations and a limb solver for presentation continuity. `Character.cpp::UpdateCrouchVisual()` also handles the fallback when the expected post-process animation instance is absent.

```mermaid
flowchart TD
    State[Character state] --> Proxy[Animation proxy PreUpdate]
    Base[Template animation graph] --> Pose[Base pose]
    Proxy --> Blend[Blend weights and presentation state]
    Clips[Optional authored crouch clips] --> Blend
    Pose --> Final[Post-process pose]
    Blend --> Final
    Final --> Driver[Template skeletal mesh]
    Driver --> Visible[Visible protagonist]
    Final --> Prop[Attached equipment presentation]
```

`RefreshEquipmentProp()` updates the visible mesh when the inventory selection changes. The presentation data includes mesh, attachment socket and adjustable appearance transforms. The development record notes a short pose gesture for selection, three original meshes, and checks for finite bounds and attachment. Natural movement, hand contact and final animation quality still required manual review.

## 6. Reusable gameplay components and inventory

### 6.1 Health and shield state

Files: [Project2090HealthComponent.h](Source/project_1_TLOU/Project2090HealthComponent.h) and [Project2090HealthComponent.cpp](Source/project_1_TLOU/Project2090HealthComponent.cpp).

`UProject2090HealthComponent` is an actor component shared by actors. `ConfigureVitals()` validates its numerical defaults before BeginPlay. At BeginPlay, it initializes current counters and subscribes to the owning actor's Unreal damage event. Invalid, non-finite or non-positive inputs are rejected. State changes are bounded to configured ranges, and shield and health changes are processed consistently. `Heal()` uses the same bounded health path. The component broadcasts notifications rather than directly managing menus or mission respawn.

| Delegate | Responsibility |
| --- | --- |
| `OnHealthChanged` | Notify observers of current health and change |
| `OnShieldChanged` | Notify observers of shield changes |
| `OnDamageReceived` | Notify listeners of the abstract game-state event |
| `OnHealthDepleted` | Trigger the owning actor or mission's defeat handling |

This is a reusable software counter model, not a real-world injury model. It allows the HUD, player character, creature actor and GameMode to observe the same source of truth.

### 6.2 Inventory and fictional action state

Files: [Project2090CombatComponent.h](Source/project_1_TLOU/Project2090CombatComponent.h), [Project2090CombatComponent.cpp](Source/project_1_TLOU/Project2090CombatComponent.cpp).

The component has a settings structure for each fictional inventory class, per-slot loaded and reserve counters, selected-slot state, reload lifecycle and temporary feedback. `Character.cpp` forwards input requests rather than duplicating that state. The component initializes counters in BeginPlay and cleans up timers in EndPlay. The three slots have distinct visual identities in the final presentation:

| Name | Original art identity | Asset |
| --- | --- | --- |
| Vesper | Teal split silhouette | `SM_2090_Vesper.uasset` |
| Cinder | Amber hexagonal design | `SM_2090_Cinder.uasset` |
| Halo | Compact ivory/cobalt design | `SM_2090_Halo.uasset` |

These are fictional stylized equipment designs, not functional weapon designs. The shared finish is `M_2090FieldFinish.uasset`.

| Source function | Software responsibility |
| --- | --- |
| `SelectWeapon`, `GetAmmo` | Select and expose inventory state |
| `StartPrimaryAction`, `StopPrimaryAction` | Manage the fictional input-request lifecycle |
| `StartReload`, `FinishReload`, `CancelReload` | Manage the counter-refresh state and its cancellation |
| `StopActions`, `EndPlay` | Release outstanding game actions and timers |
| `HasImpactFeedback` | Supply temporary HUD feedback |
| `OnWeaponStateChanged`, `OnPrimaryAction` | Notify character and presentation listeners |

The HUD queries this component. The selected prop and animation are separate presentation layers, so swapping a mesh does not redefine the gameplay state.

```mermaid
flowchart LR
    Input[Player input] --> Character[Character request handlers]
    Character --> Component[Inventory component]
    Component --> Data[Per-slot counters and selected state]
    Component --> Events[State-change delegates]
    Events --> Visual[Equipment presentation]
    Data --> HUD[HUD inventory]
```

### 6.3 Abstract effects and development fixtures

[Project2090ImpactEffect.cpp](Source/project_1_TLOU/Project2090ImpactEffect.cpp) owns temporary stylized effects, dynamic material and instanced presentation particles. Its BeginPlay/Tick/UpdateVisuals lifecycle animates and removes transient feedback. [Project2090GenerateEffectsCommandlet.cpp](Source/project_1_TLOU/Project2090GenerateEffectsCommandlet.cpp) generates the shared distortion material. `Project2090TestTarget.cpp/.h` defines a development fixture for controlled component verification. These visual effects are intentionally separate from persistent state and map geometry.

## 7. Infected AI and appearance

Files: [Project2090Infected.h](Source/project_1_TLOU/Project2090Infected.h), [Project2090Infected.cpp](Source/project_1_TLOU/Project2090Infected.cpp), [Project2090InfectedAppearance.cpp](Source/project_1_TLOU/Project2090InfectedAppearance.cpp), [Project2090EquipmentAnimation.cpp](Source/project_1_TLOU/Project2090EquipmentAnimation.cpp).

### 7.1 Stage data and state architecture

The creature actor extends `ACharacter`, uses its own health component and declares `EProject2090InfectionStage`, `EProject2090InfectedState` and a configurable stage-settings structure. Each stage has a distinct fictional gameplay identity and art/audio treatment. The original design described the first as agile, the second as intermediate, and the third as heavily shielded and slow. The first two can enter a temporary cloak state; the third cannot. The cloak is an invented visual mechanic and should not be interpreted as real-world concealment.

The six declared states are `Idle`, `Wander`, `Chase`, `CloseInteraction`, `HitReaction` and `Defeated`. The `Think()` function coordinates state updates through the AI controller. `ChangeState()` centralizes transitions; specialized functions update wandering, chasing and interaction presentation. The navigation system supplies traversable movement. The source contains separate reaction and animation logic, and the defeated delegate allows a mission zone to observe encounter completion without polling unrelated world actors.

```mermaid
stateDiagram-v2
    [*] --> Idle
    Idle --> Wander
    Wander --> Idle
    Idle --> Chase
    Wander --> Chase
    Chase --> Idle
    Chase --> CloseInteraction
    CloseInteraction --> Chase
    Chase --> HitReaction
    HitReaction --> Idle
    HitReaction --> Chase
    Chase --> Defeated
    CloseInteraction --> Defeated
    HitReaction --> Defeated
```

This is a simplified conceptual state diagram, not an exhaustive list of every condition or allowed transition. Navigation, reaction and cloak have additional guards in the source. `Defeated` is a game-state lifecycle endpoint.

### 7.2 Visual and audio representation

`TryBecomeInvisible()` and `SetInvisible()` own the temporary fictional cloak state, while `UpdateInvisibilityVisual()` owns its visual transition. A dynamic distortion material and an attached looping sound provide the visual/audio treatment. The `OnInvisibilityChanged` hook makes the transition observable. The state is intentionally distinct from the underlying actor lifecycle.

`Project2090InfectedAppearance.cpp::ConfigureAppearanceDefaults`, `ApplyStageAppearance` and `SetBodyVisible` create and control the stage-specific presentation. The archived assets include `M_InfectedOrganic.uasset`, `SM_InfectedCarapace.uasset`, and `SM_InfectedNodule.uasset`. These are procedural game-art assets; their final artistic quality was not independently verified here. Creature footsteps and ambience use the shared audio helpers. The common animation proxy provides compatible pose blending.

The campaign actor is separate from the template `Variant_Combat/AI` files. The presence of the template code does not prove that it runs as part of the Project-2090 story.

## 8. Mission system and full campaign

Files: [Project2090Mission.h](Source/project_1_TLOU/Project2090Mission.h), [Project2090Mission.cpp](Source/project_1_TLOU/Project2090Mission.cpp), [Project2090IntroSetup.cpp](Source/project_1_TLOU/Project2090IntroSetup.cpp), [Project2090BuildDepthsCommandlet.cpp](Source/project_1_TLOU/Project2090BuildDepthsCommandlet.cpp).

### 8.1 Data model

Each `AProject2090MissionZone` is an actor with a unique `ObjectiveId`, numeric `Order`, display text, objective type, optional checkpoint, trigger box and label. The mission's `StartPlay()` collects zone actors, rejects missing or repeated IDs, sorts by order (with lexical ID as tie-break), and establishes the sequence. For production, it validates the expected visible protagonist and the expected number of zones.

`CompletedObjectives` is the index of the next active objective. `GetCurrentObjective()` returns it only while the mission is active and the index is valid. This is why walking into a future objective zone cannot skip the current task.

| Objective type | Meaning |
| --- | --- |
| `ReachZone` | Complete when the player enters the current objective volume |
| `Interact` | Complete when the active zone accepts contextual interaction |
| `ClearEncounter` | Complete when the zone's configured fictional encounter resolves |

### 8.2 Completion lifecycle

`CompleteObjective(ObjectiveId)` rejects a mismatch with the active objective or an outstanding restart. When accepted, it increments progress, plays appropriate feedback, updates checkpoint information when marked, and either advances to the next task or enters the victory state. The function calls `OnRouteAdvanced` so derived campaign modes can add behavior without replacing the base mission algorithm.

```mermaid
flowchart TD
    A[Collect unique mission zones] --> B[Sort by order]
    B --> C[GetCurrentObjective]
    C --> D{Active objective condition met?}
    D -->|No| C
    D -->|Yes| E[CompleteObjective]
    E --> F{Checkpoint marked?}
    F -->|Yes| G[Update checkpoint and save]
    F -->|No| H[Update observers]
    G --> H
    H --> I{All objectives completed?}
    I -->|No| J[Check next active overlap on next tick]
    J --> C
    I -->|Yes| K[Chapter result]
```

An important edge case is handled by `CheckActiveOverlap()`: if the player is already inside the next objective volume when that objective becomes active, a new overlap-begin event may not occur. Scheduling a check on the next tick prevents that progression deadlock. `TryInteract()` checks the current zone before calling completion. The game mode owns the sequence; zones own their local completion signals.

### 8.3 Twelve-objective campaign

| Chapter | Objective ID | Player-facing task |
| --- | --- | --- |
| 01 — The Forgotten City | `IntroCheckpoint` | Reach the first checkpoint |
| 01 | `IntroDiscovery` | Find the emergency communication point |
| 01 | `IntroRelay` | Activate the emergency relay |
| 01 | `IntroEncounter` | Clear the infected encounter |
| 01 | `IntroEvacuation` | Reach the evacuation point |
| 02 — Beneath the Surface | `DepthMask` | Collect the mist mask |
| 02 | `DepthPower` | Restore power in the maintenance bay |
| 02 | `DepthPlatform` | Clear the platform |
| 02 | `DepthLift` | Restart the lift and replace the filter |
| 03 — The Last Signal | `DepthArchive` | Recover the research log |
| 03 | `DepthHall` | Clear the signal hall |
| 03 | `DepthSignal` | Transmit the research log |

The first five are created or configured by the Intro layout. The other seven are defined in the Depths commandlet. The city victory opens the descent screen; continuing loads Depths. Completing the lift changes the chapter heading and opens the third-chapter briefing. Finishing the final task invokes the ending and marks saved progress as completed.

```mermaid
flowchart LR
    City[Chapter 01: 5 objectives] --> Metro[Metro transition]
    Metro --> Depths[Chapter 02: 4 objectives]
    Depths --> Lift[Lift and chapter briefing]
    Lift --> Hall[Chapter 03: 3 objectives]
    Hall --> End[Ending]
```

## 9. Contamination and environmental mechanics

The fictional exposure system lives in [Project2090Campaign.cpp](Source/project_1_TLOU/Project2090Campaign.cpp), within `AProject2090DepthsGameMode`. `StartPlay()` schedules `UpdateMist()` as a recurring simulation timer. `IsInMist()` identifies the configured game-map regions. The meter is bounded from 0 to 100. It increases in mist, decreases in clean areas and changes behavior after completing the mask objective. At the upper bound the game applies an abstract health consequence. Checkpoints in the later map clear exposure and restore player health; `OnRouteRestored` clears the meter on retry.

```mermaid
flowchart TD
    Tick[Periodic game timer] --> Active{Mission active?}
    Active -->|No| Wait[Wait for next tick]
    Active -->|Yes| Mist{Inside fictional mist?}
    Mist -->|Yes| Increase[Increase exposure]
    Mist -->|No| Recover[Reduce exposure]
    Increase --> Bound[Clamp meter to valid range]
    Recover --> Bound
    Bound --> HUD[Display exposure]
    Checkpoint[Checkpoint or retry] --> Clear[Reset exposure]
```

This mechanism is a game-specific resource pressure system. It is not a model of real contamination or protective equipment. The HUD reads the meter directly from Depths GameMode. The stage also uses underground ambience and the lift event for the chapter transition.

## 10. Checkpoint, retry and persistence

Files: [Project2090Campaign.cpp](Source/project_1_TLOU/Project2090Campaign.cpp), [Project2090Mission.cpp](Source/project_1_TLOU/Project2090Mission.cpp), [Project2090Mission.h](Source/project_1_TLOU/Project2090Mission.h).

### 10.1 Save schema

`UProject2090Progress` derives from `USaveGame` and contains `Version`, `Map`, `Checkpoint` and `bFinished`. It is deliberately compact: it records a route checkpoint, not a full serialized snapshot of the world.

| Slot | Purpose |
| --- | --- |
| `Project2090Route_v1` | Production campaign progress |
| `Project2090Preview_v1` | Development preview progress |
| `Project2090Settings_v1` | Production preferences |
| `Project2090PreviewSettings_v1` | Preview preferences |

`WriteProgress()` executes only when `bCampaignSave` is true. Ordinary editor fixtures do not overwrite campaign saves. `Read()` rejects missing, invalid-version, completed and unsupported-map saves, and verifies the referenced map exists. This prevents an older preview save from being treated as the real production city. `RestoreProgress()` searches the active map's objective array for a matching marked checkpoint and falls back to the chapter entrance if the checkpoint is stale.

### 10.2 Retry sequence

```mermaid
sequenceDiagram
    participant P as PlayerController
    participant M as MissionGameMode
    participant Z as Mission zones
    participant W as Unreal world
    participant H as HUD
    P->>M: RequestRestart
    M->>M: Restore checkpoint progress
    M->>Z: Reset zones to saved completion state
    M->>W: Unpossess and replace previous pawn
    M->>W: RestartPlayerAtTransform
    W-->>P: Possess replacement pawn
    M->>H: OnMissionUpdated
    M->>M: CheckActiveOverlap next tick
```

`RestartFromCheckpoint()` restores the saved objective index, calls the derived restoration hook, resets each zone, replaces the previous pawn, and spawns at the checkpoint transform or starting transform. It falls back to the engine's normal restart if the requested spawn fails. It re-enables movement and returns the mission to Active. This reinitializes player components through their lifecycle; the save format does not promise to preserve every inventory counter or dynamic actor exactly.

The game uses separate settings persistence so a retry or a fresh campaign does not need to reset user preferences. Historical automation explicitly checked disk writes and restart behavior; see section 16.

## 11. HUD, menus and settings

### 11.1 HUD

[AProject2090HUD](Source/project_1_TLOU/Project2090HUD.cpp) is selected by [project_1_TLOUGameMode.cpp](Source/project_1_TLOU/project_1_TLOUGameMode.cpp). `DrawHUD()` verifies Canvas size and suppresses gameplay HUD when a project menu is open. It reads the current mission, objective, player, health and inventory components. It draws chapter information, objective text, waypoint/direction, vitals, exposure, inventory slots and temporary interaction feedback.

```mermaid
flowchart LR
    Mission[MissionGameMode] --> Task[Objective and chapter]
    Pawn[Character] --> Vitals[Health and inventory]
    Depths[DepthsGameMode] --> Exposure[Exposure]
    Task --> Canvas[Canvas DrawHUD]
    Vitals --> Canvas
    Exposure --> Canvas
    Controller[Menu state] --> Canvas
```

The HUD is a presentation layer: it should not become a second owner of mission or inventory state. Its resolution-dependent rendering is implemented in the same C++ source. The implementation record describes a font rendering issue corrected by using a UFont-backed display.

### 11.2 Front-end UI and preferences

The player controller creates Slate menu widgets and manages input/menu transitions. The final presentation uses an original layered skyline and relay illustration on the main menu and initial briefing, with translucent treatment on other screens. Pause, settings, chapter introduction, descent, ending and content-error states are handled in the controller rather than through separate independent gameplay maps for each screen.

[Project2090Settings.h](Source/project_1_TLOU/Project2090Settings.h) defines six custom preferences: master volume, environment volume, gameplay volume, look sensitivity, camera feedback and subtitles. [Project2090Settings.cpp](Source/project_1_TLOU/Project2090Settings.cpp) builds Slate controls, reads/writes a separate preference save and applies audio preferences. It also uses Unreal `UGameUserSettings` for display resolution and overall scalability. The saved preference object is distinct from mission progress and engine graphics settings.

## 12. Audio system

Primary files: [Project2090Audio.h](Source/project_1_TLOU/Project2090Audio.h), [Project2090Audio.cpp](Source/project_1_TLOU/Project2090Audio.cpp), [Project2090ImportAudioCommandlet.cpp](Source/project_1_TLOU/Project2090ImportAudioCommandlet.cpp), [generate_project2090_audio.py](Scripts/generate_project2090_audio.py).

### 12.1 Resolution and variation

`Project2090Audio::Sound()` looks for an optional recorded cue under `/Game/Project2090/Audio/Recorded/`, then looks under the base audio directory, then resolves an optional fallback. `FProject2090AudioVariants::Load()` accepts a direct Blueprint override; otherwise it attempts numbered recorded takes, with a single fallback if none are present. `Next()` avoids immediate repetition when multiple takes exist. A single take remains valid when alternatives are unavailable.

```mermaid
flowchart TD
    Event[Gameplay or UI event] --> Resolve[Resolve cue or variants]
    Resolve --> Override{Explicit override?}
    Override -->|Yes| Selected[Selected cue]
    Override -->|No| Recorded{Recorded asset available?}
    Recorded -->|Yes| Selected
    Recorded -->|No| Fallback[Archived synthesized cue or fallback]
    Fallback --> Selected
    Selected --> Gain[Apply playback gain / preference]
    Gain --> Output[Spatial or 2D playback]
```

`At()` plays sound at a world location; `UI()` plays non-spatial UI sounds and can preserve a cue through travel. Environment and gameplay gains are distinct. The fallback synthesized cues are deliberately trimmed, while authored replacements are not given the same placeholder trim.

### 12.2 Where audio is used

| Event category | Source | Representative archived assets |
| --- | --- | --- |
| Player movement | `Character.cpp::UpdateFootsteps`, landing callbacks | `Step_Walk`, `Step_Sprint`, `Step_Crouch`, `Step_Land` |
| Creature presentation | `Project2090Infected.cpp` | `Creature1_Step`, `Creature2_Step`, `Creature3_Presence`, cloak cues |
| Ambient world | `Project2090Mission.cpp::StartPlay`, creak scheduler | `Bed_City`, `Bed_Underground`, `World_CreakA/B` |
| Gameplay feedback | Component and effect lifecycle | `FX_Action`, `FX_Impact`, `FX_Reload` |
| UI and progress | Controller and mission mode | `UI_Menu`, `UI_Checkpoint`, `UI_Objective`, `UI_MissionComplete` |

The Content/Project2090/Audio directory also includes `SA_` attenuation assets and `SC_` assets for playback grouping/voice limits. The asset filenames were inventoried; binary properties were not independently opened in Unreal for this review. The project supports recorded replacements, but the final recorded natural-sound library and actual audible playback were not established. Historical mixer tests and a silent-output fallback do not establish listening quality.

## 13. Maps, navigation and environment art

### 13.1 Map inventory

| Map | Role | In archive? |
| --- | --- | --- |
| `Lvl_2090_MainMenu` | Front-end | Yes |
| `Lvl_01_AbandonedCity_Playable` | Original production city | No |
| `Lvl_2090_Intro` | Short development preview | Yes |
| `Lvl_2090_Depths` | Underground and signal hall | Yes |
| `Lvl_2090_TestMission` | Development mission fixture | Yes |
| `Lvl_ThirdPerson` | Original template | Yes |
| `Lvl_Combat` | Separate combat template | Yes |
| `Lvl_Platforming` | Separate platforming template | Yes |
| `Lvl_SideScrolling` | Separate side-scrolling template | Yes |

### 13.2 Navigation and scene dressing

[Project2090IntroSetup.cpp](Source/project_1_TLOU/Project2090IntroSetup.cpp) defines `AProject2090IntroLayout` and the editor intro generator. It has named route anchors and editor actions `InstallCityMission` and `ValidateCityNavigation`. The production city was integrated with its existing world and navigation; the generated Intro is a separate fixture. The historical record reports seven connected city landmarks verified. That original city asset, its local daylight sublevel and overgrowth graph were not included in the archive.

[Project2090BuildDepthsCommandlet.cpp](Source/project_1_TLOU/Project2090BuildDepthsCommandlet.cpp) generates a connected underground/hall scene, places the objective actors and checks navigation. The source reports validation of seven objectives, three checkpoints and four encounter spawns. [Project2090Scenery.cpp](Source/project_1_TLOU/Project2090Scenery.cpp) batches world dressing using reusable primitive helpers and instanced geometry. [Project2090DepthsArt.cpp](Source/project_1_TLOU/Project2090DepthsArt.cpp) implements Depths-specific dressing. Runtime decoration is separate from the core route actor and progression state.

The scene generation and navigation tooling reuse Unreal's existing systems rather than treating every decorative object as an individually updated gameplay actor. The intended environmental realism was not fully achieved, especially in the generated underground and hall. No visual review of the deleted production build was performed for this document.

## 14. Editor generators and asset pipeline

Editor commandlets create or validate content through Unreal's own asset tooling; `.uasset` and `.umap` are binary Unreal packages, not editable text documents. The repository stores versioned binary content through Git LFS.

```mermaid
flowchart LR
    Inputs[Project-owned source and generator inputs] --> Editor[Unreal Editor commandlets]
    Editor --> Assets[Unreal assets and maps]
    Assets --> Verify[Validation and source control]
    Verify --> Cook[Cook for target platform]
    Cook --> Package[Packaged game]
```

| Generator (under Source/project_1_TLOU) | Responsibility |
| --- | --- |
| `Project2090BuildPropsCommandlet.cpp/.h` | Generate original fictional prop meshes and finish, validate mesh bounds, preserve existing packages by default |
| `Project2090BuildInfectedCommandlet.cpp/.h` | Generate first-party creature appearance packages |
| `Project2090GenerateEffectsCommandlet.cpp/.h` | Generate abstract distortion material |
| `Project2090BuildDepthsCommandlet.cpp/.h` | Generate connected Depths level and validate its route |
| `Project2090BuildMissionCommandlet.cpp/.h` | Generate isolated mission fixture |
| `Project2090IntroSetup.cpp/.h` | Intro map generator, city layout and validation |
| `Project2090ImportAudioCommandlet.cpp/.h` | Import generated audio into Unreal packages |
| `Scripts/generate_project2090_audio.py` | Produce synthesized audio input files for the import workflow |
| `Scripts/setup_atmosphere.py` | Editor atmosphere setup workflow |

The historical record explains a mesh bounds problem corrected by fully loading existing revisions before explicit regeneration, using the complete mesh builder and validating bounds. This is a useful example of why editor asset generation requires reload checks, not just successful file creation.

## 15. Build, cook, configuration and packaging

### 15.1 Configuration reference

| File | Function |
| --- | --- |
| [DefaultEngine.ini](Config/DefaultEngine.ini) | Default maps, renderer, target RHI and engine defaults; DX12/SM6, Lumen, virtual shadows and related renderer settings |
| [DefaultGame.ini](Config/DefaultGame.ini) | Project settings, production map cooking list, always-cook audio directory |
| [DefaultScalability.ini](Config/DefaultScalability.ini) | Graphics quality and memory-budget settings |
| [DefaultGameUserSettings.ini](Config/DefaultGameUserSettings.ini) | Initial graphics/user defaults |
| [DefaultInput.ini](Config/DefaultInput.ini) | Input settings |
| [DefaultEditor.ini](Config/DefaultEditor.ini) | Editor configuration |
| [DefaultEditorPerProjectUserSettings.ini](Config/DefaultEditorPerProjectUserSettings.ini) | Per-project editor defaults |

[project_1_TLOU.cpp](Source/project_1_TLOU/project_1_TLOU.cpp) registers a cook delegate in editor builds and selects runtime-loaded generated assets. In production it includes the required protagonist and excludes preview and test mission maps. This is important because runtime-loaded packages may not otherwise be discovered by a simple map-reference traversal.

### 15.2 Build tools

[Scripts/Verify2090.ps1](Scripts/Verify2090.ps1) stages an allowlisted first-party checkout in an isolated directory, builds the editor target, generates content, runs tests and can package a **Development preview**. It checks for unexpanded LFS pointers and refuses paths that would include the excluded production city. Its current packaging guard does not permit a Shipping preview.

[Scripts/Production2090.ps1](Scripts/Production2090.ps1) verifies that required original assets exist, runs the Unreal build/cook/stage/package/archive process and checks the resulting manifest. The current script requires both the original city and Quantum character, and checks that preview or test maps are not present in production packaging. Its package check verifies the manifest rather than merely checking that an executable exists.

```mermaid
flowchart TD
    Source[Checkout and materialized Git LFS objects] --> Dependencies{Required dependencies installed?}
    Dependencies -->|No| Stop[Report missing packages]
    Dependencies -->|Yes| Build[Compile target]
    Build --> Cook[Cook target content]
    Cook --> Stage[Stage runtime files]
    Stage --> Package[Package and archive]
    Package --> Manifest[Check content manifest]
    Manifest --> Test[Launch and verify]
    Test --> Release[Distribution-ready candidate]
```

This describes the intended production pipeline. It is not evidence that a release exists today. The previous local executable, manifests and logs were deleted; no release or Actions artifact was found in the public repository at the source review.

## 16. Testing and performance evidence

### 16.1 Automated tests

The automation source lives in [Source/project_1_TLOU/Tests](Source/project_1_TLOU/Tests). A test name or source assertion establishes intended coverage; it does not by itself prove a test passed on the current checkout. The historical implementation record supplies the reported previous results.

| Test file | Coverage |
| --- | --- |
| [Project2090GameplayTest.cpp](Source/project_1_TLOU/Tests/Project2090GameplayTest.cpp) | Third-person movement, component state, HUD, inventory and presentation |
| [Project2090InfectedTest.cpp](Source/project_1_TLOU/Tests/Project2090InfectedTest.cpp) | Creature stages, appearance, navigation and fictional state responses |
| [Project2090MissionTest.cpp](Source/project_1_TLOU/Tests/Project2090MissionTest.cpp) | Ordered objectives, baked navigation, checkpoint/retry and state progression |
| [Project2090IntroTest.cpp](Source/project_1_TLOU/Tests/Project2090IntroTest.cpp) | Front-end, introduction, preferences and production resume |
| [Project2090CampaignTest.cpp](Source/project_1_TLOU/Tests/Project2090CampaignTest.cpp) | Seven later objectives, checkpoint saves, exposure, retry and ending |
| [Project2090AudioTest.cpp](Source/project_1_TLOU/Tests/Project2090AudioTest.cpp) | Cue fallback, variation, spatial and UI audio integration |
| [Project2090ProductionTest.cpp](Source/project_1_TLOU/Tests/Project2090ProductionTest.cpp) | Production route, character and prop bindings, landmarks, retry and travel |
| [Project2090RenderSample.h](Source/project_1_TLOU/Tests/Project2090RenderSample.h) | Short rendered performance sampling helper |

Example test names include `Project2090.Gameplay.ThirdPersonSmoke`, `Project2090.Gameplay.MissionSmoke`, `Project2090.Campaign.Depths`, `Project2090.Audio.Variants`, `Project2090.Production.Resume` and `Project2090.Production.Route`.

A particularly important test checks that a future objective cannot be completed early. Others check that a saved checkpoint survives restart, that the preview save cannot open as production, that the later chapter's mask checkpoint survives retry, and that optional recorded audio does not break fallback playback. These are software invariants rather than subjective quality ratings.

### 16.2 Historical performance samples

The final implementation record reports approximately five-second editor game samples at 1920×1080, High, 87% internal resolution scale:

| Area | Reported average FPS |
| --- | ---: |
| Original city street | 48.3 |
| Tunnel | 115.7 |
| Signal hall | 116.0 |

```text
Historical editor samples (each block ≈ 5 FPS)
City         ██████████               48.3
Tunnel       ███████████████████████ 115.7
Signal hall  ███████████████████████ 116.0
```

These are not new benchmarks and not sustained Shipping playthrough data. Packaging was active during later samples, and the city remained below the target. The historical record says the final Win64 Shipping build cooked with zero warnings/errors and passed startup/shutdown. Campaign automation ran using editor game executables, simulated inputs and programmatic positioning. It did not establish a complete, timed, human-controlled Shipping run with audible audio and natural camera movement.

### 16.3 What remains unverified

- Actual game duration and final balance during a human playthrough.
- Sustained Shipping FPS, frame pacing and hardware compatibility.
- Audible natural audio quality and final recorded replacements.
- Final creature and player animation quality, hand contact and environmental art fidelity.
- Reproducible original city integration from the public archive alone.
- A packaged public release that can be downloaded and played without the engine.

## 17. File-by-file reference

The paired `.h` files declare interfaces, reflected fields and class state; `.cpp` files implement them. Some runtime files deliberately have no matching same-name header because their implementations belong to a class declared in another header. The table covers the principal Project-2090 implementation units, tools and separate template groups; it is not a line-by-line reproduction of every template or binary asset.

| Source unit (relative to Source/project_1_TLOU) | Main role / entry point |
| --- | --- |
| `project_1_TLOU.cpp`, `.h` | Module registration, editor cook delegate, shared module declarations |
| `project_1_TLOU.Build.cs` | Module dependencies and editor-only libraries |
| `project_1_TLOUCharacter.cpp/.h` | Character lifecycle, input context, locomotion, camera, prop presentation, audio and gameplay-component forwarding |
| `project_1_TLOUPlayerController.cpp/.h` | Front-end mode, menu choices, pause, interaction and map travel |
| `project_1_TLOUGameMode.cpp/.h` | Base game mode and project HUD selection |
| `Project2090Route.h` | Production/preview route names and package validation |
| `Project2090HealthComponent.cpp/.h` | Reusable bounded vitals and change delegates |
| `Project2090CombatComponent.cpp/.h` | Fictional inventory/action state, counters and lifecycle |
| `Project2090ImpactEffect.cpp/.h` | Short-lived abstract visual feedback |
| `Project2090TestTarget.cpp/.h` | Development test actor |
| `Project2090Infected.cpp/.h` | Creature lifecycle, stages, state logic, navigation and presentation events |
| `Project2090InfectedAppearance.cpp` | Creature surface, stage adornments and visibility presentation |
| `Project2090EquipmentAnimation.cpp/.h` | Shared post-process animation proxy and pose blending |
| `Project2090Mission.cpp/.h` | Mission mode, zone actors, ordered progress, retry, ambient lifecycle |
| `Project2090Campaign.cpp` | SaveGame persistence, chapter labels, exposure and campaign transitions |
| `Project2090IntroSetup.cpp/.h` | Intro layout, editor generator and navigation validation |
| `Project2090Scenery.cpp/.h` | Runtime scenery and reusable geometry dressing |
| `Project2090DepthsArt.cpp` | Depths-specific dressing |
| `Project2090HUD.cpp/.h` | Canvas gameplay UI |
| `Project2090Settings.cpp/.h` | Preferences, settings UI and persistence |
| `Project2090Audio.cpp/.h` | Sound lookup, variants, playback helpers and preference gain |
| `Project2090BuildDepthsCommandlet.cpp/.h` | Generate and validate later chapters' map |
| `Project2090BuildInfectedCommandlet.cpp/.h` | Generate project-owned creature presentation assets |
| `Project2090BuildMissionCommandlet.cpp/.h` | Generate isolated mission map |
| `Project2090BuildPropsCommandlet.cpp/.h` | Generate project-owned equipment meshes/material |
| `Project2090GenerateEffectsCommandlet.cpp/.h` | Generate shared effect material |
| `Project2090ImportAudioCommandlet.cpp/.h` | Import audio packages |
| `Tests/` | Automated behavior checks and render sampling (section 16) |
| `Variant_Combat/` | Separate template characters, AI, animation, interfaces, gameplay objects and UI |
| `Variant_Platforming/` | Separate template character, controller, mode and dash animation example |
| `Variant_SideScrolling/` | Separate template AI, camera, moving platform, pickup, jump pad and UI examples |

The last three are present in the source tree and have their own content maps. They are not three additional implemented Project-2090 campaign chapters. Their individual source implementations were not audited in depth for this document; they are identified by their archived structure and filenames.

### Reading guide for key source locations

The following links refer to the reviewed baseline and are entry points for the code discussed above. Line numbers may move in later versions.

| Mechanism | Source location |
| --- | --- |
| Character initialization | [Character.cpp, BeginPlay](https://github.com/krishang25272-stack/Project-2090/blob/b9801790e693c90c60faafd6c722912636854034/Source/project_1_TLOU/project_1_TLOUCharacter.cpp#L129) |
| Camera interpolation | [Character.cpp, Tick](https://github.com/krishang25272-stack/Project-2090/blob/b9801790e693c90c60faafd6c722912636854034/Source/project_1_TLOU/project_1_TLOUCharacter.cpp#L258) |
| Movement-state coordination | [Character.cpp, RefreshMovementSettings](https://github.com/krishang25272-stack/Project-2090/blob/b9801790e693c90c60faafd6c722912636854034/Source/project_1_TLOU/project_1_TLOUCharacter.cpp#L381) |
| Runtime input context | [Character.cpp, BindProjectInput](https://github.com/krishang25272-stack/Project-2090/blob/b9801790e693c90c60faafd6c722912636854034/Source/project_1_TLOU/project_1_TLOUCharacter.cpp#L602) |
| Mission zone sorting | [Mission.cpp, StartPlay](https://github.com/krishang25272-stack/Project-2090/blob/b9801790e693c90c60faafd6c722912636854034/Source/project_1_TLOU/Project2090Mission.cpp#L114) |
| Objective advancement | [Mission.cpp, CompleteObjective](https://github.com/krishang25272-stack/Project-2090/blob/b9801790e693c90c60faafd6c722912636854034/Source/project_1_TLOU/Project2090Mission.cpp#L180) |
| Retry and overlap recovery | [Mission.cpp, RestartFromCheckpoint](https://github.com/krishang25272-stack/Project-2090/blob/b9801790e693c90c60faafd6c722912636854034/Source/project_1_TLOU/Project2090Mission.cpp#L255) |
| City objective definitions | [IntroSetup.cpp](https://github.com/krishang25272-stack/Project-2090/blob/b9801790e693c90c60faafd6c722912636854034/Source/project_1_TLOU/Project2090IntroSetup.cpp#L139) |
| Later objective definitions | [BuildDepthsCommandlet.cpp](https://github.com/krishang25272-stack/Project-2090/blob/b9801790e693c90c60faafd6c722912636854034/Source/project_1_TLOU/Project2090BuildDepthsCommandlet.cpp#L179) |
| HUD renderer | [HUD.cpp, DrawHUD](https://github.com/krishang25272-stack/Project-2090/blob/b9801790e693c90c60faafd6c722912636854034/Source/project_1_TLOU/Project2090HUD.cpp#L287) |
| Recorded audio preference | [Audio.cpp, Sound](https://github.com/krishang25272-stack/Project-2090/blob/b9801790e693c90c60faafd6c722912636854034/Source/project_1_TLOU/Project2090Audio.cpp#L40) |

## 18. Limitations, restoration and reading order

### 18.1 What the archive preserves

The repository is a source archive. It includes the C++ implementation, project configuration, scripts, tests, documentation and versioned Unreal content. The earlier archival report recorded 808 Git LFS objects uploaded and verified; this review inspected the current repository tree and text source, not every LFS object's binary contents.

The README explicitly excludes the licensed Downtown West, ProceduralNtr_vol2 and Quantum Character asset payloads, the edited production city, its daylight sublevel and the local PCG overgrowth graph. Reobtaining stock marketplace assets may not reproduce the lost local edits. Obtain assets through authorized sources under their original licenses. The deleted local Shipping package, saves and review screenshots are not a downloadable release in this repository.

The current production route requires the missing assets. The tracked preview route offers a separate development path with less complete presentation; its existing code explicitly restricts preview packaging and routing. A new public playable release would require a compatible build environment, authorized dependencies or a separately approved first-party-only edition, successful packaging and an actual release upload.

### 18.2 Suggested source reading order

1. Project descriptor and Build.cs: understand the engine target and dependencies.
2. Character and PlayerController: follow an input event from player to movement or UI.
3. Route, Mission and Campaign: follow startup, a mission objective, save and chapter travel.
4. Health and inventory components: understand shared state and delegate-based communication.
5. Creature appearance, animation, scenery and audio: understand how presentation is separated from state.
6. HUD and Settings: see how state becomes user-facing feedback and preferences.
7. Commandlets, scripts and configuration: understand content generation and packaging boundaries.
8. Tests and implementation record: compare intended behavior with documented historical verification.

### 18.3 Evidence and interpretation

This document was prepared by inspecting the public repository's C++ source, configuration, tree, test source and the existing [README](README.md), [GAME_DESIGN.md](Docs/GAME_DESIGN.md) and [MASTER_IMPLEMENTATION_PLAN.md](Docs/MASTER_IMPLEMENTATION_PLAN.md). The architecture diagrams are explanatory abstractions of the code, not generated UML from a compiler. Historical performance numbers and build outcomes are attributed to the implementation record, not independently repeated. No new compilation, playthrough, binary asset inspection or current performance test was performed. Original production assets remain absent.

---

**Project-2090 — Technical mechanism and architecture archive.**
