# Port start 00:03:37, 2026-12-02

ExCorvus started the port by her own hand at 00:03:37 with AMD's D3D12 FSR of the SDK 2.4.0 as the agent (whiwhi 2426699). ExCorvus: "it crashed at the start". (Her card: "my GPU is capable of running FSR4".)

The weave loaded AMD's D3D12 FSR loader (log line 1350). At 16.9 s, in the program's "make FSR", a read at address 0x18 inside amdxc64.dll (the AMD D3D12 driver's own extension library, +0x14186a), called from amd_fidelityfx_upscaler_dx12.dll (+0x6d00, +0x6f56, +0x74f8, +0x118249), from amd_fidelityfx_loader_dx12.dll (+0x2c04), from the weave's border (d3d12_xs.dll +0x17609e), from the program. No "[fidelityfx]" answer line: the call never came back. The same wall as the AMD driver's own D3D12 FSR on 2026-12-01 07:40 (a read at 0x18 inside amdxc64.dll): AMD's D3D12 FSR asks AMD's own D3D12 driver about the device it is given, and the port's device is vkd3d's. Crash note: "Game Init", 0 s, frame 0.

Files: weave-log.txt (the PC account's name replaced by <user>), crash-note.txt (without its session ids). The dump stays on the PC.