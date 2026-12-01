<#
.SYNOPSIS
    Builds the playable slice map /Game/Maps/L_REL001_Observatory, headless.

.DESCRIPTION
    Runs the PhysicaBuildSliceMap commandlet (PhysicaEditor module): the engine's lit default
    template with the Mass-Energy Observatory at the origin and the player start in front of
    its console. The game's default map (DefaultEngine.ini) is this map.

    Run after scripts/Import-ArtAsset.ps1 and scripts/Build-ArtMaterials.ps1. Check the result
    with scripts/Capture-Showcase.ps1 -Set play.

.EXAMPLE
    D:\PHYSICA\scripts\Build-SliceMap.ps1
#>
[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'PhysicaEnv.ps1')
Assert-PhysicaShortPath

$repo = Get-PhysicaRepoRoot
$runDir = Join-Path $repo ("TestResults\slicemap-{0}" -f (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Force -Path $runDir | Out-Null
$log = Join-Path $runDir 'slicemap.log'

$engine = Resolve-PhysicaEngineRoot
$editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'

Write-Host "Building the slice map ..."
$started = Get-Date
& $editor (Get-PhysicaProjectFile) -run=PhysicaBuildSliceMap -nosourcecontrol `
    -dx11 -unattended -nosplash -nopause -NoSound "-abslog=$log" | Out-Null
$exitCode = $LASTEXITCODE
$seconds = [int]((Get-Date) - $started).TotalSeconds

$errors = @(Select-String -Path $log -Pattern 'Error:' -SimpleMatch | Where-Object { $_.Line -notmatch 'LogInit|LogConfig' })
Select-String -Path $log -Pattern 'LogPhysica: (Display|Warning):' | ForEach-Object { Write-Host "  $($_.Line)" }

if ($exitCode -ne 0 -or $errors.Count -gt 0) {
    $errors | Select-Object -First 20 | ForEach-Object { Write-Host "  $($_.Line)" -ForegroundColor Red }
    Write-Host "Slice map FAILED (exit $exitCode, $($errors.Count) error line(s), ${seconds}s). Log: $log" -ForegroundColor Red
    exit 1
}
Write-Host "Slice map built (${seconds}s). Log: $log" -ForegroundColor Green
