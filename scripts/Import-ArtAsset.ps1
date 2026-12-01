<#
.SYNOPSIS
    Imports a scripted Blender asset's FBX exports into the Unreal project, headless.

.DESCRIPTION
    Reads Art/Source/<Asset>/unreal_import.json, resolves its source files, and runs the
    engine's ImportAssets commandlet with the legacy FBX factory (its settings are
    reproducible from JSON; Interchange is turned off for this run only). The imported
    assets are saved under the destination path in Content.

    The result is checked afterwards by the automation test named in unreal_import.json
    (run scripts/Test-Physica.ps1). Importing proves scale, collision and material slots;
    judging the asset visually still needs a GPU workstation (DECISIONS D-006).

.EXAMPLE
    D:\PHYSICA\scripts\Import-ArtAsset.ps1 -Asset PH-REL-001_MassEnergyObservatory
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
$assetDir = Join-Path $repo "Art\Source\$Asset"
$configPath = Join-Path $assetDir 'unreal_import.json'
if (-not (Test-Path $configPath)) {
    throw "No import settings at $configPath"
}
$config = Get-Content $configPath -Raw | ConvertFrom-Json

$sources = @(foreach ($relative in $config.sources) {
    $path = Join-Path $assetDir $relative
    if (-not (Test-Path $path)) {
        throw "Source file $path does not exist. Run the Blender script first."
    }
    (Resolve-Path $path).Path -replace '\\', '/'
})

$runDir = Join-Path $repo ("TestResults\import-{0}" -f (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Force -Path $runDir | Out-Null

# The commandlet takes one settings file with absolute paths; build it from the asset's
# settings, one import group per source file (each becomes its own static mesh).
$groups = @(foreach ($source in $sources) {
    [ordered]@{
        GroupName        = [IO.Path]::GetFileNameWithoutExtension($source)
        Filenames        = @($source)
        DestinationPath  = $config.destination
        FactoryName      = 'FbxFactory'
        bReplaceExisting = $true
        bSkipReadOnly    = $false
        ImportSettings   = $config.fbx_import_settings
    }
})
$settingsPath = Join-Path $runDir 'import-settings.json'
@{ ImportGroups = $groups } | ConvertTo-Json -Depth 10 | Set-Content -Path $settingsPath -Encoding utf8

# Importing over an existing asset keeps that asset's earlier import options, so each
# import starts clean. The destination folder belongs to this one asset.
if ($config.destination -notmatch '^/Game/Art/[A-Za-z0-9_/]+$') {
    throw "Destination $($config.destination) must be a dedicated folder under /Game/Art/"
}
$destinationDir = Join-Path (Join-Path $repo 'Physica\Content') (($config.destination -replace '^/Game/', '') -replace '/', '\')
if (Test-Path $destinationDir) {
    Get-ChildItem -Path $destinationDir -Filter '*.uasset' -File | Remove-Item -Force
}

$engine = Resolve-PhysicaEngineRoot
$editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$log = Join-Path $runDir 'import.log'

Write-Host "Importing $Asset into $($config.destination) ..."
$started = Get-Date
# -source and -dest repeat the group's values so the commandlet's own defaults are valid too.
& $editor (Get-PhysicaProjectFile) -run=ImportAssets "-importsettings=$settingsPath" -nosourcecontrol `
    "-source=$($sources[0])" "-dest=$($config.destination)" `
    -nullrhi -unattended -nosplash -nopause -NoSound `
    '-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0' `
    "-abslog=$log" | Out-Null
$exitCode = $LASTEXITCODE
$seconds = [int]((Get-Date) - $started).TotalSeconds

$errors = @(Select-String -Path $log -Pattern 'Error:' -SimpleMatch | Where-Object { $_.Line -notmatch 'LogInit|LogConfig' })
$imported = @(Select-String -Path $log -Pattern 'LogAutomatedImport' -SimpleMatch)
$imported | ForEach-Object { Write-Host "  $($_.Line)" }

if ($exitCode -ne 0 -or $errors.Count -gt 0) {
    $errors | Select-Object -First 20 | ForEach-Object { Write-Host "  $($_.Line)" -ForegroundColor Red }
    Write-Host "Import FAILED (exit $exitCode, $($errors.Count) error line(s), ${seconds}s). Log: $log" -ForegroundColor Red
    exit 1
}
Write-Host "Import succeeded (${seconds}s). Log: $log" -ForegroundColor Green
Write-Host "Now run: D:\PHYSICA\scripts\Test-Physica.ps1 -Filter $($config.validation_test)"
