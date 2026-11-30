@echo off
rem A measuring run started by hand. Its own text window starts minimised, so that it is not what lies in front.
if not "%1"=="min" (start "whiwhi - a measuring run started by hand" /min cmd /c ""%~f0" min" & exit /b)
powershell -NoProfile -ExecutionPolicy Bypass -File E:\whiwhi\scripts\run_program.ps1 -Game C:\XboxGames\GTA6.Xbox.v1.0.2.1 -Seconds 120 -Measure -StartedBy ExCorvus
