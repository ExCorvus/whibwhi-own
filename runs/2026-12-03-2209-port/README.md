# Port start 22:09:32, 2026-12-03 (the memory library's working-set answer against this PC; started and watched by the agent)

The port as in 21:55, with the weave's `xmem.dll` (sha256 dda58e535d225007...): XMemGetWorkingSetStatistics answers
game limit, game used, tools limit, tools used against this PC.

**How it ended, written first:** at 137.349 s the weave's log has a fault (exception 0xc0000005, a read at
0x60200000059, outside the program's image), and before it four "device lost" lines of the graphics library. Windows
wrote at 22:12:19 a LiveKernelEvent of code **117** (the graphics driver stopped answering and was recovered) and one of
code a1000001, not the 141 of the starts before; at 22:12:20 another program on the PC, the board maker's control
center (GCC.exe), stopped with a .NET error. The screen was an even dark grey at about 145 s and 165 s; then the desktop
came back with a black background. The machine kept running. Not read further (rules A and B).

- **The memory library:** no line in the whole start; the program did not ask for the working-set numbers.
- The screen (the agent's screenshots): black up to about 70 s; at about 80 s a painted picture of the intro; at about
  90 s the studio's logo on the dark screen; black; the loading screen with its pictures; then the grey above.

Files: weave-log.txt (the PC account's name replaced by <user>).
