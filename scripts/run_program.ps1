# Starts the program from your game copy inside the weave, and nothing else. Written new on 2026-11-29 with only
# what a run needs (ExCorvus: "we basically have to rewrite the script every time"): put the build in place, start
# the program, wait, write the record. It switches nothing off, moves no window and changes nothing around the
# program. You can start it yourself: Windows then treats the program as one you started.
#
#   scripts\run_program.ps1 -Game <your game folder> [-Seconds 120] [-Measure] [-Hidden] [-Out <folder>]
#
#   -Seconds  how long the program runs before the boot tool ends it (default 120).
#   -Measure  a measuring run: the weave's measuring notes are on (WHIWHI_MEASURE=1). Without it the weave only
#             answers (ExCorvus, 2026-11-28: "the test script might introduce delay too").
#   -Hidden   start it hidden, and do not show its log here.
#
# The run's record goes to <Out>\run-<time> (default %LOCALAPPDATA%\whiwhi\game-tests): its log, the call and
# wants ledgers, and run.txt (build, commit, times, whether the game folder stayed unchanged).
# scripts\game_test.ps1 -Run <that folder> judges it. Nothing of the game is written anywhere.
param(
    [string]$Game = $env:WHIWHI_GAME,
    [int]$Seconds = 120,
    [switch]$Measure,
    [switch]$Hidden,
    [string]$Out,
    [string]$StartedBy = 'by hand'
)
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'test_common.ps1')
$repo = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $repo 'weave\build'
$g = Resolve-GameFolder $Game
$Game = $g.folder
$exe = $g.exe
$outFull = Get-TestOut $Out
if ($outFull.StartsWith($Game, [StringComparison]::OrdinalIgnoreCase)) { throw 'the records must not go inside the game folder' }
if (Get-Process boot_image -ErrorAction SilentlyContinue) { throw 'a run is already going (one at a time)' }

# 1. The build in its place: the work folder holds the weave's programs and libraries as built, and nothing else.
#    A library the installation ships itself is the installation's: the weave's file of that name is not put there.
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$run = Join-Path $outFull "run-$stamp"
$work = Join-Path $outFull 'work'
New-Item -ItemType Directory -Force -Path $run, $work | Out-Null
Get-ChildItem -LiteralPath $work -File | Remove-Item -Force -ErrorAction Stop
foreach ($file in Get-ChildItem -LiteralPath $buildDir -File | Where-Object { $_.Extension -in '.exe', '.dll' }) {
    if (Test-Path -LiteralPath (Join-Path $Game $file.Name)) {
        Write-Host "the installation ships $($file.Name) itself - the weave's file is left out"
        continue
    }
    Copy-Item -LiteralPath $file.FullName -Destination $work -Force -ErrorAction Stop
    # The run must use exactly the build it is recorded for (measured 2026-11-27 19:37: an older copy was used).
    if ((Get-FileHash -LiteralPath (Join-Path $work $file.Name)).Hash -ne (Get-FileHash -LiteralPath $file.FullName).Hash) {
        throw "the work folder does not hold $($file.Name) as built - nothing was run"
    }
}

# 2. What the record needs from before the run.
$buildHash = Get-BuildHash $buildDir
$commit = (git -C $repo rev-parse --short HEAD).Trim()
$dirty = @(git -C $repo status --porcelain -- weave scripts).Count
$sha = [Security.Cryptography.SHA256]::Create()
$measureKey = [BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes((Get-MeasureKey $repo $Game $exe).TrimEnd()))).Replace('-', '')
$before = Get-Listing $Game
$exeHashBefore = (Get-FileHash -LiteralPath $exe.FullName -Algorithm SHA256).Hash

# 3. The program.
$log = Join-Path $run 'run.err'
$env:WHIWHI_CALL_LEDGER = Join-Path $run 'calls.tsv'
$env:WHIWHI_WANTS_LEDGER = Join-Path $run 'wants.txt'
if ($Measure) { $env:WHIWHI_MEASURE = '1' } else { Remove-Item Env:\WHIWHI_MEASURE -ErrorAction SilentlyContinue }
$sw = [Diagnostics.Stopwatch]::StartNew()
$p = Start-Process -FilePath (Join-Path $work 'boot_image.exe') -WorkingDirectory $work -PassThru `
    -WindowStyle $(if ($Hidden) { 'Hidden' } else { 'Normal' }) `
    -ArgumentList "`"$($exe.FullName)`"", "`"$Game`"", '--seconds', "$Seconds" `
    -RedirectStandardError $log -RedirectStandardOutput (Join-Path $run 'run.out')
Remove-Item Env:\WHIWHI_CALL_LEDGER, Env:\WHIWHI_WANTS_LEDGER
Remove-Item Env:\WHIWHI_MEASURE -ErrorAction SilentlyContinue
# A starter of lower priority hands its priority down to what it starts; the program runs at normal priority.
try { $p.PriorityClass = 'Normal' } catch {}

# 4. Wait for it. Its log is shown here as it is written (the whole log stays in run.err).
$reader = $null
if (-not $Hidden) {
    try { $reader = New-Object IO.StreamReader((New-Object IO.FileStream($log, 'Open', 'Read', 'ReadWrite, Delete'))) } catch {}
}
while (-not $p.WaitForExit(500)) {
    if ($reader) { while ($null -ne ($line = $reader.ReadLine())) { Write-Host $line } }
    if ($sw.Elapsed.TotalSeconds -gt ($Seconds + 60)) { try { $p.Kill() } catch {}; $p.WaitForExit(15000) | Out-Null; break }
}
if ($reader) { while ($null -ne ($line = $reader.ReadLine())) { Write-Host $line }; $reader.Dispose() }
$elapsed = [int]$sw.Elapsed.TotalSeconds

# 5. The record.
$unchanged = ($before -eq (Get-Listing $Game)) -and ($exeHashBefore -eq (Get-FileHash -LiteralPath $exe.FullName -Algorithm SHA256).Hash)
@("time=$stamp", "commit=$commit", "uncommitted_weave_files=$dirty", "build=$buildHash", "seconds=$Seconds",
    "elapsed=$elapsed", "game_folder_unchanged=$unchanged", "measure_key=$measureKey", "started=$StartedBy",
    "game=$Game", "measuring=$([bool]$Measure)") | Set-Content -LiteralPath (Join-Path $run 'run.txt') -Encoding utf8
Write-Output "the program ran $elapsed s; game folder unchanged: $unchanged; record: $run"
if (-not $unchanged) { Write-Output 'THE GAME FOLDER CHANGED' }
