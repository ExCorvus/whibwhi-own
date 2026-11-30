# What vkd3d hands back to the program (the way back) - list, 2026-11-27 ~20:20

Rule (ExCorvus 11-27): inside vkd3d D3D12 may become Vulkan; what comes back to the program must not be Vulkan
anymore - it must have the shape the program expects (measured in the exe). This file lists, per answer that comes
back, what vkd3d gives today (measured) and what the program expects (measured / NOT READ YET). No code changed.

| # | answer that comes back | vkd3d gives today (measured) | the program expects | weave today |
|---|---|---|---|---|
| W1 | heap CPU start (heap slot 9) | its own memory + 64 (guard area in front) | exactly the address it chose; int3 at 0x1cf336c otherwise (DESCRIPTORS C.3) | answers the program's address (two memories) |
| W2 | heap GPU start (heap slot 10) | a virtual number of vkd3d's own | NOT READ: what the program does with it | passed on unchanged |
| W3 | descriptor increment (device slot 15) | type 0: 32, type 1: 16, type 4: 'Unhandled type 0x4' | type 0 kept (0x75e7000), used as record size 32 (C.1); type 1 kept in staging heap object +0x30; console sampler size NOT READ | passed on unchanged |
| W4 | the descriptor bytes in a heap | vkd3d's own 32-byte (views) / 16-byte (samplers) format, inside vkd3d's heap, not in the program's memory | the program copies 32-byte records itself when device byte +0x18 is 0 (C.2), never reads contents | byte = 1, copies go through slot 24; 'mirror at the border' chosen, not built |
| W5 | heap memory around the descriptors | 64-B guard + 32*N + null + 4096 meta (128 KiB) | only 32*N at its own address | not covered |
| W6 | presented picture | committed resource in vkd3d's memory (slot 127, heap type 1) | NOT READ: whether the program reads its picture (focus/screenshot idea) | copied to swap chain |
| W7 | frame statistics (device slot 81) | Vulkan swap-chain interface IDXGIVkSwapChain1 (present count, QPC) | records 0x38 apart, type 0x1000 / 0x10000, byte +8 = 0, QPC at +0x18 | rebuilt into the program's records |
| W8 | device interface {54ec77fa-1377-44e6-8c32-88fd5f44c84c} = public IID of IDXGIDevice | refused (D3D12 devices on a PC do not give it) | READ 20:25: fn 0x2481ca0 (only caller fn 0x247ab10 = the frame-interval setter, SetFrameIntervalX +0x270 / ScheduleFrameEventX +0x278): device QI IDXGIDevice -> +0x38 (GetAdapter) -> adapter +0x38 (EnumOutputs, 0) -> output +0xa8 (format 0, flags 0, &count, list) twice (count, then 32-byte entries) -> any entry with +8 == 120 (refresh numerator) sets byte 0x760e660 = 1 and qword 0xa9438d4 = 120/1, else 60/1. fn 0x247ab10 then: if clock setting byte 0xff, divider = refresh / target fps (max 4); interval = table 0x61ece60 [120-Hz byte * 5 + divider] -> SetFrameIntervalX. Any failure (js) skips the store: refresh stays unset, 60-Hz table. | refused -> the program's frame interval is chosen without the display's refresh rate |
| W9 | root signature flags 0x3000000 | 'Ignoring root signature flags' (accepted) | the builder's shaders carry them | passed on |
| W10 | primitive topology 0x11 / 0x13 | fork: taken as triangle pipelines | rect/quad lists (COMMAND-LIST-ORDER 7) | draws with 0x11 held (steps 2/3 open) |
| W11 | failure codes (HRESULT) | vkd3d's own (E_INVALIDARG, E_FAIL ...) | fn 0x4e9b660 stops only on device-lost codes 0x887A0005/06/07/20 | passed on |
| W12 | resource GPU addresses (resource slot 11) | vkd3d's own VA for committed resources | NOT READ per kind | program memory address for placed ones |

Next (reading, no code): W2, W3 (sampler size), W6, W8, W12 in the exe - what the program does with each answer.

## W8 measured further (20:40)
- Public GDK sample Simple120Hz (microsoft/Xbox-GDK-Samples Samples/Graphics/Simple120Hz/Simple120Hz.cpp,
  RefreshSupportedIntervals): device QI IDXGIDevice -> GetAdapter -> EnumOutputs(0) -> IDXGIOutput::GetDisplayModeListX
  (format, 0, &count, DXGIXBOX_MODE_DESC[]) twice; RefreshRate.Numerator compared with 30/60/120; then SetFrameIntervalX.
  Same shape as the program's fn 0x2481ca0 (console method +0xa8 = GetDisplayModeListX; entries 32 B; +8 numerator).
  The sample passes the back-buffer format; the program passes format 0.
- Windows on her PC (Temp\opencode\dxgi_probe\dxgi_probe.exe): adapter 0 RX 9070 XT, output 0 = DISPLAY1, current
  3440 x 1440 at 180 Hz. GetDisplayModeList(format 0) = S_OK with 0 modes. Format 28 (the program's presented surface
  format) / 87 / 24: 369 modes, refresh numerators at 3440x1440: 30 60 75 100 120 144 165 180 /1 and 4800/100.
  Adapter 1 (integrated) DISPLAY6 59 Hz.
- So: Windows' answer to the call as the program makes it (format 0) is 'no modes' -> the program would pick 60 Hz.
  The console answers format 0 with modes (inferred: the program relies on it). The way back needs the console shape.

## Settled (ExCorvus 20:35, from earlier measurements)
- W2 heap GPU start: the program only computes start + place x 32 and hands it back (root tables, list slots 35/36);
  the weave maps it into vkd3d's heap (gpu_handle_in_heap); run 15:14: all 92 tables in a heap as the program sees it.
- W3 sampler size: the program's shaders read a sampler as 4 words (16 B) and count sampler-table places in 16-B steps
  (program_layout kSamplerWords 4) -> 16 = vkd3d's answer, already the console's shape.
- W8 IDXGIDevice: answered (commit 936, run 20:27).
Open: W6 presented picture / W12 committed resources' addresses; fault image+0x161b994 at ~70 s.
| W13 | the pipeline object the program gets back (slots 62, 86) | weave wraps the PC pipeline (kPipeline Wrap) | ExCorvus 11-28: pipelines are present and rehydrated, "they need to be the same shape windows-based xbox's does in the original port" | not measured: which bytes of it the program reads/writes (image-writes report covers objects; pipelines not looked at) |
