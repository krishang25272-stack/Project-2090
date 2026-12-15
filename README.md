# Project-2090

A single-player, third-person, post-apocalyptic action-horror prototype built in Unreal Engine 5.8.4. Set in a decaying world in 2090.

## Download and play (Windows x64)

**Release status: no downloadable game build has been published yet.** This repository currently preserves the Unreal source project. The old local Windows packages are not included.

[Check Windows game releases](https://github.com/krishang25272-stack/Project-2090/releases)

When a tested release is published:

1. Open **Releases** and choose a Windows game ZIP in the release's Assets section, not the automatically generated **Source code (zip)**.
2. Extract the entire ZIP to a normal folder with Windows Extract All. Keep its contents together.
3. Open `Play Project-2090.cmd` and choose **New Game**. New preview candidates built with the updated staging script also launch directly from `project_1_TLOU.exe` without a preview argument.
4. If a required runtime is missing, follow the release's prerequisite instructions. Unreal Editor, Visual Studio, Git and Fab are not required to play an already packaged build.

A release labeled **Preview** uses the archived short city and template character. It is not the original production city. A **Production** release requires the original missing level and licensed dependencies. Hardware requirements, sustained frame rate and manual playthrough duration have not been established.

Do not download the source ZIP expecting an executable. The release page may remain empty until the game has actually been rebuilt and tested. See [Windows release preparation](Docs/WINDOWS_RELEASE.md) for the maintainer checklist and troubleshooting.

## Project documentation

- [Game design](Docs/GAME_DESIGN.md)
- [Implementation record and historical tests](Docs/MASTER_IMPLEMENTATION_PLAN.md)
- [Detailed technical documentation — pull request #1](https://github.com/krishang25272-stack/Project-2090/pull/1)

## Source archive and restoration

This public archive preserves the project source, configuration, scripts, tests and versioned content. Unreal binary assets are stored with Git LFS.

## Restore the source project

1. Clone this repository, install Git LFS for the checkout, and run `git lfs pull`.
2. Install Unreal Engine 5.8.4, Visual Studio with the C++ game development workload, and a compatible Windows SDK. Open `project_1_TLOU.uproject` in Unreal Editor.
3. Restore licensed Downtown West, ProceduralNtr_vol2 and Quantum Character packages from your own Epic/Fab library or other authorized source. Keep the original Unreal content paths under `Content/Downtown_West`, `Content/ProceduralNtr_vol2` and `Content/QuantumCharacter`. Retain any required World Partition external actors and objects. The expected protagonist mesh is `/Game/QuantumCharacter/Mesh/SKM_QuantumCharacter`.
4. Restore or recreate the local city integration at `/Game/Project2090/Generated/Lvl_01_AbandonedCity_Playable`, its daylight sublevel, and the local overgrowth graph under `Content/Project2090/PCG`. The edited city and graph are not included. Stock asset downloads may not reproduce those local edits. See [production integration and map verification](Docs/MASTER_IMPLEMENTATION_PLAN.md) for the mission layout, map bindings, lighting, checkpoint and chapter routes.
5. With production dependencies restored, `Scripts/Production2090.ps1` contains the production verification and packaging entry points. The documented `-Project2090UseIntroPreview` switch is available for development checks without the production city. Preview play does not validate production restoration.

Local packages, saves, editor caches, screenshots, audit logs and vendor asset payloads were excluded. Obtain and use marketplace files under their original licenses.
