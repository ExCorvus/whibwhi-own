# Port start 21:34:09, 2026-12-03 (device slot 49's hint 0x11f given to AMD's driver as Fluid Motion Frames; started by the agent, watched)

The port as in 21:14, with the weave's `d3d12_xs.dll` (sha256 8eb76155125adc70...): device slot 49's hint 0x11f
goes to AMD's driver through AMD's settings library (ADLX) as AMD Fluid Motion Frames, on a thread of the weave's own.

**How it ended, written first:** at 139.811 s the weave's log has a fault (exception 0xc0000005, a read at
0xffffffffffffffff, at image+0x4e6dab), and before it six "device lost" lines of the graphics library. Windows wrote
LiveKernelEvents of code 141 (the graphics driver reset) at 21:36:36, and the program's crash at 21:36:37. The machine
kept running (the desktop came back). Not read further (rules A and B).

- **Device slot 49:** "hint 0x11f (value 1), Fluid Motion Frames: AMD's driver had it off; switched on, AMD's answer
  0". After the run the driver reports it on (scripts/fluid_motion_frames_state.cpp): it is the driver's setting for
  the whole PC and stays on.
- **The start's calls without a full answer:** the same as in 21:14, in the same order, without slot 49.
- The screen (the agent's screenshots): black, a very dark grey, the loading artwork at full brightness (another
  picture of the set), the desktop.

Files: weave-log.txt (the PC account's name replaced by <user>).
