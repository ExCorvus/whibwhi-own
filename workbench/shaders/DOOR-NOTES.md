# The door (piece 1: calculating shaders) - working notes (agent's own; essentials of the translator map + design)

ExCorvus 2026-11-30 evening: "go ahead" (piece 1). Her picture: "the shaders get runtimed before entering the gamecode.
so the door needs to point inwards"; "basically runtime throws them into the game, game utilizes them and then throws it
at our shader". Evening plan of 11-28 (yes, again today): the weave hands the program's shaders over unchanged; our
dxil-spirv (E:\vkd3d-fork\subprojects\dxil-spirv, branch whibwhi-own, remote excorvus = ExCorvus/dxil-spirv-xbox) reads
the machine code where it would read LLVM bitcode, builds dxil-spirv's in-memory llvm::Module (dx.op + our xbox.* +
llvm.*), and the existing converter writes SPIR-V. Licence of the moved part: MIT, copyright ExCorvus (decided 11-28).

## Where the door goes (dxil-spirv)
- dxil_spirv_c.cpp 440-467 dxil_spv_parse_dxil_blob: DXILContainerParser::parse_container; then
  is_dxbc_binary() ? bc.parseDXBCBinary(data,size) : bc.parse(dxil_blob). Add: is_xbox_machine_code() ? bc.parseXbox(...).
- dxil_parser.cpp 76-99 parse_dxil: ProgramHeader; bitcode substream at bitcode_offset (blob = the 4 bytes "NOBC").
- llvm_bitcode_parser.cpp: LLVMBCParser::parse / parseDXBCBinary / parseDXBC -> llvm::parseIR / parseDXBCBinary /
  parseDXBCIR (bc/module.hpp 97-98). Model to copy: bc/module_dxbc_ir.cpp (~4030 lines): ParseContext with
  emit_entry_point, emit_metadata, emit_function_bodies; context.construct<...>; ConstantInt::get(Type::getInt32Ty);
  ConstantAsMetadata, MDString; PHIs resolved after (add_incoming(value, block)).
- Our xbox.* emitters: opcodes/opcodes_llvm_builtins.cpp emit_xbox_call_instruction (loads/stores/atomics by GPU VA via
  PhysicalStorageBuffer; Min3/Med3/Max3 F32/U32, BFI, V_ALIGNBYTE_B32, V_PK_MIN/MAX_F16, S_BCNT1_U64, GetLaneID,
  ReadLane.i32, MakeUniform.i32/i64, LaneSwizzle.i32 (ds_swizzle bit-mask mode), V_CNDMASK_B32({lo,hi} mask,{a,b}),
  Ballot64(i32 cond)->{lo,hi}, MBCNT64, WaveMin_U32, TypedLoad.i32). Modules with named metadata
  "xbox.compiler.options" get buffer device addresses (dxil_converter.cpp convert_entry_point need_bda).
- dxbc-spirv IR (subprojects/dxbc-spirv/ir/ir.h) has pointers/LDS/scratch/buffers/images/flow/phi but NO wave ops ->
  build the llvm::Module directly.
- Allocas: only Thread-space arrays of 32-bit scalars are tracked (opcodes_llvm_builtins.cpp 2910).

## The weave's reader (E:\whiwhi\weave, C++17, namespace whiwhi::weave, no Windows/log/d3d12_xs deps)
Move nearly unchanged: inflate.* (40/461), shader_container.* (86/224), shader_program.* (240/502: read_packed_program
45-152 -> PackedProgram; find_module_program 154-244 -> ModuleProgram{record_offset, code_offset, code_bytes,
program_bytes, instructions, header_place}; read_module_tables 246-356 -> ModuleTables{layout: ModuleLayoutEntry{kind
0 root constants/1 root buffer address/3 descriptor table/4 static sampler/5 heap by number/6 sampler table,
offset_words, count, shader_register, scalar_register (low byte of last), fixed_index (2nd byte) = root parameter /
space p}, resources: ModuleResourceEntry{resource_class 0 SRV/1 sampler/2 CBV/3 UAV, arrival, offset_words,
shader_register, word3, descriptor_words, scalar_register, fixed_index}}; read_declared_resources (PSV0) 358-403;
read_signature 421-500), shader_walk.* (75/245: read_instruction_length 75-211, walk_program 213-243, WalkFormat),
shader_isa.* (317/704: decode_fields 300-564, decode_shader 605-671 -> DecodedShader{instructions: Instruction{pc,
word_count, format, opcode, words[5], name, dst, src[3], source_count, immediate, constant_word, address_words[3],
Vop3Fields, DsFields, FlatFields, MubufFields, MtbufFields, SmemFields, ExpFields, MimgFields, VintrpFields}}),
shader_names.* (25/130), shader_access.* (217/761), shader_flow.* (169/1191: flow_of 297-599 blocks/edges/RPO/
dominators/loops/reducibility), shader_shape.* (88/353: registers read before written, descriptor origins).
Fix on the move: decode_shader refuses code after the FIRST s_endpgm (shader_isa.cpp 641-653) though
find_module_program accepts several ends (shader_program.cpp 216-238) - compute shaders have several; DPP/SDWA second
word decoded as a literal (shader_isa.cpp 553-562; codes 0xF9/0xFA/0xE9/0xEA read as unknown inline constants 71-75);
two instruction_name overloads (shader_pc.cpp 339 picks isa's small table).
Container path: 'DXIL' chunk; skip 24-byte program header; 'XDAT' at +24; 12-byte entries {kind,offset,size}; kind 0x0D
= 'XBCH' + {tag,word,packed,0,unpacked,0} + zlib -> 'FSSM' module (+8 = size-16; one place in +0x18..+0x70 not
0xDEADBEEF; record at number+0x10; code at record[0]+0x10; length record[8]; ends with end words + filler 0xBF9F0000).
## What the DXBC writer knew about the surroundings (shader_pc.cpp; program_layout shader_pc.hpp 56-76)
- Root parameters take scalar registers in order from s8 (s4 in compute) - a claim (shader_program.hpp 42); the writer
  reads registers from the module's first table instead (shader_pc.cpp 893-935).
- kind 0 root constants: register n = cb0[n/4].{n%4} of space p, root_constants (903-921); slot 16 makes them b0 space p
  (d3d12_xs.cpp 7144-7149). kind 1 root address: the pair stands for a binding; a buffer read through a descriptor built
  from it -> b0 (class 2) or t0 (class 0) of space p (2103-2128); AND / bit-field extract from bit 0 of the upper half
  with a constant = still the address (1668-1685). kind 3 table: s_load at byte offset o -> descriptor fact place
  k = offset_words/8 of space p, size 4 or 8 words from the second table (2041-2068); run-time offset refused.
  slot 16: each table -> CBV, SRV and UAV ranges from register 0, unbounded, space p (d3d12_xs.cpp 7121-7142).
  kind 6 sampler table: 16-byte samplers, place = offset/16; samplers by number: place_temp = s[off] >> 4 ->
  unbounded sampler range from register 0 of space p (2002-2030, 2465-2469). SAMPLER_HEAP_DIRECTLY_INDEXED: slot 16
  adds a sampler table over the whole heap (7164-7185). kind 4 static sampler: refused (except code samplers
  2404-2449); slot 16 moves static samplers to space = NumParameters (7159-7163). kind 5 heap by number: refused.
  No UAV binding kind in the DXBC writer (shader_pc.hpp 80-85).
- Descriptor facts follow the last write on every path (compute_writers 722-768, desc_at 791-800).
- EXEC one-lane model: vector writes movc(live, new, old); compares AND with EXEC; saveexec 1605-1626; v_cmpx 1877-1883.
- Compute: never translated; thread/group ids mapped nowhere; slot 62 unchanged::hand_back (d3d12_xs.cpp 4058-4107,
  6174-6227; first three also given to vkd3d "as a test only" 6200-6214). Blocked by DS, FLAT/GLOBAL, stores, atomics,
  s_barrier, DPP, several end words.
- Decoder formats: SOP2, SOPK, SOP1, SOPC, SOPP, VOP2, VOP1, VOPC, VOP3, VOP3P, VINTRP, DS, FLAT (GLOBAL/SCRATCH by
  seg), MUBUF, MTBUF, MIMG (NSA), SMEM, EXP. shader_access: SMEM loads 0-4, buffer loads 8-12; MUBUF 28 forms, MTBUF 16;
  MIMG load/load_mip/store/store_mip/get_resinfo/get_lod/sample 0x20-0x3f/gather 0x40-0x5f/sample_cd 0x68-0x6f.

## Design (mine, for piece 1)
- The wave's own scalar control flow = the module's CFG (uniform branches); dxil-spirv's structurizer handles any CFG.
- Registers -> SSA (Braun et al. on-the-fly SSA; blocks in RPO, seal when all predecessors filled; PHIs).
  SGPR/VGPR values i32; floats by bitcast; 64-bit by pairs.
- EXEC = uniform pair (exec_lo, exec_hi); lane active bit from it; every vector write = select(active, new, old);
  compares -> masks by xbox.Ballot64(cond && active); v_cndmask -> xbox.V_CNDMASK_B32; memory/LDS/image/atomic
  accesses guarded by if(active).
- Symbolic facts (table address p, descriptor (p, place k, class), root address p) by a forward pass over the CFG
  before emission; descriptors -> dx.op.createHandle on ranges (space p, from register 0, unbounded) as slot 16 makes them.
- Compute entry: v0/v1/v2 = dx.op.threadIdInGroup; group ids after the user SGPRs (needs the record's hardware words:
  not known yet -> log the record header words); wave size required on the PC (check vkd3d's WaveSize path).
- Unknown instruction -> the door refuses that shader with the instruction's name; the weave falls back to hand_back.

## Build plan (22:05, after her "go ahead") - decisions
- Reader copied (not moved: the weave keeps its own for graphics) into dxil-spirv\xbox\ (MIT, ExCorvus): inflate,
  shader_container, shader_program, shader_walk, shader_isa, shader_names; namespace whiwhi::weave -> xbox_door.
  Fixes: a linear decode to program_bytes (several s_endpgm); DPP16 (0xFA) / DPP8 (0xE9/0xEA) / SDWA (0xF9) second
  word decoded in the door, not as a literal.
- Door = bc\module_xbox_ir.cpp: LLVMBC::parseXboxMachineCode(context, container, size) -> llvm::Module like
  module_dxbc_ir.cpp (model): dx.entryPoints {func, "main", null io, null, props{ShaderFlags, NumThreads(4) node,
  WaveSize(11) node}}, dx.shaderModel {"cs",6,0}, dx.resources {srvs,uavs,cbvs,samplers} (build_* node layouts copied),
  CreateHandle(class, range index, binding index, nonuniform). NO set_structured_control_flow (dxil-spirv structurizes).
- Registers: alloca arrays (Thread space) [128 x i32] scalar (index = hardware code: vcc 106/107, m0 124, exec
  126/127) and [256 x i32] vector; SCC as a bool alloca or array slot; every instruction = GEP-const load/store.
  Initial exec = Ballot(true). Vector write = select(active, new, old) unless the shader never writes EXEC.
- Facts (dataflow over the CFG): table pointer of root param p (register value = BYTE OFFSET from the table start,
  so arithmetic works), root-descriptor pointer p (value = offset), descriptor word i of (p, index) -> CreateHandle.
- PC layout to match (slot 16 rewrite, d3d12_xs.cpp 7118-7185): table p -> CBV/SRV/UAV ranges register 0.., space p,
  unbounded, offset 0 (descriptor k of the table = register k, k = byte offset / 32); sampler table p -> s0.. space p;
  root constants p -> b0 space p; root CBV/SRV/UAV p -> b0/t0/u0 space p; static sampler s -> s{s} space
  NumParameters; SAMPLER_HEAP_DIRECTLY_INDEXED -> extra table s0.. space 0 (param index = NumParameters... see code).
- Hook: dxil_spirv_c.cpp dxil_spv_parse_dxil_blob: dxil_blob == "NOBC" -> parsed->bc.parseXbox(data, size).
  vkd3d dxil.c 1544 calls it on the whole container (failure -> VKD3D_ERROR_INVALID_SHADER = the 0x80004005 today).
  Reason for the weave: a thread-local last-reason exported from d3d12core.dll (to add).
- Build: meson static_library 'xbox_door' cpp_std=c++17 (like dxbc_spv_module), linked into dxil_spirv_lib;
  WORK\build_vkd3d_xbox.cmd (vcvars + ninja -C E:\vkd3d-fork\build).
- Facts still unknown (logged by the door per shader): XDAT kind 0x7 (28 bytes = 7 words: RSRC1/2/3 + NUM_THREAD_X/Y/Z
  + ? is a GUESS) and kind 0x12 (16 bytes); wave32/64 (PSV0 min/max lane counts? b32 vs b64 EXEC ops in the code);
  user-SGPR count and group-id registers (RSRC2 if the guess holds; cross-checked with PSV0 numthreads).
  Slot 67 call argument 1 also carries a 28-byte and a 20-byte block (log 20:15 lines 357-374).

## State at 22:25 (paused for her question "now what is the next real step?")
- Done: reader copied to E:\vkd3d-fork\subprojects\dxil-spirv\xbox\ (inflate, shader_container, shader_program,
  shader_walk, shader_isa, shader_names; MIT header; namespace xbox_door); decode_program() added to shader_isa
  (linear decode to program_bytes, several s_endpgm). shader_names.* not to be compiled (its instruction_name
  overload clashes; drop it). Not built yet, not in meson yet, nothing committed in the fork.
- Public opcode tables (LLVM AMDGPU .td, main branch, downloaded 22:10): WORK\shaders\ref\*.td,
  gfx10_opcodes.py -> gfx10_opcodes.txt (FORMAT opcode NAME class; 1136 rows), gfx10_mimg.txt (MIMG gfx10 column).
  (mesa gitlab is behind a bot check - its reply page held the PC's address: deleted; never save such pages.)
- Next in the door: xbox/door_input.{hpp,cpp} (container -> PSV0 numthreads/wave counts, XDAT kind 7/0x12 words,
  module, tables, decoded program, DPP/SDWA words), then bc/module_xbox_ir.cpp (emission), meson lib, hook.
