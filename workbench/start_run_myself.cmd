@echo off
title whiwhi - a run started by hand
echo One plain run of the program, about two minutes. Nothing needs pressing.
powershell -NoProfile -ExecutionPolicy Bypass -File E:\whiwhi\scripts\run_program.ps1 -Game C:\XboxGames\GTA6.Xbox.v1.0.2.1 -Seconds 120 -StartedBy ExCorvus
echo.
echo The run has ended. You can close this window.
pause
