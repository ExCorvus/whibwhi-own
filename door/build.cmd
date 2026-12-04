@echo off
rem Builds door\build\fxd_check.exe and runs it: llvm.copysign.fxd checked outside the game, with Microsoft's
rem DirectX shader compiler and validator from the Windows SDK and Windows' own Direct3D 12, whose runtime comes from
rem Microsoft's Agility SDK (NuGet package Microsoft.Direct3D.D3D12) copied beside the check. No game data.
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
cl /nologo /EHsc /O2 /std:c++17 /W4 /utf-8 /I"%~dp0." "%~dp0llvm_copysign_fxd.cpp" "%~dp0tests\fxd_check.cpp" /Fo"%OUT%\\" /Fe"%OUT%\fxd_check.exe" ole32.lib
if errorlevel 1 exit /b 1
"%OUT%\fxd_check.exe"
endlocal & exit /b %errorlevel%
