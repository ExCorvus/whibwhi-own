# Port start 22:19:54, 2026-12-03 (the working-set answer's four counts each their own number; started and watched by the agent)

The port as in 22:09, with the weave's `xmem.dll` (sha256 d44bab5c92c06d0b...): XMemGetWorkingSetStatistics answers
game limit and game used with the RAM, tools limit and tools used with the card's own memory, read from the PC it runs
on.

**How it ended, written first:** at 137.127 s the weave's log has a fault (exception 0xc0000005, a read at
0xffffffffffffffff, instruction image+0x4e51965), and just before it the graphics library's wait on the card ended
with "device lost" (vr -4). Windows' error reporting listed LiveKernelEvent reports of codes 141, 117 and a1000001 at
22:22:14-15; which of them belong to this start is not separated. By about 130 s the desktop was back with a black
background. The machine kept running. Not read further (rules A and B).

- **The memory library:** no line of the working-set numbers in the whole start; the program did not ask for them.
- The screen (the agent's screenshots): black up to about 70 s; at about 80 s the intro's painted picture; at about
  95 s and 110 s the loading screen with its picture; then the desktop.

Files: weave-log.txt (the PC account's name replaced by <user>).
