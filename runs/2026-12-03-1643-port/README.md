# Port start 16:43:23, 2026-12-03 (started by the agent; ExCorvus: "it crashed early")

d3d12core of vkd3d-xbox e17f2996: the door writes a lane permute across 16 lanes.

**How it ended, written first:** the log's last line at 16:43:35; at 16:43:36 the program faulted inside AMD's shader
compiler library `amdxc64.dll` (0xc0000409). Windows Error Reporting sent about fifty LiveKernelEvent reports in the
same two seconds; the system log has no display-driver reset entry. The machine kept running.

- Device slot 67 at 12.3 s: its first 32 shaders written by the door and on the graphics card (in 16:26 they stopped
  at the lane permute).
- The first shader of slot 67 not written, at 12.4 s: "a vector compare this door does not read" (opcode 143).

Files: weave-log.txt (the PC account's name replaced by <user>).