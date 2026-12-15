# Development preview only. Use Production2090.ps1 for the real campaign.
# The isolated project receives checked-out template and first-party assets only.
[CmdletBinding()]
param(
    [Parameter(Mandatory, Position = 0)]
    [ValidateSet('Stage','Sync','Editor','Generate','Test','Package','CheckPackage')]
    [string] $Step,
    [ValidatePattern('^P[0-9]{2,5}$')]
    [string] $StageName = 'P90',
    [string] $Engine = (Join-Path $env:USERPROFILE 'Epic Games\UE_5.8\Engine'),
    [ValidateSet('Development','Shipping')]
    [string] $Configuration = 'Development',
    [string[]] $Maps = @(),
    [string[]] $Tests = @(),
    [string] $TestMap,
    [ValidatePattern('^P[0-9]{2,5}-Development-[0-9]{8}-[0-9]{6}$')]
    [string] $ArchiveName,
    [switch] $Render,
    [switch] $Preview
)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$project = 'project_1_TLOU.uproject'
$saved = Join-Path $root 'Saved'
$stage = Join-Path $saved $StageName
$stagedProject = Join-Path $stage $project
$marker = Join-Path $stage '.verify2090'
$identity = "Project2090 isolated staging v2 | $root | $StageName"

function Assert-PlainPath([string] $path) {
    if ((Test-Path -LiteralPath $path) -and
        (([IO.File]::GetAttributes($path) -band [IO.FileAttributes]::ReparsePoint) -ne 0)) {
        throw "Refusing to follow a link at $path"
    }
}

function Copy-ProjectFile([string] $relative) {
    if ($relative -notmatch '^[A-Za-z0-9_./ -]+$' -or $relative -match '(^/|//|(^|/)\.\.?(/|$)|[. ]/)') {
        throw "Unexpected project path $relative"
    }
    $from = $root
    $to = $stage
    foreach ($part in $relative.Split('/')) {
        $from = Join-Path $from $part
        $to = Join-Path $to $part
        Assert-PlainPath $from
        Assert-PlainPath $to
    }
    $source = [IO.FileInfo]::new($from)
    if (!$source.Exists) { throw "Missing checkout file $relative" }
    if ($relative -like 'Content/*' -and $source.Length -lt 200) {
        throw "Asset appears to be an unexpanded LFS pointer at $relative"
    }
    $dest = [IO.FileInfo]::new($to)
    if (!$dest.Exists -or $source.Length -ne $dest.Length -or $source.LastWriteTimeUtc -ne $dest.LastWriteTimeUtc) {
        if ($dest.Exists -and $source.Length -eq $dest.Length -and
            (Get-FileHash -LiteralPath $from).Hash -eq (Get-FileHash -LiteralPath $to).Hash) { return }
        [void][IO.Directory]::CreateDirectory($dest.DirectoryName)
        [IO.File]::Copy($from, $to, $true)
        # A staged source change can predate an object produced by a running build.
        if ($relative -like 'Source/*') { [IO.File]::SetLastWriteTimeUtc($to, [DateTime]::UtcNow) }
    }
}

function Get-CheckoutFiles([string[]] $gitArgs) {
    $files = & git -C $root ls-files @gitArgs
    if ($LASTEXITCODE -ne 0 -or !$files) { throw 'Unable to list project checkout files.' }
    return $files
}

if (!(Test-Path -LiteralPath (Join-Path $root $project) -PathType Leaf)) { throw 'Wrong project root.' }
Assert-PlainPath $saved
Assert-PlainPath $stage
Assert-PlainPath $marker
if ($Step -eq 'Stage') {
    if (Test-Path -LiteralPath $stage) { throw "$stage already exists. Use Sync or a fresh -StageName." }
    [void][IO.Directory]::CreateDirectory($stage)
    $allowed = @('Characters','Input','LevelPrototyping','ThirdPerson','Variant_Combat','Variant_Platforming',
        'Variant_SideScrolling','Project2090/Generated','Project2090/Audio')
    foreach ($template in @('ThirdPerson','Variant_Combat','Variant_Platforming','Variant_SideScrolling')) {
        $allowed += @("__ExternalActors__/$template","__ExternalObjects__/$template")
    }
    $paths = $allowed | ForEach-Object { "Content/$_/" }
    $assets = Get-CheckoutFiles (@('--') + $paths)
    foreach ($file in $assets) {
        if ($file -notmatch '\.(umap|uasset)$' -or $file -match '/Lvl_01_AbandonedCity_Playable\.umap$') {
            throw "Unexpected content in tracked subset at $file"
        }
        Copy-ProjectFile $file
    }
    Write-Host "Staged $($assets.Count) tracked assets."
} elseif (!(Test-Path -LiteralPath $marker -PathType Leaf) -or [IO.File]::ReadAllText($marker) -ne $identity) {
    throw "No matching isolated staging marker at $stage. Run Stage first."
}

if ($Step -in @('Stage','Sync')) {
    $sources = Get-CheckoutFiles @('--cached','--others','--exclude-standard','--','Source/','Config/')
    foreach ($file in $sources) {
        if ($file -match '^(Source/.+\.(cs|h|cpp|inl)|Config/.+\.ini)$') { Copy-ProjectFile $file }
    }
    Copy-ProjectFile $project
    # The staged Development build opens the preview even when the player runs
    # the EXE without arguments. The original checkout keeps the production default.
    $routeHeader = Join-Path $stage 'Source/project_1_TLOU/Project2090Route.h'
    $sourceRouteHeader = Join-Path $root 'Source/project_1_TLOU/Project2090Route.h'
    Assert-PlainPath $routeHeader
    Assert-PlainPath $sourceRouteHeader
    $routeText = [IO.File]::ReadAllText($sourceRouteHeader)
    if ($routeText -notmatch '(?m)^#define PROJECT2090_STAGED_PREVIEW 0\r?$') {
        throw 'Expected the unmodified default preview definition in the source route header.'
    }
    $routeText = $routeText.Replace('#define PROJECT2090_STAGED_PREVIEW 0','#define PROJECT2090_STAGED_PREVIEW 1')
    [IO.File]::WriteAllText($routeHeader, $routeText, [Text.UTF8Encoding]::new($false))
    # Only the disposable development checkout points at the test street.
    $previewConfig = Join-Path $stage 'Config/DefaultGame.ini'
    Assert-PlainPath $previewConfig
    $ini = [IO.File]::ReadAllText($previewConfig).Replace('/Generated/Lvl_01_AbandonedCity_Playable','/Generated/Lvl_2090_Intro')
    [IO.File]::WriteAllText($previewConfig, $ini, [Text.UTF8Encoding]::new($false))
    foreach ($map in $Maps) {
        if ($map -notmatch '^Lvl_(2090|02|03)_[A-Za-z0-9_]+$') { throw "Unexpected first-party map name $map" }
        Copy-ProjectFile "Content/Project2090/Generated/$map.umap"
    }
    if ($Step -eq 'Stage') { [IO.File]::WriteAllText($marker, $identity) }
    Write-Host "Ready at $stagedProject"
    return
}

Assert-PlainPath $stagedProject
if (!(Test-Path -LiteralPath $stagedProject -PathType Leaf)) { throw 'Missing staged project.' }
$routeHeader = Join-Path $stage 'Source/project_1_TLOU/Project2090Route.h'
Assert-PlainPath $routeHeader
if (!(Test-Path -LiteralPath $routeHeader -PathType Leaf) -or
    [IO.File]::ReadAllText($routeHeader) -notmatch '(?m)^#define PROJECT2090_STAGED_PREVIEW 1\r?$') {
    throw 'Staged preview definition missing. Use a fresh Stage or Sync before building.'
}
$batch = Join-Path $Engine 'Build\BatchFiles'
if ($Step -eq 'Editor') {
    & (Join-Path $batch 'Build.bat') project_1_TLOUEditor Win64 Development "-Project=$stagedProject" -WaitMutex -NoEngineChanges -NoHotReloadFromIDE -MaxParallelActions=3
    if ($LASTEXITCODE -ne 0) { throw "Editor build exited with $LASTEXITCODE" }
} elseif ($Step -eq 'Generate') {
    $editor = Join-Path $Engine 'Binaries\Win64\UnrealEditor-Cmd.exe'
    $log = Join-Path $stage ("Depths-{0}.log" -f (Get-Date -Format yyyyMMdd-HHmmssfff))
    & $editor $stagedProject -run=Project2090BuildDepths -unattended -nop4 -nosplash -nullrhi -nosound -NoCrashReports "-abslog=$log"
    if ($LASTEXITCODE -ne 0 -or !(Select-String -LiteralPath $log -Pattern 'Depths navigation verified' -Quiet)) {
        throw "Map generation or navigation verification failed. See $log"
    }
    foreach ($asset in @('Lvl_2090_Depths.umap','M_2090Weathered.uasset')) {
        $path = Join-Path $stage "Content\Project2090\Generated\$asset"
        if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing generated asset $path" }
    }
    Write-Host "Map and material verified under $stage. See $log"
} elseif ($Step -eq 'Package') {
    if (!$Preview -or $Configuration -ne 'Development') {
        throw 'This script only builds a development fixture with -Preview. Use Scripts/Production2090.ps1 Package for the original city and Quantum.'
    }
    $archive = Join-Path $saved ("{0}-{1}-{2}" -f $StageName, $Configuration, (Get-Date -Format yyyyMMdd-HHmmss))
    if (Test-Path -LiteralPath $archive) { throw "Archive already exists at $archive" }
    # Cook packages to local files. Staging still builds IoStore containers, with no dependency
    # on the Zen server retaining every cooked chunk until UnrealPak requests it.
    & (Join-Path $batch 'RunUAT.bat') -nocompileuat BuildCookRun "-project=$stagedProject" -noP4 -platform=Win64 `
        "-clientconfig=$Configuration" -build -cook '-AdditionalCookerOptions=-SkipZenStore' -stage -pak -prereqs -archive "-archivedirectory=$archive" -unattended -utf8output
    if ($LASTEXITCODE -ne 0) { throw "Windows package exited with $LASTEXITCODE" }
    $exe = Join-Path $archive 'Windows\project_1_TLOU.exe'
    if (!(Test-Path -LiteralPath $exe -PathType Leaf)) { throw "Expected packaged executable missing at $exe" }
    Write-Host "Development preview only. Launch $exe directly; no preview argument is required."
} else {
    $defaults = [ordered]@{
        'Project2090.Batch4.FrontEndSmoke'    = 'Lvl_2090_MainMenu'
        'Project2090.Batch4.IntroSmoke'       = 'Lvl_2090_Intro'
        'Project2090.Gameplay.ThirdPersonSmoke' = 'Lvl_ThirdPerson'
        'Project2090.Gameplay.InfectedSmoke'  = 'Lvl_ThirdPerson'
        'Project2090.Gameplay.InfectedAppearance' = 'Lvl_2090_Intro'
        'Project2090.Gameplay.MissionSmoke'   = 'Lvl_2090_TestMission'
        'Project2090.Audio.Smoke'             = 'Lvl_2090_Intro'
        'Project2090.Audio.Variants'          = 'Lvl_2090_Intro'
        'Project2090.Campaign.Depths'         = 'Lvl_2090_Depths'
    }
    $standalone = $Step -eq 'CheckPackage'
    if ($standalone) {
        if (!$ArchiveName -or !$ArchiveName.StartsWith("$StageName-Development-")) { throw 'Supply a Development -ArchiveName from this stage.' }
        $archive = Join-Path $saved $ArchiveName
        $windows = Join-Path $archive 'Windows'
        $launcher = Join-Path $windows 'project_1_TLOU.exe'
        foreach ($part in @($archive,$windows,$launcher)) { Assert-PlainPath $part }
        if (!(Test-Path -LiteralPath $launcher -PathType Leaf)) { throw "No launcher at $launcher" }
        $profile = Join-Path $stage ("Saved\Checks\Cooked-{0}" -f (Get-Date -Format yyyyMMdd-HHmmssfff))
        if (Test-Path -LiteralPath $profile) { throw "Profile already exists at $profile" }
        [void][IO.Directory]::CreateDirectory($profile)
        if (!$Tests) { $Tests = @('Project2090.Batch4.FrontEndSmoke','Project2090.Batch4.IntroSmoke','Project2090.Campaign.Depths') }
        $checkPrefs = $false
    }
    if (!$Tests) { $Tests = @($defaults.Keys) }
    $failed = @()
    foreach ($test in $Tests) {
        if ($test -notmatch '^Project2090\.[A-Za-z0-9_.]+$') { throw "Unexpected test name $test" }
        $map = if ($TestMap) { $TestMap } else { $defaults[$test] }
        if (!$map -or $map -notmatch '^Lvl_(2090|02|03|ThirdPerson)[A-Za-z0-9_]*$') { throw "Supply -TestMap for $test" }
        $level = if ($map -eq 'Lvl_ThirdPerson') { "/Game/ThirdPerson/$map" } else { "/Game/Project2090/Generated/$map" }
        if ($test -in @('Project2090.Campaign.Depths','Project2090.Batch4.IntroSmoke')) { $level += '?Campaign2090' }
        if ($standalone) {
            $log = Join-Path $profile "$test.log"
            $options = @()
            # Boot the packaged default map without a URL override for the menu test.
            if ($test -ne 'Project2090.Batch4.FrontEndSmoke') { $options += $level }
            if ($test -eq 'Project2090.Batch4.FrontEndSmoke') { $options += '-Write2090Prefs' }
            if ($test -eq 'Project2090.Batch4.IntroSmoke' -and $checkPrefs) { $options += '-Check2090Prefs' }
        } else {
            $profile = "$stage\Saved\Checks\$test"
            $log = Join-Path $stage ("{0}-{1}.log" -f $test, (Get-Date -Format yyyyMMdd-HHmmssfff))
            $options = @($stagedProject,$level,'-game')
        }
        $options += @('-NoCrashReports','-NoTrace',"-UserDir=$profile",'-unattended','-nop4','-nosplash',
            "-ExecCmds=Automation RunTests $test",'-TestExit=Automation Test Queue Empty',"-abslog=$log")
        if ($test -eq 'Project2090.Gameplay.InfectedSmoke') { $options += '-ini:Engine:[/Script/NavigationSystem.RecastNavMesh]:RuntimeGeneration=Dynamic' }
        if ($Render) {
            $options += @('-ResX=1920','-ResY=1080','-Windowed','-ForceRes')
            if ($test -eq 'Project2090.Campaign.Depths') { $options += '-CampaignCapture' }
            if ($test -eq 'Project2090.Batch4.IntroSmoke') { $options += '-Batch4Capture' }
            if ($test -eq 'Project2090.Gameplay.InfectedAppearance') { $options += '-CaptureInfected' }
        }
        if ($Render -or $test -eq 'Project2090.Audio.Smoke') { $options += '-RenderOffscreen' } else { $options += '-nullrhi' }
        if ($test -notlike 'Project2090.Audio.*' -and !($standalone -and $Render)) { $options += '-nosound' }
        Write-Host "Testing $test on $level. Log at $log"
        if ($standalone) {
            $quoted = $options | ForEach-Object { if ($_ -match '\s') { '"' + $_ + '"' } else { $_ } }
            $process = Start-Process -FilePath $launcher -ArgumentList $quoted -WorkingDirectory $windows -WindowStyle Hidden -PassThru -Wait
            $code = $process.ExitCode
            if ($test -eq 'Project2090.Batch4.FrontEndSmoke' -and $code -eq 0) { $checkPrefs = $true }
        } else {
            & (Join-Path $Engine 'Binaries\Win64\UnrealEditor-Cmd.exe') @options
            $code = $LASTEXITCODE
        }
        if ($code -ne 0 -or !(Test-Path -LiteralPath $log) -or
            !(Select-String -LiteralPath $log -Pattern ('Test Completed.*Result=\{Success\}.*' + [regex]::Escape($test)) -Quiet)) {
            $failed += $test
        }
    }
    if ($failed) { throw "Tests missing a successful result or exiting abnormally: $($failed -join ', ')" }
}
