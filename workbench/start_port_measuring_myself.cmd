@echo off
rem A measuring start of the port, started by ExCorvus's own hand: the installation's own program file in
rem C:\whiwhi-alpha\game, with WHIWHI_MEASURE=1 for this start only (the weave's measuring notes are on, among them the
rem read-back of the pictures the program hands over). Its log goes where every port start's log goes
rem (%LOCALAPPDATA%\whiwhi\port-logs). Close the program as usual when done. Local file, not in the repository.
setlocal
set WHIWHI_MEASURE=1
cd /d C:\whiwhi-alpha\game
start "" "C:\whiwhi-alpha\game\game_scarlett_master.exe"
