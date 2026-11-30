# Shared helpers for PHYSICA build/test scripts. Dot-source it: . "$PSScriptRoot\PhysicaEnv.ps1"
# Windows PowerShell 5.1 compatible.

$ErrorActionPreference = 'Stop'

# Version lock (Documentation/DECISIONS.md D-001).
$script:PhysicaEngineVersion = '5.8'
$script:PhysicaEnginePatch = 3

# Unreal Build Tool refuses action paths over 260 characters. Intermediate paths add ~150
# characters to the repository path, so the repository must be reached through a short path.
$script:PhysicaMaxRepoPathLength = 60

function Get-PhysicaRepoRoot {
    return (Split-Path -Parent $PSScriptRoot)
}

function Get-PhysicaProjectFile {
    return (Join-Path (Get-PhysicaRepoRoot) 'Physica\Physica.uproject')
}

function Assert-PhysicaShortPath {
    $root = Get-PhysicaRepoRoot
    if ($root.Length -gt $script:PhysicaMaxRepoPathLength) {
        throw ("The repository path is $($root.Length) characters long; Unreal's build tool fails above 260 characters " +
            "once intermediate paths are added. Run the scripts through a short path, for example the junction " +
            "described in Documentation/TECHNICAL_DECISIONS.md:`n" +
            "  New-Item -ItemType Junction -Path D:\PHYSICA -Target '$root'`n" +
            "  D:\PHYSICA\scripts\$(Split-Path -Leaf $MyInvocation.PSCommandPath)")
    }
}

function Resolve-PhysicaEngineRoot {
    if ($env:PHYSICA_UE_ROOT) {
        $root = $env:PHYSICA_UE_ROOT
    }
    else {
        $root = $null
        $manifest = Join-Path $env:ProgramData 'Epic\UnrealEngineLauncher\LauncherInstalled.dat'
        if (Test-Path $manifest) {
            $entry = (Get-Content $manifest -Raw | ConvertFrom-Json).InstallationList |
                Where-Object { $_.AppName -eq "UE_$($script:PhysicaEngineVersion)" } | Select-Object -First 1
            if ($entry) { $root = $entry.InstallLocation }
        }
        if (-not $root) {
            throw "Unreal Engine $($script:PhysicaEngineVersion) not found. Install it from the Epic Games Launcher or set PHYSICA_UE_ROOT."
        }
    }

    $versionFile = Join-Path $root 'Engine\Build\Build.version'
    if (-not (Test-Path $versionFile)) {
        throw "No Unreal Engine installation at '$root' (missing Engine\Build\Build.version)."
    }
    $version = Get-Content $versionFile -Raw | ConvertFrom-Json
    $found = "$($version.MajorVersion).$($version.MinorVersion).$($version.PatchVersion)"
    if ("$($version.MajorVersion).$($version.MinorVersion)" -ne $script:PhysicaEngineVersion) {
        throw "Engine at '$root' is $found; PHYSICA is locked to $($script:PhysicaEngineVersion).$($script:PhysicaEnginePatch)."
    }
    if ($version.PatchVersion -ne $script:PhysicaEnginePatch) {
        Write-Warning "Engine is $found but the version lock is $($script:PhysicaEngineVersion).$($script:PhysicaEnginePatch). Record a decision before changing it."
    }
    return $root
}

function New-PhysicaRunDirectory([string]$Kind) {
    $stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
    $dir = Join-Path (Get-PhysicaRepoRoot) "TestResults\$Kind-$stamp"
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    return $dir
}

# Native output captured with 2>&1 in Windows PowerShell 5.1 arrives as strings (stdout) and
# ErrorRecords (stderr). An ErrorRecord's TargetObject is the original line; stringifying the
# record instead turns blank stderr lines into "System.Management.Automation.RemoteException".
function ConvertTo-PhysicaLogLine($Item) {
    if ($Item -is [System.Management.Automation.ErrorRecord]) {
        if ($null -ne $Item.TargetObject) { return [string]$Item.TargetObject }
        return $Item.Exception.Message
    }
    return [string]$Item
}
