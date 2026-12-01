<#
.SYNOPSIS
    Records the "how to use PHYSICA" video guide: a captioned, scripted visit of the real game.

.DESCRIPTION
    Starts the game on the slice map and runs the dev-only console command Physica.RecordGuide.
    The visitor looks around, walks to the console, then points at and uses its dials and buttons
    through the visitor's own interaction ray, with large captions and a visible pointer. One frame
    per step of 1/20 s (fixed time step) is saved, then scripts/make_guide_video.py adds title
    cards and encodes the MP4 with ffmpeg.

    -ForceRes keeps 1600x900 even when the Remote Desktop screen is smaller (the engine otherwise
    shrinks the window to fit it). Renders without a window by default (works while the Remote Desktop session is disconnected);
    -Windowed shows it while it records.

    Output: Documentation\Guide\PHYSICA_How_To_Use.mp4 (and a poster image); the frames and the
    log stay in TestResults\guide-<timestamp>\.

.EXAMPLE
    D:\PHYSICA\scripts\Record-Guide.ps1
#>
[CmdletBinding()]
param(
    [switch]$Windowed,
    [int]$TimeoutMinutes = 40
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'PhysicaEnv.ps1')
Assert-PhysicaShortPath

$repo = Get-PhysicaRepoRoot
$project = Get-PhysicaProjectFile
$engine = Resolve-PhysicaEngineRoot
$editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor.exe'
$runDir = New-PhysicaRunDirectory 'guide'
$log = Join-Path $runDir 'guide-editor.log'
$saved = Join-Path (Split-Path $project -Parent) 'Saved\Guide'

$arguments = @("`"$project`"", '/Game/Maps/L_REL001_Observatory', '-game', '-windowed', '-ResX=1600', '-ResY=900', '-ForceRes', '-dx11',
    '-UseFixedTimeStep', '-FPS=20', '-nosplash', '-unattended', '-NoSound', '-NoVerifyGC', "-abslog=`"$log`"",
    '"-ExecCmds=scalability 3,Physica.RecordGuide quit"')
if (-not $Windowed) { $arguments += '-RenderOffScreen' }

Write-Host 'Recording the guide (a few minutes)...'
$started = Get-Date
$process = Start-Process -FilePath $editor -ArgumentList $arguments -PassThru
if (-not $process.WaitForExit($TimeoutMinutes * 60 * 1000)) {
    Stop-Process -Id $process.Id -Force
    throw "Timed out after $TimeoutMinutes min; see $log"
}
$seconds = [int]((Get-Date) - $started).TotalSeconds
$manifestPath = Join-Path $saved 'guide.json'
if (-not (Test-Path $manifestPath)) {
    throw "No guide.json (exit $($process.ExitCode), ${seconds}s); see $log"
}
Copy-Item -Path $saved -Destination (Join-Path $runDir 'Guide') -Recurse -Force
$manifest = Get-Content $manifestPath -Raw | ConvertFrom-Json
Write-Host ("  {0} of {1} frames, presses all accepted: {2}, {3} s" -f $manifest.frames_written, $manifest.frames_requested, $manifest.all_presses_accepted, $seconds)
if (-not $manifest.complete -or -not $manifest.all_presses_accepted) {
    $manifest.presses | ForEach-Object { Write-Host "  $_" }
    throw "The recording is incomplete; see $log"
}

$out = Join-Path $repo 'Documentation\Guide'
New-Item -ItemType Directory -Force -Path $out | Out-Null
& python -I (Join-Path $PSScriptRoot 'make_guide_video.py') (Join-Path $runDir 'Guide') $out
if ($LASTEXITCODE -ne 0) { throw 'Making the video failed.' }
Write-Host "Guide: $out" -ForegroundColor Green
