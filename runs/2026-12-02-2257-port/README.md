# Port start 22:57:39, 2026-12-02

ExCorvus started the port by her own hand and let it run to the stop (whiwhi 8ae76d7; d3d12core.dll of the fork's a5397b1f, the door's typed buffer store corrected): "i let it run until the crash, but ignore it. the start is what is important".

**The start.** The fault inside the driver's shader compiler at 26 s (starts of 22:42 and 22:49) did not come again. Device slot 67 from 12.0 s: 2,048 asked, 123 pipelines reached the graphics card, 1,925 answered "not yet". Over both roads the door had seen 4,096 shaders by then: 289 made, 3,807 not made yet. Its reasons, the largest first: 1,351 "the program reads a user register its table does not name"; 657 "a description taken from the resource heap by number and only read"; 315 "a register at its start that its setup words do not give it"; 300 "a thread number its setup words do not give it"; 504 in three lines "a sampler that comes from no sampler table". The game's FSR was made at 75.4 s (the pipelines were made anew once, the fork's library being new).

**The end, for the record.** At 197.9 s the game's first FSR dispatch came and AMD's Vulkan FSR answered 0; the eight dispatches of the ray-tracing library followed (list slot 80, log lines 1962 to 1969), and directly after them the device was lost (line 1970). Windows' Application log: LiveKernelEvent entries from that minute. The driver failed; the machine stayed up.

Files: weave-log.txt (the PC account's name replaced by <user>).
