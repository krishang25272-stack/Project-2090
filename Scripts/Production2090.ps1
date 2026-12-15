# The production checkout is the only source of the original city and Quantum.
# Keep all test profiles and local archives under Saved and out of source control.
[CmdletBinding()]
param(
    [Parameter(Mandatory,Position=0)]
    [ValidateSet('TestEditor','TestResume','Package','CheckPackage')]
    [string] $Step,
    [ValidateSet('Development','Shipping')]
    [string] $Configuration = 'Development',
    [ValidatePattern('^Production-(Development|Shipping)-[0-9]{8}-[0-9]{6}$')]
    [string] $ArchiveName,
    [ValidateSet('City','Depths','Both')]
    [string] $Chapter = 'Both',
    [switch] $Render,
    [switch] $Showcase,
    [string] $Engine = (Join-Path $env:USERPROFILE 'Epic Games\UE_5.8\Engine')
)
$ErrorActionPreference = 'Stop'
if ($Showcase) {
    if ($Step -notin 'TestEditor','CheckPackage' -or $Chapter -eq 'Depths') { throw 'Showcase requires a production city test.' }
    $Render = $true
}
$root = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$project = Join-Path $root 'project_1_TLOU.uproject'
$saved = Join-Path $root 'Saved'
$core = @('Project2090/Generated/Lvl_2090_MainMenu.umap',
    'Project2090/Generated/Lvl_01_AbandonedCity_Playable.umap',
    'Project2090/Generated/Lvl_2090_Depths.umap',
    'QuantumCharacter/Mesh/SKM_QuantumCharacter.uasset',
    'Project2090/Generated/ABP_2090EquipmentLayer.uasset',
    'Project2090/Generated/M_2090Weathered.uasset',
    'Project2090/Generated/M_ArcadeDistortion.uasset',
    'Project2090/Generated/M_2090FieldFinish.uasset',
    'Project2090/Generated/SM_2090_Vesper.uasset',
    'Project2090/Generated/SM_2090_Cinder.uasset',
    'Project2090/Generated/SM_2090_Halo.uasset',
    'Project2090/Generated/M_InfectedOrganic.uasset',
    'Project2090/Generated/SM_InfectedCarapace.uasset',
    'Project2090/Generated/SM_InfectedNodule.uasset')
if ($Step -ne 'CheckPackage') {
    foreach ($asset in $core) {
        $file = [IO.FileInfo]::new((Join-Path $root "Content/$asset"))
        if (!$file.Exists -or $file.Length -lt 200) { throw "Missing local production content at $file" }
    }
}
if ($Step -eq 'Package') {
    $ArchiveName = 'Production-{0}-{1}' -f $Configuration,(Get-Date -Format yyyyMMdd-HHmmss)
    $archive = Join-Path $saved $ArchiveName
    if (Test-Path -LiteralPath $archive) { throw "Archive name already used at $archive" }
    Write-Host "Packaging $project into $archive"
    $uat = Join-Path $Engine 'Build\BatchFiles\RunUAT.bat'
    $uatArgs = @('-nocompileuat','BuildCookRun',"-project=$project",'-noP4','-platform=Win64',
        "-clientconfig=$Configuration",'-build','-cook','-AdditionalCookerOptions=-SkipZenStore',
        '-stage','-pak','-prereqs','-archive',"-archivedirectory=$archive",'-unattended','-utf8output')
    & $uat @uatArgs
    if ($LASTEXITCODE -ne 0) { throw "Production BuildCookRun failed with $LASTEXITCODE" }
}
$useEditor = $Step -in @('TestEditor','TestResume')
if (!$useEditor) {
    if (!$ArchiveName) { throw 'Specify the production -ArchiveName under Saved.' }
    $windows = Join-Path $saved "$ArchiveName/Windows"
    $launcher = Join-Path $windows 'project_1_TLOU.exe'
    if (!(Test-Path -LiteralPath $launcher -PathType Leaf)) { throw "Missing $launcher" }
    $manifest = (Get-Content -LiteralPath (Join-Path $windows 'Manifest_UFSFiles_Win64.txt') -Raw).Replace('\','/')
    foreach ($asset in $core) {
        $pattern = '(?m)(?:^|/)' + [regex]::Escape("Content/$asset") + '(?:\s|$)'
        if ($manifest -notmatch $pattern) { throw "Production cook omitted $asset" }
    }
    if ($manifest -match '(?m)(?:^|/)Content/Project2090/Generated/Lvl_2090_(Intro|TestMission)\.umap(?:\s|$)') {
        throw 'Unexpected preview map in production'
    }
    Write-Host "Verified production manifest at $windows"
    if ($Step -eq 'Package') { Write-Host "Launcher at $launcher"; return }
    if ($ArchiveName -notlike 'Production-Development-*') { throw 'Automation requires a Development archive.' }
}

$profile = Join-Path $saved ('ProductionCheck-' + (Get-Date -Format yyyyMMdd-HHmmssfff))
if (Test-Path -LiteralPath $profile) { throw 'Test profile must be new.' }
[void][IO.Directory]::CreateDirectory($profile)
$cases = if ($Step -eq 'TestResume') { 'Write','Read' } elseif ($Chapter -eq 'Both') { 'City','Depths' } else { $Chapter }
foreach ($item in $cases) {
    $options = @()
    if ($useEditor) { $options += $project }
    if ($Step -eq 'TestResume') {
        $test = 'Project2090.Production.Resume'
        if ($item -eq 'Write') { $options += '-Write2090Prefs' } else { $options += '-Check2090Prefs' }
    } elseif ($item -eq 'Depths') {
        $options += '/Game/Project2090/Generated/Lvl_2090_Depths?Campaign2090'
        $test = 'Project2090.Campaign.Depths'
    } else {
        # No URL override. New Game must resolve the real city from the default menu.
        $test = 'Project2090.Production.Route'
    }
    $log = Join-Path $profile "$item.log"
    $options += @('-game','-Project2090ProductionCheck',"-UserDir=$profile","-abslog=$log",
        '-nosound','-unattended','-nop4','-nosplash','-NoTrace','-NoCrashReports',
        "-ExecCmds=Automation RunTests $test",'-TestExit=Automation Test Queue Empty')
    if ($Render) {
        $options += @('-RenderOffscreen','-Windowed','-ForceRes','-ResX=1920','-ResY=1080')
        if ($item -eq 'City') {
            $options += '-ProductionCapture'
            if ($Showcase) { $options += '-Showcase2090' }
        } elseif ($item -eq 'Depths') { $options += '-CampaignCapture' }
    } else { $options += '-nullrhi' }
    Write-Host "Running $test with log $log"
    if ($useEditor) {
        & (Join-Path $Engine 'Binaries\Win64\UnrealEditor-Cmd.exe') @options
        $code = $LASTEXITCODE
    } else {
        $quoted = $options | ForEach-Object { if ($_ -match '\s') { '"' + $_ + '"' } else { $_ } }
        $process = Start-Process -FilePath $launcher -WorkingDirectory $windows -ArgumentList $quoted -WindowStyle Hidden -Wait -PassThru
        $code = $process.ExitCode
    }
    $passed = 'Test Completed.*Result=\{Success\}.*' + [regex]::Escape($test)
    if ($code -ne 0 -or !(Test-Path -LiteralPath $log) -or !(Select-String -LiteralPath $log -Pattern $passed -Quiet) -or
        (Select-String -LiteralPath $log -Pattern 'LoadMap: .*Lvl_2090_Intro\b|Campaign binding failed' -Quiet)) {
        throw "Production check failed. See $log"
    }
}
