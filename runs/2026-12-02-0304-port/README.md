# Port start 03:04:29, 2026-12-02

ExCorvus started the port by her own hand with the detour through AMD's PC loader taken out (AMD's D3D12 loader and the weave's thin amd_fidelityfx_upscaler_dx12.dll set aside in C:\whiwhi-alpha\set-aside-detour-fsr; weave 4d5470a, vkd3d-xbox 62f6a5b3 unchanged). ExCorvus: "ok started".

The device was lost again (vkd3d: "Failed to submit command buffer, vr -4"), after the 142-second mark, about three and a half minutes into the process. This time without any FSR in the log: no FidelityFX line, no pass of the game's FSR made, named or asked to work. No present, no crash note of the program, no fault of the weave.

Files: weave-log.txt (the PC account's name replaced by <user>).