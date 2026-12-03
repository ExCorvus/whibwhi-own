# Port start 20:54:57, 2026-12-03 (the console's flag 0x20000 given in Windows' form; started by the agent, watched)

The port as in 20:32, with the weave's `d3d12_xs.dll` (sha256 63fbf3a021c59560...) and the fork's `d3d12core.dll` of
vkd3d-xbox 4116a163 (d2d796df0ed2321a...). Device slot 133 gives the program's 174 MiB buffer over its own memory
(flags 0x20004) to the PC device with the console's flag 0x20000 in Windows' form, the buffer's state
VIDEO_DECODE_WRITE (0x20000); the fork takes Windows' video states as states.

**How it ended, written first:** at 167.598 s the weave's log has a fault line, and its last line is that one. Windows
wrote two LiveKernelEvents of code 141 (the graphics driver reset) at 20:57:51, and the program's crash at 20:57:52
names the module `xmem.dll`. The machine kept running (the desktop came back). Not read further (rules A and B).

- **Device slot 133:** "the buffer at 0x9b6b10000 carries the console's flag 0x20000 (the video is written here); the
  PC device has it in Windows' form, the buffer's state VIDEO_DECODE_WRITE (0x20000)", then the PC buffer over the
  program's memory as before. The line "resource flag bits 0x20000 are console-only; they are not understood and not
  applied" is no longer in the start.
- **The rest of the start's calls without a full answer:** the same as in 20:32, in the same order.
- The screen (the agent's screenshots): black, an even dark grey with the account line, the loading artwork at full
  brightness, black, the desktop.

Files: weave-log.txt (the PC account's name replaced by <user>).
