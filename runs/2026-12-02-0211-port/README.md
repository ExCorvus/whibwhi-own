# Port start 02:11, 2026-12-02

ExCorvus started the port by her own hand with Vulkan's validation layer switched on by the weave (whiwhi 058ccb2, the switch file vulkan-check). ExCorvus: "it completely crashed, i cannot even open it anymore".

At about 1.4 s, while vkd3d made its Vulkan instance: a read at address 0 in msvcp140.dll +0x12f70 (the installation's own Microsoft C++ runtime, given by Windows to everything in the process), called from VkLayer_khronos_validation.dll (the Vulkan SDK 1.4.363.0's layer, +0x7844c, +0x8bcf66, +0x8f2ddc), below graphics-hook64.dll (OBS's capture hook), amdvlk64.dll and vulkan-1.dll. The validation file stayed empty. The same in all three starts of 02:09, 02:11 and 02:12. The switch file was set aside afterwards.

Files: weave-log.txt (the PC account's name replaced by <user>), crash-note.txt (without its session ids) where there is one. The dump stays on the PC.
