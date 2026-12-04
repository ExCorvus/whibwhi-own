# Registers the port with Windows as the program's package, so that Windows knows the process as one when it is
# started through its app entry (ExCorvus, 2026-12-03: "1 and 2"; "Yes, build it"; "Yes, go on").
#
# The installation says what the program is for Windows in its identity file MicrosoftGame.Config: its package name,
# publisher and version, its title number, its executable, its languages and its permanent local storage. That is the
# PC description of the same game. The installation's appxmanifest.xml is the console's (it depends on the
# OS package Microsoft.GameOs, which is not registered on this PC), so Windows does not register it; it stays untouched in the port folder.
#
# What this script does, on this PC only (nothing of it is committed but the script itself):
#   1. makes a folder beside the port (default C:\whiwhi-alpha\package) and copies into it the installation's
#      MicrosoftGame.Config and the logo files it names (the package's own place, where Windows reads them);
#   2. writes there a PC package manifest built from MicrosoftGame.Config: the same identity, the same executable and
#      application id, the same languages; a desktop program (full trust, Windows.Desktop) whose files lie in the port
#      folder (a package with an external location: Windows registers it and gives the process its identity, and does
#      not move, copy or redirect anything of the port folder);
#   3. registers it with Windows (Add-AppxPackage -Register ... -ExternalLocation <port>; this PC is in developer mode).
#
# The original installation is never read here; the port folder is only read. -Remove takes the registration away
# again (Remove-AppxPackage) and leaves the folder of step 1 in place.
#
# Start the program through its package afterwards: scripts\start_package.ps1.
param(
    [string]$Port = 'C:\whiwhi-alpha\game',
    [string]$PackageDir = 'C:\whiwhi-alpha\package',
    [switch]$Remove
)
$ErrorActionPreference = 'Stop'

$configPath = Join-Path $Port 'MicrosoftGame.Config'
[xml]$config = Get-Content -LiteralPath $configPath -Raw -Encoding UTF8
$game = $config.Game
$name = $game.Identity.Name
$publisher = $game.Identity.Publisher
$version = $game.Identity.Version
$visuals = $game.ShellVisuals
$exe = @($game.ExecutableList.Executable)[0]

if ($Remove) {
    $installed = Get-AppxPackage -Name $name
    if ($installed) {
        $installed | Remove-AppxPackage
        "removed: $($installed.PackageFullName)"
    } else {
        "not registered: $name"
    }
    return
}

New-Item -ItemType Directory -Force -Path $PackageDir | Out-Null
# The package's own copy of the identity file names its executables for the PC device family (ExCorvus, 2026-12-03:
# "Set PC family"). The installation's file names them for the console (TargetDeviceFamily="Scarlett"); Microsoft's
# documentation (MicrosoftGame.config, Executable element) gives "Launch as a Win32 x64 with identity on PC" for "PC"
# and says nothing of a console family on a PC. Only this attribute is changed, and only in the copy beside the port;
# the installation's file and the port folder's copy stay as they are.
$copy = Get-Content -LiteralPath $configPath -Raw -Encoding UTF8
$families = [regex]::Matches($copy, 'TargetDeviceFamily="([^"]*)"') | ForEach-Object { $_.Groups[1].Value }
$copy = [regex]::Replace($copy, 'TargetDeviceFamily="[^"]*"', 'TargetDeviceFamily="PC"')
[System.IO.File]::WriteAllText((Join-Path $PackageDir 'MicrosoftGame.Config'), $copy,
                               (New-Object System.Text.UTF8Encoding($true)))
"the package's identity file: TargetDeviceFamily $(($families | Select-Object -Unique) -join ', ') -> PC"
$logos = @($visuals.Square150x150Logo, $visuals.Square44x44Logo, $visuals.Square480x480Logo, $visuals.StoreLogo,
           $visuals.SplashScreenImage) | Where-Object { $_ } | Select-Object -Unique
foreach ($logo in $logos) {
    $from = Join-Path $Port $logo
    if (Test-Path -LiteralPath $from) {
        Copy-Item -LiteralPath $from -Destination (Join-Path $PackageDir $logo) -Force
    }
}

function Esc([string]$text) { [System.Security.SecurityElement]::Escape($text) }

$languages = @($game.Resources.Resource | ForEach-Object { $_.Language }) | Where-Object { $_ }
if (-not $languages) { $languages = @('en-US') }
$resources = ($languages | ForEach-Object { "    <Resource Language=`"$(Esc $_)`" />" }) -join "`r`n"
$displayName = if ($exe.OverrideDisplayName) { $exe.OverrideDisplayName } else { $visuals.DefaultDisplayName }

$manifest = @"
<?xml version="1.0" encoding="utf-8"?>
<!-- Written by whiwhi's scripts\register_package.ps1 from the installation's MicrosoftGame.Config. -->
<Package xmlns="http://schemas.microsoft.com/appx/manifest/foundation/windows10"
         xmlns:uap="http://schemas.microsoft.com/appx/manifest/uap/windows10"
         xmlns:uap10="http://schemas.microsoft.com/appx/manifest/uap/windows10/10"
         xmlns:rescap="http://schemas.microsoft.com/appx/manifest/foundation/windows10/restrictedcapabilities"
         IgnorableNamespaces="uap uap10 rescap">
  <Identity Name="$(Esc $name)" Publisher="$(Esc $publisher)" Version="$(Esc $version)" ProcessorArchitecture="x64" />
  <Properties>
    <DisplayName>$(Esc $visuals.DefaultDisplayName)</DisplayName>
    <PublisherDisplayName>$(Esc $visuals.PublisherDisplayName)</PublisherDisplayName>
    <Logo>$(Esc $visuals.StoreLogo)</Logo>
    <uap10:AllowExternalContent>true</uap10:AllowExternalContent>
  </Properties>
  <Dependencies>
    <TargetDeviceFamily Name="Windows.Desktop" MinVersion="10.0.19041.0" MaxVersionTested="10.0.26100.0" />
  </Dependencies>
  <Resources>
$resources
  </Resources>
  <Applications>
    <Application Id="$(Esc $exe.Id)" Executable="$(Esc $exe.Name)" uap10:TrustLevel="mediumIL" uap10:RuntimeBehavior="win32App">
      <uap:VisualElements DisplayName="$(Esc $displayName)" Description="$(Esc $visuals.Description)"
                          BackgroundColor="$(Esc $visuals.BackgroundColor)"
                          Square150x150Logo="$(Esc $visuals.Square150x150Logo)" Square44x44Logo="$(Esc $visuals.Square44x44Logo)" />
    </Application>
  </Applications>
  <Capabilities>
    <Capability Name="internetClient" />
    <rescap:Capability Name="runFullTrust" />
  </Capabilities>
</Package>
"@
$manifestPath = Join-Path $PackageDir 'AppxManifest.xml'
[System.IO.File]::WriteAllText($manifestPath, $manifest, (New-Object System.Text.UTF8Encoding($false)))

Add-AppxPackage -Register $manifestPath -ExternalLocation $Port
$installed = Get-AppxPackage -Name $name
"registered: $($installed.PackageFullName)"
"start it with: shell:AppsFolder\$($installed.PackageFamilyName)!$($exe.Id)"
