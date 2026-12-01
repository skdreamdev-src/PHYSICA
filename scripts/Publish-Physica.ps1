<#
.SYNOPSIS
    Publishes the repository to github.com/skdreamdev-src/PHYSICA (public), including the
    redacted Claude Code session log. Owner request of 2026-11-30 (Documentation/DECISIONS.md D-015).

.DESCRIPTION
    1. Exports this project's Claude session log to ClaudeSessions/ with personal details
       redacted (scripts/export_claude_session.py). If redaction cannot be verified, stops
       without committing or pushing.
    2. Commits any uncommitted work as an "Auto-publish snapshot" on the current branch.
    3. Pushes every local branch to origin.
    Triggered after each Claude turn (Claude Code Stop hook) and daily (Windows Task
    Scheduler task "PHYSICA Daily Publish"). Log: Artifacts\Logs\publish.log (git-ignored).

.EXAMPLE
    D:\PHYSICA\scripts\Publish-Physica.ps1 -Reason manual
#>
[CmdletBinding()]
param(
    [string]$Reason = 'manual'
)

$ErrorActionPreference = 'Continue'
$root = Split-Path -Parent $PSScriptRoot
$logDir = Join-Path $root 'Artifacts\Logs'
New-Item -ItemType Directory -Force -Path $logDir | Out-Null
$logFile = Join-Path $logDir 'publish.log'

function Write-PublishLog([string]$Message) {
    $line = "{0} [{1}] {2}" -f (Get-Date -Format 's'), $Reason, $Message
    Add-Content -Path $logFile -Value $line -Encoding UTF8
    Write-Host $line
}

function Invoke-Native([scriptblock]$Command) {
    # Collect output as text; stderr lines arrive as ErrorRecords in Windows PowerShell 5.1.
    $lines = & $Command 2>&1 | ForEach-Object { if ($_ -is [System.Management.Automation.ErrorRecord]) { [string]$_.TargetObject } else { [string]$_ } }
    return @{ Code = $LASTEXITCODE; Text = ($lines -join ' ') }
}

# One publish at a time (the hook and the daily task can coincide).
$mutex = New-Object System.Threading.Mutex($false, 'Local\PhysicaPublish')
try {
    $acquired = $mutex.WaitOne(0)
}
catch [System.Threading.AbandonedMutexException] {
    $acquired = $true # a previous run exited without releasing; we own it now
}
if (-not $acquired) {
    Write-PublishLog 'another publish is running; skipped'
    exit 0
}

function Invoke-Publish {
    $export = Invoke-Native { python -I scripts\export_claude_session.py }
    if ($export.Code -ne 0) {
        Write-PublishLog "session export failed; nothing published. $($export.Text)"
        return 1
    }
    Write-PublishLog $export.Text

    $gitDir = Join-Path $root '.git'
    if ((Test-Path (Join-Path $gitDir 'index.lock')) -or (Test-Path (Join-Path $gitDir 'MERGE_HEAD')) -or
        (Test-Path (Join-Path $gitDir 'rebase-merge')) -or (Test-Path (Join-Path $gitDir 'rebase-apply'))) {
        Write-PublishLog 'a git operation is in progress; skipped this time'
        return 0
    }

    Invoke-Native { git add -A } | Out-Null
    $staged = Invoke-Native { git diff --cached --quiet }
    if ($staged.Code -ne 0) {
        $branch = (Invoke-Native { git rev-parse --abbrev-ref HEAD }).Text
        $stamp = Get-Date -Format 'yyyy-MM-dd HH:mm'
        $commit = Invoke-Native { git commit -q -m "Auto-publish snapshot ($Reason) $stamp" -m "Automatic commit by scripts/Publish-Physica.ps1: uncommitted work and the redacted Claude session log." }
        if ($commit.Code -ne 0) {
            Write-PublishLog "commit failed: $($commit.Text)"
            return 1
        }
        Write-PublishLog "committed snapshot on $branch"
    }

    $push = Invoke-Native { git push --all origin }
    if ($push.Code -ne 0) {
        Write-PublishLog "push failed: $($push.Text)"
        return 1
    }
    Write-PublishLog 'pushed all branches to origin'
    return 0
}

$exitCode = 1
Push-Location $root
try {
    $exitCode = Invoke-Publish
}
finally {
    Pop-Location
    $mutex.ReleaseMutex()
    $mutex.Dispose()
}
exit $exitCode
