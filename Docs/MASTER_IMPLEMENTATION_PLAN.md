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
