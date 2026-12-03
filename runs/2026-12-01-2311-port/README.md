# Port start 23:11:00, 2026-12-01

ExCorvus started the port by her own hand at 23:11:00 with device slot 76 answered (whiwhi c1c42ef), the installation's own FSR and the lens off. ExCorvus: "it sounded like more shaders loaded".

Device slot 76: the installation's upscaler asked 21 times for a committed resource (textures of 1920 x 1080, writable by shaders, console layout number 0x101); every one was made by the PC device and wrapped, none "not yet". No driver refusal, no failed submission, no lost device. The program's crash note: "Game Running", 1 min 40 s, frame 961, 647 streaming requests.

The end, at 105.96 s of the process (log lines 2861-2885): the upscaler made a compute pipeline through device slot 62 (a console compute shader of 5980 bytes with an ACCC part; the door could not make it, handed back unchanged), called that pipeline's slots 6 and 11 and command list slot 53 (all answered "not provided yet, not implemented"), and then a write at address 0 inside d3d12core.dll (vkd3d-xbox 581dfd5f) at +0x1a28d: the method "CPU start handle" of a vkd3d descriptor heap (its method table has eleven entries, the fault in the ninth), called directly from amd_fidelityfx_upscaler_xbox.dll+0x5b81 with no place for the answer (rdx 0). The upscaler held a bare vkd3d descriptor heap, not the weave's wrapper; how it came to hold it is not known yet.

Files: weave-log.txt (the PC account's name replaced by <user>), crash-note.txt (without its session ids). The dump stays on the PC.