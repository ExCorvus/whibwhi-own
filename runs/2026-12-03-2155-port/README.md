# Port start 21:55:12, 2026-12-03 (the door follows the copy of the interpolation register through the blocks; started and watched by the agent)

The port as in 21:48, with the fork's `d3d12core.dll` (sha256 f2f4484b8f42cafb...; vkd3d-xbox d46d5b2a, the door
dxil-spirv-xbox d7d6ac55): the copy is followed on every way through the blocks until it is written anew.

**How it ended, written first:** at 144.431 s the weave's log has a fault (exception 0xc0000005, a read at
0xffffffffffffffff, outside the program's image), and before it six "device lost" lines of the graphics library.
Windows wrote LiveKernelEvents of code 141 (the graphics driver reset) at 21:57:39. The machine kept running. Not read
further (rules A and B).

- **ExCorvus, watching: "the intro ran again".**
- **The start register:** no shader of the whole start stops at "a drawing shader reads a scalar register at its start
  beyond its user registers" any more.
- **Still held:** 19 drawing pipelines, the first #50470 (in 21:48: #50452). The door's stops in this start by reason
  (each shader once): a descriptor whose words do not come from one table place (MUBUF opcodes 12, 14, 13: 19, 12, 4);
  a register at the start the setup words do not give (5); a scalar register the door does not carry (3).
- The screen (the agent's screenshots, every 8 s): black up to about 70 s; at about 78 s a full painted picture of the
  intro; at about 86 s a glowing star on the dark screen; from about 94 s the loading screen, changing between its
  pictures; the desktop at about 130 s.

Files: weave-log.txt (the PC account's name replaced by <user>).
