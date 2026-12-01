<#
.SYNOPSIS
    Renders the Mass-Energy Observatory in the real engine and saves screenshots for visual review (D-017).
.DESCRIPTION
    Starts the editor in game mode on the slice map (/Game/Maps/L_REL001_Observatory, built by
    scripts/Build-SliceMap.ps1; the engine's lit template level if it is missing) and runs the
    dev-only console command "Physica.Showcase": it drives the exhibit through its states and
    saves one screenshot per shot plus manifest.json (what the exhibit and its panel showed).

    Sets:
      desktop  1600x900, first-person and overview shots.
      vr       1024x1024 per eye, 100-degree field of view, eyes 64 mm apart, standing and seated.
               A simulated headset view: no lens distortion, head motion or frame timing.
      play     1600x900, the game as a desktop visitor sees it: the visitor's own view, HUD and
               panel, aiming at the Run button and pressing it through the visitor's interaction ray.

    Rendering: -Rhi dx11 (default) uses this PC's GPU at shader model 5; -Rhi warp uses Microsoft's
    software Direct3D 12 renderer on the CPU (slow, but needs no GPU at all).
    Results are copied to TestResults\visual-<timestamp>\<set>\.

    -Offscreen renders without a window (-RenderOffScreen). Use it when the Remote Desktop
    session is disconnected: a windowed run then blocks while starting up.
.EXAMPLE
    D:\PHYSICA\scripts\Capture-Showcase.ps1
    D:\PHYSICA\scripts\Capture-Showcase.ps1 -Set vr -Rhi warp
#>
[CmdletBinding()]
param(
    [ValidateSet('desktop', 'vr', 'play', 'all')]
    [string]$Set = 'all',
    [ValidateSet('dx11', 'dx12', 'warp')]
    [string]$Rhi = 'dx11',
    [ValidateRange(0, 4)]
    [int]$Scalability = 3,
    [int]$TimeoutMinutes = 90,
    [switch]$Offscreen
)
. "$PSScriptRoot\PhysicaEnv.ps1"
Assert-PhysicaShortPath
$runDir = New-PhysicaRunDirectory 'visual'
$engine = Resolve-PhysicaEngineRoot
$editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor.exe'
$project = Get-PhysicaProjectFile
$savedRoot = Join-Path (Split-Path $project -Parent) 'Saved\Showcase'
$rhiArgs = switch ($Rhi) { 'dx11' { @('-dx11') } 'dx12' { @('-dx12') } 'warp' { @('-dx12', '-warp') } }
if ($Offscreen) { $rhiArgs += '-RenderOffScreen' }
$sets = if ($Set -eq 'all') { @('desktop', 'vr', 'play') } else { @($Set) }
$sliceMap = Join-Path (Split-Path $project -Parent) 'Content\Maps\L_REL001_Observatory.umap'
$map = if (Test-Path $sliceMap) { '/Game/Maps/L_REL001_Observatory' } else { '/Engine/Maps/Templates/Template_Default' }
$failed = 0

foreach ($name in $sets) {
    $res = if ($name -eq 'vr') { @(1024, 1024) } else { @(1600, 900) }
    $log = Join-Path $runDir "$name-editor.log"
    $arguments = @("`"$project`"", $map, '-game', '-windowed',
        "-ResX=$($res[0])", "-ResY=$($res[1])", '-ForceRes', '-nosplash', '-unattended', '-NoSound', '-NoVerifyGC') + $rhiArgs +
        @("-abslog=`"$log`"", "`"-ExecCmds=scalability $Scalability,Physica.Showcase $name quit`"")
    Write-Host "Capturing '$name' on $map ($($res[0])x$($res[1]), $Rhi, scalability $Scalability)..."
    $started = Get-Date
    $process = Start-Process -FilePath $editor -ArgumentList $arguments -PassThru
    if (-not $process.WaitForExit($TimeoutMinutes * 60 * 1000)) {
        Stop-Process -Id $process.Id -Force
        Write-Host "  timed out after $TimeoutMinutes min; see $log" -ForegroundColor Red
        $failed++
        continue
    }
    $seconds = [int]((Get-Date) - $started).TotalSeconds
    $source = Join-Path $savedRoot $name
    $manifestPath = Join-Path $source 'manifest.json'
    if (-not (Test-Path $manifestPath)) {
        Write-Host "  no manifest (exit $($process.ExitCode), $seconds s); see $log" -ForegroundColor Red
        $failed++
        continue
    }
    $dest = Join-Path $runDir $name
    Copy-Item -Path $source -Destination $dest -Recurse -Force
    $manifest = Get-Content $manifestPath -Raw | ConvertFrom-Json
    $color = if ($manifest.complete) { 'Green' } else { 'Red' }
    Write-Host ("  {0}: {1} shots, {2} on {3}, {4} s -> {5}" -f $(if ($manifest.complete) { 'done' } else { 'INCOMPLETE' }),
        @($manifest.shots).Count, $manifest.rhi, $manifest.adapter, $seconds, $dest) -ForegroundColor $color
    if (-not $manifest.complete) { $failed++ }
}
Write-Host "Results: $runDir"
exit $(if ($failed -eq 0) { 0 } else { 1 })
