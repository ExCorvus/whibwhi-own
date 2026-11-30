# Audit 4 - shaders and pipelines

Counts: MATCH 7 / OWN DESIGN 3 / MISSING 7 / MAP OUTDATED 7 / UNCLEAR 0.
Most important: (1) slots 57 and 67 - the finished GPU code, most of the program's compiled code - are still answered "not implemented", so slot 55 is never reached; (2) slot 86 is answered by translating each parcel into the weave's own DXBC and its own renamed root signature (explicitly OWN DESIGN); (3) the map's "slot 67 is a cache lookup" and the live SPIR-V translator are both contradicted by newer FINDINGS and by the code.
No program, GPU, build or network was used. Documents and code only.

Source legend (all absolute): map = E:\whiwhi\docs\exe-map\SHADER-PATH.md, E:\whiwhi\docs\exe-map\GRAPHICS-CALLS.md, E:\whiwhi\docs\exe-map\COMMAND-LIST-ORDER.md; DT = E:\whiwhi\docs\SHADER-TRANSLATOR.md; IDX = E:\whiwhi\docs\INDEX.md; FIND = E:\whiwhi\FINDINGS.md; weave files = E:\whiwhi\weave\... . A newer FIND entry wins over an older map page.

## 1. Slot 57 - base graphics pipelines from finished code
- Map says: GRAPHICS-CALLS 112-113, 145-146: (record, IID_ID3D12PipelineState, out) from a job; success puts the pipeline in the base table that slot 55 reads. FIND 2559-2572: this is how base pipelines are made.
- Weave does: no override at slot 57 (d3d12_xs.cpp 7635-7670), so fill_vtable/stub_thunk (1157-1165, 820-824) calls log_slot and returns E_NOTIMPL; only shapes are logged (note_compiled_pairs 426-535).
- Verdict: MISSING.

## 2. What slots 57 and 67 are actually handed
- Map says: SHADER-PATH 24, 44-45, 172-173: descriptions "not read field by field" (U); GRAPHICS-CALLS 145-149 still uses old wording. FIND 2471-2485, 2529-2538, 2541-2557 measured the pairs: root signature plus (pointer, length) pairs, three aligned code pieces at 57, one at 67, unaligned description pieces around them.
- Weave does: reads the pairs only to log length, alignment, walk result and place (d3d12_xs.cpp 225-230, 426-535, code_place 238-312); no bytes of the program's code are used to make a pipeline.
- Verdict: MAP OUTDATED (SHADER-PATH 24/172-173 against FIND 2471-2485, 2541-2557).

## 3. Slot 55 - derived pipeline
- Map says: GRAPHICS-CALLS 112, 145: pipeline made from a base pipeline of slot 57; when no base exists the program uses slot 86 instead. SHADER-PATH 23, 44-45 (U).
- Weave does: no override at slot 55 (d3d12_xs.cpp 7635-7670), so E_NOTIMPL; it is never asked because slot 57 is refused (FIND 2559-2568).
- Verdict: MISSING.

## 4. Slot 67 - the program's first compute way
- Map says: SHADER-PATH 26, 38-40 and GRAPHICS-CALLS 116, 149: "cache lookup", called on a cache miss, root signature at first qword. FIND 2471-2485 says the cache reading "does not fit these arguments"; FIND 3160-3171: the installation's FidelityFX library names it DeserializeComputePipelineStateX - a pipeline from code already compiled for the GPU. FIND 3148-3159: the parcel is made before this call.
- Weave does: no override at slot 67 (d3d12_xs.cpp 7635-7670), E_NOTIMPL; measurements in log_slot 541-545 and note_compiled_pairs 426-535.
- Verdict: MAP OUTDATED (SHADER-PATH 38-40 and GRAPHICS-CALLS 116 against FIND 2471-2485, 3160-3171).

## 5. Slot 67 before slot 62, and its result used instead
- Map says: SHADER-PATH 38; FIND 2492-2502 (67 then 62), FIND 3148-3157 (same description handed to both; the parcel is made first).
- Weave does: supplies no slot 67 result, so the program always falls through to slot 62; the counts are logged in flow::note_order (3411) and flow::done (3493).
- Verdict: MISSING.

## 6. One effect loader, split by kind and time
- Map says: IDX 56-59 and FIND 3081-3099: graphics programs at load time go to 57, compute to 67 then 62; slot 86 comes at draw time; the builder library calls 62 itself. GRAPHICS-CALLS 158-163 describes the corresponding pipeline path.
- Weave does: does not change that path; lighting_map::note (d3d12_xs.cpp 321-424) walks the asking thread's stack and logs which of the named passes (326-337) is there - none was found (FIND 3172-3179).
- Verdict: MATCH (weave leaves the program's split intact; the stack walk is measurement only).

## 7. Where the parcel is made and when
- Map says: SHADER-PATH 96-103: fn 0x86f8e0 copies bytes out of GPU-visible memory into a buffer and unpacks the 0xDCE7 container; FIND 3137-3147 first said "after the refusal", then FIND 3148-3159 corrected it: the compute parcel is built first, in a 0x32000-byte scratch area on the asking thread's stack, and handed over only when slot 67 gives nothing.
- Weave does: code_place::count (238-312) records the actual place of each container; no code changes the parcel.
- Verdict: MAP OUTDATED (SHADER-PATH 96-103 and FIND 3137-3147 against FIND 3148-3159); the program's own code region for slots 57/67 is measured in FIND 3100-3115.

## 8. Slot 62 call shape
- Map says: SHADER-PATH 25, 31-37, 167-169; GRAPHICS-CALLS 115, 148: (device, description, 0, 0, riid, out), zeroed 0x38-byte compute description, root signature at +0, NodeMask 1 at +0x18.
- Weave does: w_device_slot62 (d3d12_xs.cpp 3832-3847) copies the description into D3D12_COMPUTE_PIPELINE_STATE_DESC and keeps the two middle arguments only for logging (3871-3873, 3923-3926); the comment at 3196-3202 records the same shape.
- Verdict: MATCH.

## 9. Slot 62 - the program's own compute container
- Map says: SHADER-PATH 100-106, 160-161, 167-169 and GRAPHICS-CALLS 115: the device is called with an unpacked DXBC container; AGENTS.md rule 4 requires providing what is missing, not changing the program's checks.
- Weave does: is_plain_pc_shader (3203-3224) is false, so w_device_slot62 refuses with E_NOTIMPL (3855-3894). The first three are also handed unchanged to vkd3d only to record its answer (3875-3892; FIND 3064-3072: 0x80004005, "Invalid shader bytecode").
- Verdict: MISSING (the program's compute shaders, ray tests and lighting do not run; FIND 2818-2865).

## 10. Slot 62 - the builder library's own shaders
- Map says: GRAPHICS-CALLS 309-340: XboxBvhBuilder.dll is a real library with seven methods and its own device calls; FIND 1216-1239, 1254-1275, 1423-1440: its 52 shaders are PC DXIL carrying console xbox.* functions, 53 pipelines made by the PC device; INDEX 51-55.
- Weave does: w_device_slot62 takes the is_plain_pc_shader branch (3203-3224, 3896-3927) and hands the description to the PC device's CreateComputePipelineState unchanged except for the root signature object.
- Verdict: MATCH (note: the weave's own DXBC writer is not used on these shaders).

## 11. The weave's own XboxBvhBuilder.dll
- Map says: GRAPHICS-CALLS 315-324 lists ctor, dtor, Set64BitMortonCodes, GetRaytracingAccelerationStructurePrebuildInfo, BuildRaytracingAccelerationStructureBatched2X, Rehydrate..., Copy... with their shapes; 336-340 says the real library only needs a device and XMemVirtualQuery.
- Weave does: xbox_bvh_builder.cpp 35-56: all seven exports log once and answer failure; xbox_bvh_builder.h 3-6 states this is a skeleton. In runs the installation's own builder is used instead (FIND 1423-1440).
- Verdict: MISSING.

## 12. The builder's root-signature flags
- Map says: GRAPHICS-CALLS 59-68 (D3D12SerializeVersionedRootSignature); FIND 2113-2138: flags 0x3000000 are refused by Windows' d3d12.dll but written and accepted by vkd3d.
- Weave does: D3D12SerializeVersionedRootSignature (d3d12_xs.cpp 7820-7832) forwards to pc_d3d12; w_device_slot16 (4863-4905) passes a library's blob as given (comment 4859-4862).
- Verdict: MATCH.

## 13. Slot 86 stream call shape
- Map says: COMMAND-LIST-ORDER 304-317: (device, {0x2b0, stream}, IID_ID3D12PipelineState, out), the public CreatePipelineState; GRAPHICS-CALLS 155, 158-163: used when no base pipeline exists.
- Weave does: w_device_stream_pipeline (d3d12_xs.cpp 5409-5433, 5558-5574) reads {size, stream}, copies and walks it, then calls ID3D12Device2::CreatePipelineState and wraps the result.
- Verdict: MATCH.

## 14. Slot 86 - translation into the weave's own PC form
- Map says: COMMAND-LIST-ORDER 313-317: the stream itself is the console's and whether a PC device accepts it is U; SHADER-PATH 132-161: the container is DXBC with a PRIV chunk; DT 7-14 asks for faithful translation into SPIR-V.
- Weave does: translate_shader_container (d3d12_xs.cpp 4001-4039) unpacks the program and calls shader_pc::write_pc_shader (E:\whiwhi\weave\shader_pc.hpp 1-37, 121-136); the produced DXBC bytes replace the shader pair in the stream (5477-5485). Code comment 3933-3936 states the choice: "the weave writes each one as a PC shader bound to the weave's layout (shader_pc.hpp), names the weave's one root signature instead of the game's, and hands the rest of the stream on unchanged."
- Verdict: OWN DESIGN.

## 15. Slot 86 - root signature rewritten and checked
- Map says: SHADER-PATH 134-147: the program converts the PRIV payload to a versioned description, serialises it and creates it at device slot 16.
- Weave does: program_layout_signature (d3d12_xs.cpp 4702-4857) re-describes each root parameter as a register space, makes every table range unbounded (4746-4760), and adds a sampler-heap table (4783-4804); bindings_against_signature (5362-5407) checks the written shaders against that layout and can refuse (5552-5556).
- Verdict: OWN DESIGN (the comments at shader_pc.hpp 56-72 and d3d12_xs.cpp 4746-4791 state this is the weave's layout, not the program's).

## 16. Container reader
- Map says: SHADER-PATH 110-130 (0xDCE7 packing, method 3/0x0D) and 132-161 (DXBC chunks, PRIV 0xDC 0xE2 and its key), section 8 (212-226) describes exactly this reader and its refusals.
- Weave does: shader_container.hpp 25-82 / shader_container.cpp read both headers, report chunks and PRIV fields, and refuse inconsistent sizes; instruction_stream (shader_container.hpp 78-82) always returns false with a reason.
- Verdict: MATCH.

## 17. Which chunk holds the instruction stream
- Map says: SHADER-PATH 155-158: the fourcc is U and "must stay open"; GRAPHICS-CALLS 366-367 still calls the shader blob the next measurement.
- Weave does: shader_program.hpp 1-73 and shader_program.cpp (read_packed_program, find_module_program, read_module_tables) now read the DXIL part's XDAT/XBCH directory, the FSSM module, the code and the two tables; FIND 1452-1471 measured this. inflate.cpp 1-33 decodes the zlib payload.
- Verdict: MAP OUTDATED (SHADER-PATH 155-158 against FIND 1452-1471 and shader_program.hpp 1-73).

## 18. PRIV root-signature key map
- Map says: SHADER-PATH 142-145: the dword at PRIV payload +3 is the key of an in-process map of root signatures; the program looks up by that key.
- Weave does: shader_container.hpp 61 reports priv_key; d3d12_xs.cpp program_layout_signature (4702-4857) reads the blob with Windows' D3D12CreateVersionedRootSignatureDeserializer instead; no keyed map is kept for the program's root signatures.
- Verdict: MISSING.

## 19. Shader cache and store
- Map says: DT 50-52 and 115: cache in memory only, "Nothing is written anywhere"; DT 10 says no .spv/temp files.
- Weave does: store::keep (d3d12_xs.cpp 4157-4184) writes each PC shader and refusal to %LOCALAPPDATA%\whiwhi\shader-store; load_shader_store (4248+) and boot_image.cpp 728-739 load it before the entry thread; vkd3d's cache is kept too (FIND 2418-2449). AGENTS.md rule 5 allows this on the PC.
- Verdict: MAP OUTDATED (DT 50-52, 115 against AGENTS.md rule 5 and FIND 2418-2449).

## 20. The SPIR-V translator as the live shader path
- Map says: DT 16-28, 118-138, 167-176: the translator lives behind device slots 62/67, writes SPIR-V, and pipeline integration is still not done.
- Weave does: shader_translate.cpp 396+ and spirv.cpp are built (CMakeLists.txt 97) but included only by tests/test_shader.cpp 13, 696, 760, 789; d3d12_xs.cpp's include list (34-43) has no shader_translate.hpp/spirv.hpp. The live slot 86 path writes DXBC (entry 14).
- Verdict: MAP OUTDATED (DT 16-28, 165 against d3d12_xs.cpp 34-43 and 4001-4039).

## 21. Translator coverage stated in the document
- Map says: DT 97-107 "Today the translator refuses all branches"; DT 128-135 a small straight-line compute subset; DT 159-165 memory instructions, graphics stages and control flow not done.
- Weave does: shader_flow.hpp 25-48 / shader_flow.cpp, shader_emit_flow.hpp 17-40 / shader_emit_flow.cpp, shader_meaning.hpp 7-22 / shader_meaning.cpp, shader_access.hpp 1-27 / shader_access.cpp, shader_shape.hpp 1-16 / shader_shape.cpp, shader_names.hpp 1-6 / shader_names.cpp now exist; FIND 2851-2863 describes DPP/SDWA refusals and programs with several ends.
- Verdict: MAP OUTDATED (DT 107, 128-135, 159-165 against these files and FIND 2851-2863).

## 22. Rectangle list (topology 0x11 / type 19)
- Map says: FIND 2663-2684 (newer than COMMAND-LIST-ORDER 357+): the program's chip adds a fourth corner; the weave must give the same answer in its own words; INDEX 87-88.
- Weave does: rectangles (d3d12_xs.cpp 2425-2592) keeps each slot 86 stream, makes a pipeline with dxbc::rectangle_geometry_shader (shader_dxbc.cpp 976+) and swaps it around the draw (2596-2618); slot 86 rewrites console topology 19 to triangle (5505-5514). Stated choice at 2427-2432: "the weave gives the same answer in its own words".
- Verdict: OWN DESIGN.

## 23. Slot 61 - samplers
- Map says: GRAPHICS-CALLS 114, 147: one call in the shader system; FIND 2486-2491 measured the 0x54-byte description; FIND 2744-2803: Windows' sampler heap is the path.
- Weave does: w_device_slot61 (d3d12_xs.cpp 1649-1693) translates the fields into D3D12_SAMPLER_DESC at the destination handle; comment 1646-1648 names two "Stated choices" for comparison samplers and address mode 0.
- Verdict: MATCH (the two stated choices are OWN DESIGN details).

## 24. Ray tests in the program's compute shaders
- Map says: FIND 2818-2830, 2851-2865: the ray test sits in the program's compute shaders (55 of 2,041 read ones), not in graphics pipelines; none of it has run.
- Weave does: the compute census counts MIMG 0xe6/0xe7 (d3d12_xs.cpp 4477+), but w_device_slot62 returns E_NOTIMPL for these containers (3855-3894).
- Verdict: MISSING.

## Code in this area the map does not mention at all
- E:\whiwhi\weave\shader_flow.cpp/.hpp - basic-block graph, loops and reducible region tree of decoded console code (shader_flow.hpp 1-48).
- E:\whiwhi\weave\shader_emit_flow.cpp/.hpp - nested or dispatch-loop form of that graph (shader_emit_flow.hpp 1-40).
- E:\whiwhi\weave\shader_meaning.cpp/.hpp - per-lane interpreter of straight-line instructions (shader_meaning.hpp 1-22).
- E:\whiwhi\weave\shader_access.cpp/.hpp - operand roles for memory, image, interpolation and export instructions (shader_access.hpp 1-27).
- E:\whiwhi\weave\shader_shape.cpp/.hpp - which registers a program expects and where its descriptors come from (shader_shape.hpp 1-16).
- E:\whiwhi\weave\shader_names.cpp/.hpp - public names for established (format, opcode) pairs (shader_names.hpp 1-6).
- E:\whiwhi\weave\shader_dxbc.cpp/.hpp - writes SM5.1 DXBC containers, including the rectangle geometry shader (shader_dxbc.hpp 1-30, 890+).
- E:\whiwhi\weave\shader_pc.cpp/.hpp - one-lane translation into DXBC and the program_layout binding scheme (shader_pc.hpp 1-37, 56-72).
- E:\whiwhi\weave\shader_translate.cpp/.hpp and spirv.cpp/.hpp - SPIR-V translator and writer, used by tests only (entry 20).
- E:\whiwhi\weave\inflate.cpp/.hpp - own zlib decoder for the packed program block (inflate.cpp 1-6).
- E:\whiwhi\weave\d3d12_xs.cpp program_layout_signature (4702-4857), bindings_against_signature (5362-5407), store namespace (4079-4186), rectangles (2439-2592) - own layout, own PC form, on-PC store, own rectangle pipeline.
- E:\whiwhi\weave\d3d12_xs.cpp flow namespace (3344+), lighting_map (321-424), code_place (238-312), compiled_match (176-223), windows_check (3559-3828) - mostly measurement; flow::done (3493) also keys the request counts.

## Measurement-only code (not an answer to the program)
- E:\whiwhi\weave\d3d12_xs.cpp compiled_match (176-223) - compares hashes of code handed to slots 57/67 with code inside slot 86 containers.
- E:\whiwhi\weave\d3d12_xs.cpp code_place (238-312) and note_compiled_pairs (426-535) - where each piece lies, pair shapes, walk results, counts only.
- E:\whiwhi\weave\d3d12_xs.cpp lighting_map (321-424) - stack frames matched against the program's pass names.
- E:\whiwhi\weave\d3d12_xs.cpp flow::note_order (3411), flow::done (3493), log_slot (539-590), note_pipeline_refusal (4330), note_ray_census (4418), note_compute_ray_census (4477) - counts, timings and reasons only.
- E:\whiwhi\weave\d3d12_xs.cpp record_shader_against_signature (4922), check_shader_tables (5050), shader_check_on (4991) - second reader of shader tables, diagnostic only.
- E:\whiwhi\weave\d3d12_xs.cpp windows_check (3559-3828) - sends copies to Windows' D3D12 for comparison; the program's answers do not change.
- E:\whiwhi\weave\shader_check.hpp/.cpp - independent minimal table reader for checks (shader_check.hpp 1-8).
- E:\whiwhi\weave\d3d12_xs.cpp rhythm (113-170) - presents, waits, submissions per second; not part of the shader answer.
