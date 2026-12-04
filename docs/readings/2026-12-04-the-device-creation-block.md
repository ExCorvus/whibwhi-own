# The device's creation block (reading, 2026-12-04)

ExCorvus: "Yes, read it": read what the settings in the program's device creation block ask, in the program code
that fills the block and on Microsoft's public pages. The reading before
([2026-12-04-the-start-in-the-programs-order.md](2026-12-04-the-start-in-the-programs-order.md)) found
D3D12XboxCreateDevice to be the first call of the start not answered in full: the weave makes a PC device and applies
nothing of the block. Rules A to C; safety rule 9 (public documentation only).

Read on the port's copy of the program, read-only (measure/pe_image.py); this file holds addresses and values, nothing
of the program itself. Microsoft's public pages and public sample code were read; its NDA pages were not opened.
Nothing was built.

## What the program puts in the block

fn 0x2478440 (the graphics set-up), just before the call at 0x24785b7:

| Place | Value | Where it comes from |
|---|---|---|
| the whole block | 0 | cleared first with three 32-byte stores at +0, +0x20 and +0x30, which reach to +0x4f: the block is 0x50 bytes (80). The record has said 64 bytes since 2026-11-27 |
| +0x00 | 0x20004 | a constant in the code |
| +0x08 | 0x100000 | a constant |
| +0x20 | 1 | the byte at 0xa943957: +0x19f of the program's settings record at 0xa9437b8 |
| +0x24 | 1 | the byte at 0xa943958: +0x1a0 of the same record |
| +0x28 | 1 | a constant |
| +0x3c | 0x20 | a constant |

Every other place is 0. The two settings bytes are read nowhere else in the program.

## Where the two settings bytes come from

1. When the program loads, a static initializer (fn 0x24709c0) builds the settings record at 0xa9437b8 with the
   record's own constructor (fn 0x5eb1c60). It writes one 32-bit 0 at +0x19d, so +0x19f and +0x1a0 start at 0.
2. At start-up fn 0x2240da0 makes the program's application object (0x2c8 bytes, kept in 0x9ab39d8; its own copy of
   the record at +0x30, built with the same defaults). It hands fn 0x43a4770 a pair of callbacks. fn 0x43a47c0 builds a
   fresh record on its stack, sets some fields of its own, and calls the first callback, fn 0x2241f10.
3. fn 0x2241f10 writes the 16-bit value 0x101 at +0x19f with no condition, so both bytes become 1. It then hands the
   record to the next callback, which the outer caller (fn 0x81b200) gives as fn 0x5955790, a bare return.
4. fn 0x43a47c0 copies the record (0x1e8 bytes) into the object at +0x30.
5. Later fn 0x43a4900 (called from fn 0x22406f0) passes the object's record to fn 0x5804360, and fn 0x19f4df0 copies
   it whole (0x1e8 bytes) over the record at 0xa9437b8. Then it calls the graphics set-up fn 0x2478440, which reads the
   two bytes into the block.

No other writer of the two bytes was found on this path. So in every start the block holds the same values. None of
them comes from the player, a file or the machine.

## What Microsoft says in public

- **The reference pages are not public.** In the d3d12_xs reference on docs.xbox.com, the pages for
  D3D12XBOX_CREATE_DEVICE_PARAMETERS (the structure), D3D12XBOX_CREATE_DEVICE_FLAGS, D3D12XBOX_PROCESS_DEBUG_FLAGS and
  D3D12ConfigureVirtualMemoryX are links into Microsoft's NDA documentation (learn.microsoft.com/gaming/xbox-nda-docs).
  Of the section's 160 pages, 8 are public: D3D_FEATURE_LEVEL, D3D_NAME, D3D_SHADER_INPUT_TYPE, D3D12_MESH_SHADER_TIER,
  D3D12_STANDARD_MULTISAMPLE_QUALITY_LEVELS, D3D12_WAVE_MMA_TIER, D3D10CreateBlob and DXGI_ADAPTER_DESC2. None of the
  NDA pages was opened (safety rule 9).
- **Microsoft's public sample code fills the structure by name.** The samples are on GitHub: Xbox-GDK-Samples (for
  example `Samples/Graphics/HDR10/DeviceResources.cpp`), Xbox-ATG-Samples (`XDKSamples/Graphics/SimpleHDR12/
  DeviceResources.cpp`, for Xbox One) and DirectML (`Samples/HelloDirectML/main.cpp`,
  `DxDispatch/src/dxdispatch/Device.cpp`). The members they set:
  - Version, set to D3D12_SDK_VERSION;
  - ProcessDebugFlags: the debug layer, the "instrumented" driver or the "validated" one; nothing in a release build;
  - GraphicsCommandQueueRingSizeBytes, GraphicsScratchMemorySizeBytes and ComputeScratchMemorySizeBytes, each set to
    D3D12XBOX_DEFAULT_SIZE_BYTES;
  - DisableGeometryShaderAllocations and DisableTessellationShaderAllocations: TRUE unless the sample uses those
    shaders;
  - on the Series consoles, DisableDXR (TRUE unless the sample uses ray tracing) and CreateDeviceFlags (the one public
    value: D3D12XBOX_CREATE_DEVICE_FLAG_NONE);
  - from GXDK edition 221000, AmplificationShaderIndirectArgsBufferSize and AmplificationShaderPayloadBufferSize, set
    when the sample uses amplification shaders.
- The samples set the members by name. They do not say in which order the structure holds them, at which place, or
  what D3D12XBOX_DEFAULT_SIZE_BYTES is.

## What the reading says

- The block's values are the title's own and fixed: in 80 bytes, 0x20004 at +0, 0x100000 at +8, 1 at +0x20, +0x24 and
  +0x28, and 0x20 at +0x3c.
- By Microsoft's public names, the structure holds the version, the debug flags and the device flags; three memory
  sizes for the console's command ring and scratch memory; two buffer sizes for amplification shaders; two switches
  that leave out the allocations for geometry shaders and for tessellation; and a switch named DisableDXR, which the
  samples set unless they use ray tracing.
- Which member each of the program's values is stands only in Microsoft's NDA reference, so it is not established here.
  Nothing public places +0x20, +0x24, +0x28 or +0x3c.
- The weave's log names the first four 32-bit words of the block only.

## Not established

- Which member each of the six places is, and so what the three 1s and the 0x20 ask.
- Whether 0x20004 is the version. The samples set the version first, but the order of the members is not public.
- What D3D12XBOX_DEFAULT_SIZE_BYTES is, and whether 0x100000 is one of the sizes.
