@echo off
rem Builds and runs the door's offline test (E:\vkd3d-fork\subprojects\dxil-spirv\xbox\door_test.cpp) against the
rem libraries of the last vkd3d-xbox build, then validates the SPIR-V it writes. No game data, no GPU.
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
set OUT=%LOCALAPPDATA%\whiwhi\door-test
if not exist "%OUT%" mkdir "%OUT%"
del /q "%OUT%\*.spv" 2>nul
cd /d E:\vkd3d-fork
cl /nologo /std:c++17 /EHsc /MT /O1 /I subprojects\dxil-spirv /Fe"%OUT%\door_test.exe" /Fo"%OUT%\door_test.obj" subprojects\dxil-spirv\xbox\door_test.cpp build\subprojects\dxil-spirv\libdxil-spirv.a build\subprojects\dxil-spirv\libxbox_door.a build\subprojects\dxil-spirv\libdxbc_spv_module.a build\subprojects\dxil-spirv\subprojects\dxbc-spirv\libdxbc_spv.a
if errorlevel 1 exit /b 1
"%OUT%\door_test.exe" "%OUT%"
set RESULT=%ERRORLEVEL%
for %%f in ("%OUT%\*.spv") do (
  echo spirv-val %%~nxf
  C:\VulkanSDK\1.4.363.0\Bin\spirv-val.exe --target-env vulkan1.3 "%%f"
  if errorlevel 1 set RESULT=1
)
exit /b %RESULT%
