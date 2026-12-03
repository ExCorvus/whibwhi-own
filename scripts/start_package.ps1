# Starts the port through its package (registered by scripts\register_package.ps1), so that Windows starts the
# program with its package identity. Started through its program file instead, the process is an ordinary program
# for Windows, as before.
param([string]$Port = 'C:\whiwhi-alpha\game')
$ErrorActionPreference = 'Stop'
[xml]$config = Get-Content -LiteralPath (Join-Path $Port 'MicrosoftGame.Config') -Raw -Encoding UTF8
$name = $config.Game.Identity.Name
$id = @($config.Game.ExecutableList.Executable)[0].Id
$installed = Get-AppxPackage -Name $name
if (-not $installed) { throw "the package $name is not registered; run scripts\register_package.ps1 first" }
Start-Process "shell:AppsFolder\$($installed.PackageFamilyName)!$id"
"started: $($installed.PackageFamilyName)!$id"
