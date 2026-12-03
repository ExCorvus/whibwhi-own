# A port start by the agent, allowed by ExCorvus for this one time ("afterwards you can test the port yourself, i am
# not home for a few minutes and that is ok", 2026-11-30 ~15:02). Starts the installation's own program file, shows its
# log live in a window of its own, notes a line every ten seconds, and ends the program after $Seconds.
# Local tool, not in the repository. Nothing of the game is copied anywhere; the weave's log is copied into WORK.
param([int]$Seconds = 360, [string]$Label = '', [switch]$Measure)
# -Measure: a measuring run (WHIWHI_MEASURE=1), a run of its own (ExCorvus, 2026-11-28): the weave's measuring notes are on,
# among them the read-back of the pictures the program presents ('[picture]' lines). Not her port start.
$ErrorActionPreference = 'Continue'
$work = 'C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work\port_test'
$logs = Join-Path $env:LOCALAPPDATA 'whiwhi\port-logs'
$stamp = Get-Date -Format 'yyyyMMdd-HHmmss'
$out = Join-Path $work ("agent-$stamp" + $(if ($Label) { "-$Label" } else { '' }))
New-Item -ItemType Directory -Force $out | Out-Null
$timeline = Join-Path $out 'timeline.txt'
function note($text) { Add-Content -LiteralPath $timeline -Value $text; Write-Host $text }

foreach ($name in @(Get-ChildItem Env: | Where-Object { $_.Name -match '^(WHIWHI|VKD3D|DXVK)' } | ForEach-Object { $_.Name })) {
    Remove-Item "Env:\$name"
}
if (Get-Process -Name game_scarlett_master, boot_image -ErrorAction SilentlyContinue) { note 'another run is going - nothing started'; exit 1 }
if ($Measure) { $env:WHIWHI_MEASURE = '1'; note 'a measuring run: WHIWHI_MEASURE=1 for this start only' }

$before = Get-Date
$p = Start-Process -FilePath 'C:\whiwhi-alpha\game\game_scarlett_master.exe' -WorkingDirectory 'C:\whiwhi-alpha\game' -PassThru
note ("started {0:HH:mm:ss}, process {1}" -f $before, $p.Id)

$log = $null
for ($i = 0; $i -lt 60 -and -not $log; $i++) {
    Start-Sleep -Milliseconds 500
    $log = Get-ChildItem $logs -File -Filter "*-$($p.Id).log" -ErrorAction SilentlyContinue | Select-Object -First 1
}
if ($log) {
    note "log: $($log.Name)"
    $tail = "`$host.UI.RawUI.WindowTitle = 'whiwhi - port start by the agent (allowed by ExCorvus) - its log, live'; Get-Content -LiteralPath '$($log.FullName)' -Wait -Tail 40"
    $tailer = Start-Process powershell -ArgumentList '-NoProfile', '-NoExit', '-Command', $tail -PassThru
} else {
    note 'no log file appeared within 30 s'
}

$patterns = [ordered]@{
    'presents'  = 'PresentX: frame token'
    'handed'    = "handed back unchanged - not made"
    'held'      = 'held: nothing run'
    'notdrawn'  = 'NOT DRAWN'
    'fault'     = '^\[fault\] (exception|C\+\+)|exception 0x'
    'onpool'    = "lies on the pool's own pages|lie on the pool's own pages"
}
$end = $before.AddSeconds($Seconds)
while ((Get-Date) -lt $end) {
    Start-Sleep -Seconds 10
    $alive = -not $p.HasExited
    $line = "{0,5:N0} s: running {1}" -f ((Get-Date) - $before).TotalSeconds, $alive
    if ($log) {
        $text = Get-Content -LiteralPath $log.FullName
        $line += "; log lines $($text.Count)"
        foreach ($k in $patterns.Keys) {
            $m = @($text | Select-String -Pattern $patterns[$k])
            $line += "; $k $($m.Count)"
        }
    }
    note $line
    if (-not $alive) { note ("the program ended by itself, exit code {0}" -f $p.ExitCode); break }
}
if (-not $p.HasExited) {
    Stop-Process -Id $p.Id -Force
    Start-Sleep -Seconds 2
    note ("ended by the agent at {0:HH:mm:ss}" -f (Get-Date))
}
if ($tailer -and -not $tailer.HasExited) { Stop-Process -Id $tailer.Id -Force -ErrorAction SilentlyContinue }
if ($log) { Copy-Item -LiteralPath $log.FullName -Destination (Join-Path $out 'run.err') }
Get-ChildItem T:\ -File -ErrorAction SilentlyContinue | Where-Object { $_.LastWriteTime -gt $before } | ForEach-Object { note "T: new or changed: $($_.Name) $($_.LastWriteTime)" }
note "done; folder $out"
