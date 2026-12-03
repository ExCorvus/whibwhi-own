# Port start 02:34:47, 2026-12-02

ExCorvus started the port by her own hand under AMD's Radeon Developer Panel with Crash Analysis on. ExCorvus: "it crashed again right at the start".

At 3.3 s, while vkd3d made its device (its last line: VK_EXT_descriptor_heap enabled), a read at address -1 inside amdvlk64.dll +0x2ec1150 (AMD's Vulkan driver), from d3d12core.dll, from the weave's device creation. Two copies of amdvlk64.dll in the process. No lost device, no driver reset.

Files: weave-log.txt (the PC account's name replaced by <user>), crash-note.txt (without its session ids). The dump stays on the PC.
