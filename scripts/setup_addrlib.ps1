# Builds AMD's address library together with the weave's bridge to it (weave\addr_bridge.cpp) into whiwhi_addr.dll.
#
# The program's archive textures lie in memory in the block arrangement of the Windows console's GPU (FINDINGS.md 2026-11-28).
# AMD publishes the rule for these arrangements as its address library (MIT licence), part of its open-source
# driver sources: https://github.com/GPUOpen-Drivers/pal, folder src/core/imported/addrlib. The library is not part
# of this repository (AGENTS.md rule 8): you get its source yourself, this script builds it and copies
# whiwhi_addr.dll beside the weave.
#
# Needs: Visual Studio Build Tools (vcvars64.bat, which also brings CMake and Ninja) and the library's source.
#
#   powershell -ExecutionPolicy Bypass -File scripts\setup_addrlib.ps1 -Source <the addrlib folder> [-Work <folder>]
#
# The source folder is not changed. The public source builds only with GNU-style compilers as it is: its header
# inc\addrtypes.h stops other compilers at the two places where the 64-bit integer type and its print format are
# chosen, and names the choice for the Windows compiler in its own comments (__int64, "I64x"). The script makes
# that choice in a copy of the source inside the work folder, and hands the compiler <intrin.h> for the bit-count
# functions the source uses. Nothing else is changed.

param(
    [Parameter(Mandatory = $true)][string]$Source,
    [string]$Work = (Join-Path $env:LOCALAPPDATA 'whiwhi\addrlib-build'),
    [string]$Vcvars = ''
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$weaveBuild = Join-Path $repo 'weave\build'

function Find-Vcvars {
    if ($Vcvars) { return $Vcvars }
    $roots = @("${env:ProgramFiles(x86)}\Microsoft Visual Studio", "$env:ProgramFiles\Microsoft Visual Studio")
    foreach ($root in $roots) {
        if (-not (Test-Path $root)) { continue }
        $found = Get-ChildItem $root -Recurse -Filter vcvars64.bat -ErrorAction SilentlyContinue | Select-Object -First 1
        if ($found) { return $found.FullName }
    }
    throw 'vcvars64.bat not found: install the Visual Studio Build Tools or pass -Vcvars'
}

if (-not (Test-Path (Join-Path $Source 'inc\addrinterface.h'))) { throw "no address library source at $Source" }
$vcvars = Find-Vcvars
$copy = Join-Path $Work 'source'
$build = Join-Path $Work 'build'
if (Test-Path $copy) { Remove-Item $copy -Recurse -Force }
New-Item -ItemType Directory -Force -Path $Work | Out-Null
Copy-Item $Source $copy -Recurse

# The Windows compiler's choice, in the copy.
$header = Join-Path $copy 'inc\addrtypes.h'
$text = [IO.File]::ReadAllText($header)
$stop = '#error Unsupported compiler and/or operating system for 64-bit integers'
$choices = [ordered]@{
    '#define INT_64  long long OR __int64'                    = '#define INT_64  __int64'
    '#define UINT_64  unsigned long long OR unsigned __int64' = '#define UINT_64  unsigned __int64'
    '#define ADDR64X "llx" OR "I64x"'                         = '#define ADDR64X "I64x"'
    '#define ADDR64D "lld" OR "I64d"'                         = '#define ADDR64D "I64d"'
}
if ($text.Contains($stop)) {
    foreach ($from in $choices.Keys) {
        if (-not $text.Contains($from)) { throw "inc\addrtypes.h is not as expected: '$from' not found" }
        $text = $text.Replace($from, $choices[$from])
    }
    $text = $text.Replace($stop, '')
    [IO.File]::WriteAllText($header, $text)
}

$bridge = Join-Path $repo 'weave\addr_bridge.cpp'
$out = Join-Path $Work 'whiwhi_addr.dll'
$configure = "cmake -S `"$copy`" -B `"$build`" -G Ninja -DCMAKE_BUILD_TYPE=Release " +
             "-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded `"-DCMAKE_CXX_FLAGS=/FIintrin.h /EHsc`""
$link = "cl /nologo /std:c++17 /O2 /EHsc /MT /LD /DLITTLEENDIAN_CPU /I`"$copy\inc`" /I`"$repo\weave`" " +
        "/Fo`"$Work\\`" `"$bridge`" `"$build\addrlib.lib`" /Fe:`"$out`""
$ErrorActionPreference = 'Continue'
cmd /c "`"$vcvars`" >nul && $configure && cmake --build `"$build`" && $link"
$code = $LASTEXITCODE
$ErrorActionPreference = 'Stop'
if ($code -ne 0) { throw "the address library build failed (exit code $code)" }
if (-not (Test-Path $out)) { throw "the build left no whiwhi_addr.dll in $Work" }

# The bridge's own check: rows copied by the bridge against the place the library names for every single element.
$check = Add-Type -PassThru -Name ('AddrCheck' + [Guid]::NewGuid().ToString('N')) -Namespace Whiwhi -MemberDefinition @"
[System.Runtime.InteropServices.DllImport(@"$out", CallingConvention = System.Runtime.InteropServices.CallingConvention.Cdecl)]
public static extern int whiwhi_addr_self_check();
"@
$wrong = $check::whiwhi_addr_self_check()
if ($wrong -ne 0) { throw "whiwhi_addr.dll: its own check failed ($wrong)" }
Write-Output 'whiwhi_addr.dll: its own check holds (rows against single elements)'

if (-not (Test-Path $weaveBuild)) { New-Item -ItemType Directory -Force -Path $weaveBuild | Out-Null }
Copy-Item $out -Destination $weaveBuild -Force
Write-Output "whiwhi_addr.dll copied to $weaveBuild"
