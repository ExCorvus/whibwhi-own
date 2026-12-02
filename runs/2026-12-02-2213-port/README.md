# Port start 22:13:33, 2026-12-02

ExCorvus started the port by her own hand and let it load (whiwhi f9d8334: list slot 80 translates the call, threads into the thread groups that hold them, nothing held; d3d12core.dll of the fork's branch port-notes; AMD's Vulkan FSR beside the program): "i finished a run".

The ray-tracing library's dispatches (list slot 80, log lines 1900 to 1907; the weave writes its first eight only): each asks 1 x 1 x 1 threads of a shader whose thread group is 32 x 1 x 1 (switches 0x8020) and went onto the PC list as 1 x 1 x 1 thread groups.

Directly after them the device was lost (vkd3d: "Failed to submit queue(s), vr -4", line 1909). At 159.8 s the program faulted (a read at image+0x40206), and in the same moment the game's first FSR dispatch came; AMD's Vulkan FSR answered it 0. Windows' Application log: LiveKernelEvent 141 at 22:16:17. The driver failed; the machine stayed up.

The same stop as every loading start before it. The log has 1941 lines.

Files: weave-log.txt (the PC account's name replaced by <user>).
