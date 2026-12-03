# Known ways: how the program hands its GPU shaders/pipelines over
Read-only lookup in E:\whiwhi (FINDINGS.md, docs/, weave/ comments, git log). Only what the record says; no interpretation added.

## 1. Device slots 55, 57, 62, 67, 86 (pipeline creation)

- Slot 55 receives a derived-pipeline request: a base pipeline made by slot 57, a number, a small stack-built description, the public ID3D12PipelineState identifier and an output. — GRAPHICS-CALLS.md:112,145; FINDINGS 2026-11-28 "slot 57 makes base pipelines" (lines 2575-2578).
- Slot 55's description fields were never read. — SHADER-PATH.md:23,45.
- Slot 57 receives bare compiled code pieces, not a container: a root signature followed by (pointer, length) pairs of aligned GPU code with unaligned description pairs around them. — FINDINGS 2026-11-28 "what device slots 57, 61 and 67 are handed" (lines 2491-2499); "the code handed to slots 57 and 67" (lines 2555-2571).
- Slot 57's call is (a block, IID_ID3D12PipelineState at 0x61e06b8, an out slot) at 0x2477578 in fn 0x24774c0, and its HRESULT is checked. — SHADER-PATH.md:24; GRAPHICS-CALLS.md:113,146; FINDINGS 2026-11-28 02:37 (line 2489).
- Slot 57 has three aligned code pieces (pairs 2, 4 and 6), each followed by an unaligned piece (pairs 3, 5); pairs 0 and 1 are also unaligned. — FINDINGS 2026-11-28 "the code handed to slots 57 and 67" (lines 2565-2568).
- Slot 57 is asked from a job (fn 0x24772f0 -> fn 0x24774c0, one per list entry), and only pipelines it makes go into the base-pipeline table. — GRAPHICS-CALLS.md:113; FINDINGS 2026-11-28 "slot 57 makes base pipelines" (line 2580).
- Measured slot 57 counts: 25,450 requests (run 01:43, cited at FINDINGS line 2498); 16,384 calls in the 03:25 run; 6,543 different programs handed in 16,384 calls in the 03:47 run. — FINDINGS 2026-11-28 02:37, 03:25, 03:47 (lines 2498, 2547, 2562).
- Slot 62 receives a container: a D3D12_COMPUTE_PIPELINE_STATE_DESC-shaped 0x38/0x40-byte block with a root signature at +0, one shader (pointer, length) pair at +8/+0x10, NodeMask 1 at +0x18, and two extra middle arguments that are both 0. — SHADER-PATH.md:25,31-37,167-169; d3d12_xs.cpp:2984-2990.
- Slot 62's call site is 0x247fe66 in fn 0x247fd30; it is the program's compute-pipeline path and also the call the installation's builder uses. — SHADER-PATH.md:25; d3d12_xs.cpp:2984-2985.
- Slot 67 receives bare code pieces: a root signature pointer plus (pointer, length) pairs (pair 2 is the aligned code block, pair 3 unaligned; pair 4 is not a readable pair). — FINDINGS 2026-11-28 02:37 and 03:47 (lines 2492-2499, 2551-2552, 2569-2570).
- Slot 67's call is 0x24800d5 in fn 0x2480050, with (device, desc, 0, 0, riid, out) shape recorded in SHADER-PATH.md. — SHADER-PATH.md:26,31-34.
- Measured slot 67 counts: 2,689 requests (run 01:43); 2,048 calls / 1,656 different programs handed in the 03:47 run. — FINDINGS 2026-11-28 02:37 and 03:47 (lines 2498, 2551, 2562).
- Slot 86 receives a whole stream: ({0x2b0, stream}, IID_ID3D12PipelineState, out), the three arguments of the public CreatePipelineState; the stream walks by public subobject layout and its shader stages hold the console's packed programs. — GRAPHICS-CALLS.md:155; FINDINGS 2026-11-26 "pipelines handed to the normal call" (lines 845-856); d3d12_xs.cpp:3714-3720.
- The stream has 15 subobjects: root signature, five graphics stages (only vertex and pixel filled), blend, sample mask, rasterizer, second depth-stencil, sample description, input layout, topology, render-target formats, depth format. — FINDINGS 2026-11-27 "the program's own root signatures in the weave's pipelines" (lines 1532-1535).
- Slot 86 built a whole pipeline stream through fn 0x86f090 (0x2b0 bytes) whenever no base pipeline was found. — FINDINGS 2026-11-28 "slot 57 makes base pipelines" (lines 2578-2579); GRAPHICS-CALLS.md:112,158-163.
- Order (static reading): the program looks its pipeline up by hash first; a stored pipeline with the same key is taken as is, one with a different key is made into a variant through slot 55, and only when nothing is stored does it call slot 86. — GRAPHICS-CALLS.md:158-162; FINDINGS 2026-11-28 "slot 57 makes base pipelines" (lines 2575-2581).
- Order (measured, compute): slot 67 is asked first and slot 62 after the refusal (67 then 62 42 times; 62 then 67 34; 62 then 62 52). — FINDINGS 2026-11-28 "the order of the program's pipeline requests on each thread" (lines 2506-2516).
- Order (measured, graphics): 86 then 86 32,667 times and 57 then 57 10,238 times, never 57 then 86 or 86 then 57 on one thread; first-on-a-thread was 67 eight times, 86 five, 62 once. — FINDINGS 2026-11-28 02:51 (lines 2510-2512).
- Correction to that per-thread reading: graphics slot 57 does have slot 86 as its other way, on another thread and later, which the per-thread count could not see. — FINDINGS 2026-11-28 "slot 57 makes base pipelines" (lines 2582-2585).
- Slot 67 is tried before slot 62 and its result is used instead of slot 62 when non-zero (static reading of a cache lookup on the pipeline request's +0x18 key, store behind global 0x75ddb90). — SHADER-PATH.md:38-40.
- The programs inside slot 57/67 code pieces are not any of the programs inside the slot 86 containers (735 different programs in slot 86 containers; 6,543 different from slot 57 and 1,656 from slot 67 in run 03:47). — FINDINGS 2026-11-28 "the code handed to slots 57 and 67" (lines 2555-2564).
- How the weave answers today: slots 57, 61 and 67 are answered "not implemented" (a measurement logs their words; the answer is unchanged). — d3d12_xs.cpp:345-350; FINDINGS 2026-11-28 02:37 (lines 2487-2490).
- Because slot 57 is answered "not implemented", the base-pipeline table stays empty, slot 55 is never asked (no run has logged it), and every graphics pipeline comes through slot 86 as a whole stream. — FINDINGS 2026-11-28 "slot 57 makes base pipelines" (lines 2580-2585).
- How the weave answers slot 62 today: a plain PC shader container (DXBC, no PRIV chunk) is handed to the PC device's CreateComputePipelineState; a console shader is answered 0x80004001 (E_NOTIMPL), with the first three handed unchanged only as a test. — d3d12_xs.cpp:2988-2990,3639-3643,3659-3678,3680-3704.
- How the weave answers slot 86 today: it writes each shader stage as a PC shader bound to the weave's layout, names the weave's one root signature instead of the game's, and hands the rest of the stream to the PC device's CreatePipelineState; later runs use the program's own root signatures with open-ended table ranges. — d3d12_xs.cpp:3714-3720; FINDINGS 2026-11-26 "pipelines made from its shaders" (lines 863-874); FINDINGS 2026-11-28 04:30 (lines 2619-2623).
- Counts: 32,768 requests at 55.5 s, 2,052 made, 30,621 refused with 0x80070057; slot 62: 53 made and 42 answered 0x80004001. — FINDINGS 2026-11-28 "the flow of pipelines" (lines 2396-2416).
- Counts: 37,833 requests / 37,138 made from 698 of 714 shaders (run 15:51); 53,656 requests / 49,560 made / 4,096 not (run 15:55). — FINDINGS 2026-11-28 15:51 and 15:55 (lines 2798-2822).
- Counts: 2,921 of 2,925 pipelines the weave makes are accepted by Windows' own D3D12; 4 refused with 0x80070057; 89 program root signatures made by both, 17 library ones refused by Windows. — FINDINGS 2026-11-28 03:11 and 03:25 (lines 2517-2542).

CONTRADICTIONS in topic 1 (newer wins):
- SHADER-PATH.md:38-40 calls slot 67 a cache lookup tried before slot 62; FINDINGS 2026-11-28 02:37 (line 2499) says that reading "does not fit these arguments". Newer: FINDINGS — slot 67 gets compiled code, not a cache lookup. The compute order (67 then 62) still held in FINDINGS 02:51 (line 2513).
- GRAPHICS-CALLS.md:146 and 2.2c say slots 67 and 86 have the same three arguments; FINDINGS 2026-11-26 "pipelines made from its shaders" (lines 881-884) says that was a guess and is wrong for 67; d3d12_xs.cpp:3714-3717 says slot 67 stays not provided. Newer: slot 67 is a different call.
- FINDINGS 2026-11-26 843-849 answered slots 86 and 67 as the normal CreatePipelineState (all 32,768 refused); FINDINGS 863 (lines 881-884) changed slot 67 back to "not provided". Newer: slot 67 not provided.
- FINDINGS 02:51 (lines 2514-2516) says graphics pipelines through slot 57 are not asked again through slot 86; FINDINGS "slot 57 makes base pipelines" (lines 2582-2585) calls that a correction. Newer: slot 86 is the other way for graphics.

## 2. XboxBvhBuilder.dll

- The installation ships XboxBvhBuilder.dll; the executable imports seven C++ methods from it. — GRAPHICS-CALLS.md:6-8,309-324.
- The seven methods are constructor XboxBvhBuilder(device, bool), destructor, Set64BitMortonCodes(bool), GetRaytracingAccelerationStructurePrebuildInfo(inputs, stream_desc, info), BuildRaytracingAccelerationStructureBatched2X(list6, count, descs2), RehydrateRaytracingAccelerationStructureBatched2X(list8, count, descs, addresses), and CopyRaytracingAccelerationStructure(list4, dst, src, mode). — GRAPHICS-CALLS.md:315-324.
- The program keeps one builder object, constructed at 0x247944f with (device, false), stored at global 0x75df0a8, destroyed at 0x248b591; object size 0x18 bytes. — GRAPHICS-CALLS.md:310-313.
- The builder imports XMemVirtualQuery from the weave's xmem.dll and D3D12SerializeVersionedRootSignature from the weave's d3d12_xs.dll. — FINDINGS 2026-11-26 22:07/22:09/22:36 (lines 1171-1173); GRAPHICS-CALLS.md:324.
- The installation's builder is loaded from the copy (not replaced by the weave's skeleton); the earlier reason that the shipped one cannot load on a PC did not hold. — FINDINGS 2026-11-26 22:36 (lines 1174-1184).
- The weave's own xbox_bvh_builder.cpp is a skeleton with seven mangled /export aliases whose functions log once and answer failure (the rehydrate one returns 0x80004001). — weave/xbox_bvh_builder.cpp:1-18,35-56; weave/tests/test_gfx_stubs.cpp:31.
- Rehydration (fn 0xea6c60 and its duplicate 0x2490a20): batches of at most 16 descriptions, converts GPU-view addresses to CPU-view addresses through globals 0x9e1dad0/0x9e1dac0/0x9e1dac8, hands an address array plus descriptions plus the command list, and checks the program's "structure ready" flag afterwards. — GRAPHICS-CALLS.md:326-334.
- The builder describes a version-1.1 root signature with three parameters (an SRV, a UAV, 16 constants, all register 0, visible to all) and flags 0x3000000; d3d12.dll refuses it ("Unsupported bit-flag set (root signature flags 3000000)"), the builder throws a long 0x80070057. — FINDINGS 2026-11-26 22:39-22:42 (lines 1201-1211).
- The two bits 0x1000000 and 0x2000000 are console additions; what they mean is not known. — FINDINGS 2026-11-26 22:39 (lines 1209-1211).
- All 52 of the builder's own shaders carry the same flags 0x3000000 in their RTS0 parts; vkd3d-proton logs "Ignoring root signature flags 0x3000000" and creates them with the serializer from the same library as the device. — FINDINGS 2026-11-26 22:47/22:48 (lines 1214-1220).
- The builder has 52 shader containers; all 52 are compute shaders, with no WaveSize, and 42 carry the console compiler's __XBOX_ENABLE_WAVE32 switch. — FINDINGS 2026-11-27 "how many lanes the builder's shaders were made for" (lines 1270-1280).
- The builder's 52 shaders are DXIL with 33 console `xbox.` functions in them (names after AMD GPU instructions); 17 of 52 use xbox.global_load_dword_with_cache. — FINDINGS 2026-11-26 23:13 (lines 1237-1245).
- With the installation's builder and its shaders' own root signatures, game test 01:34 PASSed: 53 compute pipelines of its PC shaders made by the PC device; none of them has run, so correct results are not shown. — FINDINGS 2026-11-27 "the builder's 52 shaders made with their own root signatures" (lines 1437-1454).
- Microsoft's validator (dxil.dll 1.9, SDK 10.0.26100) finds all 52 builder shaders invalid: target "dxil-ms-xb2", unknown metadata xbox.compiler.options, external xbox.* functions. — FINDINGS 2026-11-27 "what Microsoft's own tools say" (lines 2127-2140).
- Windows' own D3D12 refuses all 52 at the root signature (0x80004005); with the two bits removed, four shaders with console functions fault inside amdxc64.dll. — FINDINGS 2026-11-27 "what Microsoft's own tools say" (lines 2141-2149).

CONTRADICTION in topic 2: FINDINGS 22:48 (line 1222) calls the builder shaders "plain PC shaders (DXIL, no console part)"; FINDINGS 23:13 (lines 1243-1246) says "the builder's shaders are DXIL with console functions in them, not plain PC shaders" and explicitly corrects the 22:39 note. Newer: 23:13.

## 3. Ray tracing, ray tests, compute shaders, lighting passes, effect names

- The "ray census" in d3d12_xs.cpp counts per pipeline request whether a shader holds MIMG opcode 0xe6 (image_bvh_intersect_ray) or 0xe7 (image_bvh64_intersect_ray). — FINDINGS 2026-11-27 20:05 (lines 2285-2288); d3d12_xs.cpp:41,4192-4196.
- After 32,768 slot 86 requests, 714 graphics shaders were read and NONE held the ray test; made: 2,052 requests from 42 shaders. — FINDINGS 2026-11-27 20:05 (lines 2288-2293).
- The ray census was extended to every different program compute shader handed to slot 62. — FINDINGS 2026-11-28 15:59 (lines 2832-2837); git commit 9b049a1 "direct3d library: the ray census also reads the program compute shaders".
- Run 15:59: slot 62 handed 2,048 requests / 2,041 different shaders; 14 held the ray test; 1,171 could not be read; graphics slot 86 still 0 of 714 after 49,152 requests. — FINDINGS 2026-11-28 15:59 (lines 2838-2844).
- Run 16:31: of 2,041 different compute shaders, 69 were left unread (was 1,170) and 55 hold the ray test (was 14). — FINDINGS 2026-11-28 16:31 (lines 2865-2877); git commit ee1620a.
- The program's compute shaders carry their code as console GPU machine instructions, not PC code; their seven parts are SFI0, ISG1, OSG1, PSV0, HASH, DXIL, PRIV, with no RTS0. — FINDINGS 2026-11-27 01:44/01:46 (lines 1466-1485).
- The compute shaders are Xbox DXIL: public DXIL header, NOBC where Windows' DXIL has LLVM code, and a directory with a packed module of GPU machine code between them. — FINDINGS 2026-11-28 16:09 (lines 2847-2849).
- The 1,170 unread compute shaders stopped on a word of no known format (about 480) or reached an extra end-of-program (about 700); extension words (SDWA/DPP) and several ends were added to the reader on 16:31. — FINDINGS 2026-11-28 16:09 and 16:31 (lines 2850-2872).
- NOTHING found in the record on global illumination, lighting passes, indirect_diffuse_lighting, indirect_light_probes, tiled_lighting, sr_tracing, sr_denoising or bvh_skinning (searched FINDINGS.md, docs/, weave/, measure/, git log; no matches).
- The only "bvh4" mention is the archive pack\core_bvh4, opened and found in the 21:12 file trace alongside pack\core_licenses. — FINDINGS 2026-11-27 21:12 (lines 2336-2339).
- "Indirect" in the record refers to indirect calls, indirect draws and indirect execution, not lighting. — AGENTS.md:30; FINDINGS 2026-11-26 633-674; d3d12_xs.cpp:2415,2522.

CONTRADICTION in topic 3: the ray-test count changed from 14 (FINDINGS 15:59) to 55 (FINDINGS 16:31), with the unread count dropping from 1,171 to 69. Newer: 55 / 69. The statements are not a contradiction about graphics: "none of the 714 shaders holds the ray test" is limited to slot 86 graphics pipelines at both dates.

## 4. The listed executable functions

- fn 0x2479f40: the base-pipeline lookup on the store at image+0x75ddb90; called from fn 0x2479760 before device slot 86; asks slot 55 for a derived pipeline when a base with another key is found. — FINDINGS 2026-11-26 (line 841); FINDINGS 2026-11-28 2573-2578; SHADER-PATH.md:23; measure/stops.py:6-7,83-91.
- fn 0x2479760: the program's way to a graphics pipeline, reached from fn 0xb5a5d0 and fn 0x2479f10; builds the 0x2b0-byte stream (fn 0x86f090) and calls device slot 86 at 0x2479a87. — FINDINGS 2026-11-28 2573-2579; COMMAND-LIST-ORDER.md:306; measure/stops.py:83.
- fn 0x24774c0: makes base pipelines through device slot 57 at 0x2477578, with (block, IID_ID3D12PipelineState, out). — SHADER-PATH.md:24; GRAPHICS-CALLS.md:113; FINDINGS 2026-11-28 02:37 (line 2489).
- fn 0x24772f0: the job entry that calls fn 0x24774c0, one per list entry, for slot 57. — GRAPHICS-CALLS.md:113; FINDINGS 2026-11-28 2580.
- fn 0x86f090: the second graphics stream builder; calls fn 0x86f8e0 five times, each with its own shader record, and writes five (pointer, size) pairs; produces the 0x2b0-byte stream for slot 86. — SHADER-PATH.md:84,92-94,207-210; FINDINGS 2026-11-28 2579.
- NOTHING found for 0xcba630, 0x1adcc20, 0x15f2230, 0x19f3f90 or 0x13a1080: no match in FINDINGS.md, docs/, weave/, measure/, scripts/ or any git commit message (searched with and without the 0x prefix, both cases).

## 5. Shader containers (NOBC, XBCH, FSSM, PRIV and the others)

- The game's own outer packing has magic word 0xDCE7 (bytes E7 DC), a method byte (3 stored, 0x0D compressed), a container size and an unpacked size; fn 0x51189f0 and fn 0x5118a30 read it. — SHADER-PATH.md:110-130; shader_container.hpp:5-9.
- The unpacked blob is a public DXBC chunk container; fn 0xfa09f0 reads only the magic, chunk count, chunk offsets and the PRIV chunk, whose payload must start 0xDC 0xE2. — SHADER-PATH.md:132-161; shader_container.hpp:9-10.
- The dword at PRIV payload +3 is the key of the program's in-process root-signature map; the description from +2 is serialized with D3D12SerializeVersionedRootSignature and created through device slot 16. — SHADER-PATH.md:141-147.
- The fourcc of the chunk holding the console instruction stream is explicitly NOT established by the game's code; the weave's reader names no offset for it. — SHADER-PATH.md:155-158; shader_container.hpp:12-14,220-226.
- Inside the DXIL part the directory starts with XDAT, then 12-byte entries {kind, offset, size}; the entry of kind 0x0D starts with XBCH (word, packed bytes, 0, unpacked bytes, 0) followed by one zlib stream. — shader_program.hpp:7-11; FINDINGS 2026-11-27 01:50 (lines 1478-1485).
- The unpacked XBCH block is a module starting with FSSM; +0x04 is 0x101, +0x08 is size minus 16, +0x10 is 6, and the number at +0x38 (vertex), +0x40 (pixel) or +0x70 (compute) locates the record whose code begins after its first word. — shader_program.hpp:16-28; weave/shader_program.cpp:14,117,158,172; weave/shader_check.cpp:110,122.
- The code ends with an end-of-program word followed by filler 0xBF9F0000; all 581 distinct blocks seen in boot b95 walked exactly onto that end word. — shader_program.hpp:25-28.
- The program's own compute shaders have NOBC where Windows' DXIL would hold LLVM bitcode: their DXIL part says 4 bytes of code and those bytes are "NOBC". — FINDINGS 2026-11-27 01:44/01:46 (lines 1468-1477); weave/tests/test_shader_program.cpp:81.
- The builder's 52 shaders carry a named RTS0 part with root signature flags 0x3000000; the program's own compute shaders have no RTS0 part. — FINDINGS 2026-11-26 22:47 (line 1215); FINDINGS 2026-11-27 01:44 (line 1470).
- Counts: 714 shader modules named next to a root signature (18:48 run); 581 distinct XBCH blocks (boot b95); 52 builder shaders; 2,041 different program compute shaders (16:31); 735 different programs inside slot 86 containers (03:47). — FINDINGS 2026-11-26 18:48 (line 944); shader_program.hpp:16; FINDINGS 2026-11-27/28 (lines 1270, 2873, 2561).
- 4,199 pieces of the shader package decoded to exactly 65,536 bytes each. — FINDINGS 2026-11-26 boots b67-b74 (lines 675-678).

## Summary (10 lines)
1. Slots 57 and 67 get bare compiled GPU code pieces; slot 62 gets one shader container; slot 86 gets a whole 0x2b0-byte stream; slot 55 derives from a slot-57 base.
2. Compute order measured: slot 67 first, slot 62 after refusal; graphics: slot 57 base pipelines, slot 55 variants, slot 86 fallback when no base.
3. The weave answers 57/61/67 "not implemented" and 55 is never asked, so all graphics pipelines come through slot 86.
4. Slot 62 answers plain PC shaders via the PC device; console shaders get 0x80004001; slot 86 writes the program's shaders against its layouts.
5. Pipeline counts: 2,052 of 32,768 made early; later 37,138 of 37,833, then 49,560 of 53,656; Windows accepts 2,921 of 2,925.
6. The installation's XboxBvhBuilder.dll is loaded from the copy; its seven exports are mapped in GRAPHICS-CALLS.md and faked by a skeleton in weave/.
7. The builder has 52 compute shaders with flags 0x3000000 and 33 xbox.* functions; game test 01:34 made 53 pipelines with them, none run.
8. Ray tests sit in the program's compute shaders: 55 of 2,041 at the newest reading; none of the 714 slot 86 graphics shaders has one.
9. Container tags recorded: 0xDCE7, DXBC, PRIV, XDAT, XBCH, FSSM, NOBC, RTS0; fourcc of the instruction chunk is explicitly unknown.
10. NOTHING found on the five hex functions cba630/1adcc20/15f2230/19f3f90/13a1080, nor on lighting/effect names, global illumination or bvh4 beyond the pack\core_bvh4 archive.

