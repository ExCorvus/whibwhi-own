# Port start 21:14:36, 2026-12-03 (the memory library straight into Windows; started by the agent, watched)

The port as in 20:54, with the weave's `xmem.dll` (sha256 14002d81488f09ba...) and `d3d12_xs.dll`
(0bfd4df01dd6161d...): the program's XMem calls go into the Windows calls they are; the library keeps only the
program's page numbers and its ranges for pages with the protection the program named.

**How it ended, written first:** at 132.793 s the weave's log has a fault (exception 0xc0000005, a read at
0xffffffffffffffff, at image+0x40206), and before it the graphics library's "device lost" lines (6). Windows wrote
LiveKernelEvents of code 141 (the graphics driver reset) at 21:16:51. The machine kept running (the desktop came back).
Not read further (rules A and B).

- **The memory library:** no line of its own in the whole start (nothing refused, nothing failed).
- **The start's calls without a full answer:** the same as in 20:54, in the same order.
- The screen (the agent's screenshots): black, a very dark grey, the loading artwork at full brightness, the desktop.

Files: weave-log.txt (the PC account's name replaced by <user>).
