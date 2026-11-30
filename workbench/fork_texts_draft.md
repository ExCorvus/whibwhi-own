# Draft texts for the two forks (not applied - waiting for ExCorvus)

## ExCorvus/vkd3d-xbox - GitHub description (one line)

D3D12 on Vulkan for whibwhi-own, a fork of vkd3d-proton: runs the D3D12 calls of Xbox Series programs on a PC. Opens descriptor heaps over existing memory, draws Xbox rectangle lists as triangles, and takes Xbox shaders as SPIR-V written by the weave. What it hands back stays D3D12.

## ExCorvus/dxil-spirv-xbox - GitHub description (one line)

dxil-spirv for vkd3d-xbox: also reads the Xbox shader compiler's own functions (lane functions, typed loads, copysign) inside PC DXIL shaders.

## vkd3d-xbox - README section at the top of branch whibwhi-own

### How this fork works

This is vkd3d-proton with additions for whibwhi-own (ExCorvus), a shell that runs an unmodified Xbox Series
program on a Windows PC. The program calls Direct3D 12; the weave passes those calls on to this library, which
carries them out on Vulkan, as vkd3d-proton does.

- **What comes back stays D3D12.** Inside, D3D12 becomes Vulkan; what the program gets back (devices, heaps,
  pipelines, results) has the D3D12 shape it asked for.
- **Shaders, two ways in.**
  - A PC shader (DXBC, or DXIL with its LLVM code) goes the usual way: vkd3d-shader or dxil-spirv turns it into
    SPIR-V. The dxil-spirv fork (ExCorvus/dxil-spirv-xbox) also reads the functions the Xbox shader compiler puts
    into such shaders.
  - An Xbox shader carries no LLVM code: its DXIL part holds the GPU's finished machine code instead. The weave
    reads that code and writes SPIR-V itself; this fork takes that SPIR-V at the point where it would have made
    SPIR-V from DXIL. *(Planned, not built yet.)*
- **Descriptor heaps over existing memory:** a heap can be opened over memory the program already owns.
- **Rectangle and quad lists:** the Xbox's rectangle and quad list topology types are taken as triangle pipelines.

Licence: LGPL-2.1, as vkd3d-proton. All credit for vkd3d-proton goes to its authors.
