# Port start 21:48:47, 2026-12-03 (the door follows a copy of the interpolation register; the entire intro ran; started by the agent, watched by ExCorvus)

The port as in 21:34, with the fork's `d3d12core.dll` (sha256 9b6acfe93a45047e...; vkd3d-xbox bf712256, the door
dxil-spirv-xbox 79ba77ef): a copy of the register after the table's last is taken like a move into M0 when, in its
block, every read of the copy before the copy is written anew moves it into M0.

**How it ended, written first:** at 114.714 s the weave's log has a fault (exception 0xc0000005, a read at 0x28,
outside the program's image), and before it six "device lost" lines of the graphics library. Windows wrote
LiveKernelEvents of code 141 (the graphics driver reset) at 21:50:45. The machine kept running. Not read further
(rules A and B).

- **ExCorvus, watching: "OMH"; "the entire intro ran".**
- **The six pipelines at 7 s:** on the graphics card. The first pipeline held in this start is #50452 (in 21:34 it was
  #2965, at 7 s): another pixel shader whose copy of s9 (into s2) goes into M0 at 0x2c, with s2 written anew in the
  next block (0x150) before its next read (0x15c).
- The screen (the agent's screenshots, taken between the agent's other work): black; the studio's logo in the middle of
  an even dark screen; the loading artwork; a second picture of the artwork; black; the desktop.

Files: weave-log.txt (the PC account's name replaced by <user>).
