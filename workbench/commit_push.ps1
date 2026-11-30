# Commits the named files one per commit in E:\whiwhi and pushes to GitHub (origin = ExCorvus/whibwhi-own).
#   commit_push.ps1 -Map @{ 'shell/x.cpp' = 'What the file is'; ... }
# The no-game-data gate runs first and must be clean. GitHub only.
# The former public mirror (E:\Leonida\public-clean -> ExCorvus/gta-pipeline-reconstruction) is no longer used: that
# repository does not exist on GitHub any more (2026-11-26).
# The owner's personal name must not be in any committed file or message: a check refuses the commit if it is.
param([Parameter(Mandatory)][hashtable]$Map, [switch]$NoPush, [string]$Notes = '', [string]$GateException = '', [string]$ExeMapWord = '', [string]$DataCheckWord = '')
$ErrorActionPreference = 'Continue'
$main = 'E:\whiwhi'; $py = 'C:\Python315\python.exe'
$files = @($Map.Keys | Sort-Object)
$existing = @($files | Where-Object { Test-Path (Join-Path $main $_) })
if ($existing.Count) {
    Push-Location $main
    & $py -I scripts\check_no_game_data.py $existing
    $gate = $LASTEXITCODE
    $named = @(git grep -n -I -i -P '\brena\b' -- .)
    Pop-Location
    # A file the game-data check refuses goes in only by ExCorvus's own word for it, given as -DataCheckWord; logged.
    if ($gate -ne 0 -and $DataCheckWord) {
        Add-Content -LiteralPath (Join-Path $env:LOCALAPPDATA 'whiwhi\data-check-words.txt') -Value ((Get-Date -Format s) + ' ' + ($existing -join ',') + ' :: ' + $DataCheckWord)
        Write-Host "GAME DATA CHECK: not clean; committed by ExCorvus's word - $DataCheckWord"
    } elseif ($gate -ne 0) { Write-Host "GATE FAILED ($gate): nothing committed"; exit 1 }
    if ($named.Count) { Write-Host "NAME CHECK FAILED: $($named.Count) line(s) hold the personal name; nothing committed"; exit 1 }
}
# EXE MAP LOCK (AGENTS.md rule 13): docs/exe-map/ is the map of the original executable and is locked. A file there
# is committed only with ExCorvus's own word for that change, given here as -ExeMapWord '<her words>'; it is logged.
$exeMap = @($Map.Keys | Where-Object { ($_ -replace '\\', '/') -like 'docs/exe-map/*' })
if ($exeMap.Count -and -not $ExeMapWord) { Write-Host "EXE MAP LOCK: $($exeMap -join ', ') is in the locked folder; nothing committed (rule 13: ExCorvus's word is needed)"; exit 1 }
if ($exeMap.Count) { Add-Content -LiteralPath (Join-Path $env:LOCALAPPDATA 'whiwhi\exe-map-words.txt') -Value ((Get-Date -Format s) + ' ' + ($exeMap -join ',') + ' :: ' + $ExeMapWord) }
foreach ($m in $Map.Values) { if ("$m" -match '(?i)\brena\b') { Write-Host 'NAME CHECK FAILED: a commit message holds the personal name'; exit 1 } }
# The game test gate was removed on 2026-11-30: ExCorvus rewrote the rules ("rewrite the entire rules"; "i don't want
# to test if it is, i want to see it"). A commit no longer waits for a game test; the port she starts is the proof.
foreach ($f in $files) {
    git -C $main add -A -- $f 2>$null
    # The message goes through a file: quotes and line breaks in it would be mangled on a command line.
    $msgFile = Join-Path $env:TEMP 'opencode\commit_message.txt'
    [IO.File]::WriteAllText($msgFile, [string]$Map[$f], (New-Object Text.UTF8Encoding $false))
    git -C $main -c user.name=whiwhi -c user.email=whiwhi@local commit -q -F $msgFile -- $f 2>$null
}
Write-Host ("whiwhi {0} ({1} commits)" -f (git -C $main rev-parse --short HEAD), (git -C $main rev-list --count HEAD))
Write-Host ("left uncommitted: {0}" -f @(git -C $main status --porcelain).Count)
if (-not $NoPush) {
    # ExCorvus edits files on GitHub too: take her commits in first (with our identity, so the rebase cannot stop).
git -C $main fetch -q origin 2>&1 | Out-Null
git -C $main -c user.name=whiwhi -c user.email=whiwhi@local rebase -q origin/master 2>&1 | Out-Null
if (Test-Path (Join-Path $main '.git\rebase-merge')) { git -C $main rebase --abort 2>&1 | Out-Null; Write-Host 'push: STOPPED - her GitHub edits conflict with ours; nothing pushed'; Pop-Location; exit 1 }
$onGitHub = [int](git -C $main rev-list --count origin/master)
$p1 = (git -C $main push origin master 2>&1 | Select-Object -Last 1)
    Write-Host "push: $p1"
    # A release for every 5th commit this push brings (the owner's request), also one inside the batch.
    & (Join-Path $PSScriptRoot 'release_every5.ps1') -Notes $Notes -From $onGitHub 2>&1 | ForEach-Object { Write-Host $_ }
}
