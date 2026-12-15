# Project-2090 archive

This private archive preserves the project source, configuration, scripts, tests and versioned content. Unreal binary assets are stored with Git LFS.

## Restore the source project

1. Clone this repository, install Git LFS for the checkout, and run `git lfs pull`.
2. Install Unreal Engine 5.8.4, Visual Studio with the C++ game development workload, and a compatible Windows SDK. Open `project_1_TLOU.uproject` in Unreal Editor.
3. Restore licensed Downtown West, ProceduralNtr_vol2 and Quantum Character packages from your own Epic/Fab library or other authorized source. Keep the original Unreal content paths under `Content/Downtown_West`, `Content/ProceduralNtr_vol2` and `Content/QuantumCharacter`. Retain any required World Partition external actors and objects. The expected protagonist mesh is `/Game/QuantumCharacter/Mesh/SKM_QuantumCharacter`.
4. Restore or recreate the local city integration at `/Game/Project2090/Generated/Lvl_01_AbandonedCity_Playable`, its daylight sublevel, and the local overgrowth graph under `Content/Project2090/PCG`. The edited city and graph are not included. Stock asset downloads may not reproduce those local edits. See [production integration and map verification](Docs/MASTER_IMPLEMENTATION_PLAN.md) for the mission layout, map bindings, lighting, checkpoint and chapter routes.
5. With production dependencies restored, `Scripts/Production2090.ps1` contains the production verification and packaging entry points. The documented `-Project2090UseIntroPreview` switch is available for development checks without the production city. Preview play does not validate production restoration.

Local packages, saves, editor caches, screenshots, audit logs and vendor asset payloads were excluded. Obtain and use marketplace files under their original licenses.
