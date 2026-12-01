# Port start 23:02:43, 2026-12-01

ExCorvus started the port by her own hand at 23:02:43, the first starts with the installation's own FSR (AMD's Vulkan FSR set aside, whiwhi 44e4215) and the first with the lens switched off (afe403d). ExCorvus: "now it crashes right at the start".

The program stopped in its start: the crash note says "Game Init", 0 s, frame 0. In the weave's log (line 1354) the installation's upscaler (amd_fidelityfx_upscaler_xbox.dll, called through amd_fidelityfx_loader_xbox.dll from the program) called device slot 76 (offset 0x260) - a slot no start had called before; the weave answered "not provided yet, not implemented", and right after it the upscaler threw a C++ exception (an int of value 1). The lens: off as expected (the fold look says once that it is off; no lens-numbers file was written).

Files: weave-log.txt (the weave's log, the PC account's name replaced by <user>), crash-note.txt (the program's own crash note, without its session ids). The dump stays on the PC.