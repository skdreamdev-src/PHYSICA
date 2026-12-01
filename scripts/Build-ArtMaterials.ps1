<#
.SYNOPSIS
    Builds the Physica master materials and one scripted asset's material instances, headless.

.DESCRIPTION
    Runs the PhysicaBuildMaterials commandlet (PhysicaEditor module) with the asset's
    Art/Source/<Asset>/unreal_materials.json. It (re)creates:
      /Game/Art/Materials/M_Physica_Surface, M_Physica_Glass, M_Physica_Indicator
      <destination>/MI_<slot> for every Blender material slot of the asset
    The exhibit actor swaps the importer's flat materials for these instances by slot name.

    Run after scripts/Import-ArtAsset.ps1 and after any change to unreal_materials.json.
    Graph errors the editor reports while saving fail the build here. Shaders themselves are
    compiled when the game first renders the materials, so the proof that they work is a
    render: scripts/Capture-Showcase.ps1 (D-017). Parameter values are checked by the test
    Physica.Assets.REL001.MaterialsMatchDefinitions.

.EXAMPLE
    D:\PHYSICA\scripts\Build-ArtMaterials.ps1 -Asset PH-REL-001_MassEnergyObservatory
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$Asset
)

$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'PhysicaEnv.ps1')
Assert-PhysicaShortPath

$repo = Get-PhysicaRepoRoot
$definitions = Join-Path $repo "Art\Source\$Asset\unreal_materials.json"
if (-not (Test-Path $definitions)) {
    throw "No material definitions at $definitions"
}

$runDir = Join-Path $repo ("TestResults\materials-{0}" -f (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Force -Path $runDir | Out-Null
$log = Join-Path $runDir 'materials.log'

$engine = Resolve-PhysicaEngineRoot
$editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'

Write-Host "Building materials for $Asset ..."
$started = Get-Date
& $editor (Get-PhysicaProjectFile) -run=PhysicaBuildMaterials "-definitions=$definitions" -nosourcecontrol `
    -dx11 -unattended -nosplash -nopause -NoSound "-abslog=$log" | Out-Null
$exitCode = $LASTEXITCODE
$seconds = [int]((Get-Date) - $started).TotalSeconds

$errors = @(Select-String -Path $log -Pattern 'Error:' -SimpleMatch | Where-Object { $_.Line -notmatch 'LogInit|LogConfig' })
Select-String -Path $log -Pattern 'LogPhysica: Display: (Saved|PhysicaBuildMaterials)' | ForEach-Object { Write-Host "  $($_.Line)" }

if ($exitCode -ne 0 -or $errors.Count -gt 0) {
    $errors | Select-Object -First 20 | ForEach-Object { Write-Host "  $($_.Line)" -ForegroundColor Red }
    Write-Host "Materials FAILED (exit $exitCode, $($errors.Count) error line(s), ${seconds}s). Log: $log" -ForegroundColor Red
    exit 1
}
Write-Host "Materials built (${seconds}s). Log: $log" -ForegroundColor Green
