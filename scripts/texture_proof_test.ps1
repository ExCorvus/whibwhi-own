# The texture proof: one game test (scripts\game_test.ps1, the whole installation, its verdict and record as always)
# in whose measuring run the weave also hands a few of the program's archive textures, as their bytes lie in its
# memory, to a helper process (weave\tools\texture_proof.cpp). The helper asks AMD's address library where the
# elements of such a texture lie (whiwhi_addr.dll, built once by scripts\setup_addrlib.ps1), writes how smooth each
# reading is, and shows every texture in a window twice: as its bytes lie, and rearranged by the rule of its layout
# number. The program's answers are the same as in the plain game test. Memory to memory: the textures are not
# written to disk.
#
#   scripts\texture_proof_test.ps1 -Game <your game folder> [-Seconds 120] [-NoBuild] [-Show]
#
# The numbers go to %LOCALAPPDATA%\whiwhi\texture-proof\<time>.txt. The window stays until it is closed (15 minutes
# at most).
param(
    [string]$Game = $env:WHIWHI_GAME,
    [int]$Seconds = 120,
    [switch]$NoBuild,
    [switch]$Show
)
$ErrorActionPreference = 'Stop'
$bridge = Join-Path (Split-Path -Parent $PSScriptRoot) 'weave\build\whiwhi_addr.dll'
if (-not (Test-Path -LiteralPath $bridge)) {
    throw "whiwhi_addr.dll is not beside the weave: run scripts\setup_addrlib.ps1 first"
}
$folder = Join-Path $env:LOCALAPPDATA 'whiwhi\texture-proof'
New-Item -ItemType Directory -Force -Path $folder | Out-Null
$result = Join-Path $folder ((Get-Date -Format 'yyyyMMdd-HHmmss') + '.txt')
$env:WHIWHI_TEXTURE_PROOF = $result
try {
    $arguments = @{ Game = $Game; Seconds = $Seconds; NoBuild = $NoBuild; Show = $Show }
    & (Join-Path $PSScriptRoot 'game_test.ps1') @arguments
} finally {
    Remove-Item Env:\WHIWHI_TEXTURE_PROOF -ErrorAction SilentlyContinue
}
if (Test-Path -LiteralPath $result) {
    Write-Output "texture proof - numbers: $result"
    Get-Content -LiteralPath $result | Where-Object { $_ -match '^texture |own\)|as they lie|smoothest|pipe closed|not beside' }
} else {
    Write-Output "texture proof - no numbers were written ($result): the helper did not start"
}
# The proof is over when its window is closed: the helper holds its files in the work folder as long as it is open
# (measured 2026-11-29 00:48: with the window still open, the next runs could not be put in place).
$helper = @(Get-Process texture_proof -ErrorAction SilentlyContinue)
if ($helper.Count) {
    Write-Output 'the proof window is open: close it when you have seen it (it closes by itself after 15 minutes)'
    $helper | Wait-Process
}
