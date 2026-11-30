$out = 'C:\Users\Public\claude_probe\net_during_probe.txt'
$base = @{}; Get-NetTCPConnection -ErrorAction SilentlyContinue | ForEach-Object { $base["$($_.OwningProcess) $($_.RemoteAddress):$($_.RemotePort)"] = 1 }
Set-Content $out "watch start $(Get-Date -Format HH:mm:ss) (only connections new since start)"
$until = (Get-Date).AddMinutes(10)
while ((Get-Date) -lt $until -and -not (Test-Path 'C:\Users\Public\claude_probe\answer.txt')) {
  Get-NetTCPConnection -ErrorAction SilentlyContinue | Where-Object { $_.RemoteAddress -notin '0.0.0.0','::','127.0.0.1','::1' } | ForEach-Object {
    $k = "$($_.OwningProcess) $($_.RemoteAddress):$($_.RemotePort)"
    if (-not $base.ContainsKey($k)) { $base[$k] = 1; $n = (Get-Process -Id $_.OwningProcess -ErrorAction SilentlyContinue).Name; Add-Content $out "$(Get-Date -Format HH:mm:ss) $n -> $($_.RemoteAddress):$($_.RemotePort) $($_.State)" }
  }
  Start-Sleep -Milliseconds 500
}
Start-Sleep 5
Add-Content $out "watch end $(Get-Date -Format HH:mm:ss)"
