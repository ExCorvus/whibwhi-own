# Port start 21:44:55, 2026-12-03 (the door follows a copy of the interpolation register, first form; started by the agent, watched)

The port as in 21:34, with the fork's `d3d12core.dll` of a first form of the door's rule (sha256 db957dae7ff1e837...,
not kept): a copy of the register after the table's last is taken like a move into M0 when no other instruction writes
the copy.

**How it ended, written first:** at 155.773 s the weave's log has a fault (exception 0xc0000005, a read at
0x2b100000007, outside the program's image), and before it six "device lost" lines of the graphics library. Windows
wrote LiveKernelEvents of code 141 (the graphics driver reset) at 21:47:33. The machine kept running. Not read further
(rules A and B).

- **The six pipelines at 7 s:** still held. The door's line now says where the copy goes: "s11 first read by
  s_mov_b32 at 0x1c into s2 (s2 written by 2 instruction(s); first read other than into M0: MIMG at 0x8c)". The copy's
  register is used again later for something else, so the first form of the rule did not take it.
- The screen (the agent's screenshots): black, a very dark grey, the loading artwork, the desktop.

Files: weave-log.txt (the PC account's name replaced by <user>).
