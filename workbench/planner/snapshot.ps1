# What a planner run must leave unchanged: the repository, the vkd3d fork and the weave's libraries in the port.
# Writes one text (account name replaced) to the path given; compare two of them with Compare-Object.
param([Parameter(Mandatory = $true)][string]$Out)
$lines = @()
$lines += "repository head: " + (git -C E:\whiwhi rev-parse HEAD)
$lines += (git -C E:\whiwhi status --short --untracked-files=all | ForEach-Object { "repository: $_" })
$lines += "fork head: " + (git -C E:\vkd3d-fork rev-parse HEAD)
$lines += (git -C E:\vkd3d-fork status --short | ForEach-Object { "fork: $_" })
foreach ($line in Get-Content C:\whiwhi-alpha\weave_files.txt | Select-Object -Skip 1) {
    $name = ($line -split '\s+')[0]
    if (-not $name) { continue }
    $p = Join-Path C:\whiwhi-alpha\game $name
    $h = if (Test-Path $p) { (Get-FileHash $p -Algorithm SHA256).Hash } else { 'missing' }
    $lines += "port: $name $h"
}
$lines | ForEach-Object { $_ -replace '<user>', '<user>' } | Set-Content -Encoding utf8 $Out
"written: $($lines.Count) lines"
