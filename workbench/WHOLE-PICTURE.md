# The whole picture, read back from the repository (2026-11-29, ~02:10 on)

Agent notes. Written portion by portion while reading the whole repository at head e415c00 (1156 commits).
Source is always the repository file named; where two places disagree, that is noted as STALE.

## Portion 1: what the project says it is (README, ATTRIBUTION, CODEWEB-THEORY, MAPPING-PITFALLS, INDEX)

### The idea (README "What the weave is", CODEWEB-THEORY)
- Started as a shell around an unmodified program. The find (ExCorvus, 2026-11-26): by its code still a shell,
  but not wrapped around the executable - woven all through it.
- The PROGRAM is the web (everything hangs together). The WEAVE is the active process while the executable runs:
  call by call the program and the weave work through each other. Not a structure that sits still.
- One fabric, not layers: program, the libraries it imports, the libraries shipped beside it, its shaders, the
  memory CPU and GPU both use. Memory, hang watchdog, timing, frame pacing = one system. A wrong answer in one
  place shows somewhere else under a name that points away.
- Only the weave reaches out of the fabric: to Windows, the graphics card, the sound device. That border is the
  only place the project writes code. Inside, nothing is meant to be translated (x64 runs as is, shipped
  libraries load unchanged, their shaders handed on as they are; the program's own shaders still go through an
  older translator = open work).
- Be what the program expects: every answer measured in the program first (what it calls, with which values,
  what it does with the answer). Never change its checks, never answer "done" for work not done. A failure stays
  a failure until its cause is found.
- Where a PC library refuses what the program gives, the fix goes into that library at the border (hence the
  forks of vkd3d-proton and dxil-spirv). The program is never bent.
- Neither emulator nor port. Each game is its own web: the method carries over, the map does not.
- Theory rules: errors point away (referred pain); let a failure stand (thermometer); untangle before building;
  measure, do not assume; the same ending can hide progress; words steer (telephone game).
- "The same answer in another language": when the PC cannot give exactly the same answer, the answer must still
  be correct and the work really done (interpreter).
- Open hypothesis: two solutions, two languages, one fabric (finished code named in memory = slots 57/67; parcel
  = slots 62/86). Not built.

### What earlier attempts got wrong (README, ATTRIBUTION)
- Turned failures into successes; worked from inside the game; gave memory to the GPU piece by piece; measured
  progress by how far a run got. The earlier attempt (on another project's runtime) is not a reference (rule 9).
- ATTRIBUTION items 0-15 = ExCorvus's ideas: 0 origin (inspecting the game: ordinary 64-bit code, lacks its
  surroundings); 1 watchdog ground truth (with dated note); 2 the AI trap; 3 unified memory; 4 the game's own
  code adjusts the heaps; 5 rendering + pipeline timing + fps cap one system; 6 fps cap baked into pipeline
  timing; 13 one singular piece of software; 14 a weave not a wrapper (entry point in the middle, like crochet;
  example: builder shaders calling `xbox.` functions supplied by the graphics library at build time);
  15 do not port the game code: untangle the web, attach each call to its Windows counterpart so nothing is
  answered twice (Windows answers back into the fabric), build only what Windows does not have.

### Pitfalls (MAPPING-PITFALLS): 9 "look healthy but are not", 9 "block you from behind"
- Most relevant to the executable work: "a stale file in the test folder" (run must use exactly the build you
  think), "your own test procedure", "an answer of your own where the system has one", "time on the program's
  own clock", "the right library in the wrong version", "a fix that erases the evidence".

### State by topic (INDEX) - short
- Run ends: UI fault image+0x161b994 (flash.display.Sprite, empty script value), every run since 11-27, its own
  cause after loading. Second stop image+0x344196 = program's own stop on "no size" for a texture.
- Runs: two every time (plain, then WHIWHI_MEASURE=1). Fix at the source, no way back.
- On screen: every picture one value in all pixels; one draw per picture; video layers lie in program memory but
  nothing is written into them.
- Clocks: watchdog normal up to the fault; program's own pacer 33,333 us; weave keeps only the frame clock
  (device slots 78-81).
- Shader ways: 57 (graphics base, bare code, never answered) -> 55 derived; 86 fallback stream (translated by the
  weave); 67 (compute first, bare) -> 62 fallback container (builder's PC DXIL passes; program's own refused).
- Heaps: one memory for heaps shaders see (vkd3d-xbox); others held twice, shell copies back. Textures: bytes in
  the page pool by the page record (queue slot 31), arranged by AMD's rule (layout 0x105 = mode 5).
- Windows answers: runtime interfaces, GameInput 4.0, FidelityFX (driver's library), IDXGIDevice, window made at
  its source; the user and saves are the weave's own (local Windows user; saves on T:).

### STALE in the repository (to tell ExCorvus; README is hers)
- README "Where it stands": says no shader has been given to the graphics card and every draw is held - old
  (tens of thousands of pipelines are made, rectangle draws recorded, pictures presented but empty).
- README "Files": lists docs/SHADER-OPCODES.md, SHADER-MEANINGS.md, SHADER-ACCESS.md, SHADER-CONTAINER-WRITER.md
  that are not in the repository; xg_xs "answering with an untiled layout"; audio "(no audio device)";
  xbox_bvh_builder "(skeleton)"; tools list lacks windows_check and texture_proof; scripts lists one file.
- ATTRIBUTION "The agent's work": says `shell/` (folder is `weave/`).

## Portion 2: how it is built, run and tested (BUILD-AND-RUN, weave/README, EARLY-HISTORY, CONTRIBUTING, NOTICE)

### What a run needs (BUILD-AND-RUN)
- Windows x64, MSVC Build Tools, the user's own copy (default C:\XboxGames\GTA6.Xbox.v1.0.2.1, read-only;
  WHIWHI_GAME_DIR points elsewhere), a real drive T: of 2 GB (the program's own temporary storage; the weave does
  not redirect T:, calls go to Windows as they are; nothing empties T: after a run yet = open).
- `weave\build.cmd` -> everything in weave\build: whiwhi_weave library, the libraries under the names the image
  imports (xmem.dll, d3d12_xs.dll, XCRDAPI.dll, xgameruntime.dll, AcpHal.dll, xapu.dll, chad.dll, xg_xs.dll,
  XboxBvhBuilder.dll) and the tools. 27 tests = build check only (rule 11).
- Built separately and placed beside (never in the repo): vkd3d-xbox (d3d12.dll as d3d12_vk.dll + d3d12core.dll;
  without the fork the installation's XboxBvhBuilder.dll cannot make its pipelines, run stops ~5 s),
  FFmpeg XMA decoders (avcodec-*.dll, avutil-*.dll; scripts/setup_ffmpeg.ps1; build takes headers from there),
  libopus (scripts/setup_opus.ps1), AMD address library bridge whiwhi_addr.dll (scripts/setup_addrlib.ps1).
- Running: `boot_image.exe <exe> <game folder> --seconds N` from weave\build, the weave's libraries beside it.
  "Nothing has to be copied or linked." The program looks for xgameruntime.dll in the folder of the running
  program (ours is there). It asks for its package files on G:\; the weave answers G:\ from the game folder,
  read-only inside the weave (create/change/delete refused, never reaches Windows).
- NEVER beside boot_image: the installation's own copies of the Microsoft C++ runtime (msvcp140*, vcruntime140*,
  concrt140, vccorlib140, vcomp140): older than the weave's compiler, the weave's libraries fault with them; the
  PC's installed runtime serves both.
- Registry value ForceUseLocalServices (HKLM\Software\Microsoft\GamingServices, DWORD): with 1 the program
  searches its folder for xgameruntime.dll. Needs admin; user's decision.
- What boot_image does, in order: read the exe; place it at its preferred address (relocations if taken);
  connect imports (weave's libraries beside the tool, else the PC's library of the same name); thread-local
  storage; run thread-storage callbacks; call the entry point on a new thread. Unprovided import = logged and
  answered with failure. Faults logged with a backtrace. Game folder never written.
- Environment variables documented: WHIWHI_FILE_TRACE, WHIWHI_GAME_DIR (boot_image sets it), WHIWHI_PEB_GAME
  (report the game exe as main program file; diagnostics), VKD3D_SHADER_CACHE_PATH, WHIWHI_WATCH (stop when a
  byte in the image is written), WHIWHI_XMEM_TRACE. Also in use (other sections): WHIWHI_CALL_LEDGER (counting
  stub per import slot), WHIWHI_MEASURE, WHIWHI_WINDOWS_CHECK, WHIWHI_TEXTURE_PROOF.
- The game test: three scripts (measure_test = measures the copy, starts nothing; run_program = starts the
  program and nothing else, visible; game_test -Run judges a run folder; without -Run it does all and makes TWO
  runs: plain, then -Measure). Records per run: every import with call count + provided or not; every distinct
  "not provided" answer with the calling address; alive at end, last frame, pipelines made; against-the-map.txt.
  PASS/FAIL against the accepted baseline (-Accept): FAIL when the game folder changed, a measurement DIFFERS,
  baseline alive and this not, or a called import no longer provided. Records in %LOCALAPPDATA%\whiwhi\game-tests.
- Started by the user herself, Windows lets the window come to the front; started from a background console,
  Windows refuses that (measured 2026-11-28).

### History since the restart (EARLY-HISTORY)
- One program not two; one system; the heaps trap a second time (never chase a heap-looking error into the
  heaps); a weave not a wrapper; the installation's own libraries (leaving them out of tests was a mistake);
  the program's own layout; repeatable measurements (measure/); sound through a decoder, T: a real partition, the
  game test judges the whole; **compile first, then weave** (ExCorvus 2026-11-27: installing the port = compiling
  the weave and what it needs; the weaving itself happens only when the original executable runs; nothing of the
  game is copied); Windows answers where Windows has it.

### Conventions (CONTRIBUTING, NOTICE)
- No game data; no keys; game folder read-only; no third-party code in the repo. New module -> test with made-up
  inputs. One file per commit. Credit line required on reuse (GPL v3 section 7 additional terms).
- Third-party at run time, each built separately: vkd3d-proton fork (LGPL-2.1), FFmpeg (LGPL-2.1+), AMD address
  library (MIT). (libopus is used by xapu but has no NOTICE section - CHECK.)

### STALE in the repository
- BUILD-AND-RUN "What you will see" + "Status and limits": window titled "Americas" stays black, run ends at ~13 s
  at audio start-up, 586 of 587 imports - old. Env list: says the weave sets VKD3D_SHADER_CACHE_PATH to 0 (it now
  sets the vkd3d cache folder); WHIWHI_MEASURE etc. not in the list.
- weave/README: xgameruntime "networking and the signed-in user are held" (user and saves are answered now);
  hosting "not yet connected to a GPU"; d3d12_xs "draws are held while no pipeline state exists"; xg_xs
  "untiled layout"; XboxBvhBuilder "skeleton that logs and answers failure" (the installation ships the real one;
  the weave still builds a skeleton of that name = the open root the run script worked around by deleting it);
  chad "skeleton"; tests "17" (27); shader_* files not listed; shader_translate described as the translator.
## Portion 3a - docs/exe-map/MAP.md and CHANNELS.md (read 2026-11-29)

### MAP.md (V = read in exe, I = inferred, U = unknown)
- Image: 120 MB file, .data mostly zero-filled at load (globals set at run time), 299,257 functions, 587 imports,
  entry 0x56a1ec8. xmem.dll: 12 imports, 57 call sites in 21 functions.
- 1.1 memory start-up fn 0x1e1cf60 (once): asks fn 0x55deb88 for a value 0..8, accepts only 1/6/7/8 (U what; I a
  device type) else int3; view size 24 GiB (fn 0x75140 returned 0; U what it tests); D3D12ConfigureVirtualMemoryX
  with a 32-byte block (U field meaning), failure int3; XMemVirtualAlloc CPU view (attr 0x21, protect 4) and
  graphics-only view (attr 3, protect 0x801); then 9 committed pools (sizes table 0x71bf9b0, attr 0x183/0x283,
  protect 0x22004/0x2404), each handed to an allocator, failure int3.
- 1.2 streaming page pool fn 0x1e6c110 (once): pool pages 64 KiB; XMemAllocatePhysicalPages; if the device object
  (0x8759d00) exists: pool range (attr 0x23, protect 0x2004) -> 0x71bfaa8, XMemMapPhysicalPages whole pool in
  order, device slot 74 (pool address, pages), device slot 8 a queue of its own (0x71bfce8). If NO device object:
  ONE range serves as both views (the program itself has a mode CPU address == graphics address).
- 1.3 page mapper fn 0xf2c460/0xf2c470 (one call site, a virtual method): 32-bit operations: kind (0 map both,
  1 CPU only, 2 graphics only, 3/4/5 unmap), view page number, page count; pops pool pages from a free list (empty
  = int3); CPU side ONE XMemMapPhysicalPagesScatter (failure int3); graphics side queue slot 31 with batches
  {destination = graphics base + view page * 64 KiB, ranges naming POOL PAGE INDEX}; result not looked at.
- 1.4 meaning: no address-conversion table in the program; page P means the same in both views; graphics view
  filled ONLY through queue slot 31; kind 2 pages exist only in the graphics view (CPU reaches bytes only through
  the pool address). Faithful: one graphics-visible pool + a graphics view whose page P reads pool page Q as the
  batches say. Nothing searched or converted per descriptor.
- 1.6: buddy allocator of view pages (fn 0x221b7d0 free, fn 0x5238590 allocate); 4 KiB suballocator fn 0x52384c0.
- 1.7: nine fixed pools; pool 4 = write-combining graphics pool (protect 0x2404), unit allocator fn 0x554f680.
- 2.1 fatal stop fn 0x2474500 (int3 at 0x2474606), reached from result check fn 0x4e9b660 only for four codes
  0x887A0005/6/7/0x887A0020 (device removed/hung/reset/driver internal error); 51 call sites in 31 functions
  (fn 0x2478440 alone 11). A breakpoint there = the program reacted to 'the graphics device is gone'.
- 4 watchdog (own thread fn 0x2215a60, started by fn 0x2215a20 through the engine's thread factory fn 0x1ad0fd0:
  CreateThread suspended, entry trampoline fn 0x2215ea0, SetThreadPriority, SetThreadGroupAffinity, ResumeThread):
  Sleep(1000) passes; sleep > 2 s forgives the pass; open scopes (0x71b6334) -> 300 s per scope, else 30 passes
  without a new progress stamp (0x71b6338, written only by fn 0x22159f0) -> crash callback (0x71b6348) then write
  to address 0 + int3. Kick byte 0x71b6331 has no writer in the image. Scope openers: 11 callers (long load/IO),
  not the frame loop. Run loop fn 0x1c82b20 installs crash callback 0x258b000, reports progress, Sleeps a frame
  time; 23 callers. Other reporters fn 0x120790, fn 0xc9e350. The watchdog names no device/queue/frame event:
  LIVENESS, not cadence. Frame events: device slots 78-81, queue slots 30/32 PresentX.
- 4.8: the weave does not touch the watchdog; it only must not hold a program thread inside its own calls longer
  than the budget.
- 5: device loss reaches the program only through fn 0x4e9b660.
- 6 (ExCorvus 2026-11-25): "i think the shell is actually just the entire game flat out." One flat backing, the
  graphics card reads the program's memory directly, no shadow copies, real pages bound on demand; GPU addresses
  are driver-assigned (a uniform shift is forced); sparse CAPTURE_REPLAY banned.
- Open list (section 3, old): fn 0x1e86440 (6 reservations + 5 page maps, a second paged structure), other
  physical-page users fn 0x22163d0/0x2216940/0x2473090/0x2474660.

### CHANNELS.md
- Every channel that hands memory to the graphics card: A system memory (XMemVirtualAlloc, XMemAlloc, physical
  pages + map/scatter, XMemTransferMemory); B graphics (queue slot 31, device slot 11 descriptor heap, slots
  13-18 views, slot 25 placed resource, slot 74 pool registration, slot 148 upload memory, frame events + PresentX).
- The memory library keeps every region record and can list them (whiwhi_xmem_regions): where the graphics side
  plugs in.

### Stale in these two files
- MAP.md 4.2 mentions 'LEONIDA_TITLE_WATCHDOG=0' (earlier attempt's variable; rule 9) and says 'port-side
  injection point'; CHANNELS.md still says 'off-thread async pipeline builds' are banned (withdrawn 2026-11-26)
  and section 3's open list still lists things since read (page mapper).

### What matters for the executable
- The program's start-up has hard stops (int3) when the memory calls or D3D12ConfigureVirtualMemoryX fail, and it
  makes its threads itself through CreateThread (suspended, then priority and group affinity, then resume): the
  executable must be a normal Windows process where those calls work; nothing here needs anything from a script.
- The watchdog's clock is the program's own (QPC, Sleep): anything the executable does on a program thread counts
  against it; work before the entry thread starts does not.
## Portion 3b (part): docs/exe-map/COMMAND-LIST.md + COMMAND-LIST-ORDER.md (read 2026-11-29 ~02:30)
- Lists are made only at device slot 73 (description block of 16 bytes, allocator, interface id). Five 'frame' lists
  asked with a Windows-console-only interface id (c3827890-4024-...), only created, sized (list slots 131/132), closed
  (slot 9; a negative answer is a hard stop) and submitted - never recorded into. 576 per-thread lists (pools of 512
  and 64) asked with the public list interface; handed out by two accessors that also queue them for the submit
  thread (fn 0x2481e90); list slot 139 = 'this list belongs to this thread' (negative = hard stop). No Reset ever.
- The list object is a recorder: the program writes records into a buffer inside the object (+0x18 write place,
  +0x30 end) and calls a method only when the buffer is full. The weave's choice (option 2): keep write place = end so
  every command arrives as a call; fields the program writes without asking (+0x140, +0x544, +0x554) must exist.
- Review notes at the top correct the body: the list is the public list with four Windows-console methods put in at
  slots 27..32 and two public ones absent between 51 and 60 (ExecuteIndirect at 61). Barrier record: the file says 24
  bytes at one place and 16 at another (COMMAND-LIST.md row +0xd0) - never measured in a run (open, see rebuild notes).
- Queue: submit = queue slot 35 (count, lists, object 0x75e0e88, flags), present = slot 32, frame step slots 23/24;
  frame pacing on the device (slots 79/80).
- Topology numbers 0x11 (rectangle list, three corners written) and 0x13; pipeline type 19 later measured as the
  rectangle pipelines (FINDINGS 2026-11-28), the 'quad list' line here is stale.
- Stale in these two files: 'our wrapper is 0x50 bytes, out-of-bounds write' warnings (long since answered), section 5
  'what the next run should log', the 'quad list' inference.