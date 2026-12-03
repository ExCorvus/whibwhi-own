# Port start 23:37:29, 2026-12-01

ExCorvus started the port by her own hand at 23:37:29 with an object kept on another one kept as the caller's wrapper (whiwhi e20a282). ExCorvus: "it crashed again".

The same end as at 23:11: device slot 76 made the upscaler's 21 resources; the upscaler's compute shader through slot 62 handed back unchanged, its pipeline slots 6 and 11 and command list slot 53 answered "not implemented"; then at 106.2 s a write at address 0 in d3d12core.dll +0x1a28d (a vkd3d descriptor heap's CPU start), called from amd_fidelityfx_upscaler_xbox.dll+0x5b81 on a bare vkd3d heap. So the storing path (slot 5) was not the one. Crash note: "Game Running", 1 min 40 s, frame 903, 652 streaming requests. After the fault (log line 3314 on) the driver refused twice to take over 256 MiB of the program's memory (out of memory); no failed submission, no lost device.

Files: weave-log.txt (the PC account's name replaced by <user>), crash-note.txt (without its session ids). The dump stays on the PC.