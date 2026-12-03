# Flow: the program's drawing shaders to the driver, the same road as its calculating shaders

Written 2026-12-02 by the planning agent, read only. Nothing built, nothing started, nothing committed.
Her decision (2026-12-02): "yes, we cannot leave any out. making mistakes is not allowed for both of us"; before that:
"the driver is the cause, we didn't apply it the way we should. we already were halfway there by giving FSR to the
driver, but we forgot the normal graphics need to be given to it as well". This knowingly replaces her word of
2026-12-01 night ("the roads the shaders take are the correct ones ... don't re-route working shaders through the
door") for the drawing shaders.

Marks: **MEASURED** (read in the program file or a log), **CODE** (read in our code), **RECORD** (written in our
notes), **INFERENCE** (my reading). Paths: WORK = C:\Users\<user>\AppData\Local\Temp\opencode\whiwhi-work.

---

> **FOR EXCORVUS (plain words)**
>
> 1. Today the program hands its drawing shaders over in its own form. The weave reads each one itself and writes a
>    PC shader of its own making. The calculating shaders already go another way: handed to the graphics library
>    unchanged, read by the door, and the driver gets them in its own words. This step puts the drawing shaders on
>    that second way too, all of them.
> 2. Good news first: the program's own root signatures are already used for the drawing shaders, and the door
>    already reads them the same way. That part needs no change.
> 3. The work sits almost all in the door. It reads calculating shaders only. It must learn what drawing shaders do
>    differently: how a corner gets its input, how it hands its position and colours on, how a pixel takes its
>    values from the three corners, how it writes its colour and depth, how it throws a pixel away, and how it
>    samples a picture the usual way. I list these as small pieces, each tested alone outside the game.
> 4. The weave's own change is small: it stops writing shaders for drawing, hands the program's description on
>    unchanged, and holds a pipeline the door cannot read yet, saying so in the log. The rectangle helper learns
>    to read the program's own output list.
> 5. The honest risk: in your last start the door made none of the calculating shaders it was asked for fresh. If
>    we switch the drawing shaders before the door has learned enough, the screen you now see (the black video
>    place and the loading screen) will go dark. That would be a true result, not a fault - but you should know it
>    before.
> 6. I read in the program file what it does with the answer: when the weave says "made", the program keeps the
>    pipeline and never asks again; when the weave says "no", it asks again next time. So a held pipeline is kept
>    by the program for the whole start.
> 7. The program also has pipelines with a stage the weave never carried (a helper stage of the newer kind of
>    drawing). Those are the last piece and the least known.
> 8. Each piece is checked before your start: the door's own tests, then the shader checker outside the game.
>    Never the checker inside the game (it crashed it before).
> 9. My recommendation: build the door's pieces first, tested one by one, and switch the drawing shaders over in
>    one change at the end. The other way (switch first, let the screen go dark, fill in) is also honest; your
>    choice.

---

## 0. Where this step sits

- Strand **G** (graphics), beat 3 "I am loading, second time": the first wave of pipeline requests
  (RECORD docs/SEQUENCE.md 205-242). Layer 5 "the shaders" of "The layers, inside out" (RECORD docs/SEQUENCE.md
  47, 81-82: "The calculating shaders through the door ..., the drawing shaders through the weave's translator").
  After this step line 81-82 would say both go through the door.
- It is the same pattern as the calculating shaders since 2026-11-30 night (RECORD SEQUENCE.md 214-242; FINDINGS
  2026-11-30 night "the door for the program's calculating shaders"; WORK\shaders\DOOR-NOTES.md;
  workbench\spirv_flow.md 63: "Graphics (slot 86/57) after compute, the same way" - planned 11-28, never built).

## 1. What is already known (looked up first), with checks against the code and the program file

### 1.1 The root signature is already the program's own (correction of the task's premise)

- **CODE** d3d12_xs.cpp 10431-10437 (w_device_stream_pipeline): "The program's own root signature, made in
  program_layout at device slot 16, as the stream names it": `to_pc(game_signature)` is written into the stream's
  root-signature subobject. The weave does NOT put one root signature of its own there. The header comment at
  d3d12_xs.cpp 7587-7593 ("names the weave's one root signature instead of the game's") is stale.
- **CODE** d3d12_xs.cpp 8632-8671 (w_device_slot16): a root signature the program's own code creates is remade by
  program_layout_signature (8380-8492): same parameters, order, kinds, visibility, flags; table p -> CBV/SRV/UAV
  ranges from register 0, unbounded, space p; root constants / root buffers -> register 0 of space p; fixed
  samplers -> register s of space 1024 (8484-8492); with SAMPLER_HEAP_DIRECTLY_INDEXED one extra sampler table
  over the whole heap (8493-8504, "in the older language", i.e. for the weave's DXBC writer).
- **CODE** the door reads exactly this layout: module_xbox_ir.cpp 37-42 ("The PC root signature the weave makes for
  the same program names each parameter p by register space p ..."), and slot 62 hands calculating shaders over with
  the same `to_pc(pc.pRootSignature)` (d3d12_xs.cpp 7507-7513).
- So: **no change at slot 16 for this step.** One thing to look at in the sampler piece (D7 below): the extra
  sampler-heap parameter was made for the DXBC writer; whether the door reads samplers-by-number through it or
  through the heap directly (like its resources, door commit 157c6a27) is not settled (INFERENCE).

### 1.2 Slot 86 today

- **CODE** d3d12_xs.cpp 18106: device slot 86 = w_device_stream_pipeline (10276-10511). It copies the stream
  (size <= 0x10000), walks the public subobject shapes (7600-7629), and for VS/PS calls translated_shader
  (7847; translate_shader_container 7658-7697 -> write_pc_shader) and writes the PC container's pointer into the
  copy (10353-10354). Any other shader stage: refused "a shader of stage N (the pass writes vertex and pixel only)"
  (10361-10373). Topology type 19 (the Windows console's rectangle type) is rewritten to triangle (10374-10383).
  A cached pipeline blob: refused (10384-10390). bindings_against_signature (9137) checks the written bindings
  (10421-10425). Then CreatePipelineState on the PC device (10442). Made triangle pipelines with a VS are
  remembered for rectangles (10448-10459). A refusal answers 0x80070057 / 0x80004001 (10297, 10475-10480) - a "no",
  against rule 2.
- **MEASURED** port log 20261202-123647 (her start 12:36), its slot-86 summary lines only: 65,953 asks, 49,569 made,
  16,384 not; 64 different refusal reasons, e.g. "the decode: the program ends at word N but there are M word(s)
  after it" (many pixel shaders), "MUBUF 12, an element index into a buffer that is not a constant buffer",
  "MIMG 0, 16-bit address components", "a fixed sampler (how the program receives one is not read yet)",
  "reads v2/v3 before any write", "EXP 0, an output of a kind the pass does not carry", **"a shader of stage 24
  (the pass writes vertex and pixel only)"** (stage 24 is the public D3D12 amplification-shader subobject: the
  program has drawing pipelines of the newer kind, with amplification and probably mesh stages), and "the stream's
  root signature was not created by the program's own code" (a library's stream).
- **RECORD** FINDINGS 6502-6504 (12-01 14:06): 2,082 drawing shaders, 1,202 refused (pixel 920/417, vertex
  1,162/785); SOPK 21 was the biggest reason; since 12-01 14:35 the flat-scratch base (hardware register 20/21) is
  answered as the driver's (FINDINGS 6560-6573) in the weave's translator AND in the door (module_xbox_ir.cpp
  3421-3437). So SOPK 21 is no longer a wall on either road.

### 1.3 What the program does with slot 86's answer (read from the program file)

- **MEASURED** (WORK\flows\read_slot86_return.py, read-only on the original program file): the call returns to
  image+0x2479a8d inside fn 0x2479760 (the draw-time function, RECORD TWO-PARTS.md 1 / FLOW-BOTH-ROADS A.5). The
  stream (0x2b0 = 688 bytes, matching the log's "688 bytes") is filled by fn 0x86f090 at 0x2479a50 and handed to
  `call [rax+0x2b0]` (86 x 8) at 0x2479a87. Then: `test edi,edi; js` -> on a failure nothing is stored; on success
  `mov rax,[rbp+0x658]; mov [rsi+0x38],rax; or byte [rsi+0x1d],0x80` - the pipeline is kept in the program's own
  record and marked made.
- **INFERENCE**: today every refused drawing pipeline is asked again at the next draw that needs it (hence 65,953
  asks). With the calculating shaders' answer (success, a held object) the program keeps the held object and does
  not ask again in that start. That is how slot 62 already behaves (d3d12_xs.cpp 7537-7551).

### 1.4 The fallbacks: everything drawing already lands at slot 86

- **CODE** d3d12_xs.cpp 18116-18122: slots 55, 57, 67 are only answered with WHIWHI_FIRST_WAY=1 (a trial switch, not
  in the port). Without it they fall to the default "not implemented" answer.
- **RECORD** TWO-PARTS.md 1, CHECK-BOTH-ROADS.md 1.3: a "no" at slot 57 (base pipeline, load time) or slot 55
  (variant, draw time) sends exactly that pipeline to slot 86; the same shaders exist in both forms (FINDINGS
  3743-3744). So in the port every drawing pipeline reaches slot 86. This step does not touch 55/57/67. (That they
  answer "not implemented" is a rule-2 matter of its own, not this step.)

### 1.5 The door today (calculating shaders only)

- **CODE** dxil_spirv_c.cpp 458-465: a container whose DXIL part is "NOBC" goes to parseXbox ->
  module_xbox_ir.cpp parseXboxMachineCode (5984-6019). Every container, graphics included, already reaches this
  hook: vkd3d sends DXBC and DXIL alike through vkd3d_shader_compile_dxil (vkd3d_shader_main.c 217-220).
- **CODE** module_xbox_ir.cpp: translate() refuses every stage but 5 ("not a calculating shader", 5890-5891) and a
  missing thread-group size (5892-5893). Metadata: dx.shaderModel "cs" 6.0, NumThreads, WaveSize, no signatures
  (5852-5886). EXP and VINTRP refused by name (2867-2868). s_setpc/s_swappc/s_getpc refused (1368-1369); s_call
  refused (1370-1371). s_sendmsg refused (3460); s_kill/halt/trap refused (3461). s_setreg into hardware register
  1, 20, 21 accepted (3421-3437). Samples with implicit level of detail (forms 0, 1, 5, 6) refused "a sample whose
  level of detail comes from neighbouring lanes" (5203-5204); cube images, multisampled images, texel
  coordinates refused (5205-5210). Setup words = COMPUTE_PGM_RSRC2 at record+0x78 (2048-2089). Start of the
  program: every register zero, EXEC = ballot(true), root constants loaded, group and thread numbers
  (2688-2778).
- **CODE** door_input.cpp 54-131: reads PSV0 (stage at +24 of the runtime information, thread counts at +36..+44),
  the directory, the module, both tables; decodes linearly to the program's last end word (124-125) - so the
  weave translator's many "program ends at word N but there are M words after it" refusals do not exist on the
  door's road. The door's copy of read_signature exists (xbox\shader_program.cpp 444; .hpp 230-259) but is not
  used yet.
- **MEASURED** her start 12:36, log line 1208 (the door's own summary, one line): "2048 shaders of the program seen:
  0 made, 2048 not made yet"; reasons: 674 MUBUF 12 read-only/writable not known, 345 a register at its start the
  setup words do not give, 281 a thread number the setup words do not give, 166+65+31 a sampler from no sampler
  table (MIMG 39/71/36), 162 a user register its table does not name, 44 container walk, 32 VOP3P 32, 30 MUBUF 131.
  (Shaders made in earlier starts come from vkd3d's cache and are not counted by the door; RECORD HANDOFF 52.)
  **This is the main risk of the whole step: on fresh shaders the door's success today is near nothing.**

### 1.6 What the weave's drawing translator already learnt (knowledge to reuse, not to copy blindly)

All **CODE** in weave\shader_pc.hpp / shader_pc.cpp; where it says "taken to be so" it is the weave's own
assumption, not a measurement.
- Vertex inputs (container VS): input element r in vector registers 4+4r..7+4r, the vertex number in v0
  (system value 6); a missing component reads 0, the fourth 1 (shader_pc.hpp 18-23; shader_pc.cpp 1044-1081). The
  vertex program's call through a register (s_swappc_b64, SOP1 33) is "taken to come back with the inputs in place"
  and skipped (shader_pc.hpp 30; shader_pc.cpp 1513-1521) - on the Windows console that is the fetch of the vertex
  inputs; on the PC the input stage does that fetch from the stream's input layout.
- Self-fetching vertex programs (bare code, slot 57 form): table of 16-byte vertex-buffer records
  (shader_pc.hpp 112-133). Not on this road (first way off).
- Pixel inputs: interpolation weights v0, v1 (centre, perspective - taken to be so); position x, y in v2, v3 only
  when the shader reads exactly those (measured on 146 pixel programs, shader_pc.cpp 1003-1042, Mesa
  radv_shader_args.c declare_ps_input_vgprs as the public order). The register right after the last one the module's
  first table names holds the value interpolation reads through M0 (the primitive mask); the program only moves it
  into M0 (shader_pc.cpp 982-998, 1522-1541).
- VINTRP: p1 then p2 of the same attribute/channel = one interpolated input; v_interp_mov with selector 2 (P0) =
  the first vertex's value = a flat input; attribute n = the n-th register of the non-system input elements
  (shader_pc.cpp 2601-2680).
- EXP: colour target n -> the output element with system value 64 (target) at register n, float only;
  position target 12 -> SV_Position; parameter 32+k -> the k-th non-system output register; compressed exports =
  two 16-bit floats per register; a pixel whose lane is not live at its export with the valid-mask bit is discarded
  (shader_pc.cpp 2682-2767). Other export kinds refused (e.g. "EXP 0, an output of a kind the pass does not carry").
- Hardware register writes: flat-scratch base 20/21 = the driver's (shader_pc.cpp 2771-2788).

### 1.7 vkd3d's side for drawing pipelines

- **CODE** vkd3d links stages by semantic name and index: the earlier stage's outputs are captured, the next
  stage's inputs looked up by name (libs\vkd3d-shader\dxil.c 478-512; "Undefined semantic" if missing).
- **CODE** vkd3d reads ISG1/OSG1 itself (dxbc.c 29-32, 207, 253-268) and checks the vertex input signature against
  the stream's input layout (state.c 5275) and each stage's outputs against the next stage's inputs (state.c
  5762-5809), mesh/amplification included (5780). The program's own containers carry these parts unchanged, so
  vkd3d checks the program's own data - nothing of the program is changed for it.
- **CODE** wave size: state.c 3195-3284 sets a required subgroup size only when the shader's meta says so and only
  for stages listed in the driver's requiredSubgroupSizeStages (3280). dxil-spirv fills cs_wave_size_* from the
  WaveSize property, which DXIL defines for calculating shaders only. Whether her driver lists the vertex and pixel
  stages there: **NOT KNOWN** (a vulkaninfo look outside the program, with her word).
- **INFERENCE** a stream that mixes the weave's DXBC geometry shader (rectangles) with the program's containers is
  fine for vkd3d: both forms go through the same compile_dxil and the same stage IO map.

## 2. The flow as pushes (who writes, copies, reads, when)

At load time and at draw time (beat 3 onwards, every new pipeline the program needs):

1. **The program** builds the 688-byte stream on its own stack (fn 0x86f090; MEASURED 0x2479a50) naming its root
   signature (made at slot 16), its containers (VS, PS; sometimes AS + probably MS), input layout, topology type,
   blend, raster, depth, formats.
2. **The program** calls device slot 86 (`call [rax+0x2b0]`, MEASURED 0x2479a87).
3. **[the weave]** copies the stream (it lies on the program's stack), changes only what is not the program's to
   hand over in PC form: the root signature pointer -> the PC object of the same program root signature
   (as today), topology type 19 -> triangle (as today). **The shader stages stay as the program gave them**
   (pointer + length into the program's memory; vkd3d reads them during the call). No translation in the weave.
4. **vkd3d** (Windows' D3D12 shape, our fork) CreatePipelineState: checks the program's input layout against the VS
   input list, the stages' outputs against the next stage's inputs; for each stage calls dxil-spirv.
5. **dxil-spirv's door** reads each stage's machine code and builds the same in-memory module the bitcode door
   builds (vs/ps metadata, signatures, loadInput/storeOutput, samples); dxil-spirv writes SPIR-V; vkd3d hangs the
   root signature's heap mapping on it.
6. **The driver** turns SPIR-V into the card's own words (the GPU's answerer).
7. Back: a D3D12 pipeline object -> the weave wraps it -> the program stores it at [rsi+0x38] and marks it made
   (MEASURED 0x2479ad0-0x2479adb).
8. If a stage is one the door cannot read yet: vkd3d answers a failure -> **[the weave]** hands back a held object
   (success, nothing behind it, its draws held and counted, the log says "not yet" with the door's own reason
   line just before). The program keeps it; draws with it draw nothing and are counted as held, never as drawn.
9. At draw time: list slot 25 sets it; slot 20 topology; draws. For a rectangle list (0x11) the weave's rectangle
   pipeline (same stream + the weave's geometry shader adding the fourth corner) is set for that draw (as today).

Where the weave sits: only in step 3 (unchanged hand-over, two description words in PC form) and step 8/9 (holding,
rectangles). The door (step 5) is ours too, but inside the graphics library, where the PC form is written.

One pattern - what this change can reach: every drawing pipeline (all of beat 3 and every later draw), the
rectangle draws (the video and the screen layers are drawn as rectangles - RECORD SEQUENCE G "The draws"), the
shader store (no longer used for drawing), vkd3d's pipeline cache (new keys: a cold first start), the program's
pacing during long pipeline waves (RECORD SEQUENCE.md 252-254: its "I am running" stops while pipelines are asked;
safety rule 5, the watchdog, must be left alone), and the picture she sees today.

## 3. What the door must learn (ordered, small pieces)

Each piece: fork files and functions, the source of the knowledge, its door test (xbox\door_test.cpp, hand-made
instruction words, no game data; built and run by WORK\shaders\door_test_build.cmd, which runs spirv-val on every
.spv it writes). Pieces D1-D7 are needed before any drawing pipeline can be made; D8-D11 widen it.

**D1. The door's input knows the drawing stages.** xbox\door_input.hpp/.cpp: keep the PSV0 stage for 0 (pixel)
and 1 (vertex) (public PSVShaderKind: 0 pixel, 1 vertex, 2 geometry, 3 hull, 4 domain, 5 compute, 13 mesh,
14 amplification - DirectXShaderCompiler's public DxilPipelineStateValidation.h; INFERENCE until seen in a
container); read ISG1 and OSG1 with the door's existing read_signature (xbox\shader_program.cpp 444); read PSV0's
signature elements after its resource list when the runtime information is version 1 or later (public layout:
string table, semantic index table, then one PSVSignatureElement per element with its interpolation mode) - this
would give each pixel input's interpolation mode from the program's own container instead of the weave's guess
"perspective at the centre" (INFERENCE: that the program's PSV0 carries them; the door's readings file shows it).
decode_program with the stage. Test: a hand-made pixel and vertex container read back with their lists.

**D2. Entry point, shader model, signatures.** module_xbox_ir.cpp emit_metadata (5852-5886) and translate
(5888-5978): dx.shaderModel "vs"/"ps" (6.x), dx.entryPoints with the input and output signature nodes (public DXIL
signature element layout: id, name, component type, system value, semantic indexes, interpolation mode, rows,
columns, start row, start column) built from ISG1/OSG1 exactly as the program wrote them (names unchanged - vkd3d
links stages by those names, dxil.c 496-512); no NumThreads for these stages. Test: a vertex program that only
exports a constant position, a pixel program that only exports a constant colour; spirv-val clean.

**D3. What a drawing shader receives at its start.** module_xbox_ir.cpp read_setup_words (2055-2089),
check_inputs (2091-2180), emit_prologue (2688-2778) get a drawing branch: no COMPUTE_PGM_RSRC2. Where the program's
compiler keeps the drawing stages' setup words (SPI_SHADER_PGM_RSRC2_VS/_PS in AMD's public register list) is
**NOT KNOWN**; until it is, the door takes only what is known and refuses the rest by name ("not yet"):
vertex: v0 vertex number (ISG1 system value 6), instance number (system value 8) at the register Mesa's public
radv_shader_args.c declare_vs_input_vgprs gives for this generation (to be checked against the weave's measured
"v0" and the weave refusal "reads v3 before any write"); pixel: v0/v1 centre weights, v2/v3 position only under the
weave's measured rule (shader_pc.cpp 1003-1042); the primitive-mask register after the table's registers
(shader_pc.cpp 982-998) accepted as "the interpolation's value, the PC interpolates itself". Test: each start
register used, and one unnamed start register refused by name.

**D4. Vertex inputs from the PC's input stage.** build_blocks (1354-1423) and emit_sop1: in a vertex stage only,
s_swappc_b64 (SOP1 33) is the Windows console's fetch of the vertex inputs: at that point v[4+4r..7+4r] =
dx.op.loadInput(element r) for each non-system ISG1 element (shader_pc.hpp 18-23, 30; shader_pc.cpp 1044-1081,
1513-1521); the register pair it jumps through and the pair it writes are the input stage's, accepted in
check_inputs. Anywhere else s_swappc stays refused. Taken over from the weave as "taken to be so": write it so in
the door's comment, not as a fact. Test: a vertex program that calls through a register and moves v4..v7 to its
position export; the SPIR-V reads input 0.

**D5. Vertex outputs.** emit_instruction case kExp (2867): position target 12 -> storeOutput SV_Position;
targets 13-15 (other position slots: clip/cull distances, point size - public GFX10 export targets) by OSG1 system
value, else refused by name; parameter 32+k -> the k-th non-system OSG1 register (shader_pc.cpp 2714-2727,
including its rule for programs that declare only the position); primitive export (target 20) refused by name.
Test: position + two parameters, written and read back by name.

**D6. Pixel inputs.** case kVintrp (2868): p1/p2 of one attribute and channel -> dx.op.loadInput with the element's
interpolation mode (D1; else the weave's assumption, said in the door's comment); v_interp_mov P0 -> a constant
(flat) input; other selectors refused (shader_pc.cpp 2621-2680); M0 writes from the primitive-mask register skipped
(shader_pc.cpp 1522-1541); the 16-bit interpolation forms (VOP3) refused by name until read. Test: one interpolated
and one flat input to a colour.

**D7. Pixel outputs, depth, throwing a pixel away.** case kExp: colour targets 0-7 -> SV_Target n (float; the
compressed form = two 16-bit floats per register, shader_pc.cpp 2731-2758); target 8 (depth/stencil/sample mask
by its enable bits) -> SV_Depth etc. only by OSG1's system values; target 9 (null) writes nothing; the valid-mask
bit with a lane whose EXEC bit is clear -> dx.op.discard, which vkd3d already turns into demote
(dxil.c 1060 DXIL_SPV_OPTION_SHADER_DEMOTE_TO_HELPER; the weave did the same, shader_pc.cpp 2761-2766). Integer
colour outputs refused by name (the colour format setting is not known on this road). Test: colour, depth, a pixel
thrown away.

**D8. Sampling with the picture's own level of detail (pixel stage).** emit_mimg (4982-, refusal at 5203-5204):
sample / sample_b / sample_cl forms -> dx.op.sample / sampleBias in a pixel stage (public RDNA ISA for the forms).
s_wqm_b64 (SOP1 10) as the whole-quad mask of its source (public ISA), if not already covered (not found in the
door by name: check). The door's control flow is the wave's own scalar branches, so the quads stay together
(INFERENCE). Test: a pixel program sampling with implicit level of detail; spirv-val.

**D9. Pieces shared with the calculating shaders** (they also stop drawing shaders; RECORD weave refusals 12:36
and the door's own list): a plain buffer read through the heap, read-only or writable (MUBUF 12, the biggest door
reason); samplers built in the code or fixed (MIMG 39/71/36; the weave's PcCodeSampler, shader_pc.hpp 143-160;
the door's fixed-sampler table in space 1024); 16-bit image addresses (already in the door since 12-01, SEQUENCE
227-229); VOP3P 32; MUBUF 131. These are door pieces anyway; they count double now.

**D10. The wave's lane count in drawing stages.** decide_wave (1839) + a way to tell vkd3d the lane count for
vertex and pixel stages (dxil-spirv's shader meta; vkd3d state.c 3195-3284 already applies it where the driver
lists the stage in requiredSubgroupSizeStages). If her driver does not list those stages, the door refuses lane
work across lanes in drawing stages by name ("not yet"), and plain per-lane programs still go. Needs the vulkaninfo
look (outside the program, her word).

**D11. Amplification and mesh stages (stage 24 seen at slot 86).** What the program's compiler made of them for the
Windows console chip is **NOT KNOWN** (no reading in the record). Last piece. Until read, such a pipeline is held,
said by name. Reading: the door's analysis file of a start shows their instructions (exports, messages) - on her
PC only, never in the repository.

Also: s_sendmsg (SOPP 16/17) in drawing stages stays refused by name with its message number until a reading shows
which messages the program's drawing shaders send (the weave wrote 377 vertex programs without it - INFERENCE that
most are the older export form).

## 4. What changes in weave\d3d12_xs.cpp

**W1. Slot 86 hands the stages over unchanged.** w_device_stream_pipeline 10324-10360: for VS and PS (and the
stages of 10361-10373: GS, HS, DS, AS, MS) the payload is left as the program gave it; translated_shader,
bindings_against_signature (10421-10425) and the "pass writes vertex and pixel only" refusal go away on this road.
Kept: the stream copy, the root signature -> `to_pc(game_signature)` (10431-10437, unchanged), topology type 19 ->
triangle (10374-10383; a description word, not a shader), the measuring helpers that only read when switched on
(record_shader_against_signature, check_shader_tables, code_place::count, note_ray_census). A plain PC shader in a
library's stream (is_plain_pc_shader, as slot 62 uses at 7459-7462) passes the same way; the refusal "the stream's
root signature was not created by the program's own code" disappears with W1 (INFERENCE). A non-empty cached
pipeline blob (the console's): kept as today's reason, now answered by W2 (held, "not yet"), never seen in the log.

**W2. A pipeline the door cannot read yet is held, not refused.** After a failed CreatePipelineState
(10446-10466): hand back like slot 62 does (7537-7551) through unchanged::hand_back (4989-5027), return success,
so the program keeps it (MEASURED 0x2479ad0). hand_back takes the kind as text ("a drawing pipeline of the
program's, handed back unchanged") instead of the fixed compute text (5003-5004) and keeps a copy of every stage's
container (today it copies one). The answers "no" (0x80070057, 0x80004001 at 10297, 10475-10480) remain only for
a stream that cannot be read at all (a broken call). Log line: "device slot 86: a drawing pipeline of the
program's (stages VS PS, N bytes) not made yet through the door (the PC device answered 0x...; the door's line says
why) - held" at the first 8 and every power of two; "... reached the graphics card through the door" likewise.

**W3. Held drawing pipelines on the list.** w_list_set_pipeline 5128-5139 and pipeline_ready 5220-5227: same
mechanism (handed_back -> unchanged_set), but the words and counters say "a draw with a drawing pipeline of the
program's that the door cannot read yet - held" (unchanged::note_held 5039-5049 gets a fourth counter). The FSR
listener call in it (heard_on_list) stays only for calculating passes.

**W4. Rectangles read the program's own output list.** rectangles::remember (5352-5400) and pipeline_for
(5403-5470): the vertex bytes are now the program's container (OSG1), not the weave's DXBC (OSGN).
dxbc::rectangle_geometry_shader (shader_dxbc.cpp 976-1027) learns to take the output list from the container's
OSG1 (the weave's shader_program read_signature reads it; signature_of in d3d12_xs.cpp 7640-7653). The geometry
shader itself stays the weave's own answer for the rectangle list (decided 2026-11-28, RECORD 5306-5313), its
output names copied from the program's names so vkd3d links it to the pixel stage. **The recipe must copy the
container bytes**: today it keeps the weave's own DXBC alive (5325, 10455-10458); the program's container lies in
its memory and may be freed after the call (RECORD 4970-4971 for compute: a scratch area freed right after).

**W5. Comments corrected at their source:** 7587-7593 (slot 86 header), 4965-4978 ("handed back unchanged" now for
both kinds), SEQUENCE.md 81-82 and beat 3 (207-214) after it is built.

Nothing in slot 16, 17, 25's normal path, 41-48 (root views, vertex/index buffers), 62, 55/57/67 changes.

## 5. The weave's own translator afterwards, and what depends on it

After W1 the port's drawing road no longer calls shader_pc. Who else uses it (CODE, grep of write_pc_shader /
PcShader / translated_shader):
- d3d12_xs.cpp 7658-7697 translate_shader_container and 7704-7990 translated_shader + the shader store (namespace
  store, 7738-): used only by slot 86 -> unused after W1 (the store file on her PC stays, untouched).
- first_way (3978-4963, 9207-10274): write_pc_shader at 4775, 9916, 9951 - only with WHIWHI_FIRST_WAY=1 (trial,
  off in the port). bindings_against_signature (9137) is used by first_way (9985-9987).
- rectangles: uses the VS's output list (W4), not shader_pc itself; dxbc::rectangle_geometry_shader lives in
  shader_dxbc (the weave's DXBC writer), which stays for it.
- pipeline_ready's kept-pipeline branch (5228-5281) and draw_measure (5474-) are first_way's.
- slot 16's extra sampler-heap parameter "in the older language" (8493-8504) was made for the DXBC writer (D9
  decides whether the door needs it).
- tests\test_shader_pc.cpp (weave\build.cmd) tests shader_pc on its own: unaffected.
- The lens, the fold look and the rectangle look do not call shader_pc (grep: no use) - CODE.
Proposed: nothing on top. shader_pc is NOT kept as a second road when the door says "not yet" (no fallback;
rule 9 / rule 4). Whether shader_pc and the first-way trial are later removed from the repository is ExCorvus's
decision, not part of this step.

## 6. Risks for the driver and how each piece is seen before her start

1. **The picture goes dark** (MEASURED door 0 of 2048 fresh in 12:36): until D1-D8 and much of D9 hold, most drawing
   pipelines are held. Not a driver risk, but what she will see. Said before; her decision (section 7).
2. **Wrong reads -> page fault -> device lost.** A descriptor or buffer read the door names wrongly reads the wrong
   memory. On AMD a constant read of a page the card does not hold hangs the chip instead of reading zero (vkd3d
   device_workarounds.c 858, RECORD HANDOFF 63). Seen before: each piece's door test + spirv-val (no GPU); after a
   start the dumped SPIR-V of that start through spirv-val outside the program (the shader-check switch,
   %LOCALAPPDATA%\whiwhi\shader-check -> VKD3D_SHADER_DUMP_PATH; set aside now, only with her word, taken away after).
   spirv-val sees invalid SPIR-V, not wrong addresses.
3. **Lane count mismatch** (D10): the program's lane-mask code run with another lane count gives wrong masks;
   refuse by name where the driver cannot be told.
4. **Stage linking**: a name mismatch is refused by vkd3d itself ("Undefined semantic", dxil.c 504) - a failure, not
   a lost device; held by W2 and visible in the log.
5. **Helper pixels and discard** (D7, D8): demote keeps neighbours for level-of-detail; a mistake gives wrong
   pictures, not a lost device (INFERENCE).
6. **Cold pipeline cache**: every drawing pipeline is new for vkd3d's cache; the door runs on the program's thread
   during beat 3's wave - a longer pause in the program's "I am running" (RECORD SEQUENCE 252-254). The watchdog is
   left alone (safety 5); if the program stops itself there, that is a finding.
7. **Never** the Khronos validation layer in the program's process (it crashed in the installation's msvcp140,
   RECORD HANDOFF 31). No sparse capture-replay buffers anywhere (safety 6). If the driver fails: FINDINGS first.

## 7. Order of building (proposal) and what she decides

- Recommended: D1, D2, D3 (+D4/D5 for vertex, D6/D7 for pixel), D8 in the fork, each with its door test and
  spirv-val, committed in the fork (and the fork's subproject pointer); nothing in the port changes meanwhile.
  Then W1-W5 in one weave change, built, put into the port, started by her. Then D9-D11 as the log's reasons say.
- The other honest order: W1-W5 first (the door's refusals then name exactly what the program's drawing shaders
  need, counted), screen dark until the door catches up. Her choice.

## 8. Build, test, log

- Fork: E:\vkd3d-fork\subprojects\dxil-spirv: xbox\door_input.hpp/.cpp, xbox\door_test.cpp,
  bc\module_xbox_ir.cpp (translate, emit_metadata, read_setup_words, check_inputs, emit_prologue, build_blocks,
  emit_instruction kExp/kVintrp, emit_sop1, emit_mimg, decide_wave); possibly dxil-spirv's meta for D10.
  Built with WORK\build_vkd3d_xbox.cmd -> d3d12core.dll (+ d3d12.dll if vkd3d changes) into the port. Tested with
  WORK\shaders\door_test_build.cmd (spirv-val on every written shader).
- Weave: weave\d3d12_xs.cpp (w_device_stream_pipeline 10276-10511, unchanged namespace 4965-5051,
  w_list_set_pipeline 5097-5162, pipeline_ready 5220-5303, rectangles 5319-5472, comments 7587-7593),
  weave\shader_dxbc.cpp/.hpp (rectangle_geometry_shader reads OSG1). weave\build.cmd must stay 27 of 27 (the
  rectangle test, if any, gains an OSG1 case).
- What the log will say after her start (read only these, never the frame's flood): the door's summary line
  ("xbox door: N shaders of the program seen: M made ...", now with drawing shaders; its "why" list), "device slot
  86: ... reached the graphics card through the door" / "... not made yet ... held" counts, vkd3d "Undefined
  semantic" if any, "rectangles: ... made / no rectangle pipeline", "command list: a draw with a drawing pipeline
  ... held (time N)", presents, Failed to submit / device lost, the end and the crash note.
- What may follow (said before): a dark or partly dark screen; a longer first wave of pipelines; new vkd3d
  refusals naming stage-linking or input-layout mismatches (the program's own lists checked by vkd3d for the first
  time); FSR untouched (its passes are calculating shaders).
- The proof is her start and her eyes (rule 6).

## 9. What stays unknown

- Where the program's compiler keeps the drawing stages' setup words (what a vertex and pixel program receives
  beyond what the weave measured).
- Whether the program's PSV0 carries the pixel inputs' interpolation modes (version and layout of its PSV0 in
  drawing containers).
- Whether the program's vertex programs are of the older export form or the newer primitive form (s_sendmsg,
  primitive export); the amplification/mesh stages' form entirely.
- Whether her driver lets vkd3d fix the lane count for vertex and pixel stages.
- How many drawing pipelines the program has in all (asks are counted, distinct pipelines are not, since the program
  re-asks refused ones).
- Whether the weave's "taken to be so" rules (inputs after the fetch call, perspective at the centre, P0 = flat)
  hold for all of them; on the door's road they remain assumptions and must be written as such.
