# Port start 02:21:39, 2026-12-02

ExCorvus started the port by her own hand at 02:21:39 with every shader vkd3d hands to the driver written as its SPIR-V (whiwhi 4d5470a, vkd3d-xbox 62f6a5b3, the switch file shader-check). ExCorvus: "i have run the game. driver died again but later".

The memory passed as one. The game's FSR's first dispatch came back at 197.2 s; right after it, submissions failed with vr -4 (device lost). Just before, the driver refused 20 pieces of 64 KiB at 0x3976B0000. No report of the driver's own (VK_KHR_device_fault seems not offered). No crash note of the program.

The shader check: vkd3d wrote 99650 lines "Dumping blob" (taken out of this copy of the log), 1008 SPIR-V files, kept on the PC only. The Vulkan SDK's spirv-val (1.4.363.0, --target-env vulkan1.3 --scalar-block-layout --skip-block-layout) found all 1008 valid: no value used and never written. Shaders vkd3d took from its own cache of earlier starts may not have been written.

Files: weave-log.txt (the PC account's name replaced by <user>; vkd3d's "Dumping blob" lines left out). No crash note. The dump stays on the PC.