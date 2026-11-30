<#
.SYNOPSIS
    Builds the PHYSICA Unreal project with the locked toolchain (backlog P1-002).

.EXAMPLE
    D:\PHYSICA\scripts\Build-Physica.ps1                    # editor target, Development
    D:\PHYSICA\scripts\Build-Physica.ps1 -Target Game       # packaged-game target, Development
    D:\PHYSICA\scripts\Build-Physica.ps1 -Clean             # remove Intermediate/Binaries first

.NOTES
    Exit code 0 on success. The full build log is saved under TestResults\build-<timestamp>.
#>
[CmdletBinding()]
param(
    [ValidateSet('Editor', 'Game')] [string]$Target = 'Editor',
    [ValidateSet('Development', 'DebugGame', 'Shipping')] [string]$Configuration = 'Development',
    [switch]$Clean
)

. "$PSScriptRoot\PhysicaEnv.ps1"
Assert-PhysicaShortPath

$engine = Resolve-PhysicaEngineRoot
$project = Get-PhysicaProjectFile
$targetName = if ($Target -eq 'Editor') { 'PhysicaEditor' } else { 'Physica' }
$runDir = New-PhysicaRunDirectory 'build'
$log = Join-Path $runDir "$targetName-$Configuration.log"

if ($Clean) {
    $projectDir = Split-Path -Parent $project
    foreach ($folder in 'Intermediate', 'Binaries') {
        $path = Join-Path $projectDir $folder
        if (Test-Path $path) {
            Write-Host "Removing $path"
            Remove-Item -LiteralPath $path -Recurse -Force
        }
    }
}

Write-Host "Building $targetName Win64 $Configuration with $engine"
$started = Get-Date
# In Windows PowerShell 5.1, redirected native stderr becomes error records; under 'Stop' the
# first one would abort the script, so capture build output as plain text.
$ErrorActionPreference = 'Continue'
# Tee-Object in 5.1 writes UTF-16; write the log as UTF-8 so it can be searched with ordinary tools.
$writer = New-Object System.IO.StreamWriter($log, $false, (New-Object System.Text.UTF8Encoding($false)))
try {
    & (Join-Path $engine 'Engine\Build\BatchFiles\Build.bat') $targetName Win64 $Configuration "-Project=$project" -WaitMutex 2>&1 |
        ForEach-Object {
            $line = ConvertTo-PhysicaLogLine $_
            $writer.WriteLine($line)
            if ($line -match 'error|warning C\d|Result:|Using Visual Studio') { Write-Host $line }
        }
    $exitCode = $LASTEXITCODE
}
finally {
    $writer.Dispose()
    $ErrorActionPreference = 'Stop'
}
$seconds = [int]((Get-Date) - $started).TotalSeconds

if ($exitCode -ne 0) {
    Write-Host "BUILD FAILED ($targetName $Configuration, exit $exitCode, ${seconds}s). Log: $log" -ForegroundColor Red
    exit $exitCode
}
Write-Host "Build succeeded ($targetName $Configuration, ${seconds}s). Log: $log" -ForegroundColor Green
exit 0
