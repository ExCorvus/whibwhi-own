# The whole flow: the program's GPU code to the driver as SPIR-V (written 2026-11-28 ~19:00, for ExCorvus to check before anything is built)

ExCorvus 18:58: "yes, we need to hand it to spirv, we gave coded copysign into it for that purpose".

## Two kinds of GPU code the program hands over (measured earlier)
- A. PC DXIL with bitcode, carrying the Xbox compiler's own functions (lane functions, typed loads, copysign):
  the 53 compute shaders at slot 62 (XboxBvhBuilder). These already go unchanged to vkd3d-xbox and through
  dxil-spirv-xbox's bitcode door - the copysign work is used there today.
- B. The program's own containers: a DXIL part that says 'NOBC' (no bitcode) and holds the GPU machine code
  (zlib 'XBCH' / 'FSSM'). 2,041 compute shaders at slot 62 (14 + 55 with ray tests), the graphics shaders at slot
  86/57. Today: compute answered 0x80004001 by the weave; graphics translated by the weave into DXBC (one lane, no
  DPP, no ray query - the wall).

## ExCorvus 19:12: "you need to tread carefully with the shaders ... the shaders aren't all handed over the same way"
The ways the program hands GPU code (measured 11-28, FINDINGS):
- slot 62 (compute): a container (SFI0,ISG1,OSG1,PSV0,HASH,DXIL 'NOBC',PRIV) + root signature. Falls back from 67.
- slot 67 (compute, asked first): NO container - root signature + (pointer,length) pairs; pair 2 compiled code,
  pair 4 unreadable. 1,656 different programs, none the same as slot 86's.
- slot 86 (graphics): a stream (public layout) with one container per stage (NOBC) - today the weave writes DXBC.
- slot 57 (graphics base pipelines, asked first; falls back to 86 via fn 0x2479f40/0x86f090): NO container -
  root signature + 12 pairs, code pieces at pairs 2,4,6 each followed by an unaligned piece; 6,543 different
  programs, none the same as slot 86's.
- slot 55: derived pipeline from a base made by slot 57.
ExCorvus 19:20: "some of the shaders are handed over as the should be, the ones from the xbox retranslation, which are
NOT all of them, and that is why i was asking if we are overtranslating. we mustn't treat all of them the same. the
raytracing shaders and the compute GI shaders are part of the single lighting but they don't follow the same paths"
-> no single door for all; first a census by way and kind (see answer 19:20), nothing built.
So: the container door below covers only slots 62 and 86. Slots 57/67 hand bare code + descriptions; how those
should reach SPIR-V is a different question, not designed. Step 0 tested slot 62 only.

Step 0 result (runs 19:04, 19:07 with VKD3D_DEBUG=warn): 3 of 3 slot 62 containers -> vkd3d reaches
vkd3d_compile_shader_stage (root signature accepted), "Failed to compile shader, vkd3d result -4" (INVALID_SHADER)
-> "Invalid shader bytecode" -> 0x80004005. The door, as read.

## The flow for B, compute first (slot 62), each step and who does it
1. The program calls device slot 62 with its container, from its own memory, unchanged.          -> program
2. The shell hands that container UNCHANGED to vkd3d-xbox (CreateComputePipelineState), with the
   program's root signature as the shell already makes it today.                                  -> SHELL (only this)
3. vkd3d-xbox: vkd3d_shader_compile_dxbc -> vkd3d_shader_compile_dxil -> dxil_spv_parse_dxil_blob. -> vkd3d-xbox
4. dxil-spirv-xbox: sees 'NOBC' + the Xbox directory -> NEW third door (next to bitcode and DXBC):
   reads the machine code and builds the same in-memory Module the bitcode door builds (dx.op form,
   which already has wave operations and ray queries) -> the existing converter writes SPIR-V.     -> dxil-spirv-xbox
   The machine-code reader moves there from weave/shader_program.* and weave/shader_walk.*.
5. vkd3d hangs the root signature's heap mapping on the SPIR-V and hands it to the driver;
   the driver writes the GPU's own words (measured: it writes its own, different ones).           -> vkd3d + driver
6. What comes back to the program: a D3D12 pipeline object (the way back stays D3D12).            -> vkd3d-xbox -> shell -> program

One translation, in one place. The shell does not translate anything for B any more.

## Stores
- dxil-spirv-xbox's translation gets its own store (rule 5: a second translator, a store of its own); vkd3d's
  pipeline cache stays as it is.

## Before building: let the failure stand (negative verification)
- Step 0: the shell hands ONE kind-B compute container unchanged to vkd3d-xbox, and the log records what vkd3d
  answers. Expected (read, not run): parse error in the bitcode door -> VKD3D_ERROR_INVALID_SHADER. That fixes the
  exact spot where the new door goes, measured instead of read.

## For ExCorvus to decide
- Licence: dxil-spirv(-xbox) is MIT; the machine-code reader is whiwhi code (GPL-3.0-or-later, ExCorvus). DECIDED 19:15
  (ExCorvus: "go ahead with the license"): MIT for the part in the fork, copyright line ExCorvus; whiwhi keeps GPL.
  Order: step 0 first ("step 4" was a typo).
- Graphics (slot 86/57) after compute, the same way.
- Size of the work: not measured.
