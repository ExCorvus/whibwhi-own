# Port start 20:56:55, 2026-12-02

ExCorvus started the port by her own hand as a Series S and let it load (whiwhi 1d4f74e: list slot 80 turns asked threads into thread groups and holds a part of a group; d3d12core.dll of the fork's branch port-notes; AMD's Vulkan FSR beside the program): "my driver died by expected as much, it can crash because those were held back as well".

The pipelines were taken from vkd3d's store again (the game's "make FSR" at 23.8 s).

The ray-tracing library's dispatches (list slot 80, log lines 2624 to 2641): every one counts threads, and every one is a part of a thread group. First single threads of shaders whose thread group is 32 x 1 x 1 (switches 0x8020), then 16, 29, 1, 6, 3, 1 and 7 threads of shaders whose thread group is 64 x 1 x 1 (switches 0x20). All held, as built: more than 2,048 of them, where earlier starts saw eight before the stop.

Directly after them the device was lost (vkd3d: "Failed to submit queue(s), vr -4", line 2656). The game's first FSR dispatch came at 168.2 s, after the loss; AMD's Vulkan FSR answered it 0. At 212.4 s the program stopped itself (a write at address 0, image+0x23cf683). Windows' Application log: LiveKernelEvent 141 42 times, 117 3 times, the last at 20:59:45. The driver failed; the machine stayed up.

9,828 of the log's 11,863 lines are one line of the sound decoder's own ("[xma2 @ ...] Could not update timestamps for skipped samples").

Files: weave-log.txt (the PC account's name replaced by <user>).
