@echo off
rem The game test (two starts) started by hand. Its own text window starts minimised, so that it is not what lies in
rem front. What it says goes into game_test_by_hand.txt beside this file.
if not "%1"=="min" (start "whiwhi - the game test started by hand" /min cmd /c ""%~f0" min" & exit /b)
powershell -NoProfile -ExecutionPolicy Bypass -Command "& E:\whiwhi\scripts\game_test.ps1 -Game C:\XboxGames\GTA6.Xbox.v1.0.2.1 -Seconds 120 -NoBuild *>&1 | Tee-Object -FilePath '%~dp0game_test_by_hand.txt'"
