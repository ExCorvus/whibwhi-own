# Port start 18:00:51, 2026-12-02

ExCorvus started the port by her own hand as a Series S and pressed A on her controller (whiwhi 376a7cf: the weave listens to FSR's passes; vkd3d-xbox 62f6a5b3 in the port). ExCorvus: "i've made a run until it crashed. we should have what we need".

FSR made all 29 of its passes and each one said what it declares; 20 of them asked to shine in FSR's first dispatch (147.3 s), every one held. The table is in docs/readings/2026-12-02-fsr-passes-map.md.

The end: the ray-tracing library's eight list slot 80 dispatches (log lines 2744 to 2751), then FSR makes its passes, and while it does, at 147.299 s, a fault of the program's own on another thread (0xc0000005, a read at 0xffffffffffffffff, at image+0x40206, log line 2806). The log goes on to FSR's dispatch #1 and ends there. No "Failed to submit queue(s)" line from vkd3d and no crash note this time. Windows' Application log has a burst of LiveKernelEvent reports at 18:03:22: 141 (39 times), 117 (3), 1b8 (6), 1a8 (3), a1000001 (1). The driver failed; the machine stayed up.

Files: weave-log.txt (the PC account's name replaced by <user>).
