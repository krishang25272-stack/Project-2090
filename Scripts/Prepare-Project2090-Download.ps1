# Maintainer-only packaging helper. Never installs Unreal or publishes an untested release.
[CmdletBinding()]
param(
    [Parameter(Mandatory)] [ValidateSet('Preview','Production')] [string] $Mode,
    [Parameter(Mandatory)] [string] $Engine,
    [ValidatePattern('^P[0-9]{2,5}$')] [string] $StageName = 'P9209',
    [switch] $PreflightOnly
)
$ErrorActionPreference = 'Stop'
if ($env:OS -ne 'Windows_NT') { throw 'Requires a Windows Unreal build machine.' }
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$engineRoot = (Resolve-Path -LiteralPath $Engine).Path
$project = Join-Path $root 'project_1_TLOU.uproject'
$saved = Join-Path $root 'Saved'
if (!(Test-Path -LiteralPath $project -PathType Leaf)) { throw 'Project descriptor missing.' }
# A clean checkout must be able to build the editor module before cooking.
$buildTools = @(
    'Build\BatchFiles\RunUAT.bat',
    'Build\BatchFiles\Build.bat',
    'Build\Build.version',
    'Binaries\Win64\UnrealEditor-Cmd.exe'
)
$missingTools = @($buildTools | Where-Object {
    !(Test-Path -LiteralPath (Join-Path $engineRoot $_) -PathType Leaf)
})
if ($missingTools.Count) {
    throw ("Unreal Engine directory is incomplete (supply its Engine folder): " + ($missingTools -join ', '))
}
if (!(Get-Command git -CommandType Application -ErrorAction SilentlyContinue)) {
    throw 'Git for Windows and Git LFS are required on the build machine.'
}
$version = Get-Content -LiteralPath (Join-Path $engineRoot 'Build\Build.version') -Raw | ConvertFrom-Json
if ($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 8 -or $version.PatchVersion -ne 4) {
    throw 'The archive requires Unreal Engine 5.8.4. Do not silently upgrade it.'
}
$revision = & git -C $root rev-parse HEAD
if ($LASTEXITCODE -ne 0) { throw 'A Git checkout is required.' }
# Both editions require unchanged tracked inputs. Production also needs local
# licensed content that deliberately does not belong in the public repository.
$dirty = @(& git -C $root status --porcelain --untracked-files=no -- Source Config Content Scripts project_1_TLOU.uproject)
if ($LASTEXITCODE -ne 0) { throw 'Unable to inspect tracked build inputs.' }
if ($dirty.Count -gt 0) { throw 'Tracked build inputs differ from the source revision. Review them before building.' }
$untrackedPaths = @('Source','Config','Scripts','project_1_TLOU.uproject')
if ($Mode -eq 'Preview') { $untrackedPaths += 'Content' }
$untracked = @(& git -C $root ls-files --others --exclude-standard -- @untrackedPaths)
if ($LASTEXITCODE -ne 0) { throw 'Unable to inspect untracked build inputs.' }
if ($untracked.Count -gt 0) { throw 'Unexpected untracked build inputs. Use a clean checkout; do not publish licensed raw assets.' }
if ($Mode -eq 'Production') {
    Write-Host 'Production uses authorized local content in addition to the tracked source. Do not commit vendor assets.'
}
$required = @(
    'Content/Project2090/Generated/Lvl_2090_MainMenu.umap',
    'Content/Project2090/Generated/Lvl_2090_Depths.umap',
    'Content/Project2090/Generated/ABP_2090EquipmentLayer.uasset',
    'Content/Project2090/Generated/M_2090Weathered.uasset',
    'Content/Project2090/Generated/M_ArcadeDistortion.uasset',
    'Content/Project2090/Generated/SM_2090_Vesper.uasset',
    'Content/Project2090/Generated/SM_2090_Cinder.uasset',
    'Content/Project2090/Generated/SM_2090_Halo.uasset',
    'Content/Project2090/Generated/M_2090FieldFinish.uasset',
    'Content/Project2090/Generated/M_InfectedOrganic.uasset',
    'Content/Project2090/Generated/SM_InfectedCarapace.uasset',
    'Content/Project2090/Generated/SM_InfectedNodule.uasset'
)
if ($Mode -eq 'Preview') {
    $required += 'Content/Project2090/Generated/Lvl_2090_Intro.umap'
    if (!$PreflightOnly -and (Test-Path -LiteralPath (Join-Path $saved $StageName))) {
        throw "Preview stage $StageName already exists. Supply a fresh -StageName."
    }
} else {
    $required += @(
        'Content/Project2090/Generated/Lvl_01_AbandonedCity_Playable.umap',
        'Content/QuantumCharacter/Mesh/SKM_QuantumCharacter.uasset'
    )
}
$missing = @($required | Where-Object {
    !(Test-Path -LiteralPath (Join-Path $root $_) -PathType Leaf)
})
if ($missing.Count) { throw ("Required content missing; build not started: " + ($missing -join ', ')) }
& git -C $root lfs pull
if ($LASTEXITCODE -ne 0) { throw 'Git LFS pull failed.' }
& git -C $root lfs fsck
if ($LASTEXITCODE -ne 0) { throw 'Git LFS validation failed.' }
foreach ($asset in $required) {
    if ((Get-Item -LiteralPath (Join-Path $root $asset)).Length -lt 200) {
        throw "Required content is empty or an unexpanded LFS pointer: $asset"
    }
}
if ($PreflightOnly) {
    Write-Host "Preflight checks completed for $Mode at $revision. No compile, cook or package was attempted."
    return
}

$verify = Join-Path $PSScriptRoot 'Verify2090.ps1'
$production = Join-Path $PSScriptRoot 'Production2090.ps1'

function Get-ArchiveSnapshot {
    if (Test-Path -LiteralPath $saved -PathType Container) {
        Get-ChildItem -LiteralPath $saved -Directory | ForEach-Object { $_.FullName }
    }
}
function Find-NewArchive([string] $Pattern, [string[]] $Before) {
    $new = @(Get-ChildItem -LiteralPath $saved -Directory -Filter $Pattern |
        Where-Object { $_.FullName -notin $Before })
    if ($new.Count -ne 1) { throw "Expected exactly one new archive matching $Pattern." }
    return $new[0]
}
if ($Mode -eq 'Preview') {
    # Stage and test the isolated first-party development fixture, not the production route.
    $before = @(Get-ArchiveSnapshot)
    & $verify Stage -StageName $StageName -Engine $engineRoot
    & $verify Editor -StageName $StageName -Engine $engineRoot
    & $verify Package -StageName $StageName -Engine $engineRoot -Configuration Development -Preview
    $archive = Find-NewArchive "$StageName-Development-*" $before
    & $verify CheckPackage -StageName $StageName -Engine $engineRoot -ArchiveName $archive.Name
    $launch = 'start "" "%~dp0project_1_TLOU.exe"'
    $edition = 'Preview Development: short preview city and template character; not the original production campaign.'
} else {
    # Requires locally restored authorized content. No attempt to obtain vendor files.
    # Compile the project's editor module once before the Development and Shipping cooks.
    & (Join-Path $engineRoot 'Build\BatchFiles\Build.bat') project_1_TLOUEditor Win64 Development "-Project=$project" -WaitMutex -NoEngineChanges -NoHotReloadFromIDE -MaxParallelActions=3
    if ($LASTEXITCODE -ne 0) { throw "Production editor build exited with $LASTEXITCODE" }
    $before = @(Get-ArchiveSnapshot)
    & $production Package -Engine $engineRoot -Configuration Development
    $development = Find-NewArchive 'Production-Development-*' $before
    & $production CheckPackage -Engine $engineRoot -ArchiveName $development.Name
    $before = @(Get-ArchiveSnapshot)
    & $production Package -Engine $engineRoot -Configuration Shipping
    $archive = Find-NewArchive 'Production-Shipping-*' $before
    $launch = 'start "" "%~dp0project_1_TLOU.exe"'
    $edition = 'Production Shipping: development-route automation and shipping manifest validation completed; manual Shipping playtest still required.'
}
$windows = Join-Path $archive.FullName 'Windows'
$exe = Join-Path $windows 'project_1_TLOU.exe'
if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw 'Packaged launcher missing.' }
$manifest = (Get-Content -LiteralPath (Join-Path $windows 'Manifest_UFSFiles_Win64.txt') -Raw).Replace('\','/')
# Check the full package paths, including all explicitly cooked runtime assets.
foreach ($asset in $required) {
    $pattern = '(?m)(?:^|/)' + [regex]::Escape($asset) + '(?:\s|$)'
    if ($manifest -notmatch $pattern) { throw "Cooked manifest missing $asset." }
}
if ($Mode -eq 'Preview' -and $manifest -match '(?m)(?:^|/)Content/(?:Project2090/Generated/Lvl_01_AbandonedCity_Playable\.umap|QuantumCharacter/)') {
    throw 'Unexpected production content in the preview package.'
}
if ($Mode -eq 'Production' -and $manifest -match '(?m)(?:^|/)Content/Project2090/Generated/Lvl_2090_(Intro|TestMission)\.umap') {
    throw 'Unexpected development fixture in the production package.'
}
$containers = @(Get-ChildItem -LiteralPath $windows -Recurse -File |
    Where-Object { $_.Extension -in '.pak','.utoc','.ucas' })
if (!$containers.Count -or @($containers | Where-Object { $_.Length -le 0 }).Count) {
    throw 'Cooked game containers are missing or empty.'
}
$binaryDir = Join-Path $windows 'project_1_TLOU\Binaries\Win64'
$gameBinaries = @(Get-ChildItem -LiteralPath $binaryDir -File -Filter 'project_1_TLOU*.exe' |
    Where-Object { $_.Length -gt 0 })
if (!$gameBinaries.Count -or (Get-Item -LiteralPath $exe).Length -le 0) {
    throw 'Packaged game binary or bootstrap launcher is missing or empty.'
}
foreach ($toc in @($containers | Where-Object { $_.Extension -eq '.utoc' })) {
    $data = [IO.Path]::ChangeExtension($toc.FullName, '.ucas')
    if (!(Test-Path -LiteralPath $data -PathType Leaf) -or (Get-Item -LiteralPath $data).Length -le 0) {
        throw "IoStore data container missing or empty: $data"
    }
}
# Refuse obvious private or transient output instead of silently publishing it.
$unexpected = @(Get-ChildItem -LiteralPath $windows -Recurse -File -Force | Where-Object {
    $_.FullName.Substring($windows.Length + 1) -match '(^|[\\/])(?:Saved|Intermediate|DerivedDataCache|\.git)([\\/]|$)' -or
    $_.Extension -in '.log','.dmp','.sav' -or $_.Name -in '.env','credentials.json'
})
if ($unexpected.Count) { throw "Unexpected transient or private files in package: $($unexpected[0].FullName). Review build output before bundling." }
$prereq = @(Get-ChildItem -LiteralPath $windows -Recurse -File -Filter 'UEPrereqSetup_x64.exe')
$runtimeNote = if ($prereq.Count) {
    'If a runtime is missing, follow the release prerequisite instructions and verify the bundled Unreal prerequisite installer before running it.'
} else {
    'No bundled Unreal prerequisite installer was detected. The publisher must verify runtime requirements and document official installation sources before release.'
}
$cmd = Join-Path $windows 'Play Project-2090.cmd'
$notes = Join-Path $windows 'READ-ME-FIRST.txt'
$buildInfo = Join-Path $windows 'BUILD-INFO.txt'
foreach ($file in @($cmd,$notes,$buildInfo)) {
    if (Test-Path -LiteralPath $file) { throw "Refusing to overwrite $file" }
}
Set-Content -LiteralPath $cmd -Encoding ASCII -Value @(
    '@echo off',
    'cd /d "%~dp0"',
    'if not exist "%~dp0project_1_TLOU.exe" (',
    '  echo Extract the entire ZIP before playing.',
    '  pause',
    '  exit /b 1',
    ')',
    $launch
)
Set-Content -LiteralPath $notes -Encoding UTF8 -Value @(
    'PROJECT-2090 - Windows x64 prototype',
    $edition,
    'Extract the entire game ZIP. Double-click Play Project-2090.cmd and choose New Game.',
    'Keep all files together. Unreal Editor, Visual Studio and Git are not required to play a packaged game.',
    $runtimeNote,
    'Start with a lower graphics preset if necessary. Minimum hardware requirements are not established.',
    'If a launch error persists, report the release version, Windows version, GPU and error message. Do not share personal files or credentials.',
    'Do not disable security software or bypass an unexplained security warning.'
)
Set-Content -LiteralPath $buildInfo -Encoding ASCII -Value @(
    "Source revision: $revision",
    'Engine: Unreal Engine 5.8.4',
    "Edition: $Mode",
    $(if ($Mode -eq 'Production') { 'Content provenance: includes separately restored local assets; the source revision alone does not reproduce them.' } else { 'Content provenance: staged tracked preview assets.' }),
    'Package automation completed before this bundle was prepared.',
    'Manual clean-PC verification and redistribution review remain required.'
)
Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = Join-Path $saved ("Project-2090-{0}-{1}-Windows.zip" -f $Mode,$archive.Name)
if (Test-Path -LiteralPath $zip) { throw "ZIP already exists: $zip" }
# Keep a failed or interrupted archive visibly incomplete.
$partial = "$zip.partial"
if (Test-Path -LiteralPath $partial) { throw "Incomplete ZIP already exists: $partial. Use a new build." }
[IO.Compression.ZipFile]::CreateFromDirectory($windows,$partial,[IO.Compression.CompressionLevel]::Optimal,$false)
$check = [IO.Compression.ZipFile]::OpenRead($partial)
try {
    $entries = @{}
    foreach ($entry in $check.Entries) {
        $name = $entry.FullName.Replace('\','/')
        if ($name.EndsWith('/')) { continue }
        if ($entries.ContainsKey($name)) { throw "Duplicate ZIP entry: $name" }
        $entries[$name] = $entry
    }
    $files = @(Get-ChildItem -LiteralPath $windows -Recurse -File -Force)
    if ($entries.Count -ne $files.Count) { throw 'ZIP file count does not match staged files.' }
    foreach ($file in $files) {
        $relative = $file.FullName.Substring($windows.Length + 1).Replace('\','/')
        if (!$entries.ContainsKey($relative) -or $entries[$relative].Length -ne $file.Length) {
            throw "ZIP entry missing or size mismatch: $relative"
        }
        $stream = $entries[$relative].Open()
        try {
            $actual = (Get-FileHash -InputStream $stream -Algorithm SHA256).Hash
        } finally { $stream.Dispose() }
        $expected = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
        if ($actual -ne $expected) { throw "ZIP entry content mismatch: $relative" }
    }
} finally { $check.Dispose() }
$hash = Get-FileHash -LiteralPath $partial -Algorithm SHA256
# Only mark the archive complete after all entry checks have passed.
Move-Item -LiteralPath $partial -Destination $zip
Set-Content -LiteralPath "$zip.sha256" -Encoding ASCII -Value ("{0}  {1}" -f $hash.Hash,(Split-Path -Leaf $zip))
Write-Host "Candidate ZIP: $zip"
Write-Host "SHA256: $($hash.Hash)"
if ((Get-Item -LiteralPath $zip).Length -ge 2GB) {
    Write-Warning 'ZIP is not below 2 GiB. Check current GitHub per-asset limits and use authorized alternate hosting if necessary.'
}
Write-Host 'NOT PUBLISHED. Manually test the extracted ZIP on a clean Windows PC and verify distribution rights before uploading.'
