# Which Windows console the program believes it runs on: Windows' value ConsoleMode under
# HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\OEM (a DWORD; 0x60 the Series S, where the program makes and runs
# FSR; 0x64 the Series X, where it uses its own upscaler - docs/BUILD-AND-RUN.md, "The upscaler"). ExCorvus,
# 2026-12-02, for a start without FSR: "ok, send me that script". Changing it needs administrator rights; the script
# asks Windows for them itself. It writes nothing else.
#
#   powershell -ExecutionPolicy Bypass -File scripts\console_mode.ps1 X     (the Series X)
#   powershell -ExecutionPolicy Bypass -File scripts\console_mode.ps1 S     (the Series S)
#   powershell -ExecutionPolicy Bypass -File scripts\console_mode.ps1       (only says which it is now)
param([ValidateSet('X', 'S', '')][string]$Series = '')

$key = 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion\OEM'
$names = @{ 0x60 = 'the Series S'; 0x64 = 'the Series X' }

function Say-Now {
    $now = (Get-ItemProperty -Path $key -Name ConsoleMode -ErrorAction SilentlyContinue).ConsoleMode
    if ($null -eq $now) {
        Write-Host 'ConsoleMode is not set.'
    } else {
        $name = $names[[int]$now]
        if (-not $name) { $name = 'not one of the two' }
        Write-Host ('ConsoleMode is 0x{0:x} ({1}).' -f $now, $name)
    }
}

if (-not $Series) {
    Say-Now
    exit 0
}

$admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole(
    [Security.Principal.WindowsBuiltInRole]::Administrator)
if (-not $admin) {
    Start-Process -FilePath 'powershell.exe' -Verb RunAs -ArgumentList @(
        '-NoProfile', '-ExecutionPolicy', 'Bypass', '-NoExit', '-File', "`"$PSCommandPath`"", $Series)
    exit 0
}

Write-Host 'Before:'
Say-Now
$value = if ($Series -eq 'X') { 0x64 } else { 0x60 }
Set-ItemProperty -Path $key -Name ConsoleMode -Value $value -Type DWord
Write-Host 'After:'
Say-Now
