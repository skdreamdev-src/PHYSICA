<#
.SYNOPSIS
    Runs every PHYSICA check that does not need a GPU, speakers or a headset (backlog P1-015).

.DESCRIPTION
    1. Handoff structure validator.
    2. Asset/audio provenance validator and its unit tests; C++ sources must be ASCII-only.
    3. Editor build (skip with -SkipBuild).
    4. Unreal automation tests matching -Filter, run headless (-nullrhi).
    Results go to TestResults\test-<timestamp>\ (index.json and index.html from Unreal).

.EXAMPLE
    D:\PHYSICA\scripts\Test-Physica.ps1
    D:\PHYSICA\scripts\Test-Physica.ps1 -SkipBuild -Filter Physica.Physics

.NOTES
    Exit code 0 only if every step passed.
#>
[CmdletBinding()]
param(
    [string]$Filter = 'Physica.',
    [switch]$SkipBuild,
    [switch]$SkipPython
)

. "$PSScriptRoot\PhysicaEnv.ps1"
Assert-PhysicaShortPath

$root = Get-PhysicaRepoRoot
$runDir = New-PhysicaRunDirectory 'test'
$results = New-Object System.Collections.Generic.List[object]

function Add-StepResult([string]$Step, [bool]$Passed, [string]$Detail) {
    $results.Add([pscustomobject]@{ Step = $Step; Result = $(if ($Passed) { 'PASS' } else { 'FAIL' }); Detail = $Detail })
    $color = if ($Passed) { 'Green' } else { 'Red' }
    Write-Host ("[{0}] {1}: {2}" -f $(if ($Passed) { 'PASS' } else { 'FAIL' }), $Step, $Detail) -ForegroundColor $color
}

function Invoke-Python([string[]]$Arguments, [string]$LogName) {
    $log = Join-Path $runDir $LogName
    Push-Location $root
    try {
        # Native stderr would become PowerShell errors under 'Stop'; capture it as text instead,
        # written as UTF-8 (5.1's redirection operators write UTF-16).
        $previous = $ErrorActionPreference
        $ErrorActionPreference = 'Continue'
        & python -I @Arguments 2>&1 | ForEach-Object { ConvertTo-PhysicaLogLine $_ } | Out-File -FilePath $log -Encoding utf8
        $code = $LASTEXITCODE
        $ErrorActionPreference = $previous
    }
    finally {
        Pop-Location
    }
    return @{ Code = $code; Log = $log; Tail = ((Get-Content $log -Tail 1) -join '') }
}

if (-not $SkipPython) {
    $r = Invoke-Python @('scripts\validate_handoff.py') 'validate_handoff.log'
    Add-StepResult 'Handoff structure' ($r.Code -eq 0) $r.Tail

    $r = Invoke-Python @('scripts\validate_asset_register.py') 'validate_registers.log'
    Add-StepResult 'Provenance registers' ($r.Code -eq 0) ((Get-Content $r.Log -TotalCount 1) -join '')

    $r = Invoke-Python @('-m', 'unittest', 'discover', '-s', 'scripts\tests', '-t', 'scripts') 'python_unittest.log'
    Add-StepResult 'Register validator unit tests' ($r.Code -eq 0) $r.Tail

    $r = Invoke-Python @('scripts\check_source_ascii.py') 'check_source_ascii.log'
    Add-StepResult 'C++ sources ASCII-only' ($r.Code -eq 0) $r.Tail
}

if (-not $SkipBuild) {
    & "$PSScriptRoot\Build-Physica.ps1" -Target Editor | Out-Host
    Add-StepResult 'Editor build' ($LASTEXITCODE -eq 0) "exit $LASTEXITCODE"
    if ($LASTEXITCODE -ne 0) {
        Write-Host 'Skipping automation tests because the build failed.' -ForegroundColor Red
        $results | Format-Table -AutoSize | Out-String | Write-Host
        exit 1
    }
}

$engine = Resolve-PhysicaEngineRoot
$editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$reportDir = Join-Path $runDir 'automation'
New-Item -ItemType Directory -Force -Path $reportDir | Out-Null
$editorLog = Join-Path $runDir 'editor.log'

Write-Host "Running automation tests '$Filter' headless..."
$started = Get-Date
& $editor (Get-PhysicaProjectFile) -nullrhi -unattended -nosplash -nopause -NoSound `
    "-ExecCmds=Automation RunTests $Filter" "-TestExit=Automation Test Queue Empty" `
    "-ReportExportPath=$reportDir" "-abslog=$editorLog" | Out-Null
$editorExit = $LASTEXITCODE
$seconds = [int]((Get-Date) - $started).TotalSeconds

$indexPath = Join-Path $reportDir 'index.json'
if (-not (Test-Path $indexPath)) {
    Add-StepResult 'Automation tests' $false "no report produced (editor exit $editorExit). See $editorLog"
}
else {
    # Unreal writes the report with a BOM; Get-Content handles it.
    $index = Get-Content $indexPath -Raw | ConvertFrom-Json
    $total = $index.succeeded + $index.succeededWithWarnings + $index.failed + $index.notRun
    $passed = ($index.failed -eq 0) -and ($index.notRun -eq 0) -and ($total -gt 0)
    Add-StepResult 'Automation tests' $passed ("{0} run: {1} passed, {2} passed with warnings, {3} failed, {4} not run ({5}s)" -f `
        $total, $index.succeeded, $index.succeededWithWarnings, $index.failed, $index.notRun, $seconds)

    foreach ($test in $index.tests) {
        if ($test.state -ne 'Success') {
            Write-Host ("  {0}: {1}" -f $test.state, $test.fullTestPath) -ForegroundColor Yellow
            foreach ($entry in $test.entries) {
                if ($entry.event.type -in 'Error', 'Warning') {
                    Write-Host ("    {0}: {1}" -f $entry.event.type, $entry.event.message)
                }
            }
        }
    }
}

$results | Format-Table -AutoSize | Out-String | Write-Host
Write-Host "Results: $runDir"
if ($results | Where-Object { $_.Result -eq 'FAIL' }) { exit 1 }
exit 0
