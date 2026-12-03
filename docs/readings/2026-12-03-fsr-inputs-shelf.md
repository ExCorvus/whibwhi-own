# 2026-12-03 - how the game lays out FSR's inputs, beside AMD's public layout

ExCorvus: "the inputs need to be rearranged. NOT TRANSLATED. they have a different sorta register input shelf thing";
"it is probably something like the main avenue FSR uses"; "Yes, start". Read in the game file only: how the game
fills the descriptions it hands FSR. FSR's own files were not opened. AMD's side comes from its public FidelityFX SDK
headers (GPUOpen, main branch: `Kits/FidelityFX/api/include/ffx_api_types.h`, `dx12/ffx_api_dx12.h`,
`upscalers/include/ffx_upscale.h`).

## Make (fn 0x28ef1d0)

Already compared in FINDINGS (2026-12-03, "the FSR bridge checked"): 0x10000 the public upscaler description,
0x1000002 the device description in the shape of the public D3D12 one (0x2: header, device at +0x10), 0x1000b the
public upscaler version (4.1.1). The only thing that is not the PC's is the number 0x1000002 and the object at +0x10.

## The per-frame dispatch (fn 0x28ef700, its call of ffxDispatch at 0x28f03db)

The game builds the description on its stack and hands its address to the dispatch. Field by field, at the offsets
the game writes:

| offset | the game writes | AMD's `ffxDispatchDescUpscale` |
|---|---|---|
| +0x00 | 0x10001 | header type (dispatch upscale) |
| +0x08 | 0 | header pNext |
| +0x10 | the command list it keeps at its context +0x127c8 | commandList |
| +0x18 | resource entry, state 0xc | color |
| +0x48 | resource entry, state 0xc | depth |
| +0x78 | resource entry, state 0xc | motionVectors |
| +0xa8 | resource entry, state 0xc (or empty) | exposure |
| +0xd8 | resource entry, state 2 (only when the object's byte +0x98 is 1, else empty) | reactive |
| +0x108 | resource entry, state 2 (same) | transparencyAndComposition |
| +0x138 | resource entry, state 2 | output |
| +0x168 | two floats, the jitter with its sign turned | jitterOffset |
| +0x170 | two floats, one constant | motionVectorScale |
| +0x178 | two numbers from the picture's size and mip | renderSize |
| +0x180 | two numbers from the output's size and mip | upscaleSize |
| +0x188 | a byte, 1 when the sharpness is above 0 | enableSharpening |
| +0x18c | float | sharpness |
| +0x190 | float | frameTimeDelta |
| +0x194 | 1.0 | preExposure |
| +0x198 | a byte | reset |
| +0x19c, +0x1a0 | two floats, swapped by a flag | cameraNear, cameraFar |
| +0x1a4 | float | cameraFovAngleVertical |
| +0x1a8 | 0 | viewSpaceToMetersFactor |
| +0x1ac | the object's byte +0x144 | flags |

Seven resource entries of 0x30 bytes each from +0x18, then the rest, as in AMD's header.

## One resource entry (fn 0x28f0b40)

The game fills each entry from the resource itself:

- +0x00 the resource object; +0x28 the state handed in (0xc = AMD's PIXEL_COMPUTE_READ, 2 = UNORDERED_ACCESS).
- It asks the resource for its description (method +0x50 of the resource, GetDesc in the public D3D12 order) and
  writes from it: +0x08 the type (buffer 0, 1D 1, 2D 2, cube 3 when six layers, 3D 4), +0x0c the format through its
  table at 0x6300ee0, +0x10 width, +0x14 height, +0x18 depth or layers, +0x1c mips, +0x24 the usage (UAV 2 when the
  resource allows unordered access; depth formats 4 or 6, depth with stencil 0x24 or 0x26).
- That is AMD's `FfxApiResource` (resource, then `FfxApiResourceDescription`: type, format, width, height, depth,
  mipCount, flags, usage, then state), with AMD's numbers for type, usage and state.
- The format table: all 47 formats the game knows map to the same FSR format as AMD's public
  `ffxApiGetSurfaceFormatDX12` (for example R16G16B16A16_FLOAT to 4, R11G11B10_FLOAT to 16, D32_FLOAT to 28,
  D24_UNORM_S8_UINT to 8, B8G8R8A8_UNORM to 14). None differs.

## What this says

- The descriptions the game hands FSR are in the PC's layout and numbering, field for field. Nothing in them is in
  another order; there is nothing to move between fields.
- What is not the PC's is what the fields point at: the device (+0x10 of 0x1000002, and that number itself), the
  command list (+0x10 of the dispatch) and the resource of each entry (+0x00). These are the weave's objects; behind
  each stands a PC object. The description each entry carries comes from the weave's own answer to GetDesc.
- The weave's redirect (`fsr_redirect` in `weave/d3d12_xs.cpp`) hands on exactly that: the number 0x1000002 as 0x2,
  each of the weave's objects as the PC object behind it, and the rest as it is.
- In the starts of 15:38 and 15:41 that redirect was not used: AMD's loader lay beside the program under the game's
  name, so the game called it directly, with the weave's objects in the fields and without the stand-in for the
  driver's library (both are switched on by a file named `amd_fidelityfx_loader_dx12.dll` beside the program).
