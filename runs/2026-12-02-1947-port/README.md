# Port start 19:47:40, 2026-12-02

ExCorvus started the port by her own hand as a Series S and let it load (whiwhi 6355a5b; AMD's Vulkan FSR beside the program; vkd3d-xbox 62f6a5b3): "i started until the driver said nope".

AMD's Vulkan FSR answered the game's "make" and its question with success at 23.1 s. The game did not ask FSR for a dispatch in this start: the stop came first.

The end: the ray-tracing library's eight list slot 80 dispatches (log lines 3163 to 3170), directly after them a fault of the program's own at 157.672 s (a read at 0xffffffffffffffff, image+0x4d9f055), then vkd3d's "Failed to submit queue(s), vr -4" (line 3176), then three more faults of the program (image+0x4f36bb1, image+0x4f36bac, image+0x11f4ce). The driver did not refuse to take over any of the program's memory (no such line). No crash note. Windows' Application log has LiveKernelEvent reports from 19:50:22 to 19:50:24 (141 81 times, 117 6 times). The driver failed; the machine stayed up.

Files: weave-log.txt (the PC account's name replaced by <user>).
