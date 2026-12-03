@echo off
rem Builds and runs the door's instruction comparison (E:\vkd3d-fork\subprojects\dxil-spirv\xbox\door_compare.cpp):
rem one hand-made instruction per opcode number, read by the door and written out for LLVM's llvm-mc.
rem No game data, no GPU. The result is in %LOCALAPPDATA%\whiwhi\door-compare.
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
set OUT=%LOCALAPPDATA%\whiwhi\door-compare
if not exist "%OUT%" mkdir "%OUT%"
cd /d E:\vkd3d-fork
cl /nologo /std:c++17 /EHsc /MT /O1 /I subprojects\dxil-spirv\xbox /Fe"%OUT%\door_compare.exe" /Fo"%OUT%\door_compare.obj" subprojects\dxil-spirv\xbox\door_compare.cpp build\subprojects\dxil-spirv\libxbox_door.a
if errorlevel 1 exit /b 1
"%OUT%\door_compare.exe" "%OUT%"
