# Port start 22:30:34, 2026-12-03 (the tools memory's yes only when it is true; started and watched by the agent)

The port as in 22:19, with the weave's `xmem.dll` (sha256 666fb55e13c8a5ec...): XMemIsToolsMemAvailable answers yes
when Windows gives the process more of the card's own memory than it uses.

**How it ended, written first:** at 135.115 s the weave's log has a fault (exception 0xc0000005, a read at
0xffffffffffffffff, instruction image+0x4fafef8). Windows' error reporting listed LiveKernelEvent reports of codes 141,
117 and a1000001 at 22:32:52-53; which of them belong to this start is not separated. By about 140 s the desktop was
back with a black background. The machine kept running. Not read further (rules A and B).

- **The memory library:** no line of the tools memory or the working-set numbers in the whole start; the program did
  not ask for either.
- The screen (the agent's screenshots): black up to about 70 s; at about 85 s the intro's painted picture; at about
  100 s and 120 s the loading screen with its picture; then the desktop.

Files: weave-log.txt (the PC account's name replaced by <user>).
