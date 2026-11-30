@echo off
rem Builds vkd3d-xbox (E:\vkd3d-fork, branch whibwhi-own) in its existing meson build folder.
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
set LC_ALL=C
set PATH=C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;E:\third_party\widl\mingw64\bin;C:\Python315;%PATH%
ninja -C E:\vkd3d-fork\build
