# Project 2090 implementation record

## Character and presentation polish, 15 December 2026

**Current Windows launcher**

`C:\GameDev\project_1_TLOU\Saved\Production-Shipping-20261215-000517\Windows\project_1_TLOU.exe`

Keep the Windows folder together. Open the launcher and choose **New Game** to begin in the original city or **Continue** to use a valid existing checkpoint. The lower-right display shows all three inventory presets. This archive supersedes the 14 December builds. No new imports, downloads or manual assignments are needed here.

Three project-owned fictional designs replace the temporary sphere, cylinder and cube on the existing campaign character. Vesper has a split teal silhouette, Cinder has an amber hexagonal pattern and Halo has a compact ivory shell and a blue arc. The inventory strip shows all three numbered slots, distinct shapes, the active selection and the existing counters. The underlying preset behavior, input bindings, resources, objectives, saves and authored maps remain unchanged.

The main menu now uses an original layered skyline and relay illustration. The first briefing uses the same artwork so travel cannot leave a blurred first frame behind the text. Other story screens and pause use a translucent backdrop. The gameplay display has a chapter heading, distance marker with directional arrows, contextual prompt, segmented health and exposure bars and inventory. Each label is sized for the output resolution.

### Visual changes by file

Source file entries below are relative to Source/project_1_TLOU. All four new Unreal assets live under Content/Project2090/Generated.

| File | Change |
| --- | --- |
| Project2090BuildPropsCommandlet.h and Project2090BuildPropsCommandlet.cpp | Editor generator for the original meshes and finish. Uses the full static mesh build, checks bounds before saving and preserves existing packages by default. |
| M_2090FieldFinish.uasset | Shared material with vertex colour, surface grain, specular variation and luminous accents. |
| SM_2090_Vesper.uasset | Teal double-fin silhouette with worn edges and inset light strips. |
| SM_2090_Cinder.uasset | Wider amber silhouette with a seven-cell pattern. |
| SM_2090_Halo.uasset | Compact ivory and cobalt silhouette with a luminous arc. |
| project_1_TLOUCharacter.cpp | Resolves the three looks on spawn and retry, replacing only missing and template visuals. Artist-supplied mesh overrides retain their own transforms. |
| Project2090EquipmentAnimation.cpp | Blends a short change of pose into the existing hand animation when the active model changes. |
| Project2090HUD.cpp | Draws the three-slot inventory, icons, waypoint, chapter, prompts and status displays. |
| project_1_TLOUPlayerController.cpp | Draws the skyline and restyles the main, pause, settings and chapter menus. |
| project_1_TLOU.cpp | Includes the three meshes and material in production cooking. |
| Tests/Project2090ProductionTest.cpp | Checks mesh identity, visibility, attachment and finite bounds on all three selections, then the first model on retry and metro travel. Optional showcase captures use a temporary portrait camera. |
| Scripts/Production2090.ps1 | Requires the four new packages in both the local checkout and archive manifest. Adds the optional -Showcase test flag. |
| Config/DefaultScalability.ini | Increases High and Epic texture budgets to 1536 and 1792 MiB after a cold city briefing exceeded 1280 MiB by 170 MiB. VRAM limiting stays on. |
| Docs/MASTER_IMPLEMENTATION_PLAN.md | Records delivery, tests and remaining review work. |

To repeat the visual check after source changes, compile the Development Editor target and run `Scripts\Production2090.ps1 TestEditor -Showcase`. It uses a fresh save profile and captures the menu, briefing, normal camera, three temporary portrait views and later areas. No manual mesh assignment is required. The new assets are tracked through Git LFS. The existing city and Quantum dependencies still require the original local installation.

### Verification of the new visuals

- Win64 Shipping built and packaged with zero cook errors and warnings. The log is `Saved/Logs/Production-Shipping-20261215-000517-UAT.log`. The archive manifest includes all four new assets plus Quantum, the original city, menu and Depths. Both preview maps remain development-only. The Shipping launcher opened a responsive game window, wrote GameUserSettings.ini to the isolated `Saved/ProductionBoot-20261215-000943754` profile and exited normally with code 0. Its first launch was slow under concurrent test load. This check covered startup and shutdown. The gameplay tests below ran with the editor game executable.
- Both editor game processes under `Saved/ProductionCheck-20261215-000913404` passed the settings and restart tests. Write.log and Read.log show six preference changes surviving restart and Continue returning to the original city at relay discovery.
- The first fast mesh build produced invalid bounds on reload. The editor generator now fully loads a previous revision before an explicit regeneration, uses the full static mesh builder and checks the result against the source geometry. The first replacement read the previous Halo package with a warning, then wrote all three corrected meshes. Subsequent game launches passed the bounds checks. The generator only targets the new art and leaves existing files alone by default.
- Visual review caught a frozen city background, a transient texture warning during briefing and a Canvas font that measured correctly but drew blank in the HUD. The final artwork, texture budget and UFont-backed text are visible in `Saved/ProductionCheck-20261215-000411486`. Open `Review.html` inside this directory for a local gallery of all eight final captures. It uses the original PNGs under Saved/Screenshots/WindowsEditor. Gallery navigation logic and image paths were checked separately.
- `Saved/Logs/Project2090FieldArtEditor7.log` records the successful Win64 Development Editor build. City.log and Depths.log next to the gallery record two passing game tests. They cover the menu, Quantum, three model switches and return to Vesper, seven connected navigation landmarks, retry, the metro, resources, three later checkpoints, the uplink and ending. The tests reposition the character and complete encounters programmatically. They ran offscreen without sound.
- The final editor game samples at 1920×1080 High, 87% internal scale, averaged 48.3 FPS on the street, 115.7 FPS in the tunnel and 116.0 FPS in the hall. Each is about five seconds long. These are editor measurements. Packaging was active during the later samples. The city remains below the 60 FPS target. A timed Shipping playthrough with sound, input, moving camera, hand contact during locomotion and sustained performance checks remains open.

## Production environment restoration, 14 December 2026

**Use the original workspace for the current campaign.** The older P90 executable paths and performance numbers in the historical record belong to the rejected short preview. They do not represent the restored city. Do not distribute or use those archives for playtesting the production route.

### Launch the restored route

The restored build from 14 December predates the new inventory models and menu. Its launcher is `C:\GameDev\project_1_TLOU\Saved\Production-Shipping-20261214-233612\Windows\project_1_TLOU.exe`. For the updated version see the 15 December entry above.

The Development launcher used for automated city verification is `C:\GameDev\project_1_TLOU\Saved\Production-Development-20261214-233422\Windows\project_1_TLOU.exe`. The steps below are for running from source.

1. Open `.\project_1_TLOU.uproject` in Unreal Engine 5.8.4. The editor and game startup maps are both `/Game/Project2090/Generated/Lvl_2090_MainMenu`. If a previously open level is restored, open this menu map from the Content Browser.
2. Use Play > Standalone Game and select **New Game**. Do not supply the preview switch. Continue resumes an existing valid checkpoint, so choose New Game to check the city. The briefing should say **01 The Forgotten City**. The game log must identify `Lvl_01_AbandonedCity_Playable`, a visible Quantum mesh and five objectives.
3. Continue from the briefing. Follow the objective marker through the checkpoint and relay discovery. Press E at the relay, complete the encounter, reach evacuation and select **Enter the metro**. The game loads `Lvl_2090_Depths`. The mask, power bay, platform and lift lead to the signal hall, archive, final transmission and completion screen. See the [manual checklist](#essential) for controls and remaining human checks.
4. A direct game launch from PowerShell also works with the compiled editor target.

```powershell
& '%USERPROFILE%\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' '.\project_1_TLOU.uproject' -game -windowed
```

### Original bindings

No manual binding was required on this machine for the editor game tests. Keep the original city, imported content and external packages installed locally. Source control alone cannot restore them. No binary level, mesh, material, lighting or navigation asset was edited. Production uses Unreal's native package references. Local test packaging does not establish redistribution rights.

- **City.** The project-owned map is `/Game/Project2090/Generated/Lvl_01_AbandonedCity_Playable`. Its World Settings > GameMode Override is Project2090IntroGameMode. Preserve its existing Project2090IntroLayout, tagged start, navigation, levels, lighting and atmosphere. If another workspace is missing the project-owned map, restore the exact local map and its dependencies first. Never install a second layout over a working one.
- **Navigation.** With the city open, select the existing Project2090IntroLayout in the Outliner. Use Details > Project 2090 > Setup > Validate City Navigation. If the five mission actors are actually missing, use Install City Mission on that existing layout in the project-owned city copy. Rebuild paths only when needed, validate all landmarks, then save the project-owned map. Do not resave shared vendor levels.
- **Character.** The intended male mesh is `/Game/QuantumCharacter/Mesh/SKM_QuantumCharacter.SKM_QuantumCharacter`. Restore the existing licensed package and its dependencies at that path if absent. The game resolves it for both chapters' game modes and respawns. In `/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter` the matching optional default is Class Defaults > Project 2090 > Appearance > Protagonist Mesh. If correcting a stale default, select SKM_QuantumCharacter and compile. Keep the existing Mesh component and its Anim Blueprint as the hidden animation driver. The visible ProtagonistVisual follows its pose.
- **Saves.** New Game and Continue both check required campaign packages. Legacy preview-city saves are ignored and left in place until New Game writes progress. Valid underground saves remain compatible. Preferences remain in their separate slot. The preview flag is disabled in Shipping. The development-only fixture is reached with `-Project2090UseIntroPreview` in a checkout containing the preview level. Its saves and preferences use their own slots.

### Current verification

The root Win64 Development Editor target compiled. The first city test found that the automation still held the previous objective after the relay completed synchronously. After the test began reading the current objective on each visit, both production checks passed. The original city, mission actors and baked navigation were kept in place.

- `Saved/ProductionCheck-20261214-192212511/City.log` verifies the default menu, actual New Game destination, five objectives, visible Quantum pose binding on spawn and retry, seven connected navigation landmarks, checkpoint save, relay, encounter completion, evacuation and travel into Depths with Quantum.
- `Saved/ProductionCheck-20261214-192212511/Depths.log` verifies the visible character across the underground and signal hall, mask, recovery, meter, three saved checkpoints, transmission, ending and menu return. Checks used an isolated user directory with no preview switch. These two cases use simulated gameplay, reposition the pawn and force encounter completion. The editor checks used NullRHI with sound off.
- To verify after future changes run `Scripts\Production2090.ps1 TestEditor` from the project directory. Use `-Chapter City` or `-Chapter Depths` to narrow the test. For a production archive use `Scripts\Production2090.ps1 Package -Configuration Development` and then `Scripts\Production2090.ps1 CheckPackage -ArchiveName <production folder name>`. The optional `-Render` switch on tests saves local gameplay captures. Run these scripts in PowerShell with the installed toolchain and licensed content available.
- Production packaging requires the original map and Quantum. It checks the archived content manifest and rejects preview or mission-test maps. `Scripts/Verify2090.ps1` is now a development fixture only. It cannot produce a Shipping archive.
- The editor-only restart test runs with `Scripts\Production2090.ps1 TestResume`. The first attempt stopped before saving because Unreal included a trailing slash in its profile path. The test now checks the full SaveGames directory. Both launches passed in `Saved/ProductionCheck-20261214-234327386`. Write.log records the first launch, which rejected a simulated legacy preview save, changed six settings and reached the first checkpoint. Read.log shows a fresh process restoring the three volume values, look sensitivity, camera feedback and subtitles. Continue opened the original city with Quantum and the relay discovery objective. Only the production progress and preference slots were created in the disposable profile. The test and script changes after packaging do not change runtime game code.

### Restored Windows verification

The Win64 Shipping build, cook, stage and archive passed. The cook reported zero errors and warnings in `Saved/Logs/Production-Shipping-20261214-233612-UAT.log`. The archive manifest includes the original city and daylight level, Quantum, the main menu, Depths and the texture budget settings. It excludes the generated intro and mission test maps. The Shipping launcher opened a responsive window, wrote GameUserSettings.ini under `Saved/ProductionBoot-20261214-234030270` and exited with code 0 on a normal close. The gameplay automation below ran in Development. The Shipping check covered launch and shutdown.

The first full production build finished successfully while the review session was interrupted. On resumption the saved UAT log recorded zero errors and nine slow cache-read warnings. The first rendered Development run confirmed the original street, existing daylight sublevel and visible Quantum, including in the later chapters. Automated tests exercised the game's real menu and state transitions with direct positioning and encounter completion. Local Git checkpoint `98a4faa` records this restoration.

The first city capture showed 80.137 MiB of always-resident geometry against a 400 MiB pool's 20% threshold. The project now uses a 512 MiB ray-tracing geometry pool. After waiting for at least six seconds and 180 frames for the street to stream, the original 800 MiB High texture budget was 107 MiB short. The final High and Epic pools are 1280 and 1536 MiB with the video-memory limit enabled. Low and Medium are unchanged. No on-screen warning was suppressed. The latest city capture has neither memory warning. These project settings leave lighting and atmosphere intact.

- The updated Development cook completed with zero errors or warnings. The last texture-only change reused that cook and game binary in a fresh archive. The configuration is included in the manifest. See `Saved/Logs/Production-Development-20261214-232851-UAT.log` and `Saved/Logs/Production-Development-20261214-233422-UAT.log`.
- The latest `Saved/ProductionCheck-20261214-233518904/City.log` shows startup in the menu, New Game loading Lvl_01_AbandonedCity_Playable, Daytime_Lighting_2090 loading, seven connected city landmarks, visible Quantum, checkpoint retry and travel to the seven-objective Depths map. No preview URL was used. The capture is `Saved/ProductionCheck-20261214-233518904/Saved/Screenshots/Windows/ProductionCity.png`.
- `Saved/ProductionCheck-20261214-233241913/Depths.log` and the adjacent Saved/Screenshots/Windows/CampaignTunnel.png and CampaignHall.png document the same binary before the texture-pool adjustment. The test verified the three stored checkpoints, visible Quantum through the signal hall, resources and completion. The rendered game tests used isolated save directories with sound disabled. The audio-output issue in the earlier prototype still requires a manual listening check.

Offscreen D3D12 on the RTX 5060 Laptop GPU, 1920×1080 output, Unreal High at 87% resolution scale. Measurements exclude map travel and screenshot readback. The city had cold shader creation hitches. A crowd manager navigation warning appeared during travel. The real city path checks passed.

| Stationary view | Duration | Mean FPS | p99 tick interval |
| --- | ---: | ---: | ---: |
| Original city | 5.016 s | 59.0 | 24.64 ms |
| Underground | 5.002 s | 124.6 | 10.74 ms |
| Signal hall | 5.007 s | 125.0 | 9.70 ms |

The city misses the 16.67 ms target in this sample. These results do not establish sustained gameplay speed, the full campaign duration or the performance of the Shipping binary. The next check is a timed manual run with audio, ordinary movement, mission interactions and quitting and continuing at a checkpoint. See [current milestone status](#restored-campaign-milestones-and-handoff) and the [playthrough checklist](#essential).

### Files changed for restoration

Source files are relative to Source/project_1_TLOU.

| File | Change |
| --- | --- |
| Config/DefaultEngine.ini | Opens the campaign menu in the editor and sets the ray-tracing geometry pool for the original street. |
| Config/DefaultScalability.ini | Increases High and Epic texture budgets while keeping the VRAM limit active. |
| Config/DefaultGame.ini | Explicitly cooks the real city with the menu and Depths. Removes the broad Generated folder cook. |
| Scripts/Production2090.ps1 | Checks local prerequisites, launches isolated production and restart tests and builds and verifies local Windows archives. |
| Scripts/Verify2090.ps1 | Restricts the disposable preview to development and separates its map list. |
| Project2090Route.h | Centralizes content paths, development opt-in and installed package checks. |
| project_1_TLOU.cpp | Selects Quantum and runtime dependencies for native cooking. Excludes the test maps. |
| project_1_TLOUPlayerController.h and .cpp | Routes startup and Continue, presents missing content errors and supports returning to the menu. |
| project_1_TLOUCharacter.cpp | Resolves Quantum on each campaign pawn and keeps the animation driver hidden. |
| Project2090Mission.h and .cpp | Checks the active character and mission layout before overwriting progress. |
| Project2090Campaign.cpp and Project2090Settings.cpp | Isolate preview progress and preferences from production sessions. |
| Project2090Scenery.cpp | Leaves the original streets and foliage intact. Adds nonblocking notices at mission anchors. |
| Tests/Project2090ProductionTest.cpp | Checks real map travel, navigation, pawn binding, checkpoint, relay and evacuation by objective ID. Waits for city streaming before capture. |
| Tests/Project2090IntroTest.cpp | Checks old preview save rejection, six settings and Continue in a disposable production profile across two editor game processes. |
| Tests/Project2090RenderSample.h | Shares the same five-second frame and interval sampler across the real city, tunnel and hall. |
| Tests/Project2090CampaignTest.cpp | Checks Quantum throughout later objectives and recovery in production checks. |
| Docs/MASTER_IMPLEMENTATION_PLAN.md | Records restored launch steps, evidence, changes and outstanding checks. |

## Historical prototype work

## Baseline and current milestone

On 14 December 2026 the starting point was main at cc7237dd71afc7602b9bd88207468c27406a78fd, identical to origin/main. No tracked changes. Git LFS 3.7.1 tracks umap and uasset. Engine association 5.8 resolves to UE 5.8.4 CL 58902052 under %USERPROFILE%\Epic Games\UE_5.8. Build.bat, UnrealEditor-Cmd.exe and RunUAT.bat exist. The working project is C:\GameDev\project_1_TLOU.

See [production environment restoration](#production-environment-restoration-14-december-2026) for the current state. The baseline findings and earlier checkpoints below are historical. The implementation uses the three named chapters and compact ending from the directive, within the restrictions in AGENTS.md and Docs/GAME_DESIGN.md.

## Baseline findings

- Local only and excluded from automation and commits are Downtown_West, ProceduralNtr_vol2, QuantumCharacter (including external actors/objects), Project2090/PCG and Project2090/Generated/Lvl_01_AbandonedCity_Playable. No vendor or untracked map inspection. No OneDrive work. Verify rights before any integration or release. The repository cannot restore these assets.
- Config/DefaultEngine.ini opens Lvl_2090_MainMenu. DefaultGame.ini always cooks Generated and Audio, which would include the untracked city in an in-place cook. Use a tracked-content-only copy. The hard Quantum constructor reference needs an optional path. The template character and equipment post-process BP are tracked.
- Project2090IntroSetup.cpp installs five zones and navigation. Lvl_2090_Intro is a 52 m preview with a barrier and cabinet. Project2090Mission.cpp and project_1_TLOUPlayerController.cpp end at victory/replay. No connected second chapter, ending, settings or disk checkpoint. Verify overlap after an objective activates while the player is already inside it. Leave the separate TestMission and template variants intact.
- Project2090EquipmentAnimation.cpp normalizes a direction during reversal and samples crouch idle at time zero. No tracked authored crouch pair. Project2090Infected.cpp can tip a frozen idle, and uses one floor sample. Validate flat ground and slopes. Visual quality unverified.
- Project2090Audio.cpp and Scripts/generate_project2090_audio.py provide 29 generated waves. No tracked recorded library. Batch 8 playback was rejected by the developer. The old import commandlet skips existing waves. No listening approval.
- Hardware ray tracing, Lumen, SM6 and virtual shadows are configured. Geometry memory pressure and conflicting city lights were reported, not reproduced. Do not change shared sublevels. No current timing sample.
- Existing automated tests are map-specific. Earlier logs do not establish success for this revision. Build, runtime, rendering, audio and packaging pending. Generated assets at baseline include MainMenu, Intro, TestMission, ABP_2090EquipmentLayer, procedural materials and infected meshes.

## Handoff

Use scoped local commits. Never stage the untracked groups. Keep tool and package output in ignored directories. Record results, blockers and manual actions here as work progresses.

## M1–3 checkpoint

Fixed the obsolete editor simple map and made the local outfit optional. Tests/Project2090IntroTest.cpp checks the animated template fallback only if the local package is absent. Scripts/Verify2090.ps1 Stage copied 802 tracked assets into Saved/P90. The isolated project subsequently received the two generated assets.

- M2 partial. Project2090EquipmentAnimation.cpp now interpolates reversals through zero, scales short strides, eases foot lift and fades when airborne. Authored idle advances with time and blends with movement. The original standing, walk, sprint, jump and landing graph remains. Need an in-place non-additive crouch idle and walk pair on SK_Mannequin and a visual check.
- M3 partial. Project2090Infected.cpp/.h now keep the authored terminal pose, try the alternate clip and validate walkable supports. Eleven probes ease alignment before actor tick stops. Project2090InfectedAppearance.cpp adjusts shell and growth seating. Check slopes and unsupported ledges manually.
- Saved checkpoints at 3f18dc1 (audit), a288a84 (movement, creature and staging), 1de3ded (optional audio and outfit), and 3ab9b35 (campaign and settings).

## M4 partial

Project2090Audio, Character, CombatComponent, Infected and ImpactEffect now support lower placeholder levels, separate environment and gameplay gain, optional recorded takes with no adjacent repeat if multiple takes exist, clothing, jump and three distinct cue slots. Mission applies gain to the ambience bed. Tests/Project2090AudioTest.cpp adds the variant check. The 29 synthesized waves remain fallback only. No new recordings or listening verification.

## M5–9 integration checkpoint

- M5 partial. Project2090Scenery creates instanced, nonblocking vegetation and a metro sign relative to existing route anchors. Only the generated Intro preview receives a modular skyline, road dressing, a transit queue, end barriers and pavement changes. The original local map and shared lighting were not edited.
- M6–7 implemented in source. Project2090BuildDepthsCommandlet generates Lvl_2090_Depths and M_2090Weathered. It checks the seven zones, three checkpoints, four spawns and navigation. Project2090DepthsArt supplies the runtime rails, ribs, pipes, cables, consoles, gantries, low fog and light pools. The final hall is connected to the metro.
- M8–9 source. Project2090Campaign and Project2090Mission connect the five city objectives to the seven underground and final objectives. E equips a fictional mask, powers the bay, resets the lift, reads an archive and transmits the record. Teal mist raises a reversible meter and full exposure drains health. Equipment, replacement filter and archive are implicit in ordered objectives, so they cannot stack. The mask, lift and archive restore full health on activation or restart. The ending leaves the larger crisis unresolved.
- M10–13 source. Original placeholder shapes have weathered tints with matching HUD stripes and optional cues. Chapter, ending and completion cards, settings, Continue and the HUD use the existing controller. Save slot Project2090Route_v1 stores a known map and checkpoint ID. Fresh pawn stats replace momentary player state at checkpoints. No custom inventory, cutscene video, or authored equipment models. PlayerController, HUD, Settings and Character share this presentation.
- M14–16 in verification. The project maintains its lighting settings and now exposes Unreal scalability levels. Initial staging picked up unfinished audio edits. Corrected include order and an audio-device const error, resynced complete sources and invalidated stale objects. Only the two new project-owned assets were brought back after generation.

## Generated content and provenance

The isolated editor compiled in UE 5.8.4. The first Generate run produced Lvl_2090_Depths.umap (93,628 bytes) and M_2090Weathered.uasset (10,550 bytes) with no commandlet errors and a Python naming warning. Both were copied byte for byte to Content/Project2090/Generated with no existing files overwritten. The source now distinguishes the old enum and struct in Python. The second run validated the saved map. Forced preview has its own save slot. The updated front-end test checks Settings and a checkpoint round trip. IntroSmoke now travels through Descent.

## Consolidated manual playthrough

### Essential

1. Use the current production launch instructions above. Check for the original environment and Quantum at the checkpoint, retry, metro entry and signal hall. Direct map play has no campaign disk saves. New Game starts a fresh slot.
2. Before judging the mix, confirm Windows Settings > System > Sound > Output plays its Test sound through the intended device. Check for an application holding it exclusively and relaunch the game. In the Development log verify that InitializeHardware succeeds and there is no StartRunningNullDevice fallback. From Settings try master, environment and gameplay levels separately, adjust look sensitivity, subtitles and camera feedback, then choose Windowed or Fullscreen to enable resolution changes. Choose 1920 by 1080 if available, select High and choose Apply display and graphics. Borderless uses the desktop size. Reopen the menu after quitting to verify persistence.
3. Start The Forgotten City. Use WASD, mouse, Shift, Ctrl, Space, E at prompts, and Tab for pause. Inspect slow turns, reversals, curb contact, landing, both hands and all three preset switches. At the first checkpoint go back to Main Menu, quit and launch again. Continue should resume at the relay discovery objective. Activate the relay, complete the encounter and reach the metro sign. Choose Enter the metro.
4. In Beneath the Surface use E at MASK, turn into the POWER bay and operate GRID. Confirm that the meter rises in teal mist and drains in clear air. Try a failure, press Enter, then repeat the bay and platform. No mask pickup should be required again. Inspect creature movement, cloak cues, final floor contact, audio balance, spatial falloff and pause/resume. Use LIFT for the filter and chapter transition.
5. In The Last Signal read ARCHIVE, restart the checkpoint and verify the hall objective is active. Complete the encounter and use UPLINK. Check the ending, completion card and Main Menu. A finished slot should no longer offer Continue. Time a normal playthrough. Do not infer length from automation.
6. On the licensed local city, in Lvl_01_AbandonedCity_Playable select the existing Project2090IntroLayout actor. Use Details > Project 2090 > Setup > Validate City Navigation. If validation fails, inspect its named markers at floor height, then Build > Build Paths and validate again on the project-owned copy. Check World Outliner for conflicting active DirectionalLight or SkyLight actors. Keep the shared lighting sublevels intact. Only if a duplicate is confirmed, disable the extra project-owned actor via Details > Rendering > Visible. Compare the city, tunnels and hall using Unreal Insights or stat unit and stat gpu in a Development session. Record frame times, 1% lows and memory warnings with the chosen settings. A 60 FPS frame is 16.67 ms.

### Asset replacements and polish

- Movement requires two licensed non-additive in-place AnimSequence loops, crouch idle and crouch walk, on /Game/Characters/Mannequins/Meshes/SK_Mannequin. Open /Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter > Class Defaults > Project 2090 > Crouch and set Crouch Idle Animation and Crouch Move Animation. Compile and test sideways and reverse motion in the Intro map. Keep the existing post-process BP.
- Import permitted 48 kHz 16-bit PCM WAV takes in Content Browser > /Game/Project2090/Audio/Recorded. Use mono for spatial cues, stereo for beds and UI. Name 2–8 takes per group Step_Walk_01, Step_Run_01, Step_Sprint_01, Step_Crouch_01, Step_Land_01, Step_Jump_01 and Step_Cloth_01, incrementing the last two digits. Four or more steps per gait are preferable. Add FX_ActionA, FX_ActionB, FX_ActionC for the fictional presets and UI_Pause and UI_Transition for menus. Other overrides use existing base names including Bed_City, Bed_Underground, World_CreakA/B, Creature1/2_Step, Creature1/2_Shift, Creature1/2_CloakLoop, Creature3_Step, Creature3_Presence, the FX and UI cues. Include outdoor wind and distant activity in the city bed. Leave the original waves in place.
- For each imported Sound Wave use Details > Attenuation Settings and Concurrency Set. Assign the corresponding Audio/SA_ and SC_ assets for Steps, Effects, Creature, CreatureLoop or World. Cloth uses SA_Steps and SC_Effects. UI uses SC_Interface and beds use SC_Ambience, both without spatial attenuation. Enable Looping only on beds, presence and cloak loops. Check in headphones on both maps. Reverb and source recordings still need a listening pass. Use only assets with permission for processing, game distribution and the intended repository.
- The current production build supplies all three inventory meshes. Check the silhouettes and both hands in motion, including sprint, crouch, changes between slots and retry. To override a design later, use BP_ThirdPersonCharacter > Class Defaults > Equipment Props. Each Mesh entry accepts approved, nonfunctional original art. A blank entry resolves the project-owned default on spawn.

## Files changed since cc7237d

All source paths below are relative to Source/project_1_TLOU. The first-party assets and designs are original project work built on the tracked UE template. No new external content or plugins were installed.

| File or pair | Change |
| --- | --- |
| Config/DefaultEditor.ini | Points the editor simple map to the tracked ThirdPerson map. |
| Config/DefaultEngine.ini | Deduplicates DX12 and auto-exposure settings. Preserves the renderer and existing startup map. |
| Config/DefaultGame.ini | Sets the title and the three explicit first-party cook maps. |
| Config/DefaultGameUserSettings.ini | Supplies the UE High scalability preset for fresh profiles. |
| Content/Project2090/Generated/Lvl_2090_Depths.umap | Connected metro and hall shell, objectives, encounters, checkpoints and baked paths. |
| Content/Project2090/Generated/M_2090Weathered.uasset | Shared ISM-compatible noisy wall, wet floor and emissive surface material. |
| Scripts/Verify2090.ps1 | Stages an allowlisted checkout, syncs source, runs UBT, verifies generated assets, dispatches map-specific tests and packages to a new ignored archive, then optionally tests its launcher using CheckPackage. The cook uses local files and the stage still uses IoStore. |
| Project2090BuildDepthsCommandlet.h and .cpp | Declares and implements editor-only generation and saved-map validation. |
| Project2090Scenery.h and .cpp | Defines and batches the runtime primitives, fog, lighting, route accents and city preview. Darkens generated decks, opens the preview railings and adds façade vines, branches, a distant skyline, tram cables and map-specific exposure. |
| Project2090DepthsArt.cpp | Composes tunnel and hall detailing, controls, signs and local mist. |
| Project2090Mission.h and .cpp | Adds campaign hooks, progress data and Depths mode declaration, ambience gain, save/resume wiring and overlap recovery. |
| Project2090Campaign.cpp | Handles chapter names and messages, contamination, refill, transition triggers and validated save slots. |
| project_1_TLOUPlayerController.h and .cpp | Extends menu actions, Slate pages, focus, travel, story cards, ending and completion. |
| Project2090HUD.cpp | Adds chapter and resource feedback, mist, optional narrative hints and equipment stripes. |
| Project2090Settings.h and .cpp | Adds display choices, separate saved preferences, legacy import and live volume updates. |
| project_1_TLOUCharacter.h and .cpp | Supports optional outfit, recorded gait, cloth, jump and landing hooks, preset colours, sensitivity and camera feedback. |
| Project2090EquipmentAnimation.cpp | Improves crouch gait and authored blend handling. |
| Project2090Infected.h and .cpp | Adds slope settlement, weighted support selection, compatible fallback and live loop volume. Distinguishes duplicate Python type names. |
| Project2090InfectedAppearance.cpp | Adjusts growth and shell offsets and fixes include order. |
| Project2090Audio.h and .cpp | Loads replacement sounds, chooses variants and applies volume and placeholder trims. |
| Project2090CombatComponent.cpp | Resolves the three optional fictional action cue names. |
| Project2090ImpactEffect.cpp | Uses the gameplay volume path for contact sound. |
| Tests/Project2090AudioTest.cpp | Checks variant selection and registered movement takes. |
| Tests/Project2090IntroTest.cpp | Checks template fallback, six preference controls, relaunch, Continue, restored city progress and metro travel. |
| Tests/Project2090CampaignTest.cpp | Checks the shared map, exposure and recovery, retry, disk checkpoints, resource gating, encounter callbacks, ending and return to menu. |
| Tests/Project2090RenderSample.h | Opt-in viewport, frame and interval samples plus screenshots across all three chapters. |
| Docs/MASTER_IMPLEMENTATION_PLAN.md | Baseline, checkpoints, evidence, manual checklist and remaining work. |

## Historical prototype delivery and verification

### Superseded preview launch and remaining work

For a manual playthrough, double-click `C:\GameDev\project_1_TLOU\Saved\P90-Shipping-20261214-185054\Windows\project_1_TLOU.exe`, keep its Windows folder together and select **New Game**. Both archives are local ignored output. No external upload or asset download is required. The tracked, short street and mannequin are used in both packages.

- UE 5.8.4 built the editor target in the working checkout with no engine changes. See Saved/Logs/Project2090CampaignEditor.log. UBT reported the installed MSVC compiler was newer than its preferred version. The isolated editor and both Win64 game targets also built.
- Saved/P90/Shipping-185054-UAT.log records a successful Shipping build and archive. The cook reported zero errors and warnings. The shipping manifest includes all three maps, M_2090Weathered and default settings and contains no references to the excluded collections. The game binary is 166,482,432 bytes. Use the bootstrap executable at the path above.
- Launching Shipping with an isolated user directory produced two responsive game processes in succession during the check. Both accepted normal window-close requests. No test game process remained afterward. The test profile Saved/P90/Saved/Checks/Shipping-20261214-185444984 contains GameUserSettings.ini and a shader pipeline cache. No numeric launcher exit code was captured. This check establishes startup and configuration writes only. The three packaged automation cases below ran on Development.
- The next action is the [essential manual playthrough](#essential). Check a normal launch opens a single window, verify actual sound output, complete one timed run, test quit and Continue, change display settings and profile moving encounters. Treat the separate [asset checklist](#asset-replacements-and-polish) as polish. Keep restricted assets out of automated testing.
- Retain P90 for isolated incremental checks. After changes use Scripts/Verify2090.ps1 Sync followed by Editor. Use Test with -Tests and the affected case name. Package -Configuration Development or Shipping produces a new archive. CheckPackage -ArchiveName P90-Development-20261214-184709 -Render tests this Development archive with fresh disposable saves. For another archive use its matching directory name. Avoid a full in-place cook in the working checkout.

### Verified Development build

Open `C:\GameDev\project_1_TLOU\Saved\P90-Development-20261214-184709\Windows\project_1_TLOU.exe` and select New Game. Keep the Windows folder intact. No console command is needed. This is a standalone UE 5.8.4 game built from the allowlisted checkout. The original local map, PCG and imported outfit are absent. The menu falls back to the short Lvl_2090_Intro route and the animated template mannequin. Both later chapters are in Lvl_2090_Depths.

- Saved/P90/Development-184709-UAT.log records a successful Win64 Development build and archive with zero cook errors or warnings. The launcher, game binary, IoStore containers and pak are present. Manifest_UFSFiles_Win64.txt lists all three required maps, M_2090Weathered and DefaultGameUserSettings.ini. It has no references to the excluded collections.
- The latest packaged logs are in `Saved/P90/Saved/Checks/Cooked-20261214-184903563`. FrontEndSmoke starts the launcher with no map override, changes six controls, starts a game, opens settings from pause, returns to the menu and checks Continue. IntroSmoke starts a new process with the same isolated profile, checks the six preferences, restores the city checkpoint, completes all five objectives and enters the metro. Depths checks the remaining seven objectives, one-time pickup, rising and falling contamination, defeat and retry, three disk checkpoints, both encounters, completion and menu return. All three passed.
- These are separate automated segments using simulated inputs, direct pawn positioning and forced encounter completion. They exercise the actual packaged levels and game code. They do not time a natural run or establish encounter balance, every navigation route, display hardware behavior or audible quality. The UI map or teardown logs a crowd manager warning about missing Recast. The generated encounter paths passed the separate map check. No crash or ensure was observed during the three checks. Some shader pipeline objects were first created during play.
- The visual checks are in the same profile under Saved/Screenshots/Windows. Reviewed IntroPresentation.png, CampaignTunnel.png and CampaignHall.png. The reduced exposure preserved wet-floor detail. The city has street furniture, a skyline and overhead lines, but remains visibly constructed from simple shapes. The metro and hall are more distinct, with warm service lights, teal mist, gantries and cool overhead strips. The mannequin, vegetation and equipment still read as placeholders.

### Final Development timing

Offscreen D3D12 on the NVIDIA GeForce RTX 5060 Laptop GPU with 1920×1080 output. The selected Unreal High profile reports 87% resolution scale. Each camera was stationary after two seconds of warm-up. The p99 column measures the 99th percentile of intervals between engine ticks in the sample.

| View | Frames | Seconds | Mean FPS | p99 ms |
| --- | ---: | ---: | ---: | ---: |
| The Forgotten City | 367 | 5.005 | 73.3 | 17.73 |
| Beneath the Surface | 362 | 5.003 | 72.4 | 20.45 |
| The Last Signal | 386 | 5.008 | 77.1 | 15.89 |

The first two p99 intervals exceed the 16.67 ms budget. The samples exclude user input, travel and screenshot readback. The engine was using a null audio output device. Sustained 60 FPS in gameplay, native-resolution rendering, Shipping performance, thermal stability and the full local city remain unverified.

### Recovery record

- The session stopped between the successful P91 MissionSmoke log ending in 121343335 and the rendered InfectedAppearance recheck. The latter passed on resumption (182141467). The earlier failures came from implausibly high creature poses. The later P90 support adjustment passed both affected tests at 183135714 and 183208026. The mission sample reported a head height of 30.5 cm and pelvis height of 8.0 cm. A raised leg remains visible in DefeatVariations.png.
- Across the targeted runs all nine editor game cases have passing logs. P90 contains ThirdPersonSmoke, InfectedSmoke, InfectedAppearance, MissionSmoke, FrontEndSmoke, IntroSmoke, Audio.Smoke, Audio.Variants and Campaign.Depths. These were run incrementally on changing revisions. Depths-20261214-115810551.log verifies seven objectives, three checkpoints and four spawn paths after reloading the saved level.
- The first Development cook succeeded but UnrealPak could not retrieve Zen chunk 6e6a371ba7ffd6e900000001 for SM_Sequencer_Node. The disk cook with -SkipZenStore then packaged successfully at 183301. Its six custom preferences failed to persist after relaunch. The new custom preference slot is Project2090Settings_v1. Preview mode uses separate Project2090PreviewSettings_v1 and Project2090Preview_v1 slots. The game reads old Project2090 preferences if present.
- In the 183301 package, Cooked-20261214-183527532 verified all three Depths checkpoint writes, exposure recovery, retry, completion and menu travel. Offscreen D3D12 at 1920×1080 with custom settings and level 3 quality groups averaged 51.9 FPS at the tunnel entrance and 56.5 FPS in the hall. Discard the older 888×500 timings for 1080p comparisons. Use the latest archive below for play.
- Commit 5878bcb fixed custom settings persistence and added fresh-profile High defaults and comparable frame samples. The 184039 Development archive cooked with zero errors and warnings. Its Cooked-20261214-184327858 logs show the six real Slate controls changed and persisted between separate launches, alongside three passing campaign tests. City, tunnel and hall samples averaged 66.4, 73.9 and 73.9 FPS at 1920×1080 output and 87% resolution scale.
- The earlier editor mixer initialized Realtek at 48 kHz. During resumed tests Windows rejected the audio device handle in both the packaged game and editor. WASAPI reported IAudioClient::Initialize failure. A separate XAudio2 trial in Sound-20261214-184533206 returned 0x80070006. UE switched to a null device. Cue routing passed on that device. Audible playback and quality remain open. No backend override was retained.

## Restored campaign milestones and handoff

| Milestone | State | Evidence or next action |
| --- | --- | --- |
| 1. Audit and stabilization | Complete | Source, configuration, toolchain, local runtime bindings and staging checked. The installed city and imported packages remain outside Git. |
| 2. Movement | Partially complete | Reversals and airborne blending improved. Check authored crouch loops and turns by eye. |
| 3. Creatures | Partially complete | Navigation, appearance and mission checks passed. Inspect raised limbs, slopes, heavy variants and cloak readability in play. |
| 4. Audio | Partially complete | Routing, trim and optional replacement slots work. Hardware playback and approved natural takes are outstanding. |
| 5. City | Complete | The menu loads the original playable city with its daylight sublevel, Quantum, five objectives and connected navigation. The metro takes the player to Depths. |
| 6. Beneath the Surface | Complete | A playable generated metro, switch bay, platform, mist and lift connect to the hall. Art remains provisional. |
| 7. The Last Signal | Complete | Archive, hall encounter, final transmission, ending and completion screen. |
| 8. Progression | Complete | The automated segments cover the twelve objectives, travel and menu return. Normal playtime remains unmeasured. |
| 9. Resources | Complete | Ordered one-use mask, replacement filter, log, recovery, meter and interaction feedback. |
| 10. Equipment | Complete | Vesper, Cinder and Halo have distinct original meshes, finishes and HUD symbols. Confirm finger contact during a full playthrough. |
| 11. Presentation | Partially complete | Story and chapter cards implement the opening and ending. Final pacing and scene quality require a human review. |
| 12. UI and settings | Partially complete | Menu, HUD, pause and six preference checks passed. Display modes, apply and Quit still require a windowed playthrough. |
| 13. Checkpoints | Complete | Original city Continue across two processes, later disk reads, retry, fresh state and finished-slot handling passed. Verify quitting and continuing from the Shipping UI manually. |
| 14. Performance | Partially complete | Short stationary samples cover all three chapters. Profile motion and cold hitches, especially the city at 59 FPS in this test. |
| 15. QA | Partially complete | Targeted regressions and standalone tests cover the campaign. The essential manual playthrough above remains. |
| 16. Windows packaging | Complete | Development and Shipping archives passed manifest checks. Development passed the two production campaign tests. Shipping passed startup and normal exit. |

The original city leads into the existing compact underground and hall. The preview remains a separate development fixture. Neither the 15–30 minute target nor the reference images' visual fidelity has been established. No time was added through artificial delays. Assess duration with the real controls and approve any extra gameplay design separately.
