# Several port starts by the agent, one after the other, with the same build and nothing changed in between
# (ExCorvus, 2026-11-30 ~15:30: "you can run the game a few times and compare the errors it gives us each time and if
# they differ"). Each start: agent_port_run.ps1 (its log live in a window of its own, a line every ten seconds, the
# program ended after $Seconds). Then compare_runs.py over all of them. Local tool, not in the repository.
param([int]$Runs = 4, [int]$Seconds = 180)
$work = 'C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work\port_test'
$folders = @()
for ($i = 1; $i -le $Runs; $i++) {
    if (Get-Process -Name game_scarlett_master, boot_image -ErrorAction SilentlyContinue) {
        Write-Host "run $i not started: another run is going"; break
    }
    $before = Get-Date
    & (Join-Path $work 'agent_port_run.ps1') -Seconds $Seconds -Label "series$i" | Out-Null
    $folder = Get-ChildItem $work -Directory -Filter "agent-*-series$i" | Where-Object { $_.CreationTime -ge $before.AddSeconds(-2) } |
        Sort-Object CreationTime | Select-Object -Last 1
    if ($folder) {
        $folders += $folder.FullName
        Write-Host ("run {0}: {1}" -f $i, $folder.Name)
        Get-Content (Join-Path $folder.FullName 'timeline.txt') | Select-Object -Last 3 | ForEach-Object { Write-Host "  $_" }
    }
    Start-Sleep -Seconds 15
}
if ($folders.Count) { python (Join-Path $work 'compare_runs.py') @folders }
