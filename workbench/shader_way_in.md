# Where a shader goes in vkd3d-xbox / dxil-spirv-xbox, and where an Xbox shader could be taken (read 2026-11-28, read-only)

Sources: E:\vkd3d-fork (head bbbe475a), subprojects\dxil-spirv (head b046daf6), subprojects\dxil-spirv\subprojects\dxbc-spirv.

## The one way in today
1. vkd3d `vkd3d_shader_compile_dxbc` (libs/vkd3d-shader/vkd3d_shader_main.c:196) - every shader, DXBC or DXIL:
   `shader_is_dxil` (dxbc.c:341, true when the container has a 'DXIL' part) and then ALWAYS
   `vkd3d_shader_compile_dxil(..., is_dxil)` (dxil.c:1501). Comment there: "Shader models 4 through 6.x are handled
   externally through dxil-spirv."
2. dxil.c:1528-1538: shader hash; `vkd3d_shader_replace(hash, ...)` = vkd3d's own override by hash (SPIR-V files
   from a folder, debug feature) - a way in from disk, not the right place.
3. dxil.c:1544 `dxil_spv_parse_dxil_blob` (dxil_spirv_c.cpp:440):
   - `DXILContainerParser::parse_container` (dxil_parser.cpp:435): reads parts; SHDR/SHEX -> "dxbc binary";
     'DXIL' part -> `parse_dxil` (dxil_parser.cpp:76) takes program header, copies bitcode_offset/size bytes;
     ISG1/OSG1 signatures read; PRIV, RTS0, PSV0, HASH, SFI0 skipped.
   - then EITHER `bc.parseDXBCBinary` (DXBC: dxbc-spirv converts DXBC to its own IR, `parseDXBCIR` turns that IR
     into dxil-spirv's in-memory LLVM-shaped Module, bc/module_dxbc_ir.cpp, 4,034 lines)
     OR `bc.parse` (DXIL: LLVM bitcode reader -> the same Module type).
4. Everything after that works on the Module only: entry points, shader stage, `dxil_spv_create_converter`,
   resource remapping from vkd3d's root signature (dxil.c after 1584), `dxil_spv_converter_run`
   (dxil_spirv_c.cpp:755: Converter -> CFG structurizer -> SPIR-V).

## Correction to an earlier statement of mine
On 11-28 night I said the weave's DXBC goes "to vkd3d's DXBC front end, not dxil-spirv". In this vkd3d it goes
through dxil-spirv too, by the DXBC branch (dxbc-spirv), not by the DXIL bitcode branch. The conclusion then (the
copysign fix in the bitcode branch does not touch the weave's graphics shaders) still holds.

## What an Xbox (NOBC) container meets today
Its 'DXIL' part is there, so `shader_is_dxil` = true and `parse_dxil` copies the bytes the header names; there is
no bitcode ('NOBC'), so `bc.parse` fails -> DXIL_SPV_ERROR_PARSER -> VKD3D_ERROR_INVALID_SHADER. (Not run: today
the weave never hands the program's own compute shaders to vkd3d; it answers slot 62 for them itself.)

## Where an Xbox shader could be taken over (the place dxil-spirv already has for a second language)
dxil-spirv already has two front ends that end in ONE Module type: bitcode and DXBC. An Xbox front end is a third
of the same kind, in `dxil_spv_parse_dxil_blob`:
- recognise the Xbox form (DXIL part with 'NOBC' + directory {0x12,0x0D,0x07} + zlib 'XBCH' / 'FSSM' module,
  as weave/shader_program.* reads it today),
- build the Module from the GPU machine code,
- leave everything after (root signature mapping from vkd3d, structurizer, SPIR-V writer) unchanged.
Which Module to build:
- via dxbc-spirv's IR (like DXBC): its IR has no wave/lane or ray operations (ir/ir.h: only scope 'Subgroup', no
  wave ops; DXBC has none) -> the same wall as the weave's DXBC writer (one lane, no DPP, no ray query).
- directly as the Module that DXIL bitcode would give (dx.op calls): that Module type already carries DXIL's wave
  operations and ray queries, which the Converter already turns into SPIR-V. This is the form the Xbox compiler
  itself started from; the machine code would be read back into it.
Inference, not measured: the second is the one place where compute with cross-lane steps and ray tests can be
said in full. Size of the work is not measured.

## Files to read next (not read)
- bc/module_dxbc_ir.cpp ParseContext: how a Module is built in memory (emit_entry_point, emit_metadata,
  emit_function_bodies) - the pattern a machine-code front end would follow.
- vkd3d libs/vkd3d/state.c: where CreateComputePipelineState hands the bytecode to vkd3d_shader_compile_dxbc.

## The handshake with the driver (read 2026-11-28 ~17:00; ExCorvus: "the driver is almost like a wrapper around the gpu specific parts and we need to attach this wrapper to the weave correctly ... a very thin handshake")
- GPU test (FINDINGS 1054): the driver writes the GPU's own words; it takes code only as SPIR-V on Vulkan.
- vkd3d state.c:3295 vkd3d_compile_shader_stage: compiles ONLY when spirv_code->code is empty
  ("if (!spirv_code->code)"); a filled one (today: from vkd3d's pipeline library/cache) is taken as it is. Then
  state.c:3173 vkd3d_setup_shader_stage: checks spirv meta (d3d12_device_validate_shader_meta), sets subgroup size
  from meta (wave size min/max/preferred, workgroup size), hangs the root signature's heap mapping on the stage
  (state.c:3182: pNext = root_signature->heap.mapping_info, a VkShaderDescriptorSetAndBindingMappingInfoEXT, when
  the device uses descriptor heaps) and makes the shader module from the SPIR-V (d3d12_pipeline_state_create_shader_module).
  So vkd3d already has the place where finished SPIR-V goes in; what it needs with it: the meta and SPIR-V
  that names resources the way the root signature's mapping expects.
- MEASURED in run 16:31 (run.err): "vkd3d_bindless_state_init_heap: VK_EXT_descriptor_heap enabled (32 / 16
  size, raw uav counter off)". The driver on this PC offers VK_EXT_descriptor_heap (vulkaninfo line 1297) and
  VK_KHR_shader_untyped_pointers (1457); vkd3d already runs on the driver's own descriptor heaps, with 32-byte
  resource descriptors and 16-byte samplers - the same sizes the program's own descriptors have (measured 11-26:
  32-byte descriptors, 16-byte samplers).
- Not read yet: what the mapping entries say (state.c ~2074, root_signature->heap.mappings), and how SPIR-V
  reads a descriptor from such a heap (the SPIR-V side of VK_EXT_descriptor_heap) - that is the handshake's other half.

## One heap memory (read 2026-11-28 ~17:20; ExCorvus: "the console is a windows machine ... it does have 1 memory. the cpu entry")
- Run 17:02 (FINDINGS): every type 0/1 heap is held twice; slots differ (descriptor in driver's, program's own number in its memory).
- vkd3d resource.c:9265 d3d12_descriptor_heap_create_descriptor_heap: shader-visible heap = a Vulkan buffer
  (usage DESCRIPTOR_HEAP_BIT_EXT + device address), memory from vkd3d_allocate_internal_buffer_memory with
  device->memory_info.descriptor_heap_memory_properties, then mapped (host_allocation). Layout: redzone (SSBOs
  pointing at own heap) first, N descriptors (root signature heapOffset shifts past the redzone), 1 null
  descriptor, meta descriptors, aligned reserved range at the end. Not shader-visible: plain host memory (malloc, zeroed).
  Run 16:31 PC heap start 0x...0040 = 64 bytes after the buffer start (redzone).
- vkd3d can already import host memory (memory.c:1230 VkImportMemoryHostPointerInfoEXT, vkd3d_import_host_memory;
  used by OpenExistingHeapFromAddress, heap.c:331).
- Not measured: whether the driver accepts host-imported memory (the program's chosen memory) as the memory of a
  descriptor-heap buffer, and with what alignment; and what to do with vkd3d's redzone/reserved range around the
  program's slots.
