# Windows download and release checklist

## What a player should need

A compatible Windows x64 PC and the complete tested release ZIP. A packaged Unreal game includes its cooked content and runtime; players should not need the Unreal development environment. Some PCs may need official redistributable prerequisites. Do not promise zero compatibility problems or tell players to disable protection software.

**Current status:** no release ZIP, executable or completed public release exists in this repository. This is maintainer preparation, not a new playable build.

## Prepare a release candidate

Use a Windows machine with Unreal Engine 5.8.4, the matching Visual Studio C++ toolchain and Windows SDK, Git LFS, adequate disk space and lawful access to any required content. This can be a separate build machine; it need not be the original developer laptop. Clone the repository and materialize its LFS objects. The script does not install tools, acquire marketplace assets or upload anything.

From the repository root, in PowerShell:

```powershell
# Change the path to the installed engine's actual Engine directory.
.\Scripts\Prepare-Project2090-Download.ps1 -Mode Preview -Engine 'D:\UE_5.8\Engine'
```

Use a new unused stage name such as `-StageName P9210` when rebuilding. The v2 staging marker rejects older stages: do not reuse or distribute older archives as if they contained the new changes. Preview is the isolated Development fixture with the short preview city and template character. It does not reproduce the original production campaign. The staging script changes the preview default in the staged C++ header only, leaving the original checkout's default unchanged; Shipping always selects production. The new packaged smoke tests intentionally omit the preview command-line flag so the same no-flag launch path as players is exercised.

For Production, first restore the exact city integration, original character, lighting/overgrowth dependencies and authorized licensed content at the paths in [the restoration guide](../README.md). Then run:

```powershell
.\Scripts\Prepare-Project2090-Download.ps1 -Mode Production -Engine 'D:\UE_5.8\Engine'
```

To check the installed engine version, checkout cleanliness, required maps, explicitly cooked runtime assets and Git LFS without starting a build, add `-PreflightOnly` to the command. Both modes reject modified tracked inputs and unexpected untracked source/config/script files. Preview additionally rejects untracked Content; Production permits separately restored local Content because the original city and licensed packages are intentionally not tracked. Do not commit those packages to satisfy a cleanliness check. The source revision alone cannot reproduce the local production content. It may download required Git LFS objects, but does not compile, cook or create a ZIP. A failed preflight is not a game runtime test.

The helper calls the existing Verify2090.ps1 or Production2090.ps1 scripts. Preflight checks that the editor command-line executable and both Unreal build entry points are installed. On a real build, Preview compiles the staged editor module before cooking and runs package checks; Production compiles the original editor module, then builds and checks a Development package before producing Shipping. Editor compile errors stop the process before packaging. It checks the exact cooked-map and runtime-asset paths in the manifest and container presence, creates a launcher and explanatory notes, creates a ZIP of the full Windows directory, checks the game executable, cooked containers and each ZIP entry's name, size and SHA-256 content, and writes a SHA-256 sidecar under Saved. The build scripts request Unreal prerequisites during staging; confirm the installer is actually included and signed before distribution. Unexpected transient files block bundling. An interrupted or failed ZIP remains marked .partial. The updated wrapper has been statically reviewed against the archived scripts and asset paths, but has not been run with PowerShell or Unreal in the current environment. Existing tests do not replace human playtesting.

## Release gate (maintainer)

Before any public upload:

- Confirm that every asset in the **cooked distribution** can be redistributed under its applicable license, including Unreal/Epic/Fab and third-party content. Do not publish raw vendor packages or keys.
- Inspect the candidate ZIP: launcher, game binaries, containers, configuration and required runtime files must be present. Exclude editor caches, personal saves, crash reports, private credentials and development logs.
- Extract the ZIP on a separate compatible Windows PC without Unreal Editor or Visual Studio. Verify launch from the supplied CMD and directly from the EXE, including from a directory containing spaces.
- Complete a natural start-to-finish run with keyboard/mouse, visible UI, sound, checkpoints, retry, Continue after restart, pause/settings, ending and exit. Record real performance, tested hardware, runtime requirements and known issues.
- Check the SHA-256 hash of the distribution. Review any security warnings instead of bypassing them. Confirm required prerequisite installer sources and signatures.
- Create a release with the correct edition label and version. Publish only after the checks pass.

## Publish the verified ZIP

1. Open [GitHub Releases](https://github.com/krishang25272-stack/Project-2090/releases) and choose **Draft a new release**.
2. Select the exact tested source revision/tag. Name the edition clearly (Preview or Production).
3. Attach the tested Windows ZIP and its SHA-256 sidecar. GitHub's automatically generated source archives are not game downloads. Check GitHub's current per-asset limit; use authorized large-file hosting with a checksum link if the ZIP exceeds it.
4. Add release notes with tested Windows/GPU configuration, known limitations, prerequisites and launch instructions. Publish as a prerelease for an unfinished prototype.
5. Update the README status and link to the actual published release asset only after verifying it can be downloaded without a GitHub login.

## Player troubleshooting

| Problem | What to check |
|---|---|
| Download contains .uproject and Source instead of an executable | You downloaded source code. Return to the release's game asset. |
| Launcher cannot find the executable or game containers | Extract the full ZIP again; do not run from inside the ZIP or move the executable alone. |
| Missing runtime | Follow the verified release prerequisites; use official installers only. |
| Performance or device compatibility issue | Try a lower graphics preset if the game opens; report hardware, version and exact error. |
| Content-error screen | The release was packaged incorrectly. Report the edition and error; do not download arbitrary replacement assets. |
| Security warning | Verify the distribution source and checksum. Do not bypass an unexplained warning. |

The archive cannot recreate the original production city exactly without its missing local assets. The release helper does not make that limitation disappear.