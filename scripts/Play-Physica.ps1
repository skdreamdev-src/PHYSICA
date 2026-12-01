<#
.SYNOPSIS
    Starts PHYSICA (the E=mc2 Mass-Energy Observatory) in a window, to play on this PC.

.DESCRIPTION
    Opens the game on the exhibit's map with the desktop visitor. There is no installable
    build yet: this PC's graphics chip cannot run the packaged game (shader model 6), so the game
    runs through the Unreal Editor program in game mode, with DirectX 11.

    Easiest: double-click "Play PHYSICA.bat" in the PHYSICA folder.
    Controls: see Documentation\HOW_TO_PLAY.md or the video guide in Documentation\Guide.
    To stop: close the window.

.EXAMPLE
    D:\PHYSICA\scripts\Play-Physica.ps1
    D:\PHYSICA\scripts\Play-Physica.ps1 -Width 1920 -Height 1080
#>
[CmdletBinding()]
param(
    [int]$Width = 1600,
    [int]$Height = 900,
    [switch]$Fullscreen,
    # For checks: render without a window and stop after this many seconds (0 = play normally).
    [switch]$Offscreen,
    [int]$QuitAfterSeconds = 0
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'PhysicaEnv.ps1')

$project = Get-PhysicaProjectFile
$engine = Resolve-PhysicaEngineRoot
$editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor.exe'
$built = Join-Path (Split-Path $project -Parent) 'Binaries\Win64\UnrealEditor-Physica.dll'
if (-not (Test-Path $built)) {
    throw "PHYSICA is not built yet. Run D:\PHYSICA\scripts\Build-Physica.ps1 once, then try again."
}

# This PC's Intel graphics driver (2020) is on Unreal's list of drivers with known problems, so the
# engine would stop at start-up with a warning dialog. Everything renders correctly with it (D-017
# reviews), so the launcher skips that dialog; updating the driver is still worthwhile.
$arguments = @("`"$project`"", '/Game/Maps/L_REL001_Observatory', '-game', "-ResX=$Width", "-ResY=$Height", '-dx11',
    '-ini:Engine:[SystemSettings]:r.WarnOfBadDrivers=0')
$arguments += if ($Fullscreen) { '-fullscreen' } else { '-windowed' }
if ($Offscreen) { $arguments += '-RenderOffScreen' }
if ($QuitAfterSeconds -gt 0) { $arguments += "`"-ExecCmds=Physica.QuitAfter $QuitAfterSeconds`"" }

Write-Host 'Starting PHYSICA. The window opens in about 30 seconds (longer the first time).'
Write-Host 'Look: hold the right mouse button. Walk: W A S D. Use the console: point and click, mouse wheel turns a dial.'
$process = Start-Process -FilePath $editor -ArgumentList $arguments -PassThru
if ($QuitAfterSeconds -gt 0) {
    $process.WaitForExit()
    exit $process.ExitCode
}
