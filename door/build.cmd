@echo off
rem Builds the door's checks in door\build and runs them, outside the game.
rem   fxd_check.exe: llvm.copysign.fxd on a module written in the check (no game data), with Microsoft's DirectX
rem     shader compiler and validator from the Windows SDK and Windows' own Direct3D 12, whose runtime comes from
rem     Microsoft's Agility SDK (NuGet package Microsoft.Direct3D.D3D12) copied beside the check. Always run.
rem   head_check.exe: module_head_fxd on a module written in the check (no game data), the same way, run on the card.
rem     Run with "build.cmd head".
rem   arith_check.exe: xbox_arithmetic_fxd on modules written in the check (no game data), run on the card and
rem     compared with AMD's definitions of the instructions. Run with "build.cmd arith".
rem   lane_check.exe: xbox_lane_fxd on modules written in the check (no game data), run on the card in each lane form
rem     and compared with AMD's definitions of the instructions. Run with "build.cmd lanecheck".
rem   memory_check.exe: xbox_memory_fxd the same way, on a buffer that plays the program's memory. Run with
rem     "build.cmd memcheck".
rem   typed_check.exe: xbox_typed_fxd the same way, on a raw view of bytes. Run with "build.cmd typedcheck".
rem   builder_check.exe: the ray-tracing builder's own DXIL (the port's XboxBvhBuilder.dll, read only, in memory)
rem     through Microsoft's tools, llvm.copysign.fxd, module_head_fxd (with the vendor's lane form: the file
rem     %LOCALAPPDATA%\whiwhi\lanes-nvidia switches it from AMD to NVIDIA), xbox_arithmetic_fxd, xbox_lane_fxd,
rem     xbox_memory_fxd and xbox_typed_fxd. Run with "build.cmd builder"; "build.cmd note" reads the shaders' note
rem     'xbox.compiler.options' (its shape and the names of its options only); "xbox", "lanes", "memory" and "typed" the
rem     shapes of the arithmetic, lane, memory and typed load functions' calls (numbers and names only); "list" one line
rem     per shader; "build.cmd only" builds.
rem WHIWHI_AGILITY_DIR names the folder of the package's x64 runtime (D3D12Core.dll); WHIWHI_DXC_DIR the folder of
rem dxcompiler.dll and dxil.dll (by default the Windows SDK's).
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>nul
if not defined WHIWHI_AGILITY_DIR set "WHIWHI_AGILITY_DIR=D:\Dokumente\DirectX12-Agility-SDK\1.621.0\build\native\bin\x64"
set "OUT=%~dp0build"
if not exist "%OUT%\D3D12" mkdir "%OUT%\D3D12"
copy /y "%WHIWHI_AGILITY_DIR%\D3D12Core.dll" "%OUT%\D3D12\" >nul
if errorlevel 1 (
    echo the Agility SDK's runtime is not in %WHIWHI_AGILITY_DIR%
    exit /b 1
)
set "FLAGS=/nologo /EHsc /O2 /std:c++17 /W4 /utf-8 /I"%~dp0." /I"%~dp0tests""
cl %FLAGS% "%~dp0llvm_copysign_fxd.cpp" "%~dp0tests\fxd_check.cpp" /Fo"%OUT%\\" /Fe"%OUT%\fxd_check.exe" ole32.lib
if errorlevel 1 exit /b 1
cl %FLAGS% "%~dp0module_head_fxd.cpp" "%~dp0tests\head_check.cpp" /Fo"%OUT%\\" /Fe"%OUT%\head_check.exe" ole32.lib
if errorlevel 1 exit /b 1
cl %FLAGS% "%~dp0fxd_text.cpp" "%~dp0module_head_fxd.cpp" "%~dp0xbox_arithmetic_fxd.cpp" "%~dp0tests\arith_check.cpp" /Fo"%OUT%\\" /Fe"%OUT%\arith_check.exe" ole32.lib
if errorlevel 1 exit /b 1
cl %FLAGS% "%~dp0fxd_text.cpp" "%~dp0module_head_fxd.cpp" "%~dp0xbox_arithmetic_fxd.cpp" "%~dp0xbox_lane_fxd.cpp" "%~dp0tests\lane_check.cpp" /Fo"%OUT%\\" /Fe"%OUT%\lane_check.exe" ole32.lib
if errorlevel 1 exit /b 1
cl %FLAGS% "%~dp0fxd_text.cpp" "%~dp0module_head_fxd.cpp" "%~dp0xbox_arithmetic_fxd.cpp" "%~dp0xbox_lane_fxd.cpp" "%~dp0xbox_memory_fxd.cpp" "%~dp0tests\memory_check.cpp" /Fo"%OUT%\\" /Fe"%OUT%\memory_check.exe" ole32.lib
if errorlevel 1 exit /b 1
cl %FLAGS% "%~dp0fxd_text.cpp" "%~dp0module_head_fxd.cpp" "%~dp0xbox_typed_fxd.cpp" "%~dp0tests\typed_check.cpp" /Fo"%OUT%\\" /Fe"%OUT%\typed_check.exe" ole32.lib
if errorlevel 1 exit /b 1
cl %FLAGS% "%~dp0fxd_text.cpp" "%~dp0llvm_copysign_fxd.cpp" "%~dp0module_head_fxd.cpp" "%~dp0xbox_arithmetic_fxd.cpp" "%~dp0xbox_lane_fxd.cpp" "%~dp0xbox_memory_fxd.cpp" "%~dp0xbox_typed_fxd.cpp" "%~dp0tests\builder_check.cpp" /Fo"%OUT%\\" /Fe"%OUT%\builder_check.exe" ole32.lib
if errorlevel 1 exit /b 1
if /i "%~1"=="builder" (
    "%OUT%\builder_check.exe"
) else if /i "%~1"=="head" (
    "%OUT%\head_check.exe"
) else if /i "%~1"=="arith" (
    "%OUT%\arith_check.exe"
) else if /i "%~1"=="memcheck" (
    "%OUT%\memory_check.exe"
) else if /i "%~1"=="lanecheck" (
    "%OUT%\lane_check.exe"
) else if /i "%~1"=="typedcheck" (
    "%OUT%\typed_check.exe"
) else if /i "%~1"=="note" (
    "%OUT%\builder_check.exe" --note
) else if /i "%~1"=="xbox" (
    "%OUT%\builder_check.exe" --xbox
) else if /i "%~1"=="lanes" (
    "%OUT%\builder_check.exe" --lanes
) else if /i "%~1"=="list" (
    "%OUT%\builder_check.exe" --list
) else if /i "%~1"=="memory" (
    "%OUT%\builder_check.exe" --memory
) else if /i "%~1"=="typed" (
    "%OUT%\builder_check.exe" --typed
) else if /i "%~1"=="only" (
    rem built, nothing run
) else (
    "%OUT%\fxd_check.exe"
)
endlocal & exit /b %errorlevel%
