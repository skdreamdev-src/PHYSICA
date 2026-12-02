<#
.SYNOPSIS
    Records the video guides: "controls" (how to use PHYSICA) and "explainer" (E = mc2 in plain
    words, following the guided tour). Both are captioned, scripted visits of the real game.

.DESCRIPTION
    Starts the game on the slice map and runs the dev-only console command Physica.RecordGuide.
    The visitor looks around, walks to the console, then points at and uses its dials and buttons
    through the visitor's own interaction ray, with large captions and a visible pointer. One frame
    per step of 1/20 s (fixed time step) is saved, then scripts/make_guide_video.py adds title
    cards and encodes the MP4 with ffmpeg.

    -ForceRes keeps 1600x900 even when the Remote Desktop screen is smaller (the engine otherwise
    shrinks the window to fit it). Renders without a window by default (works while the Remote Desktop session is disconnected);
    -Windowed shows it while it records.

    -ResumeFrom N (one video only) keeps frames 0..N-1 from the last recording of that video, made with
    the same build and content: the visit is replayed at full speed and only the later frames are
    saved. Use it when a long recording stopped part-way (for example, other programs were using the
    graphics card and it hit the time limit).

    Output: Documentation\Guide\PHYSICA_How_To_Use.mp4 and PHYSICA_E_mc2_Explained.mp4 (each with a
    poster image and subtitles); the frames and logs stay in TestResults\guide-<timestamp>\.

.EXAMPLE
    D:\PHYSICA\scripts\Record-Guide.ps1
    D:\PHYSICA\scripts\Record-Guide.ps1 -Video explainer
    D:\PHYSICA\scripts\Record-Guide.ps1 -Video explainer -ResumeFrom 1990
#>
[CmdletBinding()]
param(
    [ValidateSet('controls', 'explainer', 'all')]
    [string]$Video = 'all',
    [switch]$Windowed,
    [int]$TimeoutMinutes = 40,
    [int]$ResumeFrom = 0
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'PhysicaEnv.ps1')
Assert-PhysicaShortPath

$repo = Get-PhysicaRepoRoot
$project = Get-PhysicaProjectFile
$engine = Resolve-PhysicaEngineRoot
$editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor.exe'
$runDir = New-PhysicaRunDirectory 'guide'
$out = Join-Path $repo 'Documentation\Guide'
New-Item -ItemType Directory -Force -Path $out | Out-Null
$videos = if ($Video -eq 'all') { @('controls', 'explainer') } else { @($Video) }
if ($ResumeFrom -gt 0 -and $videos.Count -ne 1) { throw '-ResumeFrom needs a single -Video.' }
$from = if ($ResumeFrom -gt 0) { " from=$ResumeFrom" } else { '' }

foreach ($name in $videos) {
    $log = Join-Path $runDir "$name-editor.log"
    $saved = Join-Path (Split-Path $project -Parent) "Saved\Guide\$name"
    $arguments = @("`"$project`"", '/Game/Maps/L_REL001_Observatory', '-game', '-windowed', '-ResX=1600', '-ResY=900', '-ForceRes', '-dx11',
        '-UseFixedTimeStep', '-FPS=20', '-nosplash', '-unattended', '-NoSound', '-NoVerifyGC', "-abslog=`"$log`"",
        "`"-ExecCmds=scalability 3,Physica.RecordGuide $name$from quit`"")
    if (-not $Windowed) { $arguments += '-RenderOffScreen' }

    Write-Host "Recording the '$name' video (several minutes)..."
    $started = Get-Date
    $process = Start-Process -FilePath $editor -ArgumentList $arguments -PassThru
    if (-not $process.WaitForExit($TimeoutMinutes * 60 * 1000)) {
        Stop-Process -Id $process.Id -Force
        throw "Timed out after $TimeoutMinutes min; see $log"
    }
    $seconds = [int]((Get-Date) - $started).TotalSeconds
    $manifestPath = Join-Path $saved 'guide.json'
    if (-not (Test-Path $manifestPath)) {
        throw "No guide.json for '$name' (exit $($process.ExitCode), ${seconds}s); see $log"
    }
    $copy = Join-Path $runDir $name
    Copy-Item -Path $saved -Destination $copy -Recurse -Force
    $manifest = Get-Content $manifestPath -Raw | ConvertFrom-Json
    Write-Host ("  {0} of {1} frames, all actions accepted: {2}, {3} s" -f $manifest.frames_written, $manifest.frames_requested, $manifest.all_presses_accepted, $seconds)
    if (-not $manifest.complete -or -not $manifest.all_presses_accepted) {
        $manifest.presses | ForEach-Object { Write-Host "  $_" }
        throw "The '$name' recording is incomplete; see $log"
    }
    & python -I (Join-Path $PSScriptRoot 'make_guide_video.py') $copy $out
    if ($LASTEXITCODE -ne 0) { throw "Making the '$name' video failed." }
}
Write-Host "Guides: $out" -ForegroundColor Green
