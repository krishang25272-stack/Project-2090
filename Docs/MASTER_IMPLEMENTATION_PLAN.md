# Project 2090 implementation record

## Baseline and current milestone

On 14 December 2026 the starting point was main at cc7237dd71afc7602b9bd88207468c27406a78fd, identical to origin/main. No tracked changes. Git LFS 3.7.1 tracks umap and uasset. Engine association 5.8 resolves to UE 5.8.4 CL 58902052 under %USERPROFILE%\Epic Games\UE_5.8. Build.bat, UnrealEditor-Cmd.exe and RunUAT.bat exist. The working project is C:\GameDev\project_1_TLOU.

M1 source and configuration audit complete. M2 movement is next. M3–16 pending. See AGENTS.md and Docs/GAME_DESIGN.md for constraints. The three named chapters and compact ending in the new directive govern this pass.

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

Fixed the obsolete editor simple map and made the local outfit optional. Tests/Project2090IntroTest.cpp checks the animated template fallback only if the local package is absent. Scripts/Verify2090.ps1 Stage copied 802 tracked assets into Saved/P90. Build running there.

- M2 partial. Project2090EquipmentAnimation.cpp now interpolates reversals through zero, scales short strides, eases foot lift and fades when airborne. Authored idle advances with time and blends with movement. The original standing, walk, sprint, jump and landing graph remains. Need an in-place non-additive crouch idle and walk pair on SK_Mannequin and a visual check.
- M3 partial. Project2090Infected.cpp/.h now keep the authored terminal pose, try the alternate clip and validate walkable supports. Eleven probes ease alignment before actor tick stops. Project2090InfectedAppearance.cpp adjusts shell and growth seating. Check slopes and unsupported ledges manually.
- Next up are optional recorded sound overrides and the first-party city dressing. M4–16 still in progress or pending.

## M4 partial

Project2090Audio, Character, CombatComponent, Infected and ImpactEffect now support lower placeholder levels, separate environment and gameplay gain, optional recorded takes with no adjacent repeat if multiple takes exist, clothing, jump and three distinct cue slots. Mission applies gain to the ambience bed. Tests/Project2090AudioTest.cpp adds the variant check. The 29 synthesized waves remain fallback only. No new recordings or listening verification. M5 city dressing is next.

## M5–9 integration checkpoint

- M5 partial. Project2090Scenery creates instanced, nonblocking vegetation and a metro sign relative to existing route anchors. Only the generated Intro preview receives a modular skyline, road dressing, a transit queue, end barriers and pavement changes. The original local map and shared lighting were not edited.
- M6–7 implemented in source. Project2090BuildDepthsCommandlet generates Lvl_2090_Depths and M_2090Weathered. It checks the seven zones, three checkpoints, four spawns and navigation. Project2090DepthsArt supplies the runtime rails, ribs, pipes, cables, consoles, gantries, low fog and light pools. The final hall is connected to the metro.
- M8–9 source. Project2090Campaign and Project2090Mission connect the five city objectives to the seven underground and final objectives. E equips a fictional mask, powers the bay, resets the lift, reads an archive and transmits the record. Teal mist raises a reversible meter and full exposure drains health. Equipment, replacement filter and archive are implicit in ordered objectives, so they cannot stack. The mask, lift and archive restore full health on activation or restart. The ending leaves the larger crisis unresolved.
- M10–13 source. Original placeholder shapes have weathered tints with matching HUD stripes and optional cues. Chapter, ending and completion cards, settings, Continue and the HUD use the existing controller. Save slot Project2090Route_v1 stores a known map and checkpoint ID. Fresh pawn stats replace momentary player state at checkpoints. No custom inventory, cutscene video, or authored equipment models. PlayerController, HUD, Settings and Character share this presentation.
- M14–16 in verification. The project maintains its lighting settings and now exposes Unreal scalability levels. Initial staging picked up unfinished audio edits. Corrected include order and an audio-device const error, resynced complete sources and invalidated stale objects. Next run generation twice, verify and bring back only the two new assets, run automation and attempt a Development package.

## Generated content and provenance

The isolated editor compiled in UE 5.8.4. The first Generate run produced Lvl_2090_Depths.umap (93,628 bytes) and M_2090Weathered.uasset (10,550 bytes) with no commandlet errors and a Python naming warning. Both were copied byte for byte to Content/Project2090/Generated with no existing files overwritten. The source now distinguishes the old enum and struct in Python. A second run checks the saved map. Forced preview has its own save slot. The updated front-end test checks Settings and a checkpoint round trip. IntroSmoke now travels through Descent.

## Consolidated manual playthrough

### Essential

1. Open the Windows Development executable listed in the delivery section, or use Unreal Editor 5.8.4, Content Browser > Project2090 > Generated > Lvl_2090_MainMenu, then Play > Standalone Game. A direct map play has no campaign disk saves. New Game starts a fresh slot. The isolated project uses the dressed template mannequin and the short city preview. The local editor uses the installed city and optional Quantum visual where available. Confirm asset permissions before using local collections.
2. From Settings try master, environment and gameplay levels separately, adjust look sensitivity, subtitles and camera feedback, then choose Windowed or Fullscreen to enable resolution changes. Choose 1920 by 1080 if available, select High and choose Apply display and graphics. Borderless uses the desktop size. Reopen the menu after quitting to verify persistence.
3. Start The Forgotten City. Use WASD, mouse, Shift, Ctrl, Space, E at prompts, and Tab for pause. Inspect slow turns, reversals, curb contact, landing, both hands and all three preset switches. At the first checkpoint go back to Main Menu, quit and launch again. Continue should resume at the relay discovery objective. Activate the relay, complete the encounter and reach the metro sign. Choose Enter the metro.
4. In Beneath the Surface use E at MASK, turn into the POWER bay and operate GRID. Confirm that the meter rises in teal mist and drains in clear air. Try a failure, press Enter, then repeat the bay and platform. No mask pickup should be required again. Inspect creature movement, cloak cues, final floor contact, audio balance, spatial falloff and pause/resume. Use LIFT for the filter and chapter transition.
5. In The Last Signal read ARCHIVE, restart the checkpoint and verify the hall objective is active. Complete the encounter and use UPLINK. Check the ending, completion card and Main Menu. A finished slot should no longer offer Continue. Time a normal playthrough. Do not infer length from automation.
6. On the licensed local city, in Lvl_01_AbandonedCity_Playable select the existing Project2090IntroLayout actor. Use Details > Project 2090 > Setup > Validate City Navigation. If validation fails, inspect its named markers at floor height, then Build > Build Paths and validate again on the project-owned copy. Check World Outliner for conflicting active DirectionalLight or SkyLight actors. Keep the shared lighting sublevels intact. Only if a duplicate is confirmed, disable the extra project-owned actor via Details > Rendering > Visible. Compare the city, tunnels and hall using Unreal Insights or stat unit and stat gpu in a Development session. Record frame times, 1% lows and memory warnings with the chosen settings. A 60 FPS frame is 16.67 ms.

### Asset replacements and polish

- Movement requires two licensed non-additive in-place AnimSequence loops, crouch idle and crouch walk, on /Game/Characters/Mannequins/Meshes/SK_Mannequin. Open /Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter > Class Defaults > Project 2090 > Crouch and set Crouch Idle Animation and Crouch Move Animation. Compile and test sideways and reverse motion in the Intro map. Keep the existing post-process BP.
- Import permitted 48 kHz 16-bit PCM WAV takes in Content Browser > /Game/Project2090/Audio/Recorded. Use mono for spatial cues, stereo for beds and UI. Name 2–8 takes per group Step_Walk_01, Step_Run_01, Step_Sprint_01, Step_Crouch_01, Step_Land_01, Step_Jump_01 and Step_Cloth_01, incrementing the last two digits. Four or more steps per gait are preferable. Add FX_ActionA, FX_ActionB, FX_ActionC for the fictional presets and UI_Pause and UI_Transition for menus. Other overrides use existing base names including Bed_City, Bed_Underground, World_CreakA/B, Creature1/2_Step, Creature1/2_Shift, Creature1/2_CloakLoop, Creature3_Step, Creature3_Presence, the FX and UI cues. Include outdoor wind and distant activity in the city bed. Leave the original waves in place.
- For each imported Sound Wave use Details > Attenuation Settings and Concurrency Set. Assign the corresponding Audio/SA_ and SC_ assets for Steps, Effects, Creature, CreatureLoop or World. Cloth uses SA_Steps and SC_Effects. UI uses SC_Interface and beds use SC_Ambience, both without spatial attenuation. Enable Looping only on beds, presence and cloak loops. Check in headphones on both maps. Reverb and source recordings still need a listening pass. Use only assets with permission for processing, game distribution and the intended repository.
- In BP_ThirdPersonCharacter > Class Defaults search Equipment Props. The three entries can accept approved, nonfunctional original art in Mesh. Check silhouette and hand contact with each switch. The current basic shapes remain temporary. Importing licensed art locally does not grant permission to redistribute raw assets.
