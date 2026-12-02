# Port start 22:42:28, 2026-12-02

ExCorvus started the port by her own hand (whiwhi 8ae76d7: device slot 67 makes the program's compute pipelines from its four pieces, through the door): "it stopped earlier".

Device slot 67: of 2,048 requests 123 reached the graphics card through the door and 1,925 were answered "not yet" (the door's own reasons; the first: "a sampler that comes from no sampler table"). The second road (device slot 62) went on beside it: 191 reached the card, 2,048 not yet.

At 25.965 s the process faulted inside the graphics driver's own library (amdvlk64.dll, the part that compiles a shader for the card; an execute fault at an address in ordinary memory). Beside it the PC graphics library wrote "Failed to create Vulkan compute pipeline" with the driver's answer -3 for one shader. No device lost, nothing in Windows' Application log, the machine stayed up. No earlier start stopped here.

The driver's compiler wrote 2 lines of a shader's machine form into the log before it fell; they are left out of the filed copy (no shader in any form in the repository).

Files: weave-log.txt (the PC account's name replaced by <user>).
