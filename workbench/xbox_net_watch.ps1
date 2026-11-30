$out = Join-Path $env:LOCALAPPDATA 'whiwhi\xbox_net_watch.txt'
Set-Content $out "watch start $(Get-Date -Format HH:mm:ss)"
$until = (Get-Date).AddMinutes(6)
$seen = @{}
while ((Get-Date) -lt $until) {
  $names = @{}; Get-Process | Where-Object { $_.Name -match '(?i)gaming|xbox|identity|boot_image' } | ForEach-Object { $names[$_.Id] = $_.Name }
  Get-NetTCPConnection -ErrorAction SilentlyContinue | Where-Object { $names.ContainsKey([int]$_.OwningProcess) -and $_.RemoteAddress -notin '0.0.0.0','::','127.0.0.1','::1' } | ForEach-Object {
    $k = "$($names[[int]$_.OwningProcess]) -> $($_.RemoteAddress):$($_.RemotePort) $($_.State)"
    if (-not $seen.ContainsKey($k)) { $seen[$k] = 1; Add-Content $out "$(Get-Date -Format HH:mm:ss) $k" }
  }
  Start-Sleep 2
}
Add-Content $out "watch end $(Get-Date -Format HH:mm:ss)"
