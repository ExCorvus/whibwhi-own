$out = 'C:\Users\<user>\AppData\Local\Temp\opencode\clear_claude_game_data.txt'
$root = 'C:\Users\claude\AppData\Local\whiwhi'
$lines = @("looked at $(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')")
if (-not (Test-Path $root)) { $lines += "$root : not there" }
else {
    foreach ($d in Get-ChildItem $root -Force) {
        $n = Get-ChildItem $d.FullName -Recurse -File -Force -ErrorAction SilentlyContinue | Measure-Object Length -Sum
        $lines += ("before: {0}  files {1}  {2:N1} MB" -f $d.Name, $n.Count, ($n.Sum / 1MB))
    }
    foreach ($name in 'shader-store', 'vkd3d-cache') {
        $p = Join-Path $root $name
        if (Test-Path $p) { Remove-Item $p -Recurse -Force -ErrorAction SilentlyContinue; $lines += "removed: $name (still there: $(Test-Path $p))" }
        else { $lines += "not there: $name" }
    }
    $lines += "left: " + ((Get-ChildItem $root -Force | ForEach-Object Name) -join ', ')
}
$lines | Set-Content -Encoding utf8 $out
