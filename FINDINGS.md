# Findings

What has been measured about the game and about the shell. The **Current state** block is always the latest;
below it is the dated log, oldest entry first. A later entry overrides an earlier one. Addresses written as
`fn 0x...` or `image+0x...` are offsets inside the game's executable.

## Current state (2026-11-30 evening: the rules rewritten, the weave attached, the textures streamed in tiles answered, the program's sound heard, the first start without a stop; game test 18:26 / 18:28; port starts 15:03 to 22:30)

Read [docs/SEQUENCE.md](docs/SEQUENCE.md) first: the same state as one start-up sequence, strand by strand. Look
things up in [docs/INDEX.md](docs/INDEX.md), sorted by topic.

- **The first start that does not stop (port start of 2026-11-30 22:30).** With the texture answer of that evening
  (a texture whose arrangement the graphics device chooses gets the Windows console's arrangement's size) the
  program no longer stops itself at its check image+0x4ffd879: it ran until ExCorvus closed it, about two minutes,
  and presented more than 2,048 frames. ExCorvus: "it doesn't crash anymore. no picture, but the game keeps running
  with empty heaps, which is ok. that is what the next step will solve." Nothing of its picture is on the screen:
  its shaders did not reach the graphics card (AGENTS.md rule 9). Entry "the first start that does not stop".
- **The door for the calculating shaders, in the port since 2026-11-30 night** (ExCorvus: "go ahead", "let's go and
  enter moria"): the program's own calculating shaders go to the PC device unchanged, and the fork's dxil-spirv reads
  their machine code and writes the PC shader; one it cannot read yet is handed back, with the reason in the log.
  ExCorvus's start of 2026-12-01 00:02 ("it started but still no picture"): none made yet, because where a shader
  states its hardware settings (wave size, the registers filled at its start, its shared memory) is not known.
  Since 00:20 in the port: the door makes the shaders that need none of those settings, and writes its readings of
  the first 64 shaders on the PC, to find where the settings are. Her start of 00:24: sixteen calculating shaders
  reached the graphics card, the first ever; no picture. The readings showed the settings: COMPUTE_PGM_RSRC2 and the
  thread counts, kept before the code. Since 00:34 in the port the door reads them (the group number, the wave count
  and place, the thread numbers, the group memory). Not known yet: where the lane count is kept. Entries "the door
  for the program's calculating shaders", 2026-12-01 "the door's first start", "the door reads no settings where a
  shader does not keep them" and "the shader's setup words".
- **The goal and the rules, since 2026-11-30 evening** (ExCorvus: "rewrite the entire rules"; "the goal is to port
  the game with the weave applied and commit our findings what we already did"): every call of the program is
  attached to its correct answer, the weave never refuses and never does the game's job, and the proof is the port
  that ExCorvus starts and sees ([AGENTS.md](AGENTS.md)). In the port since then: the program's network imports go to
  Windows and to the installation's own web library (Windows' firewall rule stops what it sends), its FidelityFX
  calls to the installation's own loader, and its Map of a texture on the pool's own pages is answered with the
  address of the texture's bytes. Her six starts from 19:19 to 19:40 with these all stopped at about 18 s at the
  program's own check image+0x4ffd879, where it streams textures in 64 KiB tiles. Since about 20:10 also in the
  port: the texture layout library answers those textures (and every description in one of AMD's block modes)
  with the Windows console's own arrangement and tiles, and the storage library carries out the requests that
  name their destination by the program's page-table entries (entry "the textures streamed in tiles"). Her two
  starts at 20:15 stopped at the same check, with the same request: 4 KiB from the start of a packed piece of 16 KiB
  (first misread as 8 KiB). Its length is the graphics device's answer to "how much memory does this texture need,
  you choose the arrangement", which the weave gave as plain rows (entry "where the length of the range at the
  stop comes from"). Since the evening in the port (ExCorvus: "let's do the textures, yes"): the weave answers it
  with the arrangement the Windows console's device chooses, asked of AMD's public chooser, and that arrangement's
  size (entry "the size of a texture whose arrangement the device chooses"). Her start at 22:30 with it did not stop
  (the first bullet).
- **The program's sound, heard (port start of 2026-11-30 20:15).** ExCorvus: "the sound i heard was clicking the A
  button and the intro music starting!"; "there is still not really a picture". The run stopped after 19 seconds
  at the same check as before (image+0x4ffd879), right after the first request by page-table entry was carried
  out (entry "ExCorvus hears the program").

- **Two ways of running.** The port: the installation's own program file, started by itself, with the weave's
  libraries beside it (the weave attaches itself in its memory library's start-up moment and writes its own log
  file). The boot tool: the weave's measuring tool, which loads the program file into itself; the game test uses
  it, twice (plain, and with the measuring notes on). What the program needs lies in the libraries both carry:
  since 2026-11-30 also the shader store, which the graphics library loads itself when it starts (until then only
  the boot tool loaded it).
- **Where a run ends.** Boot-tool runs (both PASS): the program loads in about six seconds, shows its first
  pictures at about eleven, runs its frame rhythm and falls at image+0x161b994 in its user interface: the
  interface's host movie was made and stepped once, and answers "nothing" when asked for its root. Its watchdog
  and frame pacer run normally up to that moment. That wall stands only in the boot tool's way: every boot-tool run
  that came as far as the program's question for its save container 'Player' (88 since 2026-11-28) fell there, and
  no port start did (five of five read the save and went on; entry of 2026-11-30 "the user-interface wall stands
  only in the test tool's way of starting"). Since 2026-11-30 08:10 the boot tool hands each thread's start and end
  on to the program's own per-thread callbacks, as Windows' loader does; the wall stayed, so it is not that. The port
  (starts of 2026-11-29 22:44, 2026-11-30 01:06 and 01:35):
  about fourteen seconds, the program's own crash note says "Game Running", frame 44, 39 and 40; all fell at
  image+0x13360a3 on the window thread, right after the weave refused Map for a texture the program placed (256 x 1,
  four 32-bit floats a pixel). The starts of 01:06 and 01:35 had the start's packaged word kept (Windows gave the
  four parts there too); 01:35 also had the shader store. In every port start the weave made none of the program's
  pipelines from streams: it knew the program only when the boot tool placed it. Changed 2026-11-30 (the graphics
  library notes the program's own image), and the texture of the Map now lies in the program's memory. The port
  start of 03:59 (both fixes): about 49,500 pipelines made, no stop, no fault, the window in front for minutes; on
  the screen nothing of the program (ExCorvus: "no game, no first frame with the A button, nothing"). The port start
  of 10:14 (with the night's fixes) ran for almost two hours without a stop, and ExCorvus saw the first piece of the
  program's own picture: "it showed the background of the spot where the A button sits at the start". The port
  start of 13:44 (with the one-channel textures on the pool's own pages and the frame clock's one round in each
  frame) ran for about seven minutes without a stop; ExCorvus: "it runns but still a black picture". The port
  start of 15:03 (by the agent, with ExCorvus's word; the program's own compute shaders handed back unchanged) ran
  for six minutes without a stop until the agent ended it; nobody looked at the screen. Four more starts by the agent
  (15:50 to 16:03) were the same in every refusal; a measuring one (16:11) read back the pictures the program handed
  over: one value, 0x00000000, at every picture read, and nothing written into the video's pictures in five minutes
  (with no player at the controller and the window not in front; entry "four port starts the same"). ExCorvus's
  port start of 16:50 opened a sound stream and asked for the video's pictures for the first time, and fell at both
  after about fifteen seconds: at its first sound packet (the sound area was missing; the stream channel gives it
  since the game test of 18:26) and inside the video's library (the weave refused to open the video's pictures for
  writing).
- **A run that is watched is started by the player's own hand.** Only then does Windows let the window come to
  the front. What is on the screen is confirmed by eyes, not by log lines.
- **Build and test:** `weave\build.cmd` (27 tests, sample programs only, rule 11). `scripts\game_test.ps1` measures
  only when something changed, then makes the two runs and judges each.
- **Loading:** the shader database (about 4,200 pieces) is unpacked in about three seconds. Until 2026-11-29 it
  took 55 s: the weave's unpacker read back from memory the program asks as write-combined.
- **Windows answers where it has the same thing:** the runtime's base object and task queues; since 2026-11-30
  also its package, display mode, speech and network parts, because the weave keeps the start's word "this
  process is a packaged app" and wakes Windows' runtime as an ordinary PC program (the weave's choice);
  IDXGIDevice, GameInput (the installed 4.0), FidelityFX (the AMD driver's library; not called before the runs end).
- **The weave's own answers on the player's side:** the user is the one signed in to Windows on this PC, an
  ordinary adult who may, answered the same on every question; the saves are kept on the T: drive (its name,
  "Player", is the save box the program asks for); permanent local storage is a folder of the PC; the title's
  number is read from the installation's identity file. Nothing of this reaches Windows' Xbox part.
- **Still refused:** the network's sending: the weave refuses the program's socket, name and web calls (rule 3).
  Windows' runtime refuses permanent local storage in either start; the weave answers it (above).
- **The window** is made at the program's one call: no frame, over the whole main screen.
- **Graphics:** a Direct3D 12 device on Vulkan through the vkd3d fork. The heaps the shaders see share one memory
  with the program. Textures from the archives are found by the program's page record, rearranged by AMD's public
  rule and given to the card; textures the program lays itself are handed on as they lie; a view by address of a
  texture the program placed names that texture (not yet in another family for one drawn into as a target). Where
  the driver will not take the program's memory over, the fork says so with the driver's own answer and what Windows
  says about the pages. Two small pieces, refused in the measuring runs of 05:55, 06:18 and 07:04 and silently held
  twice until then, were two buffer views the program asks at device slot 70 in its view for the graphics side only
  (memory that is only reserved there); since 07:20 the weave reads the program's page record for such a buffer and
  places it on the pool's own pages, one memory (seen in the measuring run; entries of those tests). Constants are found in the program's memory. Rectangles are drawn through a geometry shader. The shadow textures (depth targets the
  program also marks "writable by compute") are made as depth targets; the writes through their writable views
  are not done.
- **Shaders:** the program asks for finished code first (device slots 57, 67, then 55) and falls back to
  containers (slots 86, 62). The weave translates the graphics containers of slot 86 (about 49,500 pipelines
  made in the boot tool's runs, and since 2026-11-30 also in the port: 49,568 in the start of 03:59, none in the
  port starts before it, see above; a late group refused, each with its reason). Behind a switch
  (`WHIWHI_FIRST_WAY=1`) it accepts the
  finished code and makes PC pipelines from it for the shapes read so far, the two the program draws its frames
  with among them. Since 2026-11-30 night each of the program's own calculating shaders (slot 62) goes to the PC
  device unchanged, and the fork's dxil-spirv reads its machine code through the door and writes the PC shader
  (entry "the door for the program's calculating shaders"); one the door cannot read yet is handed back unchanged
  as before, and a dispatch that runs it is held. Until then every one was handed back (since the game test of
  14:49, by ExCorvus's afternoon decision, withdrawn the same evening: AGENTS.md rule 9; entry "the shaders: one
  road"); in the port start of 15:03 every dispatch that ran one was held (8,192 in about five minutes). The boot
  runs end before the program runs one; only a port start reaches it. The graphics shaders (slots 86, 67, 57) do
  not go through the door yet.
- **What is on screen:** every picture is black. The frame shows one draw with the colour (0,0,0,0) into a layer
  and one draw laying that layer onto the picture. That this black is what the program means at this stage was an
  inference; by ExCorvus's reading (2026-11-30 evening) the frame is missing the shaders that never reach the
  graphics card (entry "the shaders: one road"). The video decoder was first asked for the video's pictures in the
  port start of 16:50. The weave's frame clock is its own; since the
  game test of 2026-11-30 13:39 it hands each "now" a new frame, and the program shows one picture in each frame, 30 a
  second, as its pacer asks (before: three in each frame).
- **Older state:** the block of 2026-11-29 night (game test 22:26 / 22:27) is replaced by this one; the dated
  entries below keep it.

## 2026-11-25 - the project restarts as its own shell

- All code of the earlier attempt was removed from the repository; see docs/EARLY-HISTORY.md. From here on the
  only code is our own, in shell/.
- The first two pieces: a reader for the game's executable format (shell/image.*) and an address model for
  showing the game's memory to the GPU (shell/hosting.*), each with a test.

## 2026-11-26 - what the original executable imports (measured)

- The import table of the original executable lists 68 libraries and 587 functions, 24 of them by ordinal; it has
  no delay-load imports. Two independent readers agree on these numbers: our import table reader
  (shell/imports.*, run through shell/tools/list_imports.cpp) and a separate script.
- Seven of the libraries exist only on the console and are not shipped with the game: xmem.dll (12 functions),
  AcpHal.dll (9), xapu.dll (5), chad.dll (5), d3d12_xs.dll (3), xg_xs.dll (2), XCRDAPI.dll (1) - 37 functions in
  all. These are what the shell has to provide itself. chad.dll and XCRDAPI.dll are not yet identified.
- The graphics library is only 3 imported entry points, but the whole graphics interface is reached through them,
  so that number understates the work.
- Progress is measured against this list (what the executable itself declares it needs), not by how far a run gets.

## 2026-11-26 - what the original executable asks of a loader, and what connects on a PC (measured)

- Loader facts read from the file (shell/tools/describe_image.cpp): 176.4 MiB in memory in 10 sections; it has a
  preferred address and is also movable (598,282 relocation entries, all 64-bit); 299,257 exception-table entries;
  thread-local storage of 5,248 bytes with 2 callbacks; no delay-load imports; no control-flow guard.
- Our loader (shell/loader.*) places it without starting it: it lands at its preferred address, so none of the
  relocations are needed; all 299,257 exception-table entries register.
- Connecting imports to the same-named libraries on the PC and in the game folder (shell/host_libraries.*, run
  through shell/tools/connect_imports.cpp): 520 of 587 functions connect. 67 do not, in 9 libraries: the 7
  console-only libraries (37 functions) plus two libraries that ship with the game but do not load on a PC,
  Bink2Scarlett.dll (23) and XboxBvhBuilder.dll (7).
- Why those two do not load: each depends on console-only libraries itself. Bink2Scarlett.dll needs xmem.dll;
  XboxBvhBuilder.dll needs xmem.dll and d3d12_xs.dll. Once the shell provides those two as real libraries, both
  should load unchanged (expected, not yet shown).
- Every import that is not connected points at a stub that names the function if the game calls it.
- Not done yet: thread-local storage for the placed image, and starting it.
- The game folder listing was identical before and after (nothing written).

## 2026-11-26 - thread-local storage for the placed image (measured)

- The original executable asks for 5,248 bytes of initial thread-local data per thread, no zero-filled bytes,
  16-byte alignment, and has 2 thread-storage callbacks (shell/tools/describe_image.cpp).
- Windows gives thread-local storage only to libraries its own loader loaded, not to an image the shell placed.
  The shell therefore ships a small library of its own, whiwhi_tls.dll (shell/thread_block.*), whose thread-local
  section is one empty 64 KiB block, and lends that block to the image: the loader writes the library's storage
  index where the image's code reads it, and every thread gets the image's initial data at the start of its
  block. One loaded image can hold the block at a time.
- Measured on Windows build 26300 while building it:
  - A library that has a thread-local storage directory but imports nothing gets no storage: Windows ignores the
    directory and leaves the index unwritten. With a single import it gets an index and a block per thread. The
    library keeps one import for this reason and reports "no index" instead of using another library's block.
  - Windows honours the alignment the directory declares. Over 60 threads, with 64 bytes declared all 60 blocks
    were 64-byte aligned; with 16 declared only 3 to 6 of 60 happened to be. The library declares 64.
- Tested with a synthetic image (shell/tests/test_thread_storage.cpp) whose own machine code reads its
  thread-local data the way compiled code does: correct on the loading thread, on threads started afterwards, on
  a thread that was already running (after it asks for the data), and with the image moved from its preferred
  address. Threads do not see each other's changes. The callbacks are not called until the image is started,
  then once for the start and for every thread that starts or ends. An image asking for more bytes or more
  alignment than the block has is refused with a reason.
- On the original executable (loaded without starting it, shell/tools/connect_imports.cpp): 5,248 bytes per thread
  in storage index 1; the 2 callbacks were not called. Imports unchanged at 520 of 587. The game folder listing was
  identical before and after.
- Not done yet: the console-only libraries, and starting the image.
- Superseded: whiwhi_tls.dll was later replaced by a block in the tools' own thread-local section
  (shell/tls_seat.cpp); see the entry on thread storage at index 0.

## 2026-11-26 - the memory library, xmem.dll (our own; measured)

- What an image asks of this library was read off the original executable's own calls: 57 call sites in 21
  functions. Microsoft's reference pages for the library are not public and were not used. The flag values the
  executable passes are named in the public Windows SDK header winnt.h: MEM_64K_PAGES (0x20400000),
  MEM_LARGE_PAGES (0x20000000), MEM_RESERVE_PLACEHOLDER (0x40000), MEM_REPLACE_PLACEHOLDER (0x4000),
  PAGE_WRITECOMBINE (0x400) and the PAGE_GRAPHICS_* protections (0x800 to 0x40000). Earlier notes called 0x400
  "no cache"; that was wrong.
- The executable uses memory in four ways:
  1. It reserves a range for 64 KiB pages, asks for physical pages, and maps them in page by page: as a run from
     one address, or as a list of separate addresses. An entry of 0, or no entry list, unmaps.
  2. It reserves one placeholder range, splits it itself with VirtualFree, and turns each piece into a range for
     pages. This is the same placeholder scheme Windows has.
  3. It commits memory outright, in large-page or 64 KiB-page mode.
  4. It makes a few plain allocations with XMemAlloc and frees them with XMemFree.
- It frees what XMemVirtualAlloc gave it with Windows' VirtualFree (23 call sites), in one place passing the
  region's size where Windows wants 0. Windows refuses that call (measured: error 87).
- Our xmem.dll (shell/xmem.*) answers 9 of the 12 functions: XMemVirtualAlloc, XMemAllocatePhysicalPages,
  XMemFreePhysicalPages, XMemMapPhysicalPages, XMemMapPhysicalPagesScatter, XMemAlloc, XMemFree, XMemAllocDefault
  and XMemFreeDefault. The shell connects the executable's VirtualFree import to the library as well
  (shell/console.*), because only the library knows how its regions are built.
- Left out on purpose: XMemGetWorkingSetStatistics, XMemIsToolsMemAvailable and XMemTransferMemory. The calls show
  their arguments but not what the results mean, so they stay "not provided" and name themselves if called.
- How it sits on Windows, measured with a probe before it was written (Windows build 26300):
  - Splitting off a range that is a whole placeholder is refused (error 487), so the library keeps a record of
    every placeholder. Many adjacent placeholders merge in one call.
  - One page mapped at two addresses is the same memory at both.
  - A native release of a range that has been split releases only its first piece, and VirtualFree on a mapped
    page is refused (error 87). This is why the executable's VirtualFree has to be answered by the library.
  - 16,384 single-page mappings (1 GiB) took 45 ms to map and 33 ms to unmap. Each page is therefore its own
    mapping, so changing one page never disturbs a neighbour.
- Choices that are ours and not known console behaviour: pages read as zero when handed out; an allocation of
  pages is all or nothing; XMemAlloc memory is zero-filled and aligned to 64 KiB; write-combining is recorded but
  not applied (it is a caching hint); "large pages" are ordinary pages aligned to 2 MiB. A combination of flags
  the executable was not seen to use is refused and reported, not guessed. The graphics bits and attributes of
  every region are kept for the shell; nothing shows them to the GPU yet.
- No file is written: physical pages are pagefile-backed memory, created 256 MiB at a time as they are asked for.
- Tested with made-up sizes only (shell/tests/test_xmem.cpp, shell/tests/test_console.cpp): mapping, unmapping,
  the same page at two addresses, freed pages coming back as zero, the placeholder sequence above with the split
  done through the library and directly through Windows, release with pages still mapped, four threads changing
  one range at once, 5,000 pages across two backing sections. 41 runs in a row passed.
- On the original executable (loaded without starting it): 552 of 587 imports connect, 10 of them to our library
  (the 9 functions and VirtualFree). Bink2Scarlett.dll now loads unchanged against our library; its start-up code
  made no call to it. 35 imports are not provided: the 3 above, and 32 in 7 libraries that do not load:
  AcpHal.dll (9), XboxBvhBuilder.dll (7), chad.dll (5), xapu.dll (5), d3d12_xs.dll (3), xg_xs.dll (2),
  XCRDAPI.dll (1). XboxBvhBuilder.dll also asks our library for XMemVirtualQuery, a function the executable itself
  does not import. chad.dll is five XDsp functions and XCRDAPI.dll is DStorageGetFactory. The game folder listing
  was identical before and after.
- Not done yet: the remaining console libraries, showing the regions to the GPU, and starting the image.

## 2026-11-26 - first boot of the image inside the shell (measured)

- New tool shell/tools/boot_image.cpp (run by a local runner script that is not in the repository): loads the image, connects imports,
  runs its 2 thread-storage callbacks, then calls its entry point on a new thread with its own 1 MiB stack. An
  import the shell does not provide is logged and answered with failure (0); the image's own error handling
  decides what happens. Exceptions are logged with their image-relative address.
- Boot b1 (the original executable, game folder as library folder, 90 s budget): the image placed at its preferred
  base, TLS callbacks ran, the entry point ran, and the game stopped at its first graphics call:
  `d3d12_xs.dll!D3D12ConfigureVirtualMemoryX` - not provided, answered failure - after which the process died with
  exception 0xc0000374 in ntdll. No GPU was used (no graphics library provided). The game folder listing was
  identical before and after (150 entries); the boot's working directory was a scratch folder.
- Reading: the memory library and loader carried the game through start-up up to the graphics boundary. The next
  console library to provide is d3d12_xs.dll (3 imports: D3D12XboxCreateDevice, D3D12ConfigureVirtualMemoryX,
  D3D12SerializeVersionedRootSignature); the whole graphics interface sits behind the device it returns.
- ExCorvus has an Xbox controller: input needs no separate keyboard path; the console input library (GameInput.dll,
  1 import) can be answered from the controller directly.
- ExCorvus asked whether VRR is feasible by adjusting the shell (not acted on): yes, in principle, at the present path
  once the shell builds one (the game's frame-event calls are device slots 78-81 and PresentX on the queue;
  on a PC those map to a DXGI swapchain created with tearing allowed and presented accordingly, gated on the
  display actually supporting variable refresh). It changes the frame cadence the game's watchdog sees, so it is
  a deliberate later change with her sign-off, not something to fold into the current boot work.

## 2026-11-26 - booting the image in the shell; what the runs showed (measured)

- shell/tools/boot_image.cpp (run by a local runner script that is not in the repository) loads the image, connects imports, optionally
  runs its thread-storage callbacks, and calls the entry point on a new thread with the image's own stack size.
  Unprovided imports are logged and answered with failure (0); exceptions are logged with instruction, data
  address, registers and a stack scan. The game folder listing was identical before and after every boot.
- Imports now connect 558 of 587 (our xmem.dll answers all 12 xmem functions; our d3d12_xs.dll answers the 3
  graphics imports). Remaining 29: chad.dll (5 XDsp*), xg_xs.dll (2), XboxBvhBuilder.dll (7, needs d3d12_xs +
  XMemVirtualQuery), XCRDAPI.dll (DStorageGetFactory), xapu.dll (5), AcpHal.dll (9).
- shell/d3d12_xs.*: our graphics library. D3D12ConfigureVirtualMemoryX is answered success (a PC driver manages
  virtual memory). D3D12SerializeVersionedRootSignature is forwarded to the PC's d3d12.dll. D3D12XboxCreateDevice
  creates a real PC D3D12 device behind a COM wrapper: standard vtable slots forward to the PC object; the
  console-only slots are logged the first time they are called and answered E_NOTIMPL, except slot 74 (pool
  registration: success, nothing to register on a PC) and queue slot 31 CopyPageMappingsBatchX plus queue slots
  30/32 PresentX (success, logged). Queues, command lists and descriptor heaps returned by the wrapped device
  are wrapped the same way. The game's creation call passes a 64-byte block (dwords 0x20004, 0x100000, ...) and
  gets the wrapper; memory start-up then completes: both 24 GiB views and all fixed pools are allocated
  through our xmem (traced with WHIWHI_XMEM_TRACE=1).
- The runs then stop in one of two ways, non-deterministically: an access violation at image+0x104075 (a
  vtable thunk `mov rax,[rcx]; mov rax,[rax]; jmp rax` called with a bad object), or STATUS_HEAP_CORRUPTION
  raised inside ntdll right after the fixed pools are committed. Both happen during engine init after memory
  start-up (call path fn 0x5c34fd0 -> fn 0x1e1cdb0 -> fn 0x4fac3c0).
- Thread-local storage finding: the image reads its storage block both through its index variable (rva
  0x6e08b2c) and directly as array entry 0 (`mov rcx, gs:[0x58]; mov rcx, [rcx]`, e.g. at image+0x4ec6754 and
  +0x4ec6783) - on the console the game is the main module, so its storage owns index 0. On a PC, index 0 is
  owned by the first module with storage (kernelbase, or our own exe if it has a thread-local variable). The
  shell's tools now carry a dummy thread-local variable so the shell's own exe owns index 0, and
  whiwhi_thread_block_set_redirect (WHIWHI_TLS_REDIRECT=1) points entry 0 at the lent block while an image
  holds it. Pointing entry 0 at the block currently trips a heap-corruption check in the test process, so it
  is OFF by default and recorded here as the known next thing to solve (needs a debugger backtrace or a cleaner
  slot-0 arrangement).
- Not done yet: the remaining console libraries (audio/APU, chad, xg_xs, XCRDAPI, XboxBvhBuilder), showing the
  regions to the GPU (the flat hosting model plugs in where graphics calls name memory), and a boot that reaches
  the game's run loop.
- Superseded: the dummy variable and the entry-0 redirect described here were later removed; see the entry on
  thread storage at index 0. The remaining console libraries listed here were added in later entries.

## 2026-11-26 — the graphics boundary, mapped from the image's own calls (measured, no boot)

- A register-tracking scan of the image's code (loads of the device global 0x8759d00 and its copy 0x75df048,
  followed to the `call [reg+offset]` they feed) gives the device vtable slots the executable actually uses.
  The public D3D12 indices hold exactly: 8 CreateCommandQueue, 9 **CreateCommandAllocator**, 14
  **CreateDescriptorHeap** (not 11), 15, 16 root signature, 17-21 the five views, 24 CopyDescriptorsSimple,
  25 GetResourceAllocationInfo, 26 GetCustomHeapProperties, 27 CreateCommittedResource, 36 CreateFence,
  39 CreateQueryHeap, 41 CreateCommandSignature. A PC device can answer all of those, so the wrapper now
  forwards 9 and 14 by their real meaning and wraps what they return (allocator, heap). Console-only slots the
  image uses: 48 (five objects with a 16-byte desc at device set-up), 49, 55 (derived pipeline state), 57 (base
  pipeline), 61, 62 (compute pipeline state: desc {pointer, count 1}), 67 (pipeline from a stream desc), 70 and
  71 (views from raw descriptor words), 73 (command list: 16-byte desc + allocator + riid), 74 (pool), 78-81
  (frame events), 119, 132, 133 (placed resource). Queue slots: 31 page mapping (pool queue), 32 presentation,
  23/24 in the frame step, 18. Full map with caller RVAs: docs/exe-map/GRAPHICS-CALLS.md.
- D3D12XboxCreateDevice is called after the game has created its own window (RegisterClassExA/CreateWindowExA);
  the 64-byte creation block and the ConfigureVirtualMemoryX block are logged, their field meanings are not
  established.
- xg_xs: the game builds a 0x38/0x40-byte texture description itself and asks XGSuggestSwizzleMode only when the
  format byte is 0xff (its own fallback). XGCreateTextureComputer returns an object whose +0x10 method fills a
  0x6c8-byte layout block; the game caches that block by a format/flags hash (fn 0x5121980) and derives its
  texture sizes/mips from it (fns 0x979c40, 0x3441f0). That block is the contract our xg_xs.dll must answer.
- XboxBvhBuilder: one builder object per process (constructed in fn 0x2478440 with the device, destroyed at
  shutdown), Set64BitMortonCodes around prebuild/build, prebuild-info, batched build, rehydrate (HRESULT) and
  copy. The world-start rehydrate path (fn 0xea6c60) converts GPU-view to CPU-view addresses before handing the
  builder the game's own bytes, in batches of at most 16. The builder needs XMemVirtualQuery from our xmem.dll.
- Shader translator groundwork added (shell/shader_isa.*, shell/shader_translate.*, shell/spirv.*): reads the
  console instruction words, refuses anything it does not implement with a precise diagnostic, emits SPIR-V
  through our own writer, caches by content in memory only. It translates straight-line compute shaders of
  s_mov_b32/s_movk_i32/s_add_u32/s_sub_u32/v_mov_b32/v_add_f32/s_nop/s_endpgm; branches, memory instructions,
  graphics stages and texture tiling are refused for now. A generated module validates with the Khronos
  spirv-val (SPIR-V 1.0). Plan: docs/SHADER-TRANSLATOR.md. New test `shader`; all 9 CTest tests pass (the
  known thread-storage 0xc0000374 did not appear in these runs). No boot and no GPU run in this work.

## 2026-11-26 - the remaining console libraries, mapped and stubbed (helper agents, reviewed and folded)

Three helpers mapped the remaining console-only libraries from the exe's own call sites (docs/console-libs/) and each shipped an honest skeleton DLL whose exports log once and
answer "not provided" - never a faked success:

- **AcpHal.dll (9) + xapu.dll (5)** - the audio hardware/APU libraries (shell/acp_hal.*, shell/xapu.*). The image
  tests most of these with `js` (negative = failure), so the skeletons answer E_NOTIMPL there, 0 for the count
  and bool returns, null for address returns. A boot that reaches audio bring-up stops at the image's own int3
  (fn 0x43ad8b0's failure path) - the game's own error handling, not routed around. There is no PC equivalent of
  the APU heap / shape contexts / 32-bit APU address window; real audio needs a DSP stand-in or stays unprovided.
- **chad.dll (5)** - the audio co-processor command channel (shell/chad.*): 4096-byte command blocks in/out, one
  handle per stream (shell/chad.*, docs/console-libs/chad.md).
- **XCRDAPI.dll (1)** - DStorageGetFactory (shell/xcrdapi.*). Key finding: straight forwarding to the PC
  dstorage.dll cannot be the final answer - the image asks for a console IID and a longer factory vtable
  (CreateQueue at +0x50, SetStagingBufferSize 32 MiB at +0x40). Every read request's destination is a plain
  unified VA in the CPU view / GPU view / page pool (the xmem-owned memory), so the PC answer is our own
  factory/queue doing a plain file read into that address - no GPU resource, no staging copy. Stage 0 (forward
  to PC dstorage.dll if installed) is in place; the PC has no dstorage.dll installed here, so the image int3s at
  0x1d8e505 until the wrapper exists. Next step: the wrapper (OpenFile->CreateFileW, always-complete status
  array, synchronous read into the destination).

All 12 tests passed at that point.

## 2026-11-26 - TLS slot 0, the COM layout bug, and the storage wrapper (measured)

- **TLS slot 0.** Parts of the image read the per-thread storage array entry 0 directly (`gs:[0x58]` then entry
  0), at offsets up to 0x13a8 - on the console the game is the main module, so its storage owns index 0. With a
  small foreign block at entry 0 that crashes (boot b8's AV); with the game's own data block there it corrupts
  whatever else owns entry 0 on Windows (kernelbase; the 0xC0000374 in ntdll). Fix: entry 0 is redirected to
  the zeroed upper half of our own per-thread 64 KiB block (default on, WHIWHI_TLS_REDIRECT=0 to disable), so
  the image's entry-0 accesses land in bounds and other slot-0 users see zeros (measured safe in a probe).
  The image's index variable still points at the full block. Covered in test_thread_storage.
- **COM layout bug** (found by the xcrdapi test segfaulting): the vtable pointer must be the object's FIRST
  field - both our xcrdapi objects and the d3d12_xs wrapper had it second. Fixed in both; this was also the
  likely cause of the earlier boot AV inside a wrapper thunk.
- **XCRDAPI stage 1/2 (the storage wrapper).** DStorageGetFactory now returns OUR factory in the console
  vtable layout (+0x20 OpenFile, +0x28 CreateStatusArray, +0x40 SetStagingBufferSize, +0x50 CreateQueue). The
  queue reads each request synchronously straight into the request's destination address - host memory the
  xmem library owns - validating the destination is committed writable first (an unmapped destination is
  logged and skipped, never written). Status array reports IsComplete=true / GetHResult=S_OK, which is honest
  because the read really finished. Paths are logged and mapped onto the read-only game folder
  (WHIWHI_GAME_DIR). 12/12 tests pass, including a functional test that reads a temp file into a buffer through
  the queue. Not yet measured on the real image: which paths reach OpenFile and whether RPF member offsets
  arrive as file offsets - that needs a boot.
- Superseded: the entry-0 redirect described here was later removed; see the entry on thread storage at
  index 0.

## 2026-11-26 - boots b12-b18: how far the image gets in our shell, and the current boundary (measured)

- Boot b16/b17/b18 (boot_image, game folder as library folder): 578/587 imports connected (only xg_xs 2 and
  XboxBvhBuilder 7 remain); image at its preferred base; TLS callbacks ran; entry point ran; D3D12ConfigureVirtualMemoryX
  answered; memory start-up completed (24 GiB CPU view + 24 GiB GPU view reserved, five fixed pools committed);
  the game reached the storage layer - DStorageGetFactory answered with our console-layout factory, SetStagingBufferSize
  (32 MiB) answered - i.e. the game's own file layer started. Game folder listing unchanged after every boot.
- The stop: an unhandled int3 at image+0x22106e0, reached as pool-object vtable slot +0x30 (vtable at .rdata
  0x62fc060 -> thunk 0x2219be0 -> 0x22106e0, which is 0xCC in the file) when the game allocates from the first
  fixed pool (fn 0x4fac3c0 -> fn 0x2219620). The flag that routes there (object byte +0x18 = 1) is set
  unconditionally by fn 0x515970 during pool init, so this path is deterministic - on the console that slot must be
  filled by the console's own loader. The byte is 0xCC in the retail file and nothing in the image writes it.
- At this point the shell did not change game code, so this stub was the boundary. The next entry changes
  that: the loader now replaces such stubs in its in-memory copy.
  Runtime tooling added for this: boot_image's exception handler now logs rcx/vtable on faults, continues once
  through handled breakpoints (a second occurrence at the same address ends the boot), and WHIWHI_WATCH=<rva> arms a
  1-byte write watchpoint on the entry thread (used to find the flag writer above). 12/12 tests pass.

## 2026-11-26 - loader stub patch (the shell plays the console's loader) and the precise boundary

- Census of the whole image: exactly **4** distinct int3 stub addresses are referenced from vtables
  (0x22106e0 shared by 30 slots, plus 0xb883ff, 0xb98348, 0x486c766). All are `int3` followed by the release code
  (`cc c3` = break-in-debug, ret). They are read as slots the console's own loader fills at load time; that
  is an inference (nothing in the image writes them), not something measured on a console.
- The shell now does that loader step on its in-memory copy only (shell/loader.cpp nop_loader_stubs): pointers
  from data sections into executable gaps outside the exception-table functions that start with 0xCC get
  0xCC -> 0x90 (nop) in memory; disk untouched; each patched address logged. Boot b19 confirms the mechanism:
  the fault moved from the stub (0x22106e0) to the inline int3 right after the call (image+0x2219650).
- That inline int3 is the game's own "this call must not return here" assert on the pool-allocation path
  (fn 0x4fac3c0 -> fn 0x2219620 -> vtable slot +0x30). The slot's real body exists only in the console loader's
  patch; it is not derivable from the image. So this path is the honest boundary: the shell fills every stub it
  can derive, and stops where the game needs code only the console has.
- Update (boot b22): the loader patch now also NOPs inline int3 traps that directly follow an indirect call
  (assumed to be overwritten by the console loader as well; the code after the trap is the normal
  continuation). Boot b22
  got past image+0x2219650 and stopped at a null write at image+0x5be9387 inside the buddy allocator: the pool's
  sub-allocator slot (obj+0x1280) is null because the real body of slot +0x30 (a lazy init) is exactly what the
  console patch provides. Each converted slot reveals the next console-only body; the boundary is real.
- APU side, per ExCorvus's point that a PC's memory is already unified: AcpHal.dll now answers the memory side for
  real - ApuCreateHeap creates a committed heap below 4 GiB, ApuAlloc bump-allocates (aligned as asked), shape
  contexts are a real zeroed array, ApuIsVirtualAddressValid checks real committed memory, and
  ApuMapVirtualAddress/ApuMapApuAddress are the identity map (refused above 4 GiB, logged). AcpHalCreate still
  answers E_NOTIMPL - the audio device itself is the one thing a PC cannot fake. The pool-trap path does not call
  AcpHal (its call sites are the separate audio bring-up fn 0x43ad8b0), so this does not move the boot boundary.
- vkd3d-proton (D3D12 on Vulkan, LGPL-2.1, ExCorvus-approved with notices) was cloned outside the repository
  and built with MSVC/meson (needed widl from the MSYS2 mingw-w64 tools; meson wants LC_ALL=C on this German-locale
  machine). Its d3d12.dll/d3d12core.dll are deployed beside the tools as d3d12_vk.dll/d3d12core.dll, and d3d12_xs
  now prefers them by explicit path, falling back to the system d3d12.dll. This is what will let the shell import
  the game's own memory into the GPU zero-copy once the boot gets past start-up. NOT vendored into the repo; the
  build recipe and license notice are in docs/BUILD-AND-RUN.md and NOTICE.md.

## 2026-11-26 - the last console libraries, the GPU host-memory probe, thread storage at index 0 (measured)

- Added the last console libraries as honest skeletons: xg_xs.dll (XGCreateTextureComputer, XGSuggestSwizzleMode -
  the PC driver computes textures itself) and XboxBvhBuilder.dll (the seven mangled exports, aliased via
  /export, each logging once and answering failure; the BVH builder is real work for later). xmem.dll gained
  XMemVirtualQuery (answers from the region registry with the console protect/type bits, else VirtualQuery),
  which the shipped XboxBvhBuilder.dll needs to even load. test_gfx_stubs covers all of it; 13/13 tests pass.
- Boot with these: 68 libraries, 587 of 587 functions connected in that run. (Later runs from the staged
  folder report 586 connected and one ray-tracing builder function not provided; see Current state.) The boot boundary is unchanged (start-up
  stops at the console-patched pool stub, see above).
- Host-memory import into the GPU proven on this machine (RX 9070 XT): shell/tools/vkhost_probe.cpp opens the
  Vulkan device, imports a host buffer with VK_EXT_external_memory_host, and the GPU reads it back with zero
  mismatches (64 MiB tested). So "what has to be mapped into VRAM" is: nothing is copied - the game's own RAM is
  imported as device memory and the GPU reads it directly (the flat-out zero-copy model).
- TLS slot 0 solved structurally: the per-thread block now lives in the EXE's own .tls section (shell/tls_seat.cpp,
  linked into every tool/test), so Windows gives it index 0 - the same slot the console gives the game. The
  game's hardcoded slot-0 reads (e.g. the pool object pointer at entry0+0x13a8) and its index-variable reads now
  hit the SAME block; kernelbase takes index 1. At claim the exe's .tls template is rewritten with the image's
  initial data so every thread Windows starts afterwards gets it; the calling thread's block is filled directly.
  The old whiwhi_tls.dll + entry-0 redirect is removed (redirecting slot 0 to the real block heap-corrupted the
  PC-side slot-0 owner, boot b25; the zeroed-mirror variant left the game's slot-0 reads seeing zeros).
- With the exe-seat, boots b26/b27 get through memory start-up AND into DStorage queue creation, then stop at an
  int3 at image+0x2237178: the storage set-up (fn 0x2236e00) calls fn 0x6170 (returns [rsi+0xc] != 0) and asserts
  because [rsi+0xc] is 0 - a field our DStorage answers leave zero. test_thread_storage rewritten for the exe-seat
  (index 0, claim fills the block + rewrites the template, new threads get the template); 13/13 tests pass.

## 2026-11-26 - install path and the Game Runtime (measured, boots b28/b29)

- **Install path.** The game derives its install directory from GetModuleFileNameW(NULL) (fn 0x55e2910) and
  appends a subdir; in our process that returned the tool's path, so no storage device registered and the
  storage set-up asserted ([rsi+0xc]==0 at image+0x2237178). Fix: boot_image points the PEB main-module
  FullDllName/BaseDllName and the process ImagePathName at the game exe (the environment the console gives the
  game). After that the storage assert is gone and the game runs on to the next dependency.
- **xgameruntime.dll.** The game LoadLibraryExW's "xgameruntime.dll" (fn 0x55e29dc) and resolves
  InitializeApiImpl / InitializeApiImplEx / InitializeApiImplEx2 / QueryApiImpl / UninitializeApiImpl. It is not
  on PC. Our skeleton (shell/xgameruntime.*) answers initialize/uninitialize with success (local-only runtime)
  and QueryApiImpl with E_NOTIMPL; covered in test_gfx_stubs.
- **The packaging probe.** fn 0x55e286c reads HKLM\Software\Microsoft\GamingServices!ForceUseLocalServices
  (DWORD). Non-zero => the game uses the app-dir DLL search (mode 0xa00) and finds our xgameruntime.dll beside
  the tool; zero => it searches System32 only (mode 0x800) and the load fails (boot b29). Setting that value to
  1 makes the game take the app-folder search; it was set on this machine with ExCorvus's approval.

## 2026-11-26 - the install folder and xgameruntime (measured)

- The game derives its install dir from GetModuleFileNameW(NULL) (fn 0x55e2910): it takes the exe's folder and
  appends the string at 0x67e2008 ("xgameruntime.dll"), then GetFileAttributesW on that. The xgameruntime load
  (fn 0x55e29dc) uses mode 2 (app-dir search, 0xa00) only when that file EXISTS next to the exe and the
  ForceUseLocalServices probe (fn 0x55e286c, HKLM GamingServices) is 1; otherwise mode 1 (System32-only, 0x800).
  On a real PC GDK install the game folder holds exe + xgameruntime.dll + the package files together.
- Superseded by the entry for boots b46-b53: the links to the game's files are not needed, because the game asks
  for its packages on drive G:\ and the shell answers that drive. What stays true is that xgameruntime.dll must
  sit beside the running program. The answer at the time was: stage a work folder that looks like that install - copy our binaries (boot_image.exe + the console
  DLLs) into it and hard-link/junction every game-folder entry into it (game folder itself untouched, listing
  hash unchanged). Then GetModuleFileNameW(NULL) is the work exe, xgameruntime.dll is present beside it (mode 2),
  and the package reads resolve through the links. run_boot.ps1 does the staging; boot_image's PEB image-path
  patch is now opt-in (WHIWHI_PEB_GAME=1) since the staged folder makes the natural path correct.
- xgameruntime.dll skeleton answers InitializeApiImpl/Ex/Ex2 = 0, QueryApiImpl = E_NOTIMPL, Uninitialize = 0,
  XErrorReport = 0; the game resolves these by name from the loaded module (fn 0x55e2a70) and calls InitEx2 with
  version constants 0x633600002712 / 0x65f400001edd.

## 2026-11-26 - the main module handle, a real backtrace, and where the latest runs stop (measured, boots b43-b45)

- The game calls GetModuleHandleA(NULL) (at image+0x1e0a377) and reads the section table of what it gets back,
  so it expects the process's main module to be itself. The shell now answers a NULL module name with the game
  image (shell/console.cpp). The latest runs stop before this call is reached, so the change has not been
  exercised by a run yet.
- boot_image now prints a real backtrace of a fault (unwinding the stack) in addition to the earlier scan of
  the stack for addresses, which had named callers that were not on the call path.
- Boot b45 stops with a read of address 0 in a system library. The backtrace is: two frames outside the game,
  then image+0x1e1cfe5, image+0x1e0a375, image+0x5c1b689. image+0x1e1cfe5 is the instruction after the game's
  call to D3D12ConfigureVirtualMemoryX in its memory start-up, so the fault is inside the shell's own
  d3d12_xs.dll while it answers that call. Earlier runs (before the staged folder) got past this call. The cause
  is not established.
- boot_image writes its entry-point log lines without taking its log lock: with the lock, the line was lost and
  a run looked as if it had ended before the entry point.

## 2026-11-26 - runtime version, the package drive, the device, and the next stop (measured, boots b46-b51)

- **The null read of boots b43-b45 was the C++ runtime version.** The game folder ships the Microsoft C++ runtime
  at version 14.29; the shell is built with compiler 14.52. The staged folder linked the game's copies beside the
  shell's tools, so the shell's own libraries loaded a runtime older than they were built for and a lock in the
  graphics library read address 0. The staged folder no longer links the game's runtime files (msvcp140*,
  vcruntime140*, concrt140, vccorlib140, vcomp140); the PC's newer runtime serves the game and the shell. Boot b46
  got past the call.
- **The game runtime library takes three arguments for an interface query**: two identifiers, then the output
  variable (rcx and rdx point at identifiers in the game's read-only data, r8 at the output; 161 call sites go
  through fn 0x55de048). The shell's function took two and wrote through the second identifier. Fixed; it now
  answers "no such interface" and logs each distinct pair once. A run asks for six pairs before the graphics
  device; the game carries on after each refusal.
- **The earlier note that the storage check at image+0x2237178 had been passed was wrong.** That run had failed
  at an earlier step and never reached the check.
- **What that check tests:** fn 0x2236e00 mounts the game's packages and then requires that at least one was
  mounted. It first asks whether the file `appdata0.rpf` exists, and it asks for it as `G:\appdata0.rpf`
  (measured with the new trace of the game's file calls, WHIWHI_FILE_TRACE=1). The console mounts the game's
  package as drive G:. This PC has no such drive, so nothing was mounted.
- **The package drive.** The shell now answers the game's file calls for `G:\` from the folder with the game's
  files (shell/console.cpp; the storage library maps the same way). It is read-only by construction: a call that
  would create, change or delete anything under `G:\` is refused inside the shell with "access denied" and never
  reaches Windows. Tested with a made-up folder (shell/tests/test_console.cpp). In boot b50 the game opened
  appdata0, common, movies, shaders, anim, data, levels, navmeshes, packs, textures, audio and script, all
  through `G:\`. The game folder listing was identical before and after every run.
- **The graphics device is created.** D3D12XboxCreateDevice is asked for the public interface identifier of
  ID3D12Device11; the shell creates a real device through the vkd3d-proton build (Direct3D 12 on Vulkan) and
  returns its wrapper. vkd3d's on-disk shader cache is turned off by the shell, so nothing is written to disk.
- **Methods that return a structure use a different argument order.** At its three calls of device slot 26
  (heap properties for heap types 1, 2 and 3) the game passes the place for the structure first and the device
  second; a PC object takes the object first. The wrapper treated the first argument as the object and faulted
  (boot b50). It now forwards these methods with the two swapped (device slots 25, 26, 43; descriptor heap 8, 9,
  10; queue 18). Only slot 26 is measured; the others are given the same order by inference.
- **Where boot b51 stops.** After the main queue (device slot 8, description {0, 0, 0, 1}) and a fence, the game
  calls device slot 48 four times with a 16-byte description, the public identifier of ID3D12CommandQueue and an
  output variable; the descriptions are {2, 0, 1, 0}, {2, 0, 2, 0}, {2, 0, 3, 0} and {2, 0, 0, 1}. On the PC's
  device, slot 48 is a different function, so this is a console-only way of creating queues. The shell answers
  "not implemented" and the game stops at its own check (image+0x2478826). What the third number means is not
  known.
- **No work folder is needed any more.** With the package drive answered by the shell, a run from the build
  folder itself (only the shell's own programs and libraries beside boot_image.exe, no game files, no links)
  reaches the same point (boots b52, b53). The run wrote nothing into that folder. docs/BUILD-AND-RUN.md
  describes this way of running; the earlier staged folder with links to the game's files is superseded.

## 2026-11-26 - the game's graphics start-up completes; the next stop is the texture layout library (measured, boots b54-b64)

The game folder listing was identical before and after every run. docs/exe-map/GRAPHICS-CALLS.md section 2.2b
has the table of every device call seen, with addresses.

- **The game always gets the shell's own objects.** vkd3d-proton checks that the objects it is handed are its
  own, so the method table of a real PC object cannot be replaced. Every object the device returns is wrapped,
  and a wrapper the game passes back as an argument is replaced by its PC object before the PC library sees it.
- **A wrapper's reference count started at 0 instead of 1** (an initialisation mistake in the shell). Fixed.
- **Queues, lists, frame clock.** Device slot 48 creates four more queues and slot 73 the command lists; both
  take a 16-byte description whose first number is the public type; the remaining numbers are not understood
  and not applied. Device slots 78, 79 and 80 (frame interval, frame events, waiting for an event) are answered
  by a clock in the shell at the interval the game sets (33,333 microseconds in the runs). The clock is a
  timer, not a display. Four choices in it are the shell's own and not measured console behaviour; they are
  written in the comment above the clock in shell/d3d12_xs.cpp.
- **A buffer over the game's own memory.** The game reserves one range, splits it into five pieces, maps pages
  into them (one run of pages crosses from one piece into the next; the memory library now allows that) and
  asks the device (slot 133) for a buffer of 182,452,224 bytes at an address inside it. The shell opens that
  memory as a heap on the PC device and places a real buffer on it: the GPU device has the game's memory, with
  no copy. The same is done for the game's 6,236 MiB page pool when the game registers it (slot 74).
- **The game's allocation routines.** The game exports a table named `__XMemAllocationHooks__` with an allocate
  and a free routine. The shell's memory library now sends XMemAlloc and XMemFree through them (inferred from
  the name and from the routines' own structure; the console's memory library was not read). The game uses
  this to choose where a descriptor heap's memory lies and then checks it; with the routines connected that
  check passes. Descriptor handles the game passes are moved from that address range to the PC heap's handles.
  Not established: whether the game also writes descriptor records into that memory itself.
- **Structure-returning methods.** Measured in runs: a 16-byte result is asked with the place first and the
  object second (device slots 25, 26); an 8-byte result with the object first, answered in the register
  (descriptor heap slot 9).
- **Display surfaces.** Device slot 127 has the argument list of the public CreateCommittedResource3; the game
  creates two 3840 x 2160 surfaces with the "can be displayed" heap flag, and the shell creates real PC
  surfaces. The game also expects the graphics library to take those surfaces' memory from a 64 MiB block of
  its own through XMemAlloc, and stops itself unless nearly all of that block was taken. The shell's library
  makes that request for each surface, as the console's library is inferred to. The pixels are in the PC
  device's memory; nothing is stored in the block. (This is in the list below.)
- **Command signatures.** The game creates five. Four are real PC signatures. One has argument type 105 with
  12-byte records, which a PC device does not have and whose meaning is not known; it is kept as a description
  only, and executing it draws nothing and logs that.
- **The command list's method order is not the public one above slot 26.** The game executes its signatures
  through list slot 61 with the arguments of ExecuteIndirect; the public list has that at slot 59. The shell
  now forwards only slots 3..26 (three of the game's calls agree with the public order there) and slot 61; all
  other list slots answer "not provided" and log their arguments.
- **Next stop.** After the graphics start-up the game calls device slots 61 and 86 (not provided, tolerated),
  then XGSuggestSwizzleMode and XGCreateTextureComputer in the texture layout library. Both are refused, and
  the game faults at image+0x16f71fb inside its texture creation (call chain +0x193df50, +0x34c001,
  +0x19f545f). What the game asks of that library is in docs/exe-map/GRAPHICS-CALLS.md section 3.

## 2026-11-26 - answers that say yes with less than the full work behind them

Rule 4 says a library function must not answer success for work that was not done. These are the places where
the shell's answer is success, or an object, with less behind it than on the console. Each is stated at the
place in the code as well. They are the first places to look when the game later behaves wrongly.

| where | what is answered | what is behind it |
|---|---|---|
| xgameruntime.dll, InitializeApiImpl / Ex / Ex2 | success | nothing is initialised; every interface query is then refused |
| xmem.dll, XMemIsToolsMemAvailable | yes | a PC has no tools memory; the meaning of the answer to the game is not known |
| xmem.dll, XMemTransferMemory | success | nothing is moved |
| xmem.dll, XMemGetWorkingSetStatistics | success | the PC's memory totals, at field positions that are guessed |
| d3d12_xs.dll, D3D12ConfigureVirtualMemoryX | success | nothing is configured |
| XCRDAPI.dll, SetStagingBufferSize | success | there is no staging buffer; reads go straight to the destination |
| d3d12_xs.dll, frame interval and frame events | success | a timer in the shell, not a display |
| d3d12_xs.dll, queues (slot 48) and lists (slot 73) | real PC objects | two or three numbers of each description are ignored |
| d3d12_xs.dll, resource descriptions (slots 25, 127, 133) | real PC objects | console-only flag bits 0x20000 and 0x300000 are dropped |
| d3d12_xs.dll, display surfaces (slot 127) | real PC surfaces | the memory block the game budgets for them is requested but not used |
| d3d12_xs.dll, command signature with argument type 105 | an object | a description only; executing it draws nothing |
| fences | real PC fences | the PC library ignores the "shared" flag the game sets |
| d3d12_xs.dll, the queue's page-mapping call (slot 31) | success | the record of which pool page each view page shows is exact, but nothing reads it yet |
| shell/loader.cpp | - | breakpoint bytes in stubs are replaced in memory (the one stated exception in rule 4) |

Outside the repository: one registry value was set on the development PC with ExCorvus's agreement
(`ForceUseLocalServices`, described in docs/BUILD-AND-RUN.md).

**Network.** Rule 3 says nothing online. When this entry was written the game's network imports were connected
to the real libraries with nothing refusing them. Superseded: the boundary is built (see the entry "the network
boundary" below).

## 2026-11-26 - the queue's page-mapping call is recorded (measured layout; not yet reached by a run)

- What the game passes, read in its page mapper (fn 0xf2c470, the call is at 0xf2cc7f): the number of batches,
  the batches, the pool address, the pool size in 64 KiB pages as a 32-bit number, and a 32-bit 0. A batch is
  24 bytes: the destination address in the GPU-only view, the number of ranges, a pointer to the ranges. A range
  is 12 bytes: a kind, a pool page number, a count. The game builds two shapes only: to show pages, one range of
  kind 1 with count 1 per page, naming the pool page; to stop showing pages, one range of kind 2 with page 0 and
  the number of pages. The ranges of a batch follow each other from the destination.
- The shell's graphics library now keeps that as a record: for every 64 KiB page of the view, the pool page it
  shows (shell/d3d12_xs.cpp). A call is checked completely before anything changes. A shape the game was not
  seen to build (another kind, a showing range with a count above 1) is refused and logged, not guessed. The pool
  named must be the one the game registered with the device.
- Why a record and not more: the console's graphics processor has page tables for this view. A PC one does not
  share the process's addresses. The pool is already open on the PC device as a heap, so a pool page is an offset
  in that heap, and the record is what turns an address in the view into such an offset.
- What is missing: nothing reads the record yet. Views made from raw descriptor words (device slot 70) and
  translated shaders will have to. One open design point is recorded here so it is not lost: a span of the view
  is contiguous for the game but its pool pages are not, so a PC buffer over such a span needs either a sparse
  resource whose pieces are bound to pool pages, or the same pages mapped a second time in the process and
  opened as a heap. Neither is built or tested.
- Tested without a device (shell/tests/test_d3d12_xs.cpp) with made-up addresses: showing, showing again,
  removing, two batches in one call, and every refusal leaving the record unchanged. No run has reached this
  call: the latest run stops earlier, at the texture layout library.

## 2026-11-26 - the network boundary, the first texture description, and what the command list really is (boots b65-b66)

**The network boundary is built** (shell/offline.*, connected in shell/console.cpp; details and sources in
docs/console-libs/network.md).

- Measured: the game imports 78 network functions - 25 from the Windows socket library (23 by ordinal), 15 from
  the Windows HTTP library, 38 from the HTTP client shipped with the game.
- 49 of them could open a socket, resolve a name or build an HTTP request. Each has a replacement with the
  public argument list that touches no network, sets the documented error, returns the documented failure
  value, logs once and counts its calls. The other 29 only read, release or convert something and go to the
  real libraries.
- One decision taken when connecting it, which ExCorvus can reverse: starting the socket library (WSAStartup) goes
  to the real library. It initialises the library inside the process and sends nothing; the game stops in its
  own check if it fails (measured: one call site, a breakpoint on any failure). Creating a socket is refused, so
  nothing can go out either way. The stricter refusal stays in the code, tested, but is not connected.
- Not known: whether a run reaches the game's network start-up at all. Boot b66 ended without a single network
  call. At the end of a run the tool prints how often each function was refused.

**The texture layout library: the argument lists were wrong, and the first description is measured**
(docs/console-libs/xg-xs.md).

- Measured at all four call sites: XGCreateTextureComputer takes two arguments, the description and a place
  for the object. Ours declared four and never cleared the place, so the game used a leftover value. Fixed: both
  functions take what the game passes, still refuse, clear the place, and log each distinct description.
- Measured in boot b65: the first texture is two-dimensional, 256 x 128, one mip, format code 61, element size
  1 byte, flags 0x300000. 61 is the public DXGI number for an 8-bit single-channel format, which is 1 byte per
  pixel; the block-format code ranges the game tests (70-84, 94-99) are the public DXGI numbers of the
  block-compressed formats. Inferred from these: the format codes are DXGI format numbers, so the size of every
  mip can be computed from the public format list. Two agreeing cases, not a proof for every code.
- The call site that does not check the answer (fn 0x16f7100) then calls the object's method at +0x40 once per
  mip of each slice with (object, destination base, 0, subresource number, source pointer, bytes per row,
  rows), and the method at +0x08 at the end. Measured: the destination base is the same for every call, so the
  object itself adds each subresource's position.
- The game reads seven fields of the 0x6c8-byte layout block (a 0x38-byte header and 15 records of 0x70 bytes).
  It compares two of them with its own tightly packed sizes and copies directly when they are equal. So a layout
  that is simply the game's own packed order is one the game accepts without a second buffer. Not built yet.

**The command list is an object the game writes into** (docs/exe-map/COMMAND-LIST-ORDER.md, with review notes).

- Measured: the game keeps a write position (list +0x18) and an end (list +0x30) inside the list object and
  writes drawing records there itself; it calls a method only when the position has reached the end. It also
  writes two 16-byte blocks at list +0x544 and +0x554 without any check.
- Consequence for the shell, not yet fixed: our list object is 0x50 bytes, so those two writes land outside it.
  No run has reached a draw, so this has not happened yet; the object must be made large enough before one does.
- Inferred from the argument shapes of 15 slots: the methods the game falls back to are the ordinary public
  command-list methods (console slots 20-26 are public 20-26; console 33-50 are public 29-46). Four console-only
  methods sit at slots 27-32 and two public ones are missing before slot 61. To be confirmed by a run.
- Design choice that follows: keep the position equal to the end, so every drawing command arrives as a method
  call that can be answered with the same call on the PC list. The records the game would otherwise write are
  hardware command words; decoding those would mean recreating the console's graphics hardware, which this
  project does not do.

**Three device methods identified by the same reading** (measured argument lists; the public names are inferred):
slot 61 creates a sampler at a position in the game's descriptor memory from a console-layout description;
slot 70 writes a view at such a position from two description blocks; slot 86 is the public pipeline-state
creation from a stream (its identifier is the public pipeline-state identifier). None is answered yet.

## 2026-11-26 - the game reads its shaders, makes its textures and starts recording commands (boots b67-b74)

Each run left the game folder unchanged.

- **Objects the game is given.** Every graphics object now starts with 4 KiB the game may read and write (the
  console's objects have fields the game uses directly), and the shell's own fields come after. Two values in
  that area are the shell's choice, not measured console values: the device's byte at +0x18 is 1, which makes
  the game send descriptor copies through the device instead of copying 32-byte records itself; and a command
  list's write position (+0x18) equals its end (+0x30), which makes the game call a method for every command
  instead of writing hardware command words into the list. At the end of a run the graphics library reports
  what the game wrote into those areas; so far nothing.
- **Texture layout library (xg_xs.dll).** The description both functions take is the game's resource
  description: the same block, from the same builder, is what the game hands the device when it asks how much
  memory a texture needs, and it has the public resource description's fields in the public order (the field
  at +0x24 is samples per pixel, +0x2c a console tiling number - the game itself writes 0x105 there for a
  volume). The library answers with an untiled layout of its own: rows packed one after another, mips one
  after another, array slices after that; formats from the public format list only. The object's methods at
  +0x40 and +0x48 copy rows into and out of texture memory (arguments measured: object, memory, 0,
  subresource, rows, bytes per row, bytes per two-dimensional slice; +0x48 has the buffer second and the
  memory sixth). XGSuggestSwizzleMode is refused; the game carries on.
- **How the game makes a texture (measured, fn 0x193de10).** With starting data and no memory given: it asks
  the device for the size and alignment (slot 25, or slot 108 = the same question with a longer description
  and a 24-byte record), takes that much of its own memory (fn 0x2474690), has the layout object copy the
  rows in, and creates NO resource object: the texture is memory plus a description, named later by address
  in a view (device slot 70). A surface that can be displayed: a committed resource (slot 127). Anything else
  (render targets, depth, textures without data): a resource placed at an address of its own memory (slot
  133) whose fourth argument is the public initial-layout number (6 and 3 were seen).
- **Size and alignment (slots 25 and 108).** The game asks with alignment 0x1000 when its own estimate is at
  most 0x80007 bytes and asks again without it unless the answer's alignment is 0x1000; it stops itself when
  the size needs more than 32 bits. With the console tiling number 0x105 in the description the PC device
  answered failure, which stopped the game (boot b68, image+0x344196). The shell now answers for textures
  itself: the total of its own untiled layout, rounded up to 0x1000 when asked, to 64 KiB otherwise. Buffers
  still go to the PC device.
- **Textures placed at an address (slot 133).** Answered with a real PC texture of the same description, kept
  as standing at that address. Seen: 1 x 1 render targets and depth targets, 2560 x 1440 format 10 with flags
  0x300005, 1280 x 720 format 42 with flags 0x300004 and tiling number 0x102. Console-only flag bits seen and
  dropped: 0x300000, 0xc00000, 0x4800000. **The pixels are in the PC device's memory, not at the game's
  address**; Map on such a texture is refused.
- **Buffers placed at any address (slot 133).** The game placed a 16-byte buffer at an address ending in
  0x6fc0; the PC device places resources only on 64 KiB boundaries and refused (boot b72). The PC buffer now
  starts at the boundary below and the distance is added wherever the game names an offset inside the buffer
  (buffer copies, indirect execution). Map on such a buffer answers the game's own address.
- **Storage library.** The request the game fills is eight 64-bit words: options (0 = copy file bytes, 1 =
  the bytes are one zlib stream), destination, zero, destination bytes, file object, file offset, source bytes,
  zero. Read off a run and confirmed by behaviour: all 4,199 pieces of the shader package decoded to exactly
  65,536 bytes each. The decoder is the shell's own (shell/inflate.*, from the public format description).
  The queue's method at +0x20 is given the status array and an entry number (the public EnqueueStatus); a
  request that is not carried out now answers a failure and the next status entry carries it. The queue's
  method at +0x30 is called with (a pointer, 0x7ffffffffffffffc, 0) from image+0xe894a; what it is has not
  been read, it answers "not provided" and the game carries on.
- **Structure-returning methods, corrected.** Two orders are measured: the device takes the place for the
  structure first and itself second (slots 25, 26, 108); a resource takes itself first and the place second
  (slot 10, its 56-byte description, image+0x501f80b). A descriptor heap's 8-byte start is asked with the
  heap alone and read from the register. An earlier version answered every object-first call in the register,
  which left the resource's description unwritten.
- **The queue's method order is not the public one.** Measured: slot 18 is called with the address of one
  64-bit number and its result is checked as a success code (the public timestamp frequency, public slot 16);
  slot 16 is called with a fence and a value (the public Signal, public slot 14); slot 35 is called with a
  count, an array of lists, the frame token and a 32-bit 0 (submission; image+0x2482689). Until boot b73 the
  shell forwarded queue slots 8 to 17 by the public order, so the game's Signal call would have reached the PC
  queue's frequency method with a fence where a number's address belongs. No queue slot is forwarded by the
  public order any more.
- **Command allocator slot 9** (console-only): the game names one of its functions (image+0x555df10) and its
  rendering context. That function cuts memory out of the context's frame memory: on the console the
  allocator gets its command-buffer memory from the game. The shell keeps it on record and never calls it.
- **Command list slot 139** (console-only): (list, allocator, 0, 0), a negative result stops the game. It is
  how a list starts recording; answered with the PC list's Reset. The game never resets its allocators, so
  the PC allocators grow for as long as it runs - not handled yet.
- **Command list slot 32** was called with a count of 2 and an array of two descriptor heaps: the public
  SetDescriptorHeaps, which the public list has at slot 28. Together with the earlier measurements this puts
  console slots 32 to 52 four above the public ones (33/34 root signatures, 35/36 descriptor tables, 47/48
  index and vertex buffers, 50 render targets, 52 clearing a render target - slot 52 was called with a
  descriptor address, a pointer to four numbers, 0 and 0). Not installed yet.
- **Fence slot 12** (console-only): called with the fence alone; the game reads a 64-bit number THROUGH the
  result, compares it with -1 and with the value it waits for. So it returns the address of the fence's
  completed value. This is where boot b74 stops.
- **Pipeline states.** After reading the shaders the game asks for pipeline states through device slots 67,
  62 and 57 (and 86 at start-up), each with the public pipeline-state identifier. All refused; the game
  carries on without them.

## 2026-11-26 - frames are recorded, submitted and presented to the game's window; the stop is audio (boots b75-b79)

Measured in the game's code and in runs. The game folder listing was identical before and after every run.

**Fences.** The game asks a fence for the *address* of its completed value (fence method slot 12) once, keeps the
address, and then reads the number at it again and again without calling anything, sleeping between looks,
until the number reaches the value it wants; all ones means the device is lost (fn 0x4fb0ad0). So the console
exposes a fence's completed value as a live number. The shell keeps a 64-bit number in each fence object,
answers its address, and brings it up to date from the PC fence whenever the game signals the fence through the
queue (a wait on the PC fence's event) and at every call. Fence slot 8 is the public GetCompletedValue
(called with the fence alone, result compared with all ones; +0x4dad098).

**The queue.** No queue method is passed on by the public order. Measured and written out: slot 16 = Signal
(fence, value); slot 18 = GetTimestampFrequency; slot 35 = the console's submission (count, array of lists, the
frame token, a last number). The last number is 0 where the game submits its frame lists (+0x2482689) and 3
where its present function submits the lists its threads recorded, up to 256 at a time (+0x24821dd); what the
number tells the console is not known, both are carried out as the PC queue's ExecuteCommandLists and the
number is only logged. The game never closes a list after recording (the PC queue only takes closed lists and
treats a recording one as a fatal error of the whole device), so a list that is still recording is closed on
the PC at submission.

**Command lists.** The inference that console list slots 32 to 52 are the public methods four lower held for
every call a run made and the shell could check: 32 SetDescriptorHeaps (two heaps of ours), 34
SetGraphicsRootSignature, 36 SetGraphicsRootDescriptorTable (handles inside a shader-visible heap), 50
OMSetRenderTargets (views the game made through the device), 52 ClearRenderTargetView. Each of these is
answered by the same call on the PC list after its arguments are checked; a call whose arguments do not have
the expected shape is logged and not passed on. Draws are passed on only when a pipeline state is set, which
never happens yet. The game also sets primitive topology number 0x11 (list slot 20), which the PC library does
not have; it is not passed on and draws are held while it is set.

**Presentation.** The game's present call is queue slot 32 (+0x24824c1): (plane count, plane records, present
parameters). A plane record is 0x48 bytes: the frame token, a count of 1, a pointer to the surface pointer, a
pointer to a rectangle {0, 0, width, height}, a pointer to 16 more bytes, a colour-space number. The surface is
one of the two 3840 x 2160 display surfaces the game created. The shell copies it into the next buffer of a
swap chain on the game's own window and presents that buffer; the swap chain is the PC library's own and scales
to the window. The game's window has the class name sgaWindowClass and the title "Americas"; the game creates
it hidden, and the shell shows it, because the window is where the picture goes. The game runs its own
message loop in its end-of-frame function (fn 0x24846d0). A picture of the window taken during boot b79 shows
a black client area: the game's cleared surface.

**Pacing.** Where it presents, the game does not pace itself: at a frame's start it only asks the frame clock
for the current frame without waiting (+0x2482448), and before a present it waits for event type 2 of the frame
two back (+0x2482405), which has long passed on the shell's clock. Left alone it presented about 500 times a
second (boot b76). A display shows one picture per interval, so the shell's present takes the next interval of
the frame clock that has not shown a picture yet and waits for it (at most two intervals). With that, boots
b77 to b79 present about once per interval. This is the shell's choice; what the console does is not known.

**Other calls seen.** Device slot 81 is called with (a frame token, 0x11100, a place holding the number 6, a
place for records) and its failure is tolerated (+0x2482710); it is not answered. Fence slot 8 as above.

**Where the runs end.** About 13 seconds in, on another thread, the game starts its audio: ApuCreateHeap
(0x1c700000 bytes, answered with real memory below 4 GiB), AcpHalAllocateShapeContexts (350), ApuAlloc, then
AcpHalCreate, which the shell refuses. The game stops at its own breakpoint at image+0x43ad94e. The game
drives the audio device object through four method offsets and waits on a status number only the console's
driver writes (docs/console-libs/acp-xapu.md), so there is no small honest answer: it is either a real audio
path or a silent device accepted as a stated exception. That decision is ExCorvus's.

**Answers that are less than the full work (added by this entry).** One picture per frame-clock interval is the
shell's own pacing. The submission's last number and the frame token are not used. The present's rectangle,
colour space and parameters are not used, and only the first plane is shown. The surface is copied without
tracking the state the game left it in. The window is shown by the shell. Lists are closed by the shell at
submission. PC command allocators are never reset.

## 2026-11-26 - the sandbox name is answered; audio is the one stop left (boot b80)

**The second stop of boots b75 to b79, read.** Besides the audio stop, those runs hit a breakpoint at
image+0x3dda76b. The function there (fn 0x3dda560, a method reached through an object's table from fn 0x3da1560)
asks the game runtime library for two things and then checks one of them:

- pair `{973a344e-24bf-4d0f-8457-56c534892b29}` / `{2549f142-6419-4a06-97b5-931aab7c2f34}`, method at +0x18,
  one argument (a place for a 32-bit number). The result is not checked; the number is formatted into a text.
  Not answered. (By its shape it could be the public XGameGetXboxTitleId; that is a guess.)
- pair `{e349bd1a-fc20-4e40-b99c-4178cc6b409f}` / `{1861cf2e-e18b-4834-a9f5-b4a4e6efb4cf}`, method at +0x20,
  called with (32, a text buffer, a place for a size). The game then compares the text with names it holds in
  scrambled form in its code: `RETAIL`, `CERT`, `RKTR.99`, `CERT.DEBUG`, or anything beginning with `RKTR`, and
  stops at the breakpoint when none matches. With the query refused the text stayed empty, hence the stop.

That argument list and those values are the public `XSystemGetXboxLiveSandboxId(sandboxIdSize, sandboxId,
sandboxIdUsed)`. Microsoft's public page for it says the sandbox ID is stored on the device and "defaults to
'RETAIL'" when none is found.

**What the shell answers.** Our runtime library now provides that one interface with that one method: it
answers the sandbox name this PC stores, or `RETAIL` when it stores none (this PC stores none). Where a PC
stores it is taken to be the registry value `Sandbox` under `HKLM\SOFTWARE\Microsoft\XboxLive` (the place
Microsoft's own sandbox switching script for PCs writes; taken from memory, not re-verified). The two other
methods the game calls on that interface (+0x18 and +0x28, three arguments each, an error code back) and every
other position are logged and answered "not implemented". Boot b80: the name was asked for, answered `RETAIL`,
and the game went on (it reads more files afterwards). The shell still refuses every network call, so the name
does not put anything online.

**Related, measured on the way.** The game's device-type check (fn 0x55deb88, used by the memory start-up)
does not ask the runtime library: it reads the registry value `ConsoleMode` under
`HKLM\Software\Microsoft\Windows NT\CurrentVersion\OEM` and answers "PC" (1) when the key is absent, which
is the case here. The memory start-up accepts PC and the three Series device types.

**Audio is the one stop left, and the game has no switch for it.** The audio set-up (fn 0x43a6420) calls the
hardware start-up only when the byte at image+0xaa31c54 is 1. That byte has one writer in the whole image
(fn 0x25a4c00), which stores the constant 1. So this build always starts audio hardware; there is nothing of
the game's own to turn it off with, and the shell does not change that byte. The choices are unchanged and are
ExCorvus's: a real audio path behind the audio device object, or a silent device accepted as a stated exception.

## 2026-11-26 - bugfix: undid an AI trap; the repository is back at the state of boot b80 (re-measured, boot b169)

ExCorvus's verdict: the game and the shell are one piece of software, and the work after boot b80 started to
treat them as two. After b80 the agents rewrote the game's shaders into separate PC shaders, then built PC root
signatures, PC pipelines, PC copies of textures, a PC audio path and further layers around those, each one
answering the game with a second program of the shell's own design instead of being the system the game expects.
Every such layer made the next one necessary. All of it is taken out: every file under `shell/`, `scripts/` and
`docs/`, and NOTICE.md and FINDINGS.md, are restored to commit e288f85 (the last commit of the b80 state). Kept
from later: README.md, AGENTS.md (rule 7 as changed by ExCorvus), ATTRIBUTION.md and docs/EARLY-HISTORY.md. The
later work is not lost; it is kept outside the repository by ExCorvus's choice.

Re-measured from e288f85, built on its own (boot b169, 40 s asked, game folder unchanged): the game is placed and
started, reads its files, creates the graphics device, records and submits command lists and presents its
display surface to its window (16 or more frames, black). Its pipeline requests (device slots 57 and 86) are
answered "not provided", and its start-up goes on at once. About 13 seconds in, it asks for the audio device
(AcpHalCreate), which is not provided, and stops at its own breakpoint at image+0x43ad94e, unwind +0x43a657a
+0x25a4e47 +0x25a4c98 +0x1d857a6.

Measured with the later work, for comparison (boots b163-b166): when pipeline requests are answered with real
PC pipelines, the game's start-up waits for them (about 35,000 in 200 s, one frame presented), so the shaders are
tied into the game's own frame timing.

**The idea kept from the later work (ExCorvus): compare the game's Direct3D 12 with the normal one.** The game
uses the console's variant of Direct3D 12. Each call it makes is to be set side by side with the normal (PC)
Direct3D 12: where the two are the same, the shell is the normal one; where they differ, the difference is read
from the executable (how the game calls it, what it reads back, when it waits) and the shell is what the game
expects there. A first case to read: before it asks for a pipeline, the game checks a pipeline store of its own
(fn 0x2479f40 on the store at image+0x75ddb90, called from fn 0x2479760 before device slot 86).

## 2026-11-26 - the game's pipelines handed to the normal call unchanged: all refused (measured, boots b170-b171)

The comparison of the game's Direct3D 12 with the normal one (docs/exe-map/GRAPHICS-CALLS.md section 2.2c) shows
device slots 86 and 67 with the same three arguments as the normal CreatePipelineState: a {size, stream}
description, the pipeline identifier and the place for the result. So the shell now answers them as the normal
call: the stream is passed to the PC device's CreatePipelineState unchanged, except that a root signature of the
shell's own is replaced by the PC object behind it (`w_device_stream_pipeline` in shell/d3d12_xs.cpp).

Boot b170 (40 s, game folder unchanged): every stream walks by the public subobject layout (688 bytes, types
0 1 2 3 4 5 8 9 10 21 17 12 14 15 16: root signature, five shader stages, blend, sample mask, rasterizer, depth
stencil 1, sample description, input layout, topology, render-target formats, depth-stencil format). The PC
device refused all of them: 32,768 of 32,768 with 0x80004005 (E_FAIL), none made. The game takes the refusal
and goes on; the run ends where b169 ends, at the audio device (AcpHalCreate) and the game's breakpoint at
image+0x43ad94e. Boot b171 with vkd3d-proton's error log switched on (VKD3D_DEBUG=err, VKD3D_SHADER_DEBUG=err)
printed no reason.

So the normal call does not take the game's shaders as they are: the stream is the normal one, its shader stages
are not. That is where the game's Direct3D 12 differs from the normal one for pipelines. What the console device
does with these shader containers is to be read from the executable and the containers next.

## 2026-11-26 - the game's pipelines made from its shaders written against the shell's layout (measured, boots b172-b174)

The shader translator came back from the saved work, bound to one layout of the shell's own
(shell/shader_pc.hpp, `shell_layout`): every console program is written as a PC shader that reads its starting
registers from one arguments buffer and takes its descriptors from the shell's heaps by place. Device slot 86
now writes the stream's vertex and pixel programs that way, names the shell's one root signature instead of the
game's, and hands the rest of the stream to the PC device's CreatePipelineState unchanged
(`w_device_stream_pipeline` and `shell_layout_root_signature` in shell/d3d12_xs.cpp). Written shaders are kept in
memory and each container is written once.

The shell's root signature (19 parameters: a sampler table, the arguments buffer, one table over the resource
heap with 12 ranges, and 16 root buffers for addresses) is accepted by the PC device.

Boot b172 (60 s, game folder unchanged): the PC device made every pipeline whose shaders were written: 16,384
made by the last log line, none refused by the device. The 384 not made were refused by the translator itself
for three reasons (pixel programs only): a texel read whose values go to an instruction the pass cannot type,
`MIMG 32` with a sampler the pass cannot tell, and a resource taken from the descriptor heap by number.

Slot 67 is not the same call as slot 86: at the image's call that returns to image+0x24800db its first argument
is not a {size, stream} pair (the "size" read was 0x260a...). The earlier reading in GRAPHICS-CALLS.md section
2.2c that slots 67 and 86 have the same three arguments was a guess from the comparison and is wrong for 67. Slot
67 is back to "not provided" until its shape is read.

Boot b174 (300 s, game folder unchanged, no fault of the driver or the machine): about 44,700 pipeline requests,
32,768 made by the last power-of-two line, 714 shaders written, 89,428 taken from memory. The game presented one
frame and its start-up was still waiting for pipelines when the run ended (boot b141 of the saved work saw about
50,000 asked before the game moved on). So the start-up is bound by how fast the PC device compiles pipelines.

Draws are held: a list that names one of these pipelines does not set it on the PC list, because its draws need
the arguments buffer and the shell's heaps filled from the game's root arguments, which is not built yet. No list
named a pipeline in these runs (the start-up had not finished).

## 2026-11-26 - what went wrong: the shell was not tested on the game's own code, so the heaps went in and out

What happened, written down at ExCorvus's request as research on AI agents (2026-11-25 to 2026-11-26):

1. The shell was never tested on the game's own code. Its checks were sample tests on hand-made programs and
   containers (17, later 27) and "how far a run gets". Neither took the game's native code as the reference.

2. Without that reference, the AI agents doing the work (several models, one after another) judged their own
   work by their own samples. Work that passed them was committed as progress. Later it was found wrong against
   the game, removed, and then put back. The descriptor heaps went in and out most often:
   - a PC root signature rebuilt for every pipeline from the game's console layout (shader_root): dropped;
   - descriptor records written into the game's heap memory and translated again at every submission: built,
     crashed after 6 s (boot b167), reverted;
   - the shader translator bound to heap places of a layout of the shell's own: built again on 2026-11-26.
   The same happened around the heaps:
   - every pipeline request translated both of its shaders again (34,136 requests in boot b165), until a cache
     came after ExCorvus said "they are getting retranslated";
   - pipeline threading: a render-thread queue and a frame-wait pump, both stalled the game (boot b142), both
     reverted;
   - audio: a silent device that answered success was undone; real audio was built and then taken out again;
   - the whole repository: 69 commits took out everything after boot b80 ("bugfix: undid an AI trap"), and an
     hour later 35 commits brought the shader translator back.

3. Why (ExCorvus's reading, which the record above supports): because the shell was not tested on the game's
   native code, the agents translated the heaps (and the other shims) in and out. Each turn rebuilt what the turn
   before had removed, because nothing fixed said what the game itself does. Large reads (heap dumps, address
   lists) also filled the agents' working context and pushed the project's rules out of it.

4. What ends it: rule 11 (every test of the shell runs on the game's own code, read fresh from the user's copy)
   and scripts/game_test.ps1. The game test runs the real game read-only. It counts every call the game makes
   through its import table and records every "not provided" answer, where the run ended, frames and pipelines.
   Then it compares all of that with the last accepted run. The agents' commit tool refuses a change under shell/
   or scripts/ unless the game test passed on that exact build. First baseline (2026-11-26, 60 s): the game was
   alive at the end, it called 133 of its 587 imports (770,462 calls), none of them unprovided, 16,384 pipelines
   were made, and the shell gave 19 distinct "not provided" answers.

## 2026-11-26 - the game's own root signatures say where each shader finds its data (measured, game test 18:48)

ExCorvus: the shell has to be "the same as in the original exe"; what it provides is the rehydration of what the
game itself describes. So before anything else was changed, this run recorded the game's own root signatures
next to its shader modules (`WHIWHI_ROOT_SIGNATURE_RECORD`, device slot 16 and slot 86 in shell/d3d12_xs.cpp;
the record stays on the user's PC).

Game test 2026-11-26 18:48 (60 s, PASS, game folder unchanged):

- The game made 15 root signatures. The PC's own root-signature reader reads every one of the game's blobs as an
  ordinary version-1.1 root signature. Examples: one parameter that is a root buffer (t0, space 3); a root buffer
  plus two root constants at b500, space 0; a descriptor table with t266, u23 and b27 in space 1, plus 22 fixed
  samplers in space 1.
- 714 shader modules were named next to a root signature, every one next to a signature the game had made.
- Each entry of a module's first table names a root parameter, and the game's root signature has the matching
  kind of parameter at that number:
  - 710 entries of kind 0 (constants) name root constants at b500 with the same register number (500), and
    their count is the number of 32-bit values (2);
  - 2 entries of kind 1 (a buffer's address) name a root buffer (t0, space 3);
  - 2,591 entries of kind 3 (a descriptor table's address) name a descriptor table;
  - 704 entries of kind 6 (the sampler heap) and 6 of kind 5 (by number) name the number of a descriptor table;
  - kind 4 (fixed sampler) entries name a fixed sampler, not a parameter (their number is not a parameter of
    that signature, as the field's description in shader_program.hpp says).

So the game's own description is enough: a translated shader can take each resource from the register and space
the game's own root signature gives it, and the pipeline can use the game's own root signature. The shell's own
layout (one root signature of the shell's, an arguments buffer, heap places) is not needed. That is the next
change; nothing of it is built yet.

## 2026-11-26 - the shader tables checked by a second reader against the root signatures (measured, test run 19:05)

ExCorvus: the record of the entry above came from the translator's own reader, which was brought back from work
that went wrong, so it is not proof ("it introduces flawed patterns into the shaderlog"). The exe map settles one
half (docs/exe-map/SHADER-PATH.md section 4, verified): the program takes each pipeline's root signature from the
`PRIV` part of the shader container itself (fn 0xfa09f0, converted by fn 0x55ac630, made through device slot 16).
The other half - which register of a shader reads which root parameter - is never worked out in the exe file: on
the console it is done by the graphics library the exe imports, whose place the shell takes. The data for it is in
the two tables the console's shader compiler writes into each container.

So a second, minimal reader of those tables was written (shell/shader_check.*). It shares no code with the
translator, gives back the raw words of each table entry, and refuses with a reason whenever a step of the
description in shell/shader_program.hpp does not hold. With `WHIWHI_SHADER_CHECK=<file>`, shell/d3d12_xs.cpp
checks each claim of that description against the root signature the request names, as the PC's own reader of
root signatures reads it (on the user's PC, numbers only).

Test run 2026-11-26 19:05 (scripts/game_test.ps1, 60 s, PASS, the copy's folder unchanged; 714 pairs of a shader and its request's root
signature, 15 root signatures):

- Every one of the 714 containers was read by the second reader; no step of the description failed.
- Every claim about how a table entry names a root parameter held, with no exception: the parameter number
  (4,013 first-table and 1,994 second-table entries); constants (710 entries: same register, count = number of
  32-bit values; 453 declared constants: same register); root descriptors (2 + 1: same register); fixed samplers
  (14 + 5: number and register); descriptor tables (3,301 first-table entries name a table parameter).
- Not held: for a resource that arrives through a descriptor table, the table of the named root signature holds a
  range of that class with the shader's register for only **216 of 1,540**. For the other 1,324 the shader reads
  a register the named table does not list. Where it does list it, the shader's word 1 is 8 words times the
  register's position in the table for 190 of 216.
- The containers carry 6 different `PRIV` keys; each key came with only one root signature.

This corrects the conclusion of the entry above. The program's own root signatures are exactly right about the
kind, order and registers of their parameters, but what a descriptor table holds is, for most shaders, not what
the named root signature's table lists (measured). Why the console does not mind is inferred, not measured: its
shaders read a table by position, and each shader's own table says which position. Using the program's root signatures unchanged on the PC would therefore not give most shaders
their table resources. How the shell is to provide the table contents is not decided; nothing of it is built.

A second test run (2026-11-26 19:20, PASS, the copy's folder unchanged) checked the shaders' own tables on their
own, with no root signature and no heap memory read. For all 1,540 resources that come through a descriptor
table: word 1 is a whole multiple of the descriptor's size in words (the low byte of word 4); no two resources of
one table share a word 1; and the first table has a kind 3 entry with the same parameter, the same word 1 and the
same register. So each such resource has a position of its own in its table, said twice and consistently by the
shader's own tables (measured). That the console reads the table at that position is still inferred.

## 2026-11-26 - render-target views kept in the program's own heap memory (game test 19:46)

The program treats every descriptor as 32 bytes of its own memory at the address it chose for the heap, copies
those bytes as raw memory and never reads what is inside (docs/exe-map/DESCRIPTORS.md C.2/C.3). Until now the
shell kept descriptors only in the PC heap and left that memory empty. ExCorvus chose constant rehydration: the
program's memory is the record, and the shell turns it into PC objects as they are used. This is the first heap
done that way, the render-target heap (type 2), written by a helper agent and read through before the test.

- Device slot 20 (CreateRenderTargetView) still makes the PC view, and also writes a 32-byte note at the
  program's own address: a fixed mark, the kind and a view number. The note's layout is the shell's own (the
  program never reads it). The view number names a record of the resource and a copy of the description.
- The description the program passes is the public 24-byte one (measured at the exe's one call site,
  fn 0xcc2960, call at 0xcc29e4: 24 bytes zeroed on the stack, then format, view kind and the kind's fields).
- Copies (device slots 23 and 24) of type 2 also copy the notes in the program's memory; the sources are read
  before anything is written.
- Where a render-target handle is used (list slots 50 and 52), the note is read first; if the PC position does not
  hold the view it names, the view is made again there from the record.

Game test 2026-11-26 19:46: PASS, alive after 60 s, the copy's folder unchanged, no new missing answers, a
render-target clear reached the PC list. The last frame token was 108 against 116 in the accepted run; one run
does not tell whether that is variation.

Open, to be fixed next (ExCorvus, 2026-11-26): (1) the records only grow - every slot-20 call adds one and none
is removed; (2) a record keeps the resource without a reference, so a remake after the resource is gone would use
a stale one; (3) a copy from a position without a note writes zeros instead of the source's bytes; (4) the remake
almost never happens, because the PC copy already carries the view across.

## 2026-11-26 - render-target notes: the four open points fixed (game test 20:06)

The four points left open in the entry above, fixed as ExCorvus decided (written by a helper agent, read through
and corrected once before the test):

1. Each record counts the notes in the program's memory that name it. A note is added by device slot 20 and by a
   copy, and removed when its 32-byte place is overwritten or its heap is released (the heap's memory is walked
   for notes before it is given back). At zero the record is freed and its number used again.
2. A record holds a reference on its resource while notes name it, and gives it back when it is freed, so a view
   is never made again from a resource that is gone.
3. A copy is a raw copy: the 32 bytes move as they are, whatever they hold.
4. The notes are the only record: a render-target copy between two heaps with program memory is no longer passed
   to the PC library. The destination's PC position is cleared, and the view is made there from the note when a
   binding or a clear uses it. Where one side is not in such a heap, the PC copy is passed on as before.

Game test 2026-11-26 20:06: PASS, alive after 60 s, the copy's folder unchanged, no new missing answers, a
render-target clear reached the PC list, last frame token 122 (accepted run 116).

Not changed (rare cases, written down): a view being made again while another thread overwrites the last note
naming it could let its resource go during the remake; a held resource can outlive the program's use of its
memory, which the program may reuse - using such a view would be the program's own late use.

## 2026-11-26 - render-target and depth views in the heap memory the program was given; the notes dropped (game test 20:25)

The notes of the two entries above were a layout of the shell's own, and they kept a second heap next to the
memory the program was given, with machinery to keep the two in step. The program asks for none of that: it
expects the 32 bytes at its own address to be the view. The notes and their four fixes are dropped (the graphics
library is back to its state at commit 699 for them), and the views now live where the program expects them.

The layers sit inside each other: the program calls its graphics library, which calls the PC library, which
writes into the heap memory the memory library handed down for that heap. Measured in the PC library the user
builds (vkd3d-proton 71cae09; read, nothing copied): a render-target or depth handle is a plain address; the view
is a 32-byte record written at that address; copies of these heap types are a plain byte copy; the view itself
belongs to its resource, so the record holds no count of its own. So for heap types 2 and 3 the graphics library
now hands the program's own address down unchanged instead of moving it into a heap of its own. This is a
measured fact of that PC library version, not something Direct3D 12 promises.

Game test 2026-11-26 20:25: PASS, alive after 60 s, the copy's folder unchanged, no new missing answers, a
render-target clear reached the PC list, last frame token 119. Measured in the run: 21 render-target and depth
views made, all 21 found filled in the program's own heap memory, none empty.

## 2026-11-26 - which memory the program holds for the graphics side (measured, game test 20:48)

The memory library keeps every region the program asked for, with the protection it gave. A count at the end of
the run (the graphics library's end-of-run report, numbers only) groups them. The bits above the low byte of the
protection are Windows' own public page flags (winnt.h, SDK 10.0.26100: PAGE_GRAPHICS_NOACCESS 0x800, _READONLY
0x1000, _READWRITE 0x2000, _EXECUTE_READ 0x8000, _COHERENT 0x20000, _NOCACHE 0x40000; PAGE_WRITECOMBINE 0x400).
Held at the end of the 60-second run:

- the two 24 GiB views: processor read-write (0x4), and graphics no-access (0x801) with no pages mapped yet;
- graphics read-write (0x2004): the 6.5 GB streaming pool, a 100 MiB and a 30 MiB pool;
- graphics read-write, write-combined (0x2404): 2.3 GB and 49 MB;
- graphics read-write and coherent (0x22004): three pools, 2.4 GB together;
- graphics execute-read, write-combined (0x8404): 28 MB (inferred: shader code);
- graphics read-only (0x1004, 0x1404): 11 MB; graphics read-write, write-combined, no-cache (0x42404): 64 KiB;
- processor only (0x4): one 20 MiB pool; and through XMemAlloc (protection 0x4) the five descriptor heaps
  (attributes 0x00800004) and the display surface (0x00808000).

The shell's memory library uses only the low byte (processor access) when it asks Windows; none of the memory is
reachable by the graphics card today. The coherent flag is where the graphics side writes memory the processor
reads at once: free on the console's shared memory, a property of the memory on a PC (ExCorvus: "a precise flag
where the pipeline injects into the cpu").

## 2026-11-26 - the processor part of the program's memory flags passed on to Windows (game test 21:00)

The memory library used only the low byte of the protection the program gives (the processor's access). Asked
directly on the user's PC (VirtualAlloc reserve+commit and MapViewOfFile3 of a page section, 64 KiB each, no
program involved): Windows accepts PAGE_READWRITE with PAGE_WRITECOMBINE (0x404) and with PAGE_NOCACHE (0x204),
for committed memory and for mapped pages; it refuses every PAGE_GRAPHICS_* flag the program uses (0x801, 0x1004,
0x1404, 0x2004, 0x2404, 0x8404, 0x22004, 0x42404) with error 50, not supported. The memory library now passes
write-combined and no-cache on as the program asked; the graphics bits stay in the region record only. The
sample test that expected write-combined memory to come back as plain read-write was changed to expect it
write-combined.

Game test 2026-11-26 21:00: PASS, alive after 60 s, the copy's folder unchanged, no new missing answers, no
fault and no watchdog stop. The last frame token was 1,610, against about 120 in every run before (about 29
frames a second instead of about 2). Pipelines made in the run: 4,096 against 16,384. Why fewer pipelines are
made in the same time is not known (open). ExCorvus: the watchdog checks the loop's pace (measured in the map:
one-second passes, 30 ticks re-armed by progress, so about 30 seconds without progress stops it), and a program
that runs slower than it should skews boot results - earlier frame counts are not comparable with this one.

## 2026-11-26 - the program's progress reports, read during a run (game tests 21:08 and 21:09)

The boot tool now reads, every half second and without writing anything, the time of the program's last progress
report (image+0x71b6338; written by one function of the program; its watchdog thread compares it once a second,
and when about 30 passes go by without a new one - 300 s while a watch scope is open - the program stops itself,
docs/exe-map/MAP.md sections 2.2 and 4). The game test lists the number of new reports and the longest time
without one.

- 60-second run (21:08): PASS; 1 new report, about 6 s before the end; last frame token 1,581; 4,096 pipelines.
- 150-second run (21:09): PASS, alive after 150 s; still 1 new report, then 96.6 s without another, and the
  program did not stop itself; last frame token 1,561 (about the same as after 60 s); 26,310 pipelines.

So around the first minute the program reports progress once, its frame count stops rising, and it keeps making
pipelines while it allows itself more than 30 s. That a watch scope is open then (the 300 s budget) is inferred
from the map, not measured. Not chased further (written down for ExCorvus).

## 2026-11-26 - device slot 70: buffer views of the program's own memory (game test 21:29)

Slot 70 is (device, block A, block B, destination) (docs/exe-map/DESCRIPTORS.md B). Block B's first 0x28 bytes are
the public D3D12_SHADER_RESOURCE_VIEW_DESC (measured with the compiler on the SDK header; the map was corrected),
and +0x28 is the resource's GPU address. For a buffer (block A type 1, size at +0x10) the graphics library now
opens the memory at that address on the PC device as it is (as for slot 133, nothing copied), places a PC buffer
over it from the 64 KiB boundary below, and makes the view with the program's own public description, its first
element counted from that boundary. Texture views (block A types 2-4) are logged and not answered yet.

Game test 2026-11-26 21:29: PASS, alive after 60 s, the copy's folder unchanged, slot 70 no longer "not
provided". Buffer views made, for example 182,452,224 bytes (format 39), 6,144 and 768 bytes (format 57, the
second with first element 3,072 after the shift), 2,048 bytes of one 2,048-byte structure. Open: one buffer of
2,048-byte structures lies 0x6200 bytes after a 64 KiB boundary, not a whole number of structures, so no view was
made for it (the PC places buffers only on 64 KiB boundaries).

## 2026-11-26 - which memory the descriptor heaps lie in, and what vkd3d-proton needs around a heap (game test 21:54)

The graphics library now logs, when a descriptor heap is made, what Windows reports for the page at the heap's
address and which of the memory library's regions hold it. Game test 2026-11-26 21:54: PASS, alive after 60 s,
the copy's folder unchanged. The large shader-visible heap (1,245,184 descriptors of 32 bytes) lies in **mapped**
memory (Windows type MEM_MAPPED), inside no single region of the memory library. The other heaps lie in private
memory from XMemAlloc. Windows reports writes to memory (GetWriteWatch) only for private memory that was reserved
for it, so it cannot report the program's writes into the large heap.

Measured in vkd3d-proton 71cae09 and on this PC: the build here runs the VK_EXT_descriptor_heap path ("VK_EXT_descriptor_heap
enabled (32 / 16 size)"). For a shader-visible resource heap it keeps a 64-byte guard area in front of the first
descriptor (the heap's CPU start is its memory + 64; the log's PC heap addresses end in 0x40) and, behind the last
descriptor, one null descriptor and 4,096 descriptors for its own internal work, all in the same memory, and it
writes into them. The program's heap memory is exactly the size it asked for, and the memory around it is the
program's, so vkd3d-proton cannot use that memory as its heap as it is. ExCorvus chose to mirror the program's heap
into vkd3d-proton's heap at the border instead (no vkd3d-proton change for this).
## 2026-11-26 - the device byte watched in two visible runs, and the installation's own libraries (game tests 22:07, 22:09, 22:36)

Two runs with the window shown (game_test.ps1 -Show), one with the device byte at +0x18 set to 0 for that run only
(22:07) and one with the committed 1 (22:09). Both passed: alive after 60 s, the copy's folder unchanged, frame
tokens 1,591 and 1,579, 4,096 pipelines each. ExCorvus watched: with 0 the window was white, with 1 it was black.
In both runs the log shows exactly one picture presented to the window, at the very end of the run; for the rest
of each run the window held nothing from the program, so the white and the black are not the program's picture.
The log does not record the calls in which the two settings differ (device slots 17 and 24). Why the two windows
differ is not measured.

ExCorvus: a test has to run with the program's whole installation, not with libraries left out. Measured, from the
files only: the executable imports 68 libraries; six of them ship in the installation (XboxBvhBuilder.dll,
Bink2Scarlett.dll, amd_fidelityfx_loader_xbox.dll, libHttpClient.GDK.dll, MSVCP140.dll, VCRUNTIME140(_1).dll).
Everything those shipped libraries import is present: the shell's d3d12_xs.dll and xmem.dll export the functions
they ask for (XboxBvhBuilder: D3D12SerializeVersionedRootSignature and XMemVirtualQuery; Bink2Scarlett: XMemAlloc,
XMemFree and Windows' own XAudio2_9.dll, which is in System32; the FidelityFX upscaler: D3D12CreateRootSignatureDeserializer,
XMemAlloc, XMemFree, XMemGetWorkingSetStatistics). Until now the shell put its own XboxBvhBuilder.dll (a skeleton
that answers failure) in place of the installation's, with the stated reason that the shipped one cannot load on
a PC; that reason did not hold. The exe map (GRAPHICS-CALLS.md section 5, item 7) already said it is to be loaded
unchanged against the shell's device and memory libraries.

Changed for the run at 22:36 (not committed: the run failed): host_libraries.cpp logs, once per library, the file
it was loaded from; game_test.ps1 leaves out of the run folder every shell file whose name the installation ships
itself. Result of that run (FAIL, 5 s, the copy's folder unchanged):
- every import connected (587 of 587). The shipped XboxBvhBuilder.dll, amd_fidelityfx_loader_xbox.dll,
  libHttpClient.GDK.dll and Bink2Scarlett.dll were loaded from the installation. MSVCP140.dll, VCRUNTIME140.dll and
  VCRUNTIME140_1.dll were loaded from C:\Windows\System32, not from the installation (why is not measured).
- the run ended at the step where, in the passing run 22:09, the program constructs its ray-tracing builder (right
  after the second 3840 x 2160 surface). Windows recorded an application crash of boot_image.exe in KERNELBASE.dll
  with code 0xe06d7363 (a C++ exception that nothing caught). No device call is logged between the surface and the
  end. Which code threw it, and what it was given, is not measured.
- Windows also recorded two LiveKernelEvent 141 reports (a graphics hang report) at 22:36:40. Their attached dumps
  are named WATCHDOG-20261125-2149 and -2150 (the day before), and the System log holds no driver event from these
  minutes; so they look like older reports sent now, not a failure of this run. Not established.

Also noted, not followed: the tool connect_imports now ends with a Windows heap-corruption stop (0xc0000374)
before printing its report, with and without the installation folder.

Follow-up, game tests 22:39, 22:40, 22:42 (all FAIL at the same step, the copy's folder unchanged; recording only,
nothing answered differently): boot_image.cpp now records every C++ exception (its type names, a number's value,
and the calls that led to it) and every text written for a debugger (OutputDebugString); d3d12_xs.cpp records a
refused D3D12SerializeVersionedRootSignature (the description's parts and d3d12.dll's reason), the answer staying
d3d12.dll's.
- What is thrown: a `long`, value 0x80070057 (E_INVALIDARG), thrown inside the installation's XboxBvhBuilder.dll,
  called from the program's construction of the builder (returns to image+0x2479455).
- Why (the builder's own code, read from the copy: the path that ends in the throw follows a failed
  D3D12SerializeVersionedRootSignature): the builder describes a root signature of version 1.1 with three
  parameters (a shader-resource view, an unordered-access view, 16 constants, all registers 0, visible to all) and
  root signature flags 0x3000000. d3d12.dll refuses it: "Unsupported bit-flag set (root signature flags 3000000)".
  The builder then writes "D3D12 XDXR Error: Unexpected internal Failure:
  D3D12SerializeVersionedRootSignature(&desc, &pRootSignatureBlob, nullptr)" and throws.
- The two bits 0x1000000 and 0x2000000 are not among the PC's root signature flags. They are console additions to an
  otherwise public description. What they mean is not known: nothing in the executable or the builder reads them
  back; they are for the console's own graphics library.

Follow-up, game tests 22:47 and 22:48 (both stop about 5 s in; the copy's folder unchanged):
- The installation's builder carries the same two bits in the root signatures inside all 52 of its own shaders
  (measured: every RTS0 part of the 52 shader containers in XboxBvhBuilder.dll has flags 0x3000000). The bits were
  part of how those shaders were built, not something the builder adds on its own.
- vkd3d-proton writes a root signature description with these flags unchanged and, when it is created, logs
  "Ignoring root signature flags 0x3000000" (its source: unknown flags are noted, not refused). With the
  serializer taken from the same library as the device (d3d12_vk.dll), the builder's root signature is created
  (22:47). The next stop was device slot 62, which the shell did not provide.
- Device slot 62 (public description D3D12_COMPUTE_PIPELINE_STATE_DESC, docs/exe-map/SHADER-PATH.md) now makes a
  compute pipeline on the PC device when the shader is a plain PC shader (DXIL, no console part). At 22:48 the
  PC device refuses the builder's first one (5,136 bytes) with E_FAIL; vkd3d-proton's shader converter
  (dxil-spirv) logs "Unhandled instruction!". The builder throws that error.
- Why (dxil-spirv source, and the builder's 52 shaders read by an own reader of their DXIL bitcode): dxil-spirv
  reads every LLVM instruction kind these shaders use except one, `insertvalue` (record 27). Five of the 52 shaders
  use it (13, 8, 16, 16 and 64 times); the refused one has 13. The newest dxil-spirv on GitHub (b540c8a, the same
  commit vkd3d-proton uses) does not read it either.
- Not changed: nothing of the builder; the shaders are given to the PC device as they are.
## 2026-11-26 - the builder's shaders call the console's own shader functions (game test 23:13, measured)

- vkd3d-proton built from the fork (E:\vkd3d-fork, branch descriptor-heap-over-host-memory) with one change in its
  shader converter dxil-spirv: it now reads the LLVM instruction `insertvalue`. In the game test 23:13 (stops about
  5 s in, the copy's folder unchanged) the builder's first shader passes that point. dxil-spirv then stops with
  "Function 'xbox.global_store_dwordx4_with_cache' is declared but has no definition", and the builder throws
  E_INVALIDARG from device slot 62.
- Why (the builder's 52 shaders read from the copy with an own reader of their DXIL bitcode, names of the functions
  each one declares but does not contain): beside Microsoft's public `dx.op` functions, the shaders call 33
  functions whose names begin with `xbox.`. They are named after AMD GPU instructions and operations: bit-field
  insert, three-way minimum/median/maximum, lane id, ballot, lane read and swizzle, conditional mask, byte align,
  packed 16-bit minimum/maximum, bit count, loads and stores at a GPU address "with cache", scalar loads, atomic
  add/sub/fmin/fmax at an address, a typed load. 17 of the 52 shaders use `xbox.global_load_dword_with_cache`.
- So the builder's shaders are DXIL with console functions in them, not plain PC shaders. On the console these
  functions are supplied by the console's shader compiler in its graphics library. What each function's arguments
  mean is not established; only the names and the types are read.
- This corrects the earlier note (22:39) that the builder's shaders are "plain PC DXIL".- Follow-up (same day, the builder's 52 shaders read again): every `xbox.` function is called with one fixed first
  number, an operation number like the one Microsoft's public shader functions take. These numbers are not
  Microsoft's public operation numbers (bit-field insert is 23 here and 53 in Microsoft's list; the address loads,
  stores and atomics are 355 to 369, beyond Microsoft's list): the console numbers them itself, and the names say
  what they do. 64-bit lane masks are passed as pairs of 32-bit halves, which is what the shaders build with
  `insertvalue`. Loads, stores and atomics take a 64-bit GPU address; the two "cache" inputs of every load and
  store are left undefined at every call, so no cache setting is passed. Where these functions' code lives on the
  console (the console's own graphics library) is not in any file of the installation that may be opened.
## 2026-11-26 - the shell is called the weave (game test 23:50)

ExCorvus's find (ATTRIBUTION.md item 14): by its code the shell is a shell, but it is not wrapped around the
executable, it is woven all through it. The project now calls it a shell-based weave. The folder `shell/` is now
`weave/` (build: `weave\build.cmd`), the code's namespace is `whiwhi::weave`, and the word is changed in the code,
its comments and log texts, the scripts and the docs. Windows' own word PowerShell is unchanged. ExCorvus's own
words keep the word she used, and so do the dated entries before this one: there, `shell/...` paths mean `weave/...`.

Check (visible game test 23:50 on the renamed build, the copy's folder unchanged): the run stops at the same place
as the run of 23:13 - the same throw inside the installation's XboxBvhBuilder.dll after device slot 62, through the
same calls into it from the program, with the same counts in the summary. The log differs in one line only, a
measurement that was switched on at 23:13 and not at 23:50, apart from the boot tool's own code offsets, which moved
with its changed texts. The rename was one commit (735), by ExCorvus's exception to one file per commit and to the
game-test gate; the docs followed one file per commit (736-753).
## 2026-11-27 - how many lanes the builder's shaders were made for, and what the PC side does with it (measured, no run)

Read from the installation's XboxBvhBuilder.dll (read-only; numbers only, tools in the agent's temp folder):
- All 52 shaders are compute shaders. Their PSV0 part leaves the lane count open (minimum 0, maximum any); none
  declares a WaveSize the PC way.
- Every shader carries one named metadata entry a PC shader does not have, `xbox.compiler.options`: the options
  the console's shader compiler (`dxcxbox 2504.2509.11601.10011`) was given. In 42 of the 52 it holds the switch
  `__XBOX_ENABLE_WAVE32`. All 35 shaders with thread groups of 32 have it, among them the one the PC device refused
  at 23:13 (5,136 bytes); so do six of the seven with groups of 1,024 and the one with a group of 1. The ten without
  it have groups of 64 (4), 256 (1), 512 (4) and 1,024 (1).
- So the "64" in names such as `xbox.Ballot64` is the width of the answer (a 64-bit lane mask), not the lane
  count. Which lane count a shader without the switch runs with on the console is not written in it; that it is
  64 follows only from the switch's name (inferred).
- Her card (vulkaninfo): subgroup size 64 by default, 32 to 64 possible, and a compute shader can require one
  (subgroupSizeControl, computeFullSubgroups, requiredSubgroupSizeStages includes compute).
- vkd3d-proton (libs/vkd3d/state.c, the stage setup for a shader that uses lane operations): with no WaveSize in
  the shader it allows a varying lane count and leaves the choice to the driver. Nothing reads the console's
  switch, so whether a shader made for 32 lanes runs with 32 is not decided by anything that knows what it was
  made for.
- Not changed: nothing. The step this points to, taking the console compiler's switch as the lane count the
  shader requires, is for ExCorvus to decide.
## 2026-11-27 - the lane count taken from the console compiler's switch (game test 00:04)

- vkd3d-proton's shader converter (dxil-spirv, in ExCorvus/dxil-spirv, not yet committed there) now reads the
  console compiler's options that every builder shader carries (`xbox.compiler.options`). When a shader has no lane
  count of its own (no WaveSize tag), it asks for 32 lanes where the options hold `__XBOX_ENABLE_WAVE32` and 64
  where they do not. Her card offers both (vulkaninfo: subgroup size 32 to 64, size control for compute).
- Game test 00:04 (visible, the copy's folder unchanged): FAIL, the same stop as 23:13 and 23:50. The first shader
  the builder hands over (5,136 bytes) is refused at a console memory function,
  `xbox.global_store_dwordx4_with_cache`, which the converter does not know. The run ends before its report.
- So this run cannot show whether the lane count is taken: the converter stops before the shader is finished.
  Not shown either way; left as it stands.
Follow-up, game test 00:12 (visible, the copy's folder unchanged; FAIL about 5 s in):
- The converter now writes the two console stores the first builder shader uses
  (`xbox.global_store_dword_with_cache`, `xbox.global_store_dwordx4_with_cache`: 4 or 16 bytes to a GPU virtual
  address; the last two arguments are taken and not interpreted). With them that shader (5,136 bytes) is accepted:
  device slot 62 answers 0x0, a compute pipeline made by the PC device. That the pipeline does what the console's
  does is not shown: it has not run yet.
- The builder then hands over its next shader (7,876 bytes). It uses two console loads,
  `xbox.global_load_dwordx3_with_cache` and `xbox.global_load_dwordx4_with_cache`; the converter does not know
  them yet, the device answers 0x80070057 and the builder throws. That is the new stop.
- The lane count change is in the same converter; this run still cannot show whether it is taken.
## 2026-11-27 - all builder shaders through the translator at once, and the next stop (game test 00:22)

- A checker outside the repository (in the user's temporary folder, bvh_check) reads XboxBvhBuilder.dll
  from the copy into memory, finds its 52 shader containers and passes each through dxil-spirv as vkd3d-proton does
  (buffers by GPU address, root constants as push constants). Nothing of the file or of the translated code is
  written anywhere. Before any change it agreed with the game test of 00:12 on both shaders that run reached
  (the 5,136-byte one accepted, the 7,876-byte one refused for the 16-byte load).
- Taught in the fork's dxil-spirv after that: the loads of 4, 8, 12 and 16 bytes and the constant load, the
  12-byte store, atomic add and subtract, float atomic minimum and maximum, Min3 / Med3 / Max3 (float and
  unsigned), BFI, V_ALIGNBYTE_B32, V_PK_MIN_F16 / V_PK_MAX_F16 and S_BCNT1_U64. The float atomic minimum and
  maximum need VK_EXT_shader_atomic_float2, which vkd3d-proton did not turn on; the fork now turns it on when the
  card has it (this card: shaderBufferFloat32AtomicMinMax = true).
- Checker: 41 of 52 accepted. The 11 others stop at lane functions (LaneSwizzle 7, MakeUniform 3; held, they
  depend on the lane count) and one typed load. "Accepted" says the translator understood a shader, not that the
  shader computes what it should.
- Game test 00:22 (run-20261127-002228; FAIL about 5 s in, the copy's folder unchanged): four builder pipelines are
  made (5,136, 7,876, 5,504 and 18,748 bytes, all 0x0), the second of them the one that stopped the run of 00:12.
  Then an access violation: execution at an address in ordinary memory (the bytes there look like a pointer, not
  code), called from 0x7ffd2920ae8a. That address lies in none of the libraries whose load the log names; which
  library it belongs to was not recorded. Not chased (it may be a binding symptom, rule of 2026-11-26).
Follow-up, game test 00:24 (run-20261127-002450; boot_image now names the library each stack word near a fault
points into): the same four builder pipelines are made, then an access violation inside AMD's Vulkan driver: a
read at an address made of text bytes, at an instruction whose stack words point only into amdvlk64.dll
(+0xfdae8a, +0xfdad80, +0xfce7cf). +0xfdae8a is the calling address of the run of 00:22, so both runs fail in the
same place of the driver, while the fifth pipeline is being made. The driver's own process failed; the machine and
the display stayed up. Which shader the fifth pipeline holds, and whether the translated code handed to the driver
is valid, was not measured.
Follow-up, game test 00:28 (run-20261127-002835): the same build, but the translator without the lane count taken
from the console compiler's switch (that change was held and not committed, but it was in the translator of the
runs of 00:04, 00:12, 00:22 and 00:24). Measured: no fault in the driver. 20 builder pipelines are made, among them
the fifth one (29,996 bytes) during which the driver failed twice with the lane count set. The run then stops where
expected: the 21st shader (8,188 bytes) uses MakeUniform, a lane function not taught yet, and the builder throws
E_INVALIDARG. So the driver failure came with the lane count the translator asked for: with it, the driver
failed; without it, the driver made the pipeline. Why, was not measured. The lane-count change stays held.
Follow-up, lane functions (game test 00:40, run-20261127-004049; FAIL about 5 s in, the copy's folder unchanged):
- Taught in the fork's dxil-spirv, all working from the lane number and lane count the driver chose (none assumes
  32 or 64): GetLaneID, ReadLane, MakeUniform (i32, i64), LaneSwizzle, V_CNDMASK_B32, Ballot64, MBCNT64,
  WaveMin_U32. How LaneSwizzle and V_CNDMASK_B32 are called was read from the shaders (in memory, to the screen
  only): LaneSwizzle gets the patterns 30, 60, 120, 240, 480, which as AMD's ds_swizzle bit-mask encoding read
  lane&~1, (lane&28)|1, (lane&24)|3, (lane&16)|7 and lane 15 within each 32 lanes; each is followed by
  V_CNDMASK_B32 with the lane masks 0xAAAAAAAA, 0xCCCCCCCC, 0xF0F0F0F0, 0xFF00FF00 (both halves) and the values
  {0, 1}. Together these are the steps of a running sum across lanes, so the reading holds for both (inferred
  from use).
- Checker: 51 of 52 accepted; the one left uses TypedLoad.
- Game test: 31 builder pipelines made, none refused. Then the driver fails again at amdvlk64.dll+0xfdae8a (the
  same place as at 00:22 and 00:24) while the 32nd is made. The translator set no lane count in this run. So that
  place in the driver is not reached only through the lane count. Which shader the 32nd pipeline holds was not
  recorded.
Follow-up, the typed load (game test 00:49, run-20261127-004956; FAIL about 5 s in, the copy's folder unchanged):
- xbox.TypedLoad.i32 has the shape of dx.op.bufferLoad (handle, index, a result of four values and a status). In
  the one shader that uses it, the handle is a raw buffer (DXIL resource kind 11) passed by GPU address and the
  last argument is 65 at both calls. The formats the program uses are the PC's DXGI numbers (28, 39, ... in every
  log), and DXGI 65 is A8_UNORM, one byte; the index is built as "x3 + ..." and "x9 + ...", and the shader keeps
  only the low four bits of the result. Taught as: the byte at byte offset index, as an integer in the first
  value (inferred from these fits, not written anywhere); other formats and buffer kinds are refused.
- Checker (its root-constant limit raised from 16 to 64 words, a limit of the checker only): 52 of 52 accepted.
- Game test: 31 builder pipelines made, none refused, then the driver fails in the same place as at 00:40, while
  the 32nd is made. So the driver failure does not depend on which builder shaders the translator understands.
Follow-up, which shader (game test 00:54, run-20261127-005424; the weave now names each shader before its pipeline
is handed to the PC device, by size and the first 8 bytes of the container's checksum):
- The 32nd pipeline, during which the driver fails, holds the builder's largest shader (74,508 bytes, position 20
  of 52 in the file). The failure lies in the driver's own program code while the pipeline is made, before
  anything runs on the GPU (an access violation in amdvlk64.dll reading an address made of text bytes).
- Its translated code asks for no Vulkan feature that the 31 pipelines made before it did not ask for (Shader,
  Int64, GroupNonUniform, its arithmetic and ballot parts, the Vulkan memory model, physical storage buffers, float
  atomic minimum/maximum; each is used by at least one of the 31, all of which the driver made). The driver reports
  every one of them as supported.
- What sets it apart: its translated code is 34,003 words long, more than twice the largest of the 31 (16,304).
  Whether size or something in its content leads the driver's compiler into the fault was not measured.
Follow-up, 2026-11-27 ~01:30 - the driver fault reproduced outside the program (a test tool, not in the repository):
- A small tool reads the builder library fresh from the copy into memory and makes its compute pipelines the way
  the builder does in a game run: one device of the same graphics library build (the fork's, from 00:49), the
  builder's one root signature (as recorded at 23:07: version 1.1, flags 0x3000000, root SRV, root UAV, 16
  constants), the shaders in the order the builder made them at 00:54 (32 measured, the other 20 in file order -
  the tool's choice). Nothing is dispatched; nothing of the shaders is written anywhere.
- Result, seven runs: the first 4 pipelines are made; making the 5th (29,996 bytes) faults in the driver at
  amdvlk64.dll+0xf0a3d4, reading address 0x6e6f69746f5d - the same instruction and the same address as in the game
  runs (00:24 on the 5th; 00:40, 00:49 and 00:54 on the 32nd). The address's bytes are text ("]otion"); that text
  is not in the builder library, its shader, the driver file or the graphics library file.
- Not the reason (each tried, same fault on the 5th): the root signature taken from each shader's own RTS0 part
  instead of the builder's (each shader's RTS0 part differs byte for byte from the builder's serialized one, same
  meaning not checked); feature level 12_0 or 12_1; a 64 MiB stack for the thread that makes them.
- Open: why the game runs since 00:28 get past the 5th and the tool does not. Differences left: what the program
  and the weave have made on the device before the builder, and the driver's own cache per program (guess).
Follow-up, 2026-11-27 ~01:15 - the driver fault found: a value the translator left unwritten (game test 01:13):
- The Vulkan SDK's validator (spirv-val, fed through a pipe in memory, nothing on disk) found 3 of the 52 translated
  builder shaders invalid: 29,996, 74,508 and 34,020 bytes - the one the tool faulted on, the one the game runs
  faulted on, and one not reached yet. In each, a calculation uses an ID that is never defined.
- That ID is the result of `llvm.copysign.f32(1.0, x)` (the sign of x as +1/-1; the shader takes 0 where x is 0).
  It is a plain LLVM function, not a console one. dxil-spirv passed over every `llvm.` call without a word (written
  for markers like llvm.lifetime that compute nothing), so the result was never written and the driver read
  whatever lay in memory - text, taken as an address.
- Changed in the dxil-spirv fork (not yet committed there): llvm.copysign.f32 is translated (the magnitude bits of
  the first value with the sign bit of the second); an `llvm.` call that produces a value and is not known is now
  refused with an error instead of passed over. Validator afterwards: 52 of 52 valid.
- The test tool (one device, builder order, each shader's own root signature): 51 of 52 made, no fault. The one
  refused is 38,248 bytes: xbox.TypedLoad on a buffer that its root signature hands over through the descriptor heap,
  where the translation taught so far covers only a buffer passed by its GPU address. (The tool's first attempt with
  the builder's one recorded root signature was wrong: the builder has more than one; 37 shaders use buffers it
  lacks.)
- Game test 01:13 (visible, the copy's folder unchanged): FAIL - the builder makes 48 pipelines without a fault (up
  to here 31) and stops at the 49th, that same 38,248-byte shader, refused the same way; the builder throws.
## 2026-11-27 - two changes to the shader translator offered upstream

ExCorvus decided to offer the two changes that are not Xbox-specific to dxil-spirv itself (the shader translator
inside vkd3d-proton), each with a full description of the problem, how it showed up, the change and how it was
tested:
- https://github.com/HansKristian-Work/dxil-spirv/pull/384 - `llvm.copysign.f32`, and LLVM helper calls that
  return a value are refused instead of skipped (the skip left a value unwritten and crashed the AMD driver).
- https://github.com/HansKristian-Work/dxil-spirv/pull/385 - `insertvalue`, with the fix for `extractvalue` on a
  structure that has no meta entry.
Both branches are built on upstream's newest state (b540c8a) and build there. Both texts say what is not shown:
the shaders pass the validator and their pipelines are made, but nothing of them has run, so correct results are
not checked; and the public compiler produces neither case, so no test of upstream's usual kind is added. The
Xbox compiler's own functions and the vkd3d-proton float-atomics change are held back until the builder runs.
## 2026-11-27 - the checker's "52 of 52 accepted" was a false pass (measured)

The shader checker (a tool outside the repository that runs the builder's 52 shaders, read from the copy in
memory, through the translator) handed every buffer of every shader to the translator as passed directly by GPU
address. That was the checker's own simplification, not what the shaders say. `xbox.TypedLoad` was then taught
only for that case, and the checker reported 52 of 52 accepted. The shader that uses it (38,248 bytes) takes its
buffer through a descriptor table in its own root signature, inside the builder library. With the real root
signatures (the driver test tool, and the game test at 01:13) it is refused. So the 52 of 52 held only because of
the checker's simplification: a pass made by a stitch in the test, not by the translator. No code of the weave is
involved; the refusal happens while the pipeline is made, before any descriptor exists.
Next (ExCorvus agreed): the checker takes each shader's own root signature, and is run again to see whether other
shaders were also passed only by the simplification; then TypedLoad is taught the descriptor-table path.
## 2026-11-27 - the builder's 52 shaders made with their own root signatures, and the first passing game test with the installation's builder (game test 01:34, measured)

- The driver test tool (outside the program; it reads XboxBvhBuilder.dll from the copy in memory and hands every
  shader, in the builder's own order, with the shader's own root signature, to vkd3d-proton on one device) ran
  with Vulkan's validation layer on. Before the change below: 51 of 52 made, no message from the layer; the one
  refused is the 38,248-byte shader with xbox.TypedLoad, whose buffer (u0, a raw buffer) comes through the root
  signature's descriptor table, not by GPU address. The checker's earlier "52 of 52" had hidden that (entry above).
- A first attempt to read that buffer through the table was reported by the layer
  (VUID-VkShaderModuleCreateInfo-pCode-08737: the access's type did not match the buffer's) and made the driver
  fault in the tool. So the layer does report, and a translation the layer reports is one the driver may fault on.
  Cause: the translator's first pass, which decides how each buffer is declared, did not know TypedLoad.
- Taught in the translator (dxil-spirv fork, commit b046daf6; vkd3d-proton fork 0bb92ce7): the first pass counts
  TypedLoad as a read of a byte address, and TypedLoad reads the 32-bit word that holds the byte through the
  table's buffer. Tool afterwards: 52 tried, 52 made, nothing from the layer, no fault.
- Game test 01:34 (visible, all files committed): **PASS**. Alive 60 s, the copy's folder unchanged, frame token
  1,584, 4,096 pipelines, 17 calls answered "not provided", one new progress report (longest unchanged 6.0 s).
  The installation's own builder is constructed: 53 compute pipelines of its PC shaders made by the PC device.
- What this does not show: that the builder's shaders compute the right thing. None of them has run yet.
- Next stop seen in the same run: device slot 62 is asked for a compute pipeline of a console shader (1,264 bytes,
  with the console part), returning into a library outside the executable (address 0x7FFD91A179F2; which
  library is not identified - the run did not record library start addresses). Answered "not provided".
- Also in the log, as before: the weave's own shader translator refuses some pixel shaders ("a texel read whose
  values go to an instruction the pass cannot type"). Not looked at.
Correction, game test 01:39 (PASS, same counts in kind; frame token 1,473, 8,865 pipelines): the 1,264-byte console
shader for device slot 62 does **not** come from a library outside the executable. The address in the 01:34 line
was read inside the routine that logs only once, so it named that routine's caller, not the program's call. Read
at the call itself, it is the executable: image+0x247fe6d, right after the call at 0x247fe66 in fn 0x247fd30, the
program's own compute-pipeline path (docs/exe-map/SHADER-PATH.md, row 62). So the next stop is the program's own
compute shaders, which carry the console part (PRIV); the weave does not make those yet.
## 2026-11-27 - what the program's own compute shaders carry (game tests 01:44 and 01:46, measured)

- Device slot 62 now names, for each console compute shader, its parts and the numbers in the DXIL part's header
  (numbers only). In both runs every console compute shader (10 and more per run, fewer than 100) carries the same
  seven parts: SFI0, ISG1, OSG1, PSV0, HASH, DXIL, PRIV. There is no RTS0 part.
- The DXIL part states a compute program (kind 5) of shader model 6.6, magic "DXIL", DXIL version 1.6. Its header
  says the code is 4 bytes long, and those 4 bytes are the letters "NOBC". So the PC part does not carry the
  program's LLVM code: where it would be, the shader says "no bitcode". In the 1,460-byte example the DXIL part
  is 816 bytes; what the roughly 790 bytes between its header and "NOBC" are is not read yet.
- What this means: the PC part of these shaders is a description without the program. A PC translator, LLVM
  included, has nothing to translate in it. Where the program's code for these shaders is, is not known: the
  220-byte PRIV part is too small to be it by size alone, which is an inference, not a reading.
Follow-up, game test 01:50 (PASS): the roughly 790 bytes in the DXIL part are the same directory the graphics
shaders carry (weave/shader_program.hpp, docs/exe-map/SHADER-PATH.md). Read with the weave's existing reader, three
console compute shaders (1,356, 1,264 and 1,460 bytes) each have three entries (kinds 0x12, 0x0D and 0x07, of 16,
roughly 550-700, and 28 bytes); the 0x0D block is packed (525-674 bytes) and unpacks to a module of 1,435-1,675
bytes laid out like the graphics modules, with its number at +0x70 (the place seen before in a compute module).
In it stands the program in the console's instruction set: 35, 49 and 66 instructions (196-380 bytes), each walk
ending exactly on the end-of-program word. So the program's own compute shaders carry their code as console GPU
instructions, the same form as its graphics shaders, and no PC code.
## 2026-11-27 - the program's named root signatures do not describe where its shaders' table resources sit (game test 02:04, measured)

Asked before changing how translated shaders bind: can a translated shader use the root signature the program
names for its pipeline exactly as it is? For that, the named signature's descriptor table would have to hold, at the
place where the shader's own tables put a resource, a range of that resource's class. Two claims were added to the
table check (`WHIWHI_SHADER_CHECK`, weave/d3d12_xs.cpp) and measured in game test 02:04 (PASS, 60 s, the copy's
folder unchanged; 1,540 table resources of the program's vertex and pixel shaders):

- With the place counted in 32-byte records (word 1 / 8, how the program fills its tables, DESCRIPTORS.md C.2):
  994 checks held, 1,593 did not (a resource whose record size is 8 words is counted twice in these numbers).
- With the place counted in records of the resource's own size (word 1 / low byte of word 4): 4 held, 489 not.
- Unchanged from 2026-11-26: the named table lists the shader's register for 216 of the 1,540.

So the table ranges of the named root signatures are mostly not where the shaders' resources are, by register or
by place. What does hold for every shader is the part about parameters (their number, kind, the constants'
registers and counts, the root descriptors), measured on 2026-11-26. On the console, the program's shaders find
their table resources by their own tables (parameter and place), not by the ranges of the root signature.
## 2026-11-27 - the program's own root signatures in the weave's pipelines, first run (game test 02:23, measured)

Built (not committed: the test failed): the weave no longer uses a layout of its own for the program's graphics
pipelines. Each root signature the program's own code creates is made on the PC with the same parameters in the same
order, with each parameter's number as the register space of what its shaders read (a table's place k = register k);
the translated shaders name their resources that way, from their own tables; a pipeline uses the program's root
signature and is set on the PC list as the program names it. Root signatures a library creates (the installation's
builder) are made as given. 27 of 27 sample tests pass.

- **The graphics driver failed** (rule 7: written first): about 60 s in, boot_image.exe ended inside the AMD Vulkan
  driver (amdvlk64.dll +0xf22645, status c0000409, Windows' fail-fast stop; Windows Error Reporting, 02:24:00). The
  machine and the desktop stayed up. The last line before it is vkd3d-proton's "Invalid primitive topology type #13":
  a pipeline description names primitive topology type 13, which the public list (0 to 4) does not have. That
  message did not appear in the run before (02:04). The copy's folder is unchanged.
- The four root signatures the program created were made on the PC renamed (92, 116, 1304 and 1280 bytes).
- What the pipelines refused, each reason once: a vertex shader reads a register holding a table's or buffer's
  address as a number (s9); a sampler taken from a sampler table at a place computed at run time; a constant buffer
  at place 3 of a table whose root signature range has 2 places (also 2 of 2, 1 of 1); a resource taken from the
  descriptor heap by number; a fixed sampler. 2,052 pipelines were made (16,384 in the run before, made against the
  weave's own layout and never drawn).
- So, measured: the program's shaders read places past the ranges its named root signatures give their tables
  (as the 02:04 entry found from the other side); some shaders compute a sampler's place at run time; a vertex
  shader uses an address as a number. Nothing was changed after this run.
Follow-up, game test 02:33 (the same build plus one record: every pipeline description whose primitive topology
type is not one of the public 0 to 4; behaviour unchanged). The run ended the same way, about 58 s in, in the AMD
driver after vkd3d-proton's "Invalid primitive topology type #13". The copy's folder is unchanged.
- In the whole run one description names a type outside 0 to 4: type 19, near the end, from the program's own
  pipeline path (the call returns to image+0x2479a8d, fn 0x2479760). vkd3d-proton prints that number in hex: 0x13 is
  19, so its message is about this description (inferred from the number; that this one request was made, and not
  refused, is not shown by the log). All pipeline descriptions of the program have the same 15 subobjects (root
  signature, the five graphics shader stages with only the vertex and pixel ones filled, blend, sample mask,
  rasterizer, second depth-stencil, sample description, input layout, topology type, render-target formats,
  depth format).
- Read in the executable: the description is put together in the program's draw path (fn 0x32520, which calls fn
  0xb5a5d0 at 0x3275f). There, at 0x32710-0x3273e, the program turns the topology number set on the list into a
  class of its own for the pipeline's key: number 1 stays apart, 2 and 3 become 2, 0x11 stays 0x11, any other number
  below 0x20 becomes 4, and 0x20 and above become 0x20. 0x11 (17) is the topology number not on the public list
  that the program sets on its lists (seen in earlier runs; the weave holds draws while it is set). Where that class becomes the
  description's type 19 is not read (fn 0xb5a5d0 hashes the key and hands a request on; the request is filled
  elsewhere).
## 2026-11-27 - the program's topology numbers 0x11 and 0x13 are the AMD rectangle list and quad list (read in the executable)

- The renderer's state keeps the topology number at +0x1237d of its context object; 211 instructions in the
  executable read or write it (list in a local file). 39 places write 0x11 and 2 write 0x13; the others write the
  public numbers. The draw path (fn 0x32520) passes it to command-list slot 20 (IASetPrimitiveTopology) and sorts it
  into its own class for the pipeline key (previous entry).
- What the program draws with 0x11, read at one of the 39 places (0x124995): it sets 0x11, asks a vertex area of 3
  vertices of 24 bytes (call 0x517a290, 3 and 0x18), and writes three corners of the screen: (-1, 1), (-1, -1) and
  (1, -1), each followed by its other values; the fourth corner, (1, 1), is not written. Then it draws. Three corners
  of an axis-aligned rectangle, the fourth left to the hardware: that is a rectangle list.
- AMD's own numbering of hardware primitive types (public, in Mesa's register description
  src/amd/registers/gfx10.json, VGT primitive type): DI_PT_RECTLIST = 17 (0x11), DI_PT_LINELOOP = 18, DI_PT_QUADLIST =
  19 (0x13), DI_PT_QUADSTRIP = 20, DI_PT_POLYGON = 21. The program's two extra topology numbers are exactly AMD's
  rectangle list and quad list. The public D3D12 numbers it also uses (1 to 5, 10 to 13, 33 and above) are D3D's
  own. That the console's library passes 0x11 and 0x13 to the GPU as these hardware types is inferred from the
  numbers and from what the program draws with 0x11.
- The one pipeline description with topology type 19 (previous entry) therefore names the quad list (inferred:
  the same number, 0x13).
- On a PC: AMD's hardware has these primitive types, but Vulkan (and so vkd3d-proton) offers neither a rectangle
  list nor a quad list; the PC library has no number for them. Nothing was changed.
## 2026-11-27 - can the PC reach the GPU's own rectangle and quad modes? (measured, chain: the executable, AMD's public code, the installed driver)

ExCorvus set the order: first the executable, then AMD's public documents, then the installed driver itself.
- The executable: 37 functions set the topology number 0x11 (rectangles) or 0x13 (quads). 33 of them set nothing
  else and test nothing before it; in three more, other numbers follow as separate draws, not as a replacement. One
  (fn 0x5178b90) has a triangle path and a rectangle path side by side; what chooses between them is not read. So
  the program has no path without these two modes: it expects them to be drawn.
- AMD's public driver code (GPUOpen xgl, icd/api/include/vk_conv.h): the table that turns a Vulkan topology into
  the GPU's own lists exactly Vulkan's eleven topologies. None leads to a rectangle or quad mode.
- The installed driver (the one Windows names for the RX 9070 XT, amdvlk.inf_amd64_1d6da6c2496b97d2\amdvlk64.dll,
  driver 32.0.32029.2010), read only: its own list of Vulkan topology names has the same eleven. The word "RectList"
  appears many times inside the pipelines the driver keeps for its own work (copies and clears), so the driver uses
  the GPU's rectangle mode itself. Of the 244 extensions the driver offers (vulkaninfo), none is about rectangle or
  quad lists. The driver keeps its extension names in a form a plain text search does not find, so the offered list
  is taken from vulkaninfo, not from the file.
- Result: the GPU and its driver know rectangles; nothing in the PC's graphics interface reaches them from outside.
  On the PC they have to be drawn as triangles: quads by an index list, rectangles by a small extra shader that
  makes the fourth corner (v0 + v2 - v1).
## 2026-11-27 - rectangle and quad pipelines taken as triangle pipelines; the next stop is the audio device (game test 02:57, measured)

- Change (vkd3d-proton fork, libs/vkd3d/state.c): a graphics pipeline whose topology type is the Xbox Series
  rectangle-list (0x11) or quad-list (0x13) number is made as a triangle pipeline, with a warning in the log. The
  GPU rasterizes both as triangles. Draws with these topologies are still held by the weave (they need the
  topology turned into triangles when they are recorded: steps 2 and 3, not built).
- Game test 02:57 (run-20261127-025735, visible, the copy's folder unchanged): FAIL. "Invalid primitive topology
  type" is gone from the log and the AMD driver no longer ends the run. The program set pipelines on its lists
  (4 times) and asked for draws; draws while topology 0x11 is set were held (32 counted). 32 pictures were
  presented, frame token 1725. Calls reached for the first time: command list slots 44, 47, 48, 70, 75, 126, 142
  and device slot 81 (answered not implemented), and a console compute shader of 1376 bytes through slot 62.
- The run ends where the program stops itself: an int3 at image+0x43ad94e in its audio setup. The order in the
  log: ApuCreateHeap (answered, 477,102,080 bytes), AcpHalAllocateShapeContexts (350 contexts), ApuAlloc, then
  AcpHalCreate, which the weave answers "not provided" (E_NOTIMPL, no handle). The function the setup calls at
  that point (fn 0x43aec40) returns false and the next instruction is the int3. So the program does not go on
  without its audio device. Earlier runs ended or were measured before the program got this far.
## 2026-11-27 - the program's audio setup, read in the executable (first reading, measured)

ExCorvus: audio next, and "answering it silently might be a trap". So first what the program puts in and reads
back, before any answer. Read in fn 0x43aec40 (the setup) and the places that use the same globals.
- The executable imports nothing for sound except AcpHal.dll and xapu.dll (no XAudio2, no Windows audio). All of
  its sound goes through the audio device. (The installation's Bink library uses XAudio2 itself.)
- Order in fn 0x43aec40: the status word at 0x9ae98c8 is set to 0; AcpHalAllocateShapeContexts with a block at
  0x9ae98d0 asking for 350 (0x15e) records; the 350 x 64 bytes are zeroed; 350 flag bytes set to 1; a table of
  350 x 32 bytes at 0x9ae9938; ApuAlloc of 0x222e00 bytes (kind 2), cut into 350 pairs of 0x1700 and 0x200
  bytes (one pair per record); AcpHalCreate(&0x9ae98b8); the object's slot 0 with 0x1000, 0x1000;
  CreateEventA (manual reset, not set) at 0x9ae98c0; wait while the status word is negative (Sleep 10); then
  the object's slot 0x10 with opcode 2, 0xf0f0f0f0, -1, a 4-byte block holding 0xc0, 0. The setup succeeds when
  that last call is not negative.
- The status word: the program writes it once (0, before the create) and only reads it afterwards: at start-up
  it waits while it is negative, at shut-down (fn 0x43ae840) while it is positive. So a device that never writes
  it does not make the program wait. This corrects docs/console-libs/acp-xapu.md section 3.1, which inferred that
  a success without the console driver would hang here for ever. What the word means is still not known. The
  event at 0x9ae98c0 is only used at shut-down.
- The 64-byte records are filled by the program's per-packet feed (fn 0x785d0, fn 0x78120) with packed bit fields
  (for example bits 20-23 of the dword at +4 set to 4, bits 22-26 of the dword at +0 set to 0x17, the top bit of
  byte +7 set) and 32-bit APU addresses of the record's two buffers at +0x1c and +0x20. They have the form of a
  hardware descriptor for the console's audio processor, not of a library call. Their meaning is not in the
  executable.
- No codec name (Opus, XMA, AAC) appears in the executable's text.
- Also corrected: the table in section 6 of acp-xapu.md is older than the weave: AcpHalAllocateShapeContexts,
  ApuCreateHeap, ApuAlloc and the address functions are answered with real memory now (weave/acp_hal.cpp).- Follow-up (same day): fn 0x55cbd10, called by the per-packet feed (fn 0x785d0) with a buffer and its size
  before the records are filled, walks the data in packets of 2048 bytes. Per packet it requires the low 3 bits
  of byte +2 to be 1, takes the top 6 bits of byte +0 times 512 as a sample count, and steps
  (byte +3 + 1) x 2048 bytes to the next packet. Every one of these fields is where the public XMA2 packet
  header has it (frame count 6 bits, 512 samples per frame, packet metadata 3 bits = 1, packet skip count), so
  the data this path hands the audio processor is XMA2 (measured against the public format). ExCorvus knows the
  audio library to be Opus; the stream channel (xapu, opcode 3) submits blocks of 960, which is 20 ms of Opus
  at 48 kHz - not measured yet. So both formats may be in use (her view: music and voice lines may differ).
- Downloaded for that, outside the repository (rule 8), source only, nothing built yet: libopus (xiph.org,
  BSD, E:\third_party\opus at fed7c79) and FFmpeg, whose libavcodec has the public XMA1/XMA2 decoder (LGPL,
  E:\third_party\ffmpeg at 420f158).- Follow-up: the stream channel's buffer submit (fn 0x4f20ad0, opcode 3, called from a queue of pending submits
  in fn 0x4f20990). Per stream index the program has an input slot of 640 bytes at 0x9ae98a8 + index x 640 and an
  output area of 0x1e00 bytes at 0x9ae98a8 + 0x14000 + index x 0x1e00. It copies the packet without its first
  two bytes into the input slot and hands over: +0x24 = 0x3c0 (960), +0x28 = packet bytes, +0x2c = the input
  slot, +0x34 = channels (byte [obj+0x24]) x 0xf00, +0x38 = the output area, +0x1c = a float from [obj+0x18],
  +0x20 = [obj+0x20]. 0xf00 = 960 x 4 bytes, so the output asked for is 960 samples of 4 bytes per channel,
  up to two channels (0x1e00) - decoded sound written back into the program's own memory. So this channel is a
  decoding service whose result comes back to the program (measured layout; that the 4-byte samples are floats
  and that [obj+0x18] is the sample rate is inferred). 960 samples per packet is Opus's 20 ms at 48 kHz;
  that the packets are Opus is still not shown from the data itself. The channel is not reached in today's runs:
  XApuConnect comes after the AcpHal setup, which stops first.- Follow-up: the first step, the sound device's object (docs/console-libs/acp-xapu.md 3.1, re-read against the
  code). The program calls only four of its slots: [0] start (0x1000, 0x1000; negative = audio start-up fails),
  [0x10] the command door, [8] and [0x28] on the way down (results ignored). Of the commands only opcode 2 (setup,
  0xf0f0f0f0, block {0xc0}) has its result used (>= 0 = success). Opcode 0x12 (0xf1f1f1f1) is sent by fn 0x78120
  after it copied new data into one record's ring of 0x1700 bytes (the position at [record+0x30] wraps at 0x1700);
  its block is {voice, bytes >> 8}: "this many 256-byte units of new data for this voice". Opcodes 5 and 7 carry
  a stream id. The records' memory pointer (0x9ae9908) is used only by fn 0x78120 and fn 0x785d0 (and set up by
  fn 0x43aec40). Where the decoded sound goes - played out by the device itself, or read back by the program -
  is not read yet.- Follow-up: what the device gives back, read in fn 0x785d0 and fn 0x78120 (the only functions besides the setup
  that load the records' pointer 0x9ae9908). fn 0x785d0 starts a voice: it zeroes its 64-byte record and writes
  it field by field: a rate class in bits 27-28 of dword +4 by thresholds 24000 / 32000 / 44100 Hz, a channel
  bit 29, the ring size 0x17 in bits 22-26 of dword +0 (0x17 x 256 = 0x1700, the ring's size), a 4 in bits
  20-23 of dword +4, values from the stream's header into dwords +0xc and +0x10 and bits 12-13 / 17-19 of
  dword +4, a valid bit (top bit of byte +7), and the device addresses of the ring and of a second 0x200-byte
  area at +0x1c / +0x20. Before that it walks the stream's XMA2 packets (fn 0x55cbd10). fn 0x78120 then reads
  back two 5-bit positions in 256-byte units: bits 27-31 of dword +0 and the low 5 bits of dword +0x24. Neither
  is written anywhere in these functions (the record is zeroed at the start), so both are written by the device
  (measured: no write by the program in the functions that hold the pointer; that nothing else reaches the
  records is not shown). From their difference the program works out how much of the ring the device has used,
  refills that much and sends opcode 0x12. So the device must keep these positions current as it consumes the
  data. Where the decoded sound itself goes is still not read: nothing in these two functions reads decoded
  samples back (the 0x200-byte area is only copied between two records of the same stream).- Follow-up: where the stream channel's decoded sound goes (fn 0x4e64b10, the only other reader of the payload
  area 0x9ae98a8). Per stream it takes the count the device reported (the stream's state entry +0x334, in
  bytes, /4 = samples), reads that many 4-byte values from the stream's output area (0x9ae98a8 + 0x14010 +
  index x 0x1e00), multiplies each by 32767.0 and packs them to signed 16-bit (vcvtps2dq + vpackssdw) - so the
  device's output is float samples in -1..1 (measured: the constant 32767.0 at .rdata 0x615b954). The 16-bit
  samples go through fn 0x4e64f00 into a ring inside the program's own object (+0x100), then the stream's state
  is set to 4 (fn 0x4eaa940). fn 0x4e64f00 is the program's ring copy (a direction flag: 0 = into the ring, 1 =
  out of it); fn 0x78120 uses it with flag 1 to copy from a ring in its own object (+0x10) into a sound-device
  voice's 0x1700-byte input ring, and counts what it copied as bytes / 2 / channels ([obj+0x2004]) - 16-bit
  samples. So the sound device's voices are also fed 16-bit samples, not only XMA2 (measured for the counting;
  that the stream channel's ring and the voice's source ring are the same ring is NOT shown - the two objects'
  layouts differ). Picture so far: the stream channel decodes (960 samples per packet) and hands float samples
  back; the program turns them into 16-bit samples and gives them to the sound device's voices, whose mixing
  and output are the device's (not read). Nothing in the program reads mixed sound back.- Follow-up: the remaining commands. Opcode 5 (fn 0x43a73e0, magic 0xf6f6f6f6, block {voice}) is sent by fn
  0x78120 when a voice has not started, and the voice's table entry +0x10 is then set to 2: start a voice.
  Opcode 7 (fn 0x925e0, r8d = voice + 1, block {voice}; called by fn 0x78120, fn 0x92580, fn 0x50f2ae0) sets
  entry +0x10 to 0 and +0x18 to 1 (the value the setup gives a free voice): stop and free a voice. Opcode 2
  (setup) carries one constant, 0xc0; what it means is not readable from the program's side. The command door's
  form is the same everywhere: (object, opcode, magic or value, -1, pointer to a small block, 0). Nothing the
  program sends (commands, the 64-byte records, the setup) carries a volume, a mix or an output channel layout -
  in what was read the program gives the device no mixing instructions. fn 0x785d0 also writes device
  addresses of two more buffers into record +0x14 / +0x18 on one of its paths; what they are is not read.- Follow-up: the two extra buffers. On the XMA2 path fn 0x785d0 writes into record +0x14 and +0x18 the device
  address of the stream's own packet data (the pointer it walked with fn 0x55cbd10, after skipped packets; each
  required to be 2048-byte aligned), and the data's length in 2048-byte packets into the low 12 bits of dword +0
  (bytes >> 11, at most 0x7ff800 bytes). So these are the decoder's input, pointing straight at the program's
  packets, not an output area. Nothing read so far gives the program decoded XMA2 samples back.
- ExCorvus, on where the volume is (2026-11-27): "the volume is in the web"; "it's a weave because it is an
  active process while the game runs, but the programm itself is a web". The program is the web; the weave is
  the running process through it. So the volume is to be looked for inside the program, not added by the weave.
## 2026-11-27 - the measurements made repeatable: measure/ (first script: audio)

ExCorvus (2026-11-27): "we need to commit it in a way that people can repeat the step to here and independently
verify"; "basically if they have the game, they should be able to help". Until now most readings of the
executable were made with tools outside the repository (one of them a private local map that is never shared),
so nobody else could repeat them.

- New folder `measure/` (our own code; not part of the build or the game test, so the commit gate for weave/ and
  scripts/ does not apply - ExCorvus's choice): `pe_image.py` reads the executable named on the command line,
  read-only and in memory (sections, functions from its own `.pdata`, direct callers, rip-relative references,
  the number or offset held by one instruction); `audio.py` checks the statements of today's audio entries and
  prints `same` / `DIFFERS` for each. Only addresses and numbers are kept in the scripts, no instruction text.
- `python measure/audio.py <executable>` on this copy: 41 of 41 the same.
- Correction found by it: the payload area 0x9ae98a8 is used by four functions, not three. The fourth, fn
  0x5a87480, is the start-up initialisation of that data and only writes it (zero); the earlier reading had
  dismissed the hit as a false one because the tool used then decoded it wrongly. The statement "fn 0x4e64b10 is
  the only other reader" still holds.- Follow-up: measure/topology.py repeats the executable's part of the three topology entries (12 of 12 the same).
  Correction found by it: the entry above says "211 instructions in the executable read or write" the field
  +0x1237d. Counted again: 430 instructions address it; 211 of them store a byte into it, 189 of those a fixed
  number. The numbers of places writing 0x11 (39) and 0x13 (2), and of functions setting them (37, 33 of them
  setting nothing else), stay as they were.- Follow-up: measure/builder_shaders.py (with the shared bitcode reader measure/dxil_bitcode.py) repeats the
  builder library entries: 52 shaders, their nine parts, the root signature flags 0x3000000 in all, feature flags,
  stage and thread groups, insertvalue in five shaders, the 33 console shader compiler functions (9 shaders use
  none), the 32-lane switch in 42, the compiler named in all. 13 of 13 the same. The functions' operation numbers
  are not repeated by a script yet.
## 2026-11-27 - the builder's pipelines made repeatable: measure/builder_pipelines.cpp (measured)

- `measure/builder_pipelines.cpp` repeats the entry "the builder's 52 shaders made with their own root
  signatures" outside the program, on anyone's own copy: it reads XboxBvhBuilder.dll read-only into memory and
  makes all 52 compute pipelines on one device of the vkd3d-proton fork, each with the root signature from the
  shader's own RTS0 part, in the builder's order measured in game test 01:13. Nothing is dispatched.
- Run 2026-11-27 with the fork's libraries and the Vulkan validation layer: 9 of 9 the same - 52 containers, 49
  of them found in the measured order, 52 root signatures, 52 pipelines made, none refused, the bits 0x3000000
  noted and taken, no error line of the PC library, the validation layer loaded and silent.
- The same program beside an unchanged vkd3d-proton (71cae09): 9 pipelines made, 43 refused, 81 error lines. The
  9 made are exactly the 9 shaders that use none of the console shader compiler's functions (compared by size
  with the per-shader list). So the check can tell the fork's work from its absence.
- The earlier checker that passed shaders through the translator alone is not part of measure/: it gave every
  buffer to the shaders by GPU address, which is how the false "52 of 52 accepted" came about (entry above).
  This program takes the path the PC library itself takes.
## 2026-11-27 - two more results made repeatable: the imports and the watchdog (measured)

- `measure/imports.py` repeats the file part of "the installation's own libraries" (2026-11-26): 10 of 10 the
  same - 68 libraries and 587 functions imported by the executable; the shipped XboxBvhBuilder, Bink2Scarlett and
  FidelityFX upscaler ask exactly the console functions named there; XAudio2_9.dll is Windows' own; nothing the
  shipped libraries ask for is missing. One wording made exact: the entry says "six" shipped libraries and names
  seven files (VCRUNTIME140 and VCRUNTIME140_1 written as one); the script counts seven.
- `measure/watchdog.py` repeats what "the program's progress reports" (2026-11-26) stands on: the watchdog as
  docs/exe-map/MAP.md section 4 describes it. 26 of 26 the same after the first run, which showed five
  differences. Each was read before anything was changed:
  - three were the script's own blind spots, not the map's: the crash-callback installer fn 0x22161f0 is a leaf
    with no `.pdata` entry, so a scan over `.pdata` functions cannot see its store (read directly now, at
    0x221620c); the countdown of 30 passes is kept in a register (9 places set it), not stored in memory; and of
    the 23 functions that run the loop fn 0x1c82b20, 6 reach it by a tail jump, not a call (20 calls, 6 jumps).
  - two were the map's: the progress stamp 0x71b6338 is written by the program's reporter fn 0x22159f0 and also
    by the watchdog itself, 4 times, when it re-arms (the table said "only"); and the reporter is 35 bytes, not
    18 (what it does - one QueryPerformanceCounter, one store - was right). MAP.md corrected in both places.
- The shared reader `measure/pe_image.py` now reads import tables (`imports`, `import_at`) and finds functions
  that call or tail-jump to a target (`callers_and_jumps`); its reference scan states that it sees only code
  covered by `.pdata`. audio.py and topology.py still give 41 of 41 and 12 of 12 with it.
## 2026-11-27 - the measurements run inside the game test; where the runs stopped, made repeatable (game test 04:06)

- ExCorvus: "we need to fold the tests into the repo" - chosen: the game test runs measure/. `scripts\game_test.ps1`
  now runs every script of measure/ on the copy before it starts the game (the C++ one compiled with the weave's
  compiler, beside the weave's PC graphics library), writes their output to measure.txt of the run, and gives
  FAIL when one says DIFFERS, or when a script that checks results names no file to read.
- The first run with it (04:01) passed but ran only five of the seven: audio.py and topology.py named their input
  in another wording, and the game test skipped them without a word. Both usage lines are now written the same
  way, and a silent skip is now a failure.
- Checked that it can fail: a temporary script made to say DIFFERS (never committed, deleted after) gave
  FAIL at 04:04 with that script named.
- New `measure/stops.py`, 16 of 16: the audio setup's breakpoint at image+0x43ad94e and the boot b169 unwind
  chain; the pipeline store fn 0x2479760 checks before device slot 86; the builder's construction at
  image+0x247944f (the installation's constructor, with false); device slot 62 at image+0x247fe66. One thing read
  that FINDINGS had not said: the breakpoint is reached four ways - after the call at 0x43ad933 (sign test), after
  the audio setup fn 0x43aec40 returns false (the way of our runs), after fn 0x5b52510 returns false (0x43ada59;
  what that function is, is not read), and by falling through after fn 0x43aee50 returns false.
- Game test 04:06 (visible, built fresh): PASS, the copy's folder unchanged, the seven measurements 41, 7, 13,
  10, 16, 12 and 26 the same; the run still ends at the audio setup's breakpoint.
## 2026-11-27 - the memory map made repeatable: measure/memory.py (measured, no run)

ExCorvus asleep; read-only work on the copy, no game or GPU run.

- New `measure/memory.py`, 37 of 37 the same: docs/exe-map/MAP.md sections 1.1-1.3, 1.6 and 1.7 (their verified
  parts). The memory start-up fn 0x1e1cf60 (1,677 bytes, one caller, run-once guard 0x71bf9f8; the value from
  fn 0x55deb88 tested against 8 and the mask 0x1c2; view size ((fn 0x75140() ^ 1) | 2) << 33;
  D3D12ConfigureVirtualMemoryX with fn 0x4da2350(ceil(size / 16 GiB)) + 2, int3 on failure; the two views with
  attributes 0x21/protect 4 and attributes 3/protect 0x801; the loop over 9 pool sizes from 0x71bf9b0 with
  0x183/0x22004 and 0x283/0x2404, ten 16-byte slots, the four allocators, the pool switch 0x674c270). The
  streaming page pool fn 0x1e6c110 (951 bytes, one caller; the view globals touched by these two functions only,
  7 references; 64 KiB pages; XMemAllocatePhysicalPages with 0x380; the pool range with attributes 0x23/protect
  0x2004 kept in 0x71bfaa8; device methods +0x250 and +0x40; the free list's end 0x1fffff). The page mapper
  (the leaf 0xf2c460 and its one calling function fn 0xe88f0, stored at .rdata 0x62fc790; the six operation
  kinds at the code places MAP.md names; lock 0x71bfad8; one XMemMapPhysicalPagesScatter; the GPU batches to queue
  method +0xf8 with the pool address). The reference counts of section 1.6 (53 in 14, 47 in 34, 59 in 41, 5 in 3,
  2 in 2) and the buddy allocator sizes and callers (495 and 199 bytes).
- No correction to the map this time. One blind spot of the script itself was found and closed on the first run
  (the test against 8 lay one instruction past the window it looked in); the map was right.
- Not repeated: what the values mean (MAP.md marks those U or I), and section 1.4/1.5, which are reasoning and
  hosting, not readings.
## 2026-11-27 - the descriptor map made repeatable: measure/descriptors.py, and a correction (measured, no run)

ExCorvus asleep; read-only work on the copy, no game or GPU run.

- New `measure/descriptors.py`, 29 of 29 the same after the correction below: docs/exe-map/DESCRIPTORS.md
  section C. The record size 0x75e7000 (slot 15 asked for heap types 0-4 in a row, only the first answer stored,
  at 0x2478e4c; the four places it multiplies an index), the sampler heap offset 0x75e7010 (one store); the five
  places where the program copies 32-byte descriptors itself, each of which loads the device, tests its byte
  +0x18 and otherwise calls device slot 24; the canned null descriptors (format 0x2a, view dimension 2, mapping
  0x1688, five made through the public view call, their addresses turned into indices); the type-0 heap's
  requested address and the int3 at 0x1cf336c; the staging sampler heap asked for without an address.
- Correction (DESCRIPTORS.md C.2 point 2, changed in the map): the three record copy functions take the place from
  bits 16..25 of the record (`bextr` control 0xa10), not bits 4..11. They do not share one null table: fn
  0x4fd2b50 falls back to five null descriptors at 0x75e7540 (index bits 12..13, or 4), fn 0x4fd2c60 to a second
  set of five at 0x75e7570, fn 0x4fd2bf0 to one descriptor at 0x75e7598 and writes to its first argument itself
  (not to its +0x10). What the second set and the single descriptor are was not read: they lead into the
  descriptor tables, which are not followed tonight.
- Not repeated: the device byte's other places found on 2026-11-26 (they were written only in a working note,
  not in FINDINGS or the map).
## 2026-11-27 - the device's creation and the builder library made repeatable: measure/graphics_calls.py, and a correction (measured, no run)

`measure/graphics_calls.py` repeats docs/exe-map/GRAPHICS-CALLS.md sections 1.2 and 4 on the copy, read-only:
27 of 27 the same after the corrections below.

- Held as written: fn 0x2478440 is the only function that asks for the device, through a jump at 0x5f3fd80 to the
  D3D12XboxCreateDevice import, after the program has registered, created and shown its own window; the 64-byte
  creation block (cleared, then 0x20004 at +0, 0x100000 at +8, two settings bytes at +0x20 and +0x24, 1 at +0x28,
  0x20 at +0x3c); the arguments (no adapter, the block, the interface id, the device arriving at 0x75df048); custom
  heap properties for heap types 1, 2, 3; one pool queue; the builder object of 0x18 bytes made with the device and
  false and kept in global 0x75df0a8; the seven builder methods and every call site the map names.
- Corrected in the map (GRAPHICS-CALLS.md 1.2): device slot 48 is called **four** times (the map said five), and
  slot 41 (command signatures) **five** times, each without a root signature (the map said one; its description
  fits the first of the five). Slot 49 is the first of these calls, made only when a settings byte is 1 and a
  version is 10.0.26100.9628 or newer. Besides global 0x8759d00 the device is copied into ten more globals.
- Not read here: what the other four command signatures describe, what the objects of slot 48 are, what slot 49
  does.
## 2026-11-27 - the command list map made repeatable: measure/command_lists.py, and corrections (measured, no run)

`measure/command_lists.py` repeats docs/exe-map/COMMAND-LIST-ORDER.md sections 1 and 2 on the copy: 26 of 26 the
same after the corrections below. It checks the list object's fields in the four flush functions (sizes 6,037,
1,005, 1,027 and 935 bytes), the record words 0xc000b600 / 0xc000b800 / 0x4001b700 (0xc000b600 occurs once in the
whole file, inside its writer), that the builder library is handed the list at 0x24902ac, and each method slot at
each of the places the map names (Close, CopyBufferRegion, ResourceBarrier, ExecuteIndirect, the 40 "emit this
record" places, and the four console-only slots).

Corrections written into the map:
- Byte `+0x140` is not only set after a test that the record's first word is below 0x40000000. That test comes
  before 15 of the sets (5 in each of fn 0x32130, 0x248c2a0, 0x248c6b0). Four sets have no test: after the 28-byte
  record that also copies bit 20 into `+0x141` (one in each of fn 0x32520, 0x248c2a0, 0x248c6b0) and after a run
  of records in fn 0x32520. Two of the places the map listed for `+0x140` (0x32940, 0x248c44c) are the branch and
  the record store next to such a set, not the set itself.
- One place listed for `+0x18` (0x32a48) reads a renderer field instead.
- The two 16-byte blocks `+0x544` / `+0x554` are also written in fn 0x248c6b0 (0x248c705, 0x248c712), not only in
  fn 0x248c2a0 and fn 0x32520.
- Close (`+0x48`): its result is tested after all three calls, not at one place only. In the graphics set-up a
  negative result stops the program (int3); at the third place it returns.

What the slots mean on the PC is not checked by the script; the map still marks most of it unknown.
## 2026-11-27 - the console libraries' call sites made repeatable: measure/console_libs.py, and two corrections (measured, no run)

measure/console_libs.py repeats what docs/console-libs/ says about where the program asks chad.dll, XCRDAPI.dll,
xg_xs.dll, the three network libraries and the run-time loaded xgameruntime.dll (the sound libraries are in
measure/audio.py). On this copy: 53 of 53 the same, after these readings:

- **XDspActivate is not dead code** (chad.md section 2 said its wrapper has no referrer at all). The wrapper is
  reached by a jump at 0x11d4740 that ends a small function at 0x11d4720 with no `.pdata` entry, which is why a
  search over the `.pdata` functions did not see it. That function is called at 0x3b97e (fn 0x3b770) and 0x43b3966
  (fn 0x43b3920). fn 0x3b770 hands the address of the stream's +0x70, uses the index at +0xac and keeps the result
  at +0x60 - the fields XDspDeactivate's caller reads (section 3). Whether a run reaches these two functions is not
  measured; what the arguments mean is not read. chad.md corrected; its proposal for this function is left as it
  was, for ExCorvus to decide.
- **The storage factory's interface id has a wrong digit in the map and in the weave**: the program asks for
  `{62959d11-d45f-4884-...}` (bytes `84 48` at 0x62fc7de; the weave's own log of the request in game test 04:06
  shows `-4884-`). xcrdapi-dstorage.md said `-4888-` and corrected. weave/xcrdapi.cpp, weave/xcrdapi.h and
  weave/tests/test_xcrdapi.cpp carry the same wrong digit: the weave answers DStorageGetFactory whatever the id, so
  the runs were not stopped by it, but its log line never adds "the console factory IID the image asks for", and
  its factory's QueryInterface would not recognise the program's id. Not changed tonight (no weave changes).
- Smaller: XDspDeactivate's chain has one more jump than chad.md section 3 listed (0x1166020 jumps to the import
  thunk 0x5f3ff10); added.

Everything else held as written: the five chad imports and their thunks, XDspConnect's chain from the audio start
fn 0x43ad8b0 (whose order CoInitializeEx, ApuCreateHeap, fn 0x43aec40, fn 0x43aee50, fn 0x5b52510 is repeated),
the six XDspSubmitCommand sites, XDspDisconnect from the teardown; DStorageGetFactory's one site, its arguments,
int3, the 32 MiB call and the guard's six callers; the texture library's four plus two sites, their argument shape
and callers; the network import counts, WSAStartup's single site with its int3 and its start-up chain, the socket,
bind, listen, accept and connect sites; and the runtime loader, its six cached exports, the query helper's 161
callers and the 58 wrappers that poke the runtime first.
## 2026-11-27 - the maps checked with Ghidra: four "no caller" claims were wrong, and why (measured, no run)

ExCorvus asked for the executable to be read with REA (Ghidra 12.2, the copy's file read-only) to see whether the
agents who wrote the maps made mistakes. Every claim in docs/ of the kind "no caller at all", "dead", "one
caller", "only reader", "only store" was checked against Ghidra's references, which also see small pieces of code
that have no `.pdata` entry and function addresses kept as data.

**The mistake, and its one cause:** every claim that did not hold was a reachability claim made from a search that
saw only the functions listed in the executable's `.pdata` table, or from what one run showed. The executable has
small pieces of code without a `.pdata` entry - a null check and a tail jump, or an argument shuffle and a tail
jump - and every caller behind one of them was invisible to that search. measure/pe_image.py had the same blind
spot; it now has `reached_by`, which follows such pieces, and measure/console_libs.py checks each case (61 of 61
the same on this copy; every other measurement re-run unchanged).

Corrected in the maps:
- xgameruntime.md: the three runtime methods it called "no caller at all in this build" (#2 `+0x30`, #5 `+0x70`,
  #15 `+0x138`) are all reached, each through such a piece: `+0x30` from ten functions through 0x2213b10, `+0x70`
  from fn 0x3e40e80 through 0x3e41b40, `+0x138` through 0x2937bf0, whose address fn 0x1ce6f10 keeps for a later
  call. Of the 161 runtime wrappers these three are exactly the ones a `.pdata`-only search cannot reach.
- xgameruntime.md section 0: the method that hands out the sandbox text (fn 0x55deaf4) has four callers, not one.
  Only fn 0x3dda560 compares the text with RETAIL and the others; what the other three do is not read.
- network.md 2.1: the one WSAStartup assertion has a second way in (through 0x5a61130 from fn 0x221edc0, which the
  runtime set-up fn 0x1d109b0 calls).
- (Found the night before by measure/console_libs.py, the same cause: chad.md's "XDspActivate is dead code".)

Held as written: every "only store / only reader" claim about a global that was checked - the descriptor size
global 0x75e7000 (with three more readers not listed in DESCRIPTORS.md C.1), 0x75e7010, 0x75df188, the sound status
word 0x9ae98c8, the audio areas 0x9ae98a8 and 0x9ae9908, the watchdog's progress stamp 0x71b6338 and crash callback
0x71b6348, the two null descriptor sets, the frame-list table 0x75e72a0..0x75e7318, the chad counter 0x9aea514 -
and the "one caller" claims of MAP.md 1.1, 1.2 and 1.6.

Nothing in the weave was changed. Whether any of the newly reachable places is reached in a run is not measured.
## 2026-11-27 - the frame rhythm and the frame pacer, read in the executable; the weave's own pacer removed (game test 12:42, measured)

- The program sets its frame rate itself. One object of the program, the frame pacer (named by what it does; no
  class name is in the executable), takes a target frame rate, turns it into an interval of 1,000,000 / fps
  microseconds (fn 0x1e0fb30, kept at 0x98f84ac) and, through fn 0x1d70c40 -> fn 0x22434a0, also sets how many frames
  back the program waits (0xa94390c). Its methods sit side by side in one method table (.rdata near 0x6194d58).
  The graphics set-up (fn 0x2478440) hands that interval to the console clock: SetFrameIntervalX with 33,333
  microseconds (30 a second) through fn 0x247ab10, which three more places call when the clock changes.
- Each frame (fn 0x2481e90, reached through a table) the program asks for the current frame start (WaitFrameEventX
  event 0, no wait), keeps the frame token in its own timing table (0x75de4b0, 16 entries), waits without a time
  limit for event 2 of the frame it names from that table, and asks the frame statistics (device slot 81, in
  Microsoft's public samples GetFrameStatisticsX). Public samples (Xbox-GDK-Samples, FramePacing) give the names and
  the argument order of these four calls; the numbers of the event types and flags are not public.
- A frame ledger (every call of slots 78 to 81 with time, thread, return place, token in and out, time held; first
  1,500 calls) showed in run 12:19: the program passed its frame loop about every 1.1 ms (about 900 times a second);
  991 of 997 waits were answered at once, because on the weave's frame clock the frame a token named was always
  already past (the weave read token t as frame t - 1, a rule of its own). Slot 81 is asked on every pass and is not
  answered.
- Changed in weave/d3d12_xs.cpp: the present pacer of the weave's own (one picture per interval, cut C5) is
  removed - the program keeps its own timing; the weave no longer shows the program's window when the program has
  left it hidden; a wait for token t now lasts until frame t has come on the clock; the frame ledger and a logged
  answer for slot 81 (still not implemented) were added. weave/xcrdapi.*: the console storage factory IID is
  {62959d11-d45f-4884-...} as the executable holds it (the map had -4888-).
- Game test 12:42 (visible, Windows spatial sound switched on before the run): PASS - alive at the end, the copy's
  folder unchanged, every measurement the same. The watchdog's progress stamp was renewed 5 times (runs before: once),
  the longest it stood still was 1.5 s (before: about 6 s; once 96 s). The frame calls fell to 292 in 60 s; waits are
  held up to 30.5 ms. The sound device stop (int3 at image+0x43ad94e after AcpHalCreate) is still logged.
- What this is: an observation. The fast frame loop was a symptom of parts of the web that are missing (ExCorvus:
  "it clocked 900 times because it was missing important parts of the web"); the run does not show that the wait
  rule was the cause. Still missing: the frame statistics, and the sound device.
- Also measured today, read-only: the program creates Windows' own spatial audio stream itself (ISpatialAudioClient
  in fn 0x1e7f580, set up from the audio engine start); both console sound chips only decode, and the program copies
  the decoded samples out and mixes itself. The weave must not make a sound output of its own.- The watchdog is the weaver (ExCorvus). It does not pace the frames or run any of the work itself. It checks that
  the threads of the one program keep moving together: two threads renew its progress stamp (the run loop fn
  0x1c82b20, and fn 0x120790 with fn 0xc9e350, reached through a table), and when the stamp stands still for about
  30 seconds the program stops itself. Its progress reports are therefore the measure of whether the web holds; the
  frame pacer, the timing table and the frame statistics are threads it watches, not parts of it.
## 2026-11-27 - which files the program asks Windows for (game test 13:37, file trace on, measured)

The weave's file trace (`WHIWHI_FILE_TRACE=1`) in a visible game test; the run ended at the sound device's stop
as before (image+0x43ad94e).
- 26 file calls. The program checks and opens **12 of the installation's 22 archives** through its package drive
  G:\ - appdata0, common, movies, shaders, anim, data, levels, navmeshes, packs, textures, audio, script - and
  every one is found. This corrects the earlier reading that only 5 were opened: that count came from the
  storage requests, not from the files the program opens.
- One file beside the program: `xgameruntime.dll` in the work folder (found: the weave's own). Nothing else is
  looked for next to the program; so far "all files together" is not what stops it.
- One file is not found: `t:\telemetrycache.dat`, error 3 (path not found). The program names a second drive, T:,
  which the weave does not answer. What the program does with that failure, and what T: is on the console, is not
  read yet.
- The window pictures did not work in this run (the tool found no visible window although the log says the
  program showed it); not followed.
## 2026-11-27 - the T: drive: what the program keeps there (measured, no run)

Follow-up to the file trace of 13:37, read in the executable and in Microsoft's public GDK documentation.
- The program names T: in four places of its own code: fn 0x1dec9c0 builds `t:\` + `telemetrycache.dat` (format
  `%s%s`), opens it through its own file layer and reads up to 0x200000 bytes into a buffer; when the file is not
  there it notes the failure with an error code and carries on (it is not what stops a run). fn 0x58d7840 hands out
  `t:\` as a root path. fn 0x2213d00 and fn 0x2214540 put a wide `t:\` in front of a name and write the file
  ("WER - Saving %ls - %I64u bytes": crash reports). fn 0x308240 builds `T:\` + `%s/studiocache/%s/%d`, next to a
  `D:\` string.
- Microsoft's public page "Local storage on Xbox console" names the console's drives: G:\ installed game data
  (read-only), **T:\ temporary local storage** (2 GB, written by the title while it runs, content deleted after the
  title ends, kept across suspend), D:\ developer scratch partition (development only). Persistent local storage
  has no drive letter; the title asks for its path (XPersistentLocalStorageGetPath). The installation's
  MicrosoftGame.config asks for 2048 MB of persistent local storage.
- So T: is not the installation: it is a writable place of the program's own that starts empty. That the telemetry
  cache is missing at the start is what a console shows too.
- What the weave answers today: G:\ only. A call for T:\ goes to Windows as written and fails (error 3).
Follow-up, game test 13:57 (PASS: alive at the end, 5 progress reports, frame token 1,637; the run still ends at
the sound device's stop), with T:\ answered for this one run from a temporary folder (that change was taken out
again afterwards and never committed; T: is now meant to be a real drive, docs/BUILD-AND-RUN.md):
- Correction: the program does not only read the telemetry cache. With T: there, its `CreateFileW` for
  `t:\telemetrycache.dat` succeeds and the file is left behind at exactly 2,097,152 bytes (0x200000, the size
  fn 0x1dec9c0 hands to its file layer): the program makes the file itself, at its full size. Its contents were
  not read.
- Nothing else was written to T: in that run.
## 2026-11-27 - the sound chip's two ring positions: which is which (measured, no run)

Read in fn 0x78120, the program's read-out of a voice's ring (it takes the chip's decoded 16-bit samples out of the
ring into its own, fn 0x4e64f00 with flag 1, and then sends opcode 0x12 with the number of bytes taken):
- **Decoded up to** = bits 27-31 of record +0, in 256-byte units (shr 0x13, and 0x1f00 at 0x78214/0x7821b).
- **Taken out up to** = low 5 bits of record +0x24, in 256-byte units (0x78205, 0x78211, 0x78218).
- Ring size = bits 22-26 of record +0 (0x7822e/0x78231; the program writes 0x17 there = 0x1700 bytes).
- Available = decoded - taken; when decoded is below taken the ring has wrapped: size - taken + decoded. When the
  two are equal, the sign of the dword at record +4 (its top bit, which the program sets at voice start) decides:
  set -> nothing to take; clear -> the whole ring is full (0x782e6 / 0x782eb).
- The program never writes either position (earlier reading, measure/audio.py). So both are the chip's: it moves
  "decoded up to" as it decodes, and "taken out up to" after an opcode 0x12 has told it how many bytes the program
  took (inferred from the order of the calls); and it clears the top bit of +4 when its decoding has filled the
  ring up to the taken-out position (inferred: the only way the "full" case can arise).
- measure/audio.py checks the four new points (45 of 45 the same).
## 2026-11-27 - what the voice start hands the sound chip (measured, no run; measure/audio.py 56 of 56)

Read in the executable at the program's voice start (fn 0x785d0), so that the weave's sound chip can take exactly
what the program gives it. Everything below is repeated by measure/audio.py.

- The voice's data must start on a 2048-byte boundary (the program tests the low 11 bits and stops the voice
  otherwise). The data is XMA2 packets of 2048 bytes (the packet walk fn 0x55cbd10, entry of 2026-11-27 on audio).
- The record of the voice gets: the rate class in bits 27-28 of +4 (24,000 Hz or less, 32,000 or less, 44,100 or less,
  above that), one or two channels in bit 29 of +4 (from the object's channel count), the ring size 0x17 (0x1700
  bytes) in bits 22-26 of +0, the ring's and the second area's chip addresses at +0x1c and +0x20, the data address at
  +0x14 and +0x18, the length in 2048-byte packets in the low 12 bits of +0, the bit position of the first frame to
  play in the low 26 bits of +8, and a loop count in bits 12-19 of +0 (255 when the program's loop count is over 4).
- Where a loop begins and ends is found by fn 0x43a7440 and written into the low 26 bits of +0xc and +0x10; the
  samples are counted by fn 0x55cbd70. Neither function was read further.
- Nothing about volume, mixing or the output is in the record (as before).

What this means for decoding (not built yet): each voice is one XMA2 stream of one or two channels at one of four
rates. FFmpeg's XMA2 decoder (libavcodec/wmaprodec.c, xma_decode_init) takes exactly that: a stream count, the
channel count, the sample rate and 2048-byte packets. Starting at a bit position inside a packet and the loop
points are open: FFmpeg decodes whole packets.
## 2026-11-27 - the sound chip answers; the next stop is the stream channel (game test 14:46, measured)

The weave now hands out a sound chip (weave/acp_chip.cpp). It answers what the program measurably gives it (entries
above and measure/audio.py): method 0 starts it, opcode 2 sets it up, opcode 5 starts a voice (decoding that voice's
XMA2 packets through FFmpeg's XMA2 decoder into the voice's ring and moving "decoded up to"), opcode 7 stops one,
opcode 0x12 moves "taken out up to". FFmpeg is built separately by scripts/setup_ffmpeg.ps1 (only the XMA1/XMA2
decoders) and loaded at run time. Read in the executable before it was built: the voice number in opcodes 5 and 7 is
the record number (fn 0x43a73e0 and fn 0x925e0 use the same index for the voice table), and "start voice" is sent once
per voice (fn 0x78120 sends it only when the voice table's +0x34 is 0 and then sets it to 2; stopping sets it to 0).

Game test 14:46 (run-20261127-144642, visible, PASS: alive after 60 s, copy's folder unchanged, all 12 measurement
scripts the same):
- The program created the chip (AcpHalCreate), started it (method 0 with 4096 and 4096) and set it up (opcode 2,
  value 0xf0f0f0f0, block word 0xc0); each answer was taken.
- It then asked the second half of the sound system, the stream channel: XApuConnect (xapu.dll), still refused by the
  weave ("no audio command channel exists on a PC"). The program stopped itself at the same int3 as before
  (image+0x43ad94e), now reached the fourth of the four ways measure/stops.py lists: after the stream channel's
  connect (fn 0x43aee50).
- No voice was started yet (no opcode 5), so the decoding itself has not run on the program's data.
- New in this run: Bink (BinkSetSoundSystem, BinkStartAsyncThread, BinkSetMemory), CoCreateInstance, WriteFile and
  BCryptGenRandom were called for the first time, and 180 imports in all (153-177 before).

Not measured, the weave's choices (each logged once when used): "taken out up to" is moved by the amount the program
names in opcode 0x12 (inferred: the program never writes it); the ring is marked empty again when both positions
meet after a take; a voice starts and loops at whole 2048-byte packets, because FFmpeg decodes whole packets.
## 2026-11-27 - the game test judges the whole: the wants ledger, and the first picture of the whole (game test 15:42, measured)

- The game test is the real scenario: the whole installation runs as it is started, and the verdict no longer
  hangs on one error. Two rules stay hard (the copy's folder unchanged; every script in measure/ still holds).
  Beyond them a run is judged against the baseline's whole: every meeting point between the program and the weave
  must be the same or better, and every import provided in the baseline still provided (scripts/game_test.ps1).
- The meeting points come from a new record the weave writes while the program runs, the wants ledger
  (weave/d3d12_xs.cpp, WHIWHI_WANTS_LEDGER; the game test sets it): one line per step of the program's flow, what
  the program asked for there, and what the weave gave, with a count, the time of the first one and the place in
  the program it came from. Numbers and words only. The game test folds it into whole.txt: each point attached,
  partly or missing.
- Why "alive at 60 s" is no longer a rule (measured): every run since 11:00 reaches the program's breakpoint at
  image+0x43ad94e exactly once, and Windows' application log has a crash entry for that breakpoint for every one
  of them, including the runs that counted as alive. The program's own handler for unhandled errors
  (SetUnhandledExceptionFilter, imported by the executable) hands it to Windows, which ends the process; other
  threads go on presenting frames meanwhile. Whether that happens before or after the 60 s mark is Windows'
  timing, not a second cause. The breakpoint itself is reached because the weave's stream channel (xapu.dll)
  answers XApuConnect "not provided": the stop points to the sound device, but its cause is in the weave.
- Run 15:42 (run-20261127-154207, visible): copy's folder unchanged, 13 measurements the same, PASS. The whole of
  the graphics library: 19 points attached (all six kinds of descriptor heap, every kind of view, the sampler
  copies, the builder's 53 compute pipelines, triangle topology, pipelines, root signatures and tables set on the
  lists), 1 partly (the program's graphics pipelines: 2,905 made, 47,564 not made), 19 missing (the program's own
  compute shaders, slot 62, and their lookup, slot 67, 2,689 each; base pipelines, slot 57, 25,450; samplers,
  slot 61, 43; the rectangle topology and all 54 draws; 13 command-list methods).
- A mistake of the gate's own, found in its first run: it counted the "not provided" points as attached (35
  attached, 3 missing). Its pattern looked only at the answer's words. Corrected and counted again from the same
  ledger.
- Every pipeline the weave's translator refuses is a C++ error the weave throws and catches itself on the program's
  worker threads: about 47,000 in about 8 s of this run. They do not reach the program; what they cost in time on
  those threads is not measured.
- Not in the ledger yet: the weave's other libraries (sound chip, stream channel, memory, files, runtime). They
  appear only through the import list so far.
## 2026-11-27 - the runtime's start and base object answered by Windows' own runtime, and the port installer (game tests 16:17, 16:31, measured)

- The first errors the program meets in a run are six runtime interfaces the weave refused. Followed along the
  thread: the first of them is the runtime's base object, which 58 of the program's 161 runtime calls touch before
  anything else (docs/console-libs/xgameruntime.md section 3.2). Windows has the runtime itself
  (System32\xgameruntime.dll), and the weave was answering in its place.
- Measured first without the program (a small test of its own, outside the repository): Windows' runtime starts with
  the program's own start values (InitializeApiImpl(0x6336, 0x2712) = 0) and hands out the base object; its
  methods, including +0xe8, lie in Windows' library. No network endpoint opened by that process, none by the Gaming
  Services processes (IPv4 checked).
- Woven in (weave/xgameruntime.cpp): the runtime's start (InitializeApiImpl, Ex, Ex2) and the base object are
  passed to Windows' own runtime unchanged; the weave adds nothing. The other interfaces stay as they were.
- Game test 16:17: PASS; Windows answered the start (Ex2) and the base object with success. The program then went
  on to ask for two runtime interfaces it had not asked for before ({3e241977-...}, {973a344e-...}).
- Game test 16:31, with a watch of the program's process every 2 s (29 samples over its 60 s): 0 TCP connections and
  0 UDP endpoints the whole time. The weave's offline layer refused getaddrinfo and the installation's HTTP library
  as before. Not watched: Windows' runtime service, which runs in a system process of its own. A first watch during
  the 16:17 run wrote nothing (a mistake in how it was started); that run has no network record.
- Still answered by the weave in Windows' place: the sandbox name ("RETAIL") and the remaining interfaces (user,
  networking, state reporting, one-time initialisation, two more).
- scripts/install_port.ps1: installs the weave on a PC as a personal port of one's own copy. It compiles first (the
  weave with its sample tests, the vkd3d-proton fork, FFmpeg's XMA2 decoder, libopus), then puts the weave's
  programs and libraries into a port folder outside the repository and the game folder (it refuses others), without
  the libraries the installation ships, with a start script that runs the original executable through the weave.
  Nothing of the game is copied; the weaving happens when the program runs. Installed and started on this PC at
  16:10: it ran as the game test runs and ended at the same place (the stream channel). The port folder is for the
  owner's own PC and research and is not shared.
## 2026-11-27 - every runtime interface the program asks for goes to Windows' own runtime (game test 16:52, measured)

- What changed: the weave no longer answers any part of the console runtime with an object of its own. The
  interfaces measured with Windows' own xgameruntime.dll (10.0.26100.9676, System32) go to it unchanged: the base
  object, the system interface, state reporting, the one-time start, and three more pairs the program asks for
  ({03f0fe74...}, {3e241977...}, {973a344e...}). The weave's own system object, which answered "retail", is gone:
  it was a stitch. The user and networking interfaces are held (rule 3: nothing online; ExCorvus decides). Any pair
  not yet measured with Windows' runtime is refused and logged. XErrorReport stays the weave's (Windows' own may send
  a report).
- Measured beforehand with a small test program outside the game, which loads Windows' runtime directly: every one
  of these pairs answered S_OK there except the one-time start (0x80004005), and no network connection was opened.
- Game test 16:52 (visible; copy's folder unchanged; 13 measurements the same; a network watch every 2 s during the
  run saw no connection of the process): 152 imports called (181 before), 18 answers not provided (25 before).
  Inside the program's process Windows' runtime answered the base object and the system interface with S_OK, the
  pair {973a344e...} with S_OK, but state reporting, the one-time start, {03f0fe74...} and {3e241977...} with
  0x8924010d. The test program got S_OK for those. What 0x8924010d means was not found; that it depends on which
  process asks is a guess, not measured.
- The program then takes another path: XApuConnect, the name lookups, the HTTP client start, BCrypt, the C++ stream
  functions and some file writes are no longer called. The run still ends at the same breakpoint, image+0x43ad94e,
  reached through another of the four ways into it; which one is not read yet.
## 2026-11-27 - what Microsoft's own tools say about the builder's shaders (measured, no game run)

Asked for on dxil-spirv's llvm.copysign change ("Does it pass dxil.dll validator? Is there evidence Windows drivers
don't explode on that code?"). A small program, written for that question and kept on its own branch of our
dxil-spirv fork (`evidence-xbox-builder`, folder `evidence/xbox-builder/`), reads the 52 compute shaders of the
installation's XboxBvhBuilder.dll in memory and hands each one to Microsoft's tools. Nothing is written to disk.

- **Microsoft's validator** (dxil.dll 1.9 from the Windows SDK 10.0.26100): all 52 invalid. Every one is refused
  first for its target, "Unknown target triple 'dxil-ms-xb2'", and for "Named metadata 'xbox.compiler.options' is
  unknown": these are the Xbox's form of DXIL, not the PC's. Further messages: "External function 'xbox.*' is not a
  DXIL function" for each console function, "ExtractValue should only be used on dxil struct types and cmpxchg",
  "Instructions must be of an allowed type", and for the three shaders that
  declare it, "External function 'llvm.copysign.f32' is not a DXIL function". So the maintainer's reading holds:
  llvm.copysign is not valid PC DXIL. It comes only in the Xbox's form.
- **Windows' own D3D12** (system d3d12.dll, AMD Radeon RX 9070 XT, driver 32.0.32029.2010): with the containers'
  own root signatures, all 52 refused at the root signature (0x80004005: the two Xbox-only bits 0x3000000). With
  each root signature rewritten without just those two bits (a measuring option, the shader unchanged), the first
  seven shaders gave: the two without console functions made; four with console functions an access violation
  inside AMD's D3D12 shader compiler (amdxc64.dll+0x1aab91c, the same place each time); the fifth the pipeline
  refused 0x887A0005 and the device removed with 0x887A0020 (driver internal error); no new device could be made
  after that, so the run ended there.
- **Driver and machine after it** (rule 7): the device removal stayed inside the test program; Windows' System log
  has no display or driver event from that time, and both graphics adapters report OK.
- What this does and does not show: Windows' own path does not take these shaders either; AMD's D3D12 compiler
  faults on those with console functions. Whether llvm.copysign itself would make a Windows driver fail is not
  shown: none of the three shaders that use it was reached, and all of them also use console functions.
## 2026-11-27 - one command repeats every measurement: measure/run_all.py (measured, no game run)

`python measure/run_all.py "<your game folder>" --report report.txt` runs every script in measure/ on a game folder
side by side and prints one report: the tool versions, the size and SHA-256 of each file read, and for each script
"holds", "differs" (with its DIFFERS lines) or "could not run". The report holds nothing of the game, so it can be
posted as it is; anyone with their own copy can check the results without us measuring again. The script that needs
the graphics card runs only when its built program is passed with --pipelines.

On this copy (executable 120,181,760 bytes, SHA-256 e95020b2fa4a721db3df59fdecf75621730ac559d8835252f6c3b658d5a08993;
XboxBvhBuilder.dll 884,224 bytes, SHA-256 99f803ac22c01ef329dddb1d40be67238d2a812d01e8d040b3cb5135bc23707e): all 11
measurements hold, 313 statements, in one run with the scripts side by side.- Posted on the copysign change (dxil-spirv PR 384) the same day: the measurement, the link to the evidence
  program, and the question whether dxil-spirv wants Xbox Series DXIL support as one described set (only for shaders
  with the `dxil-ms-xb2` target, so PC DXIL is not touched). Not yet shown and said so: that the builder's shaders
  compute the same results as on the console.- **Correction (same day)** to the entry "every runtime interface the program asks for goes to Windows' own runtime
  (game test 16:52)": its list of functions "no longer called" at 16:52 (XApuConnect, the name lookups,
  the HTTP client start, BCrypt, the C++ stream functions, some file writes) is wrong. The run's log shows
  XApuConnect called and refused at 16:52 exactly as before; the call ledger (calls.tsv) has 0 for it because the
  process was ended by Windows at the breakpoint before the ledger's last counts were written. So nothing shows that
  the program took another path: it stops where it stopped before, at the stream channel (XApuConnect refused, way 4
  into image+0x43ad94e). The ledger's counts are only complete for a run that ends the ledger's own way; a run
  Windows ends gives a lower bound.
## 2026-11-27 - the stream channel answers; the program passes the sound start for the first time (game test 17:41, measured)

weave/xapu.cpp now answers the stream channel the way the program was read using it (docs/console-libs/acp-xapu.md
section 5, the 17:xx entries above): XApuConnect succeeds and writes a client handle into the program's slot; open,
close and reset are answered with result types 1, 2 and 5; a submitted packet is checked with libopus and decoded
only when libopus reads it as exactly the samples the command asks for, and the result carries the bytes written
(0 when nothing was decoded). The weave's own choices are logged once (results answered at once, 48 kHz, floats
interleaved). libopus is built separately (scripts/setup_opus.ps1) and loaded from beside the library.

Game test 17:41 (run-20261127-174115, visible, the build with the change): PASS - the copy's folder unchanged, every
measurement the same, no network endpoint in 32 samples of the network watch.
- XApuConnect was answered (descriptor words 0x1, 0x100, 0x2, 0x104000, 0x0, 0x1) and the program did NOT stop at
  image+0x43ad94e, where every run since 02:57 had stopped. It went on: 192 imports called, 10 progress reports to
  the watchdog (5 before), frame token 1683.
- In the 60 s the program polled XApuGetResultCount but opened no stream and submitted no packet; the sound chip
  had no voice started. So the decoding itself is not tested yet.
- Newly called: among others AcpHalCreate, AcpHalAllocateShapeContexts, ApuCreateHeap, XMemAlloc (now counted,
  because the run is no longer ended by Windows at the breakpoint before the call ledger is written), the C++ stream
  and lock functions, BCryptCloseAlgorithmProvider, SetFilePointerEx, CloseHandle.
- New errors, not followed yet (recorded as they are): 21 storage reads failed with Windows error 38 (end of file):
  the weave's storage library (weave/xcrdapi.cpp) read past the end of the file a request names, at offsets up to
  0x277fb6000; its log does not say which file. At 57.3 s a read at address 0x733000 faulted at image+0x2942c8
  (one exception line, the run went on to 60 s). Whether the two are connected is not established. An error that
  shows up in the program may point away from its cause (ExCorvus); the failed reads are the weave's own and come
  first.
Follow-up, game test 17:57 (run-20261127-175726, visible; the storage library's failure line now names the file and
its size): PASS on the hard rules, the copy's folder unchanged. One read failed before the run ended at 54 s:
- 10,464 bytes at offset 0x10f1e6000 of audio.rpf, which is 28,543,454,672 bytes long: the piece lies INSIDE the
  file, yet the read was answered "end of file" (Windows error 38). So the failed reads are not reads past an end
  the installation has; the requests may be right and the weave's read wrong.
- The run then ended in the middle of writing that very failure line: an access violation inside the C runtime
  (ucrtbase.dll, called from the weave's XCRDAPI.dll), read at 0x7ffb00000000.
- The weave's read (weave/xcrdapi.cpp read_exactly) uses an OVERLAPPED structure on its own stack with no event of
  its own, on a file handle opened for overlapped use, and waits with GetOverlappedResult. Windows' documentation
  says that without an event the handle itself is signalled and advises against it when several operations run on
  the same handle at once: a wait can then return for another read's completion. A read that is reported failed
  but still completes later writes into memory that is no longer its own (the stack and, for zlib pieces, a freed
  buffer). That would explain both an "end of file" inside the file and faults in unrelated places (here the C
  runtime, at 17:41 the program at image+0x2942c8). This is inferred from the measured pieces and the documentation;
  that several reads ran at once on one handle is not measured.
Follow-up, game test 18:20 (run-20261127-182007, visible; the storage library now counts, per file, the reads open
at the same moment and names the reading thread): PASS on the hard rules, the copy's folder unchanged, the run
alive at 60 s (frame token 1711, 6 progress reports).
- Several reads ARE open on one file at once: two on audio.rpf (the first time at request #1, thread 40812).
- 14 reads failed, all on audio.rpf, every piece inside the file, and every one that kept its own numbers started
  while another read was open on the same file.
- The trace of the cause is in the failure lines themselves: in most of them the two numbers printed last are not
  the line's own - "0 bytes asked for at the destination" and a "thread" number that is exactly the size of the
  piece (33984, 14816, 766160, ...). Those are the two words Windows writes into an OVERLAPPED structure when a read
  completes (its status, 0, and the bytes moved). So the read reported as "end of file" did finish later and wrote
  its completion into stack memory the weave had already given to the next function - the inference of 17:57 is
  measured now.
- The fix (weave/xcrdapi.cpp read_exactly): each reading thread has its own event, every read names it, and its
  result is always taken through GetOverlappedResult, which then waits for that read alone. To be tested.
Follow-up, game test 18:32 (run-20261127-183211, visible, the build with the read fix): PASS, the copy's folder
unchanged, every measurement the same, the run alive at 60 s (frame token 1680, 9 progress reports, 196 imports
called). Two reads were again open at once on audio.rpf and on data.rpf, and NO read failed (14 before the fix,
21 at 17:41). The fix holds for this run.
- The one exception line of the run, at 57.6 s: a read at address 0x8 at image+0x161b994 (unwind +0x161b943,
  +0xeae076, +0xea8d14, +0xea8144, +0xea778b, +0x6c52a9, ...); the run went on to 60 s. Not followed yet. The
  faults of 17:41 (image+0x2942c8) and 17:57 (inside the C runtime) did not come back.
- The stream channel still opened no stream in the 60 s.
Follow-up, game test 18:49 (run-20261127-184935, visible): the weave's call counter now also keeps, per thread,
the last four imports that thread called, and a fault prints them for the faulting thread (weave/loader.cpp
set_call_history_slots, weave/tools/boot_image.cpp; the stubs use rax, which no call takes an argument in). PASS,
the copy's folder unchanged, every measurement the same. This run had NO fault at all: no exception line, no
Windows crash report (the last one is 18:43:25, the run of 18:32), alive at 60 s, frame token 1745, 64 pictures
presented, no failed read. So the fault at image+0x161b994 does not come in every run; its thread's history is
not seen yet. Seen in 3 of the last 4 runs: a fault in a different place each time (17:41 image+0x2942c8, 17:57
the C runtime, 18:32 image+0x161b994; the first two came from the weave's reads, fixed since).
## 2026-11-27 - the silent answer: chad said "success" and did nothing (game test 19:15, measured)

The program's sound circle has a fourth part besides the sound chip, the stream channel and Windows' spatial audio:
chad.dll, which takes 4096-byte pages from the program and gives back an answer page and a completion number.
ExCorvus heard that the sound stays silent and named it: a silent answer, a signal you cannot hear that confirms
the audio part of the weave.
- The weave's chad answered every call with 0 and did nothing. In the program 0 is SUCCESS at every call site; the
  map (docs/console-libs/chad.md, corrected) and the weave's own sample test had taken 0 for failure. So the program
  ran with "channel open, streams started, pages taken" while nothing answered: no handle, no status block, no
  answer page, no completion number (rule 4). It also means one of the four ways into the old sound stop at
  image+0x43ad94e was only passed because of this false success.
- Read in the exe: activate (channel, description, where the status block goes = stream +0x68, where the stream
  handle goes = stream +0x70); submit (stream, {1.0, 1.0, page in, page out, 0}, completion number out); the stream
  then waits until its status block carries the completion number (+4) and a 0 (+0xc), and takes the answer page
  in four quarters.
- weave/chad.cpp now opens the channel, gives every stream a handle and a status block, and closes each round trip
  at once. The answer page is, as a TEST of what the program expects back (ExCorvus: "test what it expects back
  first, and if that isn't the solution, it's what it wants to go in"), the input page unchanged; the first pages'
  contents are logged as numbers for the next step. The sample test that pinned 0 = failure is rewritten.
- Game test 19:15 (run-20261127-191524, visible): PASS, the copy's folder unchanged, every measurement the same,
  alive at 60 s, no fault, frame token 1755. The channel opened and its handle was written; in the 60 s the program
  activated no chad stream and submitted no page, opened no stream on the stream channel and started no voice on
  the sound chip. So the round trip itself is not tested yet: the program has not got to playing sound.
## 2026-11-27 - the presented picture is not in the program's memory; the window thread's fault at about 70 s (game tests 19:37 and 19:50, measured)

- The game test now checks that its work folder holds exactly the build it is recorded for, file by file, and runs
  nothing otherwise. Measured at 19:37: the work folder still held an older copy of d3d12_xs.dll (from 15:14),
  because removing the old files failed without stopping the script; that run used the older library. Every other
  file matched. The 19:37 run is therefore not counted for the picture measurement.
- New measurement in PresentX (weave/d3d12_xs.cpp): the exact pixel values of the picture the program presents, counted
  where it lies, with the window's focus. Run 19:50 (3 minutes asked, PASS, copy's folder unchanged, every
  measurement the same, no network): every presented picture (1, 2, 3, 4, 8, ... 128) is a texture of 3840 x 2160,
  format 28 (R8G8B8A8_UNORM), that the program asks for as a committed resource (device slot 127, heap type 1). It
  lies in the PC library's memory, not in the program's, so its values were not counted. The window never had the
  focus at any present.
- Both 3-minute runs ended at about 70 s (69 and 72 s) at the fault image+0x161b994 (a read at 0x8), and in both the
  thread that faulted was the program's own window thread (the thread of the window PresentX presents to). Its last
  imports were memcpy, __stdio_common_vsprintf, memcpy, memcpy. The 60-second runs end before 70 s, which may be why
  this fault was seen only once before (18:32). Not followed further.
## 2026-11-27 - the refused pipelines hold no ray test; the display's refresh rate is asked through the device (game test 20:05, measured)

- Count in device slot 86 (weave/d3d12_xs.cpp, 'ray census'): per pipeline request, whether one of its shaders holds
  the GPU's ray test against an acceleration structure (MIMG opcode 0xe6 image_bvh_intersect_ray or 0xe7
  image_bvh64_intersect_ray on this GPU generation, LLVM AMDGPU MIMGInstructions.td, gfx10 column), and a fingerprint
  per shader. Run 20:05 (PASS, copy's folder unchanged, every measurement the same; ended at 74 s at the fault
  image+0x161b994 on the window thread, as at 19:37 and 19:50): after 32,768 requests, 714 different shaders were read
  and NONE holds the ray test. Made: 2,052 requests from 42 different shaders. The largest refusal ('a sampler taken
  from a table at a place computed at run time') is 29,608 requests from 638 different shaders - the same shaders are
  asked for many times (about 46 requests per shader). The program's own compute shaders (device slot 62, not
  translated) are not in this count; whether ray tracing sits there is not measured. Limit: a shader whose walk stops
  early is read only up to that point.
- What vkd3d hands back to the program, read in the executable (one point of a longer list): the interface the
  program asks the device for and is refused, {54ec77fa-1377-44e6-8c32-88fd5f44c84c}, is the public IID of
  IDXGIDevice. fn 0x2481ca0 (only caller fn 0x247ab10, the frame-interval setter that calls SetFrameIntervalX and
  ScheduleFrameEventX) asks device -> IDXGIDevice -> GetAdapter (+0x38) -> EnumOutputs(0) (+0x38) -> the output's
  method +0xa8 (format 0, flags 0, count, list) twice, list entries 32 bytes; an entry whose refresh numerator (+8) is
  120 sets a byte (0x760e660) and the refresh 120/1 at 0xa9438d4, else 60/1. fn 0x247ab10 then takes the frame
  interval from a table at 0x61ece60 by that byte and a divider (refresh / target frames per second, at most 4). Any
  failure skips the store. So today the program chooses its frame interval without the display's refresh rate. On a
  PC an ID3D12Device does not give IDXGIDevice; which method sits at +0xa8 of the console's output object is not
  established (on a PC, +0xa8 of IDXGIOutput1 is GetDisplaySurfaceData1).
## 2026-11-27 - the device's IDXGIDevice answered from Windows' adapter and monitor (game test 20:27, measured)

- weave/d3d12_xs.cpp: the device now gives IDXGIDevice (until now refused). Three objects with the method order the
  image calls (fn 0x2481ca0; the same steps as Microsoft's public sample Simple120Hz): IDXGIDevice +0x38 GetAdapter =
  Windows' adapter of the device's LUID; IDXGIAdapter +0x38 EnumOutputs = Windows' own answer; IDXGIOutput +0xa8
  GetDisplayModeListX = Windows' mode list in the console's 32-byte entries (DXGI_MODE_DESC, then a flags word 0).
  Every other method of the three is logged and answered not implemented. The weave's stated choice: the image passes
  format 0, for which Windows lists no modes (measured on the user's PC with a small test program, no game code); the
  modes are then asked in format 28, the format of the picture the image presents.
- Run 20:27 (PASS, copy's folder unchanged, every measurement the same; ended at 69 s at the fault image+0x161b994 as
  before): the image asked three times; Windows gave the RX 9070 XT (LUID 0001698b) and its output 0 (DISPLAY1), 369
  modes with refresh rates 30, 60, 75, 100, 120, 144, 165, 180 /1 and 4800/100. No other method of the three was
  called. SetFrameIntervalX was the same as without the answer: 33,333 us, period 3 (three times).
- Read in the image: the interval comes from a table at 0x61ece60, 60-Hz row 16667 16667 33333 50000 66667 and
  120-Hz row 8333 8333 16667 25000 33333, by the 120-Hz byte and a divider. 33,333 us is in both rows (60 Hz divider
  2, 120 Hz divider 4) - the image's target is 30 frames per second either way (inferred; which row it took is not
  read at run time).
## 2026-11-27 - the fault at about 70 s: in the program's user interface, while it reports progress (game tests 20:49, 21:01, 21:12, measured)

- weave/tools/boot_image.cpp: the fault report now lists every general register and what it points at (text when it
  starts with printable characters, else four words), and the watchdog's progress stamp is logged as it changes
  (each new report with its time, and when it has been unchanged 10, 20, 25, 29 s). Read only, as before.
- Run 20:49: at the fault image+0x161b994 two registers point at the text "flash.display.Sprite", one at a pointer
  written as text ("000001CCDC3F5FA0"). The program is creating an object of the user-interface class
  flash.display.Sprite (Flash-based user interface; the class name is in the executable once, at 0x678094b, near
  '.swf' at 0x678026a and 'ttpf' at 0x67802a0). Read in the exe (fn 0xea8c90 -> fn 0xeadcd0 -> piece fn 0x161b910 ->
  fn 0x161b950): the object worked on carries a name as text at +0x10 (or +0xa0); for one type the program hands
  its part at +0x128 on, and that part's +0x20 is empty.
- Run 21:01 (timeline): the progress stamp first changes at 55.6 s, then every half second up to the fault at about
  60 s of the run. The watchdog was nowhere near its 30 s: the program was running normally when it fell over. A
  second stop follows on another thread, a breakpoint in the program at image+0x344196 (not followed).
- Run 21:12 (file trace, WHIWHI_FILE_TRACE=1): the program checks and opens 12 archives, two pack archives
  (pack\core_bvh4, pack\core_licenses), and the texture database files under data\ttdb\ (92 lines naming .ttpf
  files), among them data\ttdb\ui\ttdb_ui.ttpf and data\ttdb\ui\platform.ttpf - all found and opened, well before the
  fault. No storage read failed. Not found (and not in the installation): data\data\effects\animimgfilters.zmt; the
  program also lists D:\decorations\presets\* and D:\decorations\compressed_textures\* (D: on the console is the
  development scratch drive), not there. Correction to the 13:37 entry: that trace ended before these opens.
## 2026-11-27 - the import GameInput.dll answered by Windows' current GameInput (game test 23:13, measured)

- The executable imports one input function, GameInputCreate (GameInput.dll, ordinal 1). Until now Windows answered
  it with the file of that name in System32, the old in-box version 0.2309. The user's PC has Microsoft GameInput
  4.0.306.0 installed (GameInputRedist.dll in System32, its service GameInputRedistService running), which serves the
  controllers today and also exports GameInputCreate as ordinal 1. A real Xbox controller is connected.
- weave/host_libraries.cpp (ExCorvus's decision): when the image asks for GameInput.dll, the weave loads Windows'
  GameInputRedist.dll from System32; if it is not there, the old way is taken.
- Game test 23:13 (run-20261127-231340, visible): PASS, copy's folder unchanged, every measurement the same. The log
  says "GameInput.dll: loaded from C:\Windows\SYSTEM32\GameInputRedist.dll", GameInputCreate called once. The run
  ended as before, at the fault image+0x161b994 (a read at 0x8) in the user interface, after progress reports up to
  61.9 s. So the GameInput version is not what leaves the user interface's value empty. What the program does with
  the interface Windows returns is not logged (Windows answers directly).

## 2026-11-27 - the second stop at image+0x344196 is the program's own stop on the weave's "no size" answer, new since the IDXGIDevice answer (game tests 19:15 to 23:13, read from their logs, no new run)

- In run 23:13 the line right before the breakpoint at image+0x344196 is the weave's device slot 25
  (GetResourceAllocationInfo): "no size for a texture of dimension 3, 2560 x 1440 x 1, 1 mips, format 118, 1 samples,
  layout number 0x0, flags 0x80300006 - the texture library does not answer this description; answered the failure
  value". Format 118 is not in the public DXGI list (which has nothing between 115 and 130), so it is a console
  format number; the flags include 0x2, a depth-stencil texture.
- Read in the exe: the breakpoint sits in fn 0x343e80 right after its call of the device's method +0xc8 (slot 25):
  it copies the answer and stops itself when the size's upper 32 bits are not 0 (the comment at weave/d3d12_xs.cpp
  slot 25 had already noted "it stops itself when the size does not fit in 32 bits"). The failure value (all ones)
  does not fit, so the stop is the program's direct, measured reaction to that answer.
- Over the last nine runs: the breakpoint and the 2560 x 1440 request appear together, in every run from 20:27 on
  (20:27, 20:49, 21:01, 21:12, 23:13) and in none before (19:15, 19:37, 19:50, 20:05). 20:27 is the first run in
  which the device gives IDXGIDevice (Windows' adapter, DISPLAY1 and its 369 modes). So since the program learns
  the display, it also asks for this texture. Why 2560 x 1440 (the display is 3440 x 1440) is not read.
- The fault at image+0x161b994 (the user interface) is a separate thing: it comes first, on another thread (the
  window thread), and was there before 20:27 (19:37, 19:50, 20:05, and once at 18:32) without the breakpoint.
- Also in the log, on the thread that later stops (same stack): at 57.4 s the texture object's method +0x50 (texture
  library) was called for a 512 x 512 texture of format 71 and answered "not provided"; the program (fn 0x3441f0)
  does not check that answer and reads the values the method should have written (they stay the program's own
  zeros). The storage queue's method +0x30 is answered "not recognised" six times early in the run.
- Nothing changed in the weave for this entry.
## 2026-11-27 - console formats 118-120 have a size; the program's window made the whole screen from outside (game tests 23:39, 23:56, measured)

- The second stop (image+0x344196, entry above) follows the weave's "no size" answer for a 2560 x 1440 depth-stencil
  texture of format 118. The program's own format table (fn 0x4d9f3c0 reads the table at 0x61ed5b8, one byte per
  format, format - 1) gives bits per pixel; checked against the public formats it agrees for every one checked, and
  for the console-only formats it gives 118, 119, 120: 16 bits; 116, 117, 125, 126: 0; 121-124: 4; 127: 8.
  measure/texture_formats.py repeats this on anyone's copy. weave/xg_xs.cpp now answers 16 bits for 118-120, as the
  program's table says (121-124 and 127 are left out: whether they are block formats is not measured).
  Run 23:39 and run 23:56 passed with it; the program did not ask for that texture in either, so the new answer was
  not reached yet, and neither run had the second stop.
- The program's window (fn 0x2478440): one window class whose window function is a single jump to Windows'
  DefWindowProcA - the program handles no window message, no key, no fullscreen switch; one CreateWindowExA with an
  ordinary framed style (0xcf0000) at Windows' default place, with a width and height the program sets itself. On
  the console that window is the screen. Run 23:56: the program's window was 3840 x 2160 (style 0x14cf0000), larger
  than the monitor (DISPLAY1, 2560 x 1440). scripts/fullscreen_window.ps1 (started by the game test with -Show)
  asks Windows from outside to make it a frameless window over the whole of DISPLAY1: done, now 2560 x 1440, style
  0x94000000. The weave and the program are unchanged. The run ended as before at the user-interface fault
  image+0x161b994; the first progress report came at 50.6 s (55.6 s in run 21:01).
## 2026-11-28 - the flow of pipelines: when they come, how often, how long (game test 00:21, measured)

- weave/d3d12_xs.cpp now counts, for every pipeline request of device slots 62 and 86, the second of the run, the
  thread, how many were being answered at that moment, how long the answer took, whether the same request came
  before (its description with each shader named by its contents), its root signature, the answer the program got
  back, and how many pipelines the program lets go ("[pipeline flow]" lines; numbers only, no answer changed).
- When: 53 requests at second 2 (all made: the plain PC compute shaders), 6 at second 4, then none until second 54.
  At seconds 54-56 the program asks for about 53,000 pipelines (12,862 / 37,642 / 2,650), then 30 at 58 and 4,097
  at 59; the fault follows. The first progress report came at 53.2 s. So the time before the first picture is not
  spent on pipelines: they come after it, all at once.
- Repeats: none. Up to the 32,768th request (55.5 s) every request was different (slot 86: 32,673 asked, 32,673
  different; slot 62: 95 and 95). The program does not ask for the same pipeline again.
- Threads: 14 of the program's threads asked, at most 8 at the same moment. Answering the first 32,768 took 6.2 s
  of thread time together (the longest single one 226 ms): writing 3,040 PC shaders 1.9 s, inside the PC device
  3.7 s.
- Out: the program let go of no pipeline up to the fault.
- What the program got back (slot 86): 2,052 requests a pipeline (0x00000000 with an object), 30,621 different
  requests one and the same answer, 0x80070057 with no object. Slot 62: 53 made, 42 answered 0x80004001 (the
  program's own compute shaders, not made yet). No request got two different answers.
- Root signatures (slot 86): every made pipeline uses one and the same root signature; the refused ones use 5,
  that one among them.
## 2026-11-28 - the progress reports stop while the pipelines are asked (game test 00:36, measured)

- weave/tools/boot_image.cpp now looks at the progress stamp every 50 ms (it was 500 ms) and logs each report at
  its own moment, read from the stamp itself (the program's QueryPerformanceCounter value), in seconds since the
  process was created; weave/d3d12_xs.cpp logs the pipeline requests per tenth of a second on the same time base.
  Read only, as before. Correction: the "every half second" of the earlier entries was the boot tool's own reading
  rhythm; the program reports much more often (57 reports between 51.3 s and 57.1 s, mostly 0.05-0.13 s apart).
- Timeline: 53 pipelines at 2.8-2.9 s (all made), 6 at 4.5 s, then none until 51.2 s. Report 1 at 51.26 s. Then
  the big wave: 51.5-52.9 s, about 62,000 requests (up to 6,783 in one tenth), from 5-6 threads. No report during
  it: report 2 comes at 53.07 s, 1.81 s after report 1, right after the wave ends (53.0 s: 16 requests). Then
  reports every tenth or faster while small groups of requests go on. A second wave at 56.3-57.0 s (about 3,600):
  the gap before report 57 (57.12 s) is 0.71 s. Last requests at 57.4 s, then the fault at image+0x161b994.
- So the program does not report progress while a wave of pipeline requests is being answered, and reports again
  right after it. Which thread waits for which is not measured. The watchdog's budget (30 s) is not near in this
  run; the time the pipelines take is time without an answer to it.
## 2026-11-28 - the shader store: filled in one run, loaded before the start in the next (game tests 01:06, 01:17, measured)

- weave/d3d12_xs.cpp keeps every PC shader it writes, and every refusal with its reason, in a store on the PC
  (AGENTS.md rule 5; %LOCALAPPDATA%\whiwhi\shader-store, one file per build of the graphics library); the boot tool
  loads it before the program's entry thread starts.
- Run 01:06 (empty store): 3,148 translations were made, but only 1,111 different shaders were kept (735 of them
  refusals). The difference: several of the program's threads ask for pipelines with the same shader at the same
  moment, each writes it, and only the first is kept (about 2,000 translations were made twice or more). After
  about 4,000 requests no new shader comes; the later requests only combine shaders already seen. Store file 1.9 MB.
- Run 01:17 (same build): "loaded 1111 written shaders ... in 0.00 s, before the program starts". No shader was
  written during the run (0 translations); the shaders were taken from the store 65,342 times. Pipelines made inside
  the PC device: 3.68 s of thread time up to the 32,768th request (3.91 s in run 01:06).
- The time without a progress report during the big wave: 1.62 s (run 00:36: 1.81 s). So the shaders were the
  smaller part of it; the larger part is the PC device building the pipelines. The time before the first report
  (57.1 s in this run, 51.3 s in run 00:36) is not changed by the store: no pipeline is asked before it.
- Both runs ended as before at the user-interface fault image+0x161b994.
## 2026-11-28 - vkd3d's pipeline cache: the pipelines built once, taken again in the next run (game tests 01:32, 01:43, measured)

- weave/d3d12_xs.cpp no longer turns vkd3d's on-disk pipeline cache off; it keeps it on the PC in
  %LOCALAPPDATA%\whiwhi\vkd3d-cache (AGENTS.md rule 5). vkd3d confirms it in its log ("shader_cache is used",
  "Attempting to load disk cache from ...").
- Run 01:32 (new build: both stores empty): 2,751 translations (27.3 s of thread time together - about ten times
  the earlier runs, not explained), the PC device 3.42 s; vkd3d wrote 781 KB. The first report came at 58.7 s of the
  process; the program itself started about 9.5 minutes after the game test began (the network watch's and the
  window pictures' times; most likely the measure/ scripts the test runs first).
- Run 01:43 (same build): 1,091 shaders loaded from the store before the start; vkd3d took its cache ("Promoting
  write cache to read cache"). Up to the 32,768th request: 0 translations, the store used 65,343 times, and the PC
  device took **0.07 s** of thread time together (3.42 s in run 01:32, 3.68-3.91 s in the runs before).
- The time without a progress report during the big wave: **0.58 s** (1.62 s in run 01:17 with the shader store
  only, 1.81 s in run 00:36 with neither).
- The run ended as before at the user-interface fault image+0x161b994: the fault does not move when the pipelines
  come about three times faster.
- Not changed by any of this: the same 16 device and command-list methods, the storage queue's method +0x30 and
  (since run 2026-11-27 17:41) the texture object's method +0x50 are answered "not implemented" in every run. Where
  each returns to in the program: Temp notes; command-list slot 72 returns into a function one of whose callers is
  a progress report of the watchdog (fn 0xc9e350, MAP.md 4.6); slots 131 and 132 are the buffer requests made right
  after each frame list is created (COMMAND-LIST.md).
## 2026-11-28 - the watchdog's whole state over a run, and the version gate's byte (game test 02:24, measured)

- weave/tools/boot_image.cpp also reads, every 50 ms and only reading, the rest of the watchdog's state
  (docs/exe-map/MAP.md section 4: pause 0x71b6330, kick 0x71b6331, open watch scopes 0x71b6334, stop 0x71b6340,
  crash callback 0x71b6348) and two bytes of the one version gate in fn 0x2478440 (0xa9438f4, and 0x765a6d9 that
  is set when device slot 49 is called), and logs each change.
- Pause, kick and stop stay 0 for the whole run. One watch scope is open from 3.4 s to 56.0 s: all of loading runs
  under the watchdog's long budget (300 s). After that, scopes open and close for a few tenths of a second each.
- The crash callback is set at 0.1 s to image+0x4380, which is an empty function (a single ret). From 57.7 s, when
  frames run, it switches back and forth between that and image+0x258b000 (`mov dword [0], 0x2ef1e94b; ret` - the
  program's own crash with a marker number, MAP.md 4.5): the run loop arms the marker for part of each frame. The
  fault in the user interface (image+0x161b994, at 60.4 s) came while the marker was armed; the callback was
  switched back afterwards, so other threads went on running after the fault.
- The gate byte 0xa9438f4 is 0 for the whole run, so the version gate never reaches its Windows-version test and
  device slot 49 is not called because of that byte, not because of the Windows version. In the exe the byte is
  read at 34 places and has no direct store, so it is filled some other way (not read further).
## 2026-11-28 - what device slots 57, 61 and 67 are handed (game test 02:37, measured; answers unchanged)

- weave/d3d12_xs.cpp logs, for device slots 57, 61 and 67 (all still answered "not implemented"), the thread and
  the first 0x60 bytes behind each of the first two arguments, as words (slot 61 up to 64 calls, 57 and 67 the
  first 6). In the exe, slot 57 is called in fn 0x24774c0 with (a block, 0x61e06b8 = IID_ID3D12PipelineState, a
  result slot) and its HRESULT is checked (negative -> 0x2477a07).
- Slots 57 and 67 both get IID_ID3D12PipelineState as their second argument: both ask for a pipeline object.
  Their first argument is a pointer (the root signature, as in slot 62) followed by pairs of (pointer, length):
  for slot 67 blocks of 0x1c and 0x14 bytes, then one of 0x180-0x2c0 bytes at a 0x200-aligned place, then 0x118-0x1d8
  bytes, two pointers and an 8-byte number that differs per call; for slot 57 a block of 0x184 bytes, one of 0xbc,
  then 0x200-aligned blocks of 0x140-0x200 bytes each with a block of 0xd0 next to it, one pair per stage (one call
  has an empty pair). Reading (inference, not measured: the blocks' bytes were not read): these are the program's
  own compiled GPU code at aligned places with their descriptions - a pipeline made from already compiled code,
  graphics (57, 25,450 requests in run 01:43) and compute (67, 2,689). The earlier reading of slot 67 as a cache
  lookup (docs/exe-map/SHADER-PATH.md) does not fit these arguments.
- Slot 61 (the program's only way to make a sampler, DESCRIPTORS.md A): 46 calls, 26 different descriptions. Word +0x00 is 0; +0x04/+0x08 take 1, 2 or 3 (always equal to each other); +0x0c and +0x10 take 1
  or 2; +0x14 is 0; +0x18/+0x1c/+0x20 take 1, 2, 3, 4 (the public address modes wrap, mirror, clamp, border);
  +0x24 0.0 and +0x28 12.0 (min and max LOD); +0x30 0.0 (bias); +0x34 takes 1, 4 or 8 and is above 1 only where
  +0x04 is 3 (reading: maximum anisotropy, 3 = anisotropic filter); +0x40 is 1; +0x44..+0x50 are 0 or four times
  1.0, the 1.0 only with address mode 4 (border colour). So a PC sampler description can be read from all fields
  except the exact meaning of the values 1/2 at +0x04..+0x10 (point or linear for min, mag, mip).
## 2026-11-28 - the order of the program's pipeline requests on each thread (game test 02:51, measured)

- weave/d3d12_xs.cpp counts, per thread, which pipeline request follows which (device slots 57, 62, 67, 86), and
  prints it with the whole picture of the pipeline flow. Answers unchanged.
- At 32,768 requests to slots 62/86 (56.9 s): 86 then 86 32,667 times, 57 then 57 10,238 times, and not once 57 then
  86 or 86 then 57. Compute: 67 then 62 42 times, 62 then 67 34, 62 then 62 52. First on a thread: 67 8 times, 86 5,
  62 once.
- So for compute the program asks slot 67 (a pipeline from its compiled code) first and slot 62 after the refusal,
  as docs/exe-map/SHADER-PATH.md says. For graphics the two ways are separate: the requests through slot 57 (25,450
  in this run) are not asked again through slot 86. Those pipelines are not asked for in any other way, so today
  they are not made at all.
## 2026-11-28 - Windows' own Direct3D 12 accepts 2,921 of 2,925 pipelines the weave makes (the "Windows accepts" game test 03:11, measured)

- New: scripts/windows_check_test.ps1 runs the game test with WHIWHI_WINDOWS_CHECK set. weave/d3d12_xs.cpp then also
  hands a copy of every root signature (device slot 16) and pipeline (slot 62 compute, slot 86 stream, with its
  shaders and input layout) it gives vkd3d to weave/tools/windows_check.exe, through a pipe in memory, by a thread of
  its own; the program's answers do not change. The helper loads d3d12.dll and dxgi.dll from System32 only (the run
  folder also holds vkd3d's d3d12core.dll) and logs which files it got: C:\Windows\system32\d3d12.dll and
  D3D12Core.dll, adapter AMD Radeon RX 9070 XT (vendor 0x1002, device 0x7550, 16,191 MiB).
- Result of the run (game test PASS, the same fault at image+0x161b994):
  - pipeline streams (slot 86; their vertex and pixel shaders are the weave's own DXBC, written from the program's
    machine code): 2,921 made by both vkd3d and Windows; 4 made by vkd3d and refused by Windows with 0x80070057
    (copies 2990, 3078, 3079, 3084, the last of the run);
  - root signatures: 89 made by both; 17 made by vkd3d and refused by Windows with 0x80004005;
  - compute pipelines (slot 62, the 53 shaders of the console library XboxBvhBuilder.dll, handed on unchanged in
    the console's form of DXIL): not handed to Windows, because their root signature is among the 17 Windows did not
    make.
- Windows' debug layer (d3d12SDKLayers.dll) is not installed on this PC, so Windows gives its answer numbers only, no
  reasons. Which root signatures the 17 are (the program's, renamed by the weave, or a library's as given) is not
  measured yet.
## 2026-11-28 - which root signatures Windows refuses, and what the program hands over with device slots 57 and 67 (game test 03:25, measured)

- The Windows check (scripts/windows_check_test.ps1) now tells the program's root signatures (made by the weave from
  the program's own layout) from a library's (handed over as given). Run 03:25: the program's 89 are made by vkd3d and
  by Windows alike; the 17 Windows refuses (0x80004005) are all a library's, as given. Pipeline streams as before:
  2,921 made by both, 4 refused by Windows (0x80070057). The 53 compute pipelines of that library are not handed to
  Windows because their root signature was not made there.
- weave/d3d12_xs.cpp: for device slots 57 (graphics) and 67 (compute) the weave reads the 12 (pointer, length) pairs
  after the root signature and logs only their shape: empty, not readable, aligned to the GPU's code alignment or
  not, and for aligned ones whether the weave's own instruction walker reaches an end-of-program within the length.
  No bytes are logged.
- Slot 57, 16,384 calls: pairs 2 and 4 are aligned blocks; in 13,744 (pair 2) and 12,368 (pair 4) calls the walker
  reaches an end-of-program (inference: the program's compiled GPU code, two stages; pair 2 empty in 579 calls,
  pair 4 empty in 4,016). In 2,061 (pair 2) the walker stops on a word it has no format for. Pairs 0, 1, 3, 5 are
  unaligned blocks of tens to hundreds of bytes (inference: descriptions); pairs 6-11 empty in all.
- Slot 67, 2,048 calls: pair 2 is the aligned block (end-of-program in 1,213, unknown word in 835); pairs 0, 1, 3
  unaligned; pair 4 is not a readable (pointer, length) in 2,036.
- Both: after the end-of-program the rest of the block is not all filler. Not read further.
- Fault unchanged at image+0x161b994.
## 2026-11-28 - the code handed to device slots 57 and 67 is not the code inside the containers of slot 86 (game test 03:47, measured)

- weave/d3d12_xs.cpp: each program is named by a hash of its words (first word through the end-of-program word):
  the programs inside the containers this library translates (slot 86), and the aligned pieces of slots 57 and 67
  whose walk reaches an end-of-program. Only counts are logged. The unaligned pieces are checked for the two
  container forms the library reads (DXBC, the program's own 0xDCE7 packing).
- Run 03:47 (new build, so a new and empty shader store: every slot 86 container was translated in this run): 735
  different programs inside the slot 86 containers; slot 57 handed 6,543 different programs in 16,384 calls, slot 67
  1,656 in 2,048. **None of them is the same as one inside the slot 86 containers.** So the bulk of the program's
  compiled code reaches the device only through slots 57 and 67, and it is not code the translator has seen.
- Slot 57 has three aligned code pieces, not two: pairs 2, 4 and 6 (pair 6: 3,996 of 16,384 calls reach an
  end-of-program; pair 4 and 5 empty together in 4,016 calls, pair 2 and 3 empty together in 579). Each code piece
  is followed by an unaligned piece (pairs 3, 5); pairs 0 and 1 are unaligned pieces too. None of the unaligned
  pieces is a DXBC container or the program's 0xDCE7 packing.
- Slot 67: pair 2 is code, pair 3 an unaligned piece, pairs 0 and 1 small pieces; pair 4 is not a readable
  (pointer, length), so slot 67's description has another layout after pair 3.
- The weave's walk stops on a word it has no format for in 2,061 of slot 57's pair 2 and 836 of slot 67's pair 2.
- Fault unchanged at image+0x161b994.
## 2026-11-28 - slot 57 makes base pipelines; without them the program builds whole pipelines through slot 86 (read in the exe)

- fn 0x2479760 (the program's way to a graphics pipeline, reached from fn 0xb5a5d0 and fn 0x2479f10): if the
  base-pipeline manager exists (global at 0x75ddb90), it first calls fn 0x2479f40. That function looks a base
  pipeline up in a hash table; when one is there it asks device slot 55 (+0x1b8) for a pipeline derived from it,
  with a small description built on its stack. When none is there it returns no pipeline, and fn 0x2479760 then
  builds a whole pipeline stream (fn 0x86f090, 0x2b0 bytes) and asks device slot 86 (+0x2b0).
- The base pipelines are made by device slot 57 from a job (fn 0x24772f0 -> fn 0x24774c0, one per list entry); only
  a pipeline slot 57 made goes into the table.
- So: because the weave answers slot 57 with "not implemented", the table stays empty, slot 55 is never asked
  (no run has logged it), and every graphics pipeline comes through slot 86 as a whole stream. Correction to the
  02:51 entry: graphics slot 57 does have the program's own other way - slot 86, on another thread and later, which
  the per-thread order count could not see.
- docs/exe-map/GRAPHICS-CALLS.md rows 55 and 57 say this now.
## 2026-11-28 - samplers taken by number: written in the PC's own form; the next stop is where the shaders' tables meet the root signatures (game test 04:19, measured)

- weave/shader_pc.cpp: a sampler the program loads from its sampler table at a place computed at run time (the
  offset register holds bytes into the table, 16 to a sampler) is now written as the PC's own form of it: the table's
  whole range is declared from place 0 (dcl_sampler S[0:*] in the table's register space) and the sampler is taken
  from it by number, place = the load's fixed place + offset register / 16, taken where the program reads the
  register. Fixed samplers of the same table are read from that one range at their place, so no two declarations
  overlap. weave/tests/test_shader_pc.cpp: the pixel program of the sampler test once more with the place by number
  (runs on the test machine and is read back by the system disassembler). 27 of 27.
- Run 04:19 (new build, empty shader store), set against run 03:47: of 32,768 slot 86 requests, 29,608 had stopped
  on "a sampler taken from a table at a place computed at run time"; now none does. Made pipelines unchanged at
  2,052. The requests now stop at the library's own check of the written shader against the stream's root signature
  (bindings_against_signature, before vkd3d is asked):
  - "a constant buffer at place N of table 0, which has 2 places" (N = 2..6): 24,010 requests, 534 different
    shaders (was 864);
  - "a sampler named as root parameter 0, which is 'T' in the root signature": 6,048 requests, 120 shaders (new);
  - smaller: a sampler the pass cannot tell 126, a resource from the descriptor heap by number 162, a texel read the
    pass cannot type 288, s9 read as a number 10.
- Windows check of the same run: unchanged (2,921 streams made by both, 4 refused by Windows; 89 program root
  signatures made by both). No new shape reached Windows, because the requests stop before vkd3d.
- Not read yet: why shaders name table places the stream's root signature does not have. The shaders' containers
  carry their own root-signature key (PRIV, docs/console-libs). Fault unchanged at image+0x161b994.
## 2026-11-28 - the shaders read table places past the root signature's ranges; the PC tables now have no end (shader table check ~04:30, game test 11:57, measured)

- Shader table check (WHIWHI_SHADER_CHECK, no code change, file kept on the PC): 1,088 pairs of a shader and the root
  signature its request names, 106 root signatures. Every parameter number the shaders' tables give is one of the
  named signature's parameters (17,886 and 2,886 held, 0 not) and of the right kind (constants, root buffer,
  table). The containers' PRIV keys: 11, none named with more than one root signature. But of the table resources,
  2,255 of 3,856 sit at a place (word offset / 8) the named table's ranges do not have, and 1,941 of 2,428 at a
  register its ranges do not hold. So the shaders and their root signatures belong together, and the shaders read
  past the end of the ranges: on the console a table is the address the program sets, and nothing bounds a read.
  Separate, not read: 1,716 fixed-sampler entries name no fixed sampler of the named signature.
- weave/d3d12_xs.cpp program_layout_signature: the PC table ranges the weave makes from the program's root
  signatures have no end (NumDescriptors UINT_MAX), so register k of space p is place k of the table for any k.
- Run 11:57 (new build): slot 86 made 2,986 pipelines (was 2,052); answering took 12.5 s together (was 2.2 s: vkd3d
  now builds more). Windows check: the 89 program root signatures with open-ended tables are made by Windows too;
  4,271 pipeline streams made by both (was 2,921), 4 refused by Windows as before.
- The requests now stop at "a sampler named as root parameter 0, which is 'T' in the root signature": 29,194 of
  32,768. Fault unchanged at image+0x161b994 (progress reports up to 72.2 s).
## 2026-11-28 - the program's other systems from outside: a steady 30-frame rhythm, every frame empty (game tests 12:38, 12:43, measured)

- weave/d3d12_xs.cpp `rhythm`: once a second, on its own thread and on the process clock the boot tool's watchdog
  reports use, the weave writes how many pictures the program presented and the longest stretch without one, how
  many frame events it waited for and how long, and how many submissions (the console's own queue method, slot 35)
  with how many command lists it handed to its queues. Counts only. (The first build counted the PC's ordinary
  submit method, which the program does not use, and showed 0 submissions: corrected the same day.)
- scripts/game_test.ps1 with the measurement cache: the program started 1 s after the test (was 9 minutes).
- Run 12:43, per second from 61 s to 75 s of the process: 90 presents, the longest stretch without one 32 ms; 180
  frame waits, about 945 ms waited; 180 submissions with 270 command lists. Per frame of the frame clock (33.3 ms,
  30 a second): 3 presents, 6 frame waits, 6 submissions, 9 command lists. Run 12:38 counted the frames: from
  present 512 to present 1,024 the frame token advanced 171 - about 420 frames in 14 s, 1,256 presents.
- Every draw of those frames is held (whole.txt: 1,247 draws held, 1,255 lists set the console's rectangle
  topology 0x11 before them): no frame has anything drawn in it. The program waits most of each second for its
  next frame: it is not overloaded.
- At about 76 s the rhythm stops in one second (no present, no wait, no submission), then the fault at
  image+0x161b994, the same as in every run since 2026-11-27. Set against run 2026-11-27 23:13 (253 lists, 241
  draws), the program now records about 5 to 7 times as many frames before it: the same ending hides that
  (docs/MAPPING-PITFALLS.md, "The same ending hides progress").
## 2026-11-28 - the window in front and on the whole screen; the graphics driver takes it for a game (game test 12:58, seen by ExCorvus)

- Where the program's picture size comes from (read with Windows' own DXGI on this PC, outside the weave): Windows
  lists for the main screen (\\.\DISPLAY1, desktop 2560 x 1440) 369 modes up to 3440 x 1440, none of 3840 x 2160.
  The program still makes its window and its surface 3840 x 2160: that size is the program's own, the console's
  output size (on the console the display hardware scales it to the TV), not a mode Windows offered. The program
  pumps its own window messages (PeekMessageA, TranslateMessage, DispatchMessageA in fn 0x24846d0, called from fn
  0xc9e5e0) and leaves every message to Windows (DefWindowProcA).
- Run 12:43: scripts\fullscreen_window.ps1 made the window frameless over DISPLAY1 within 0.5 s, but Windows
  refused to bring it to the front (the run was started from a console in the background, not by the user).
- Run 12:58, with ExCorvus at the PC: the same, and Windows brought it to the front ("in front: True", responding
  until the fault). ExCorvus saw it come to the front and fill the screen, and then the graphics driver's own
  Radeon overlay appeared - the sign AMD's driver shows when it takes a program in front on the whole screen for a
  game. The fault at image+0x161b994 came as in every run.
- What follows (ExCorvus): the program is started apart from the test's measurements, the way it is started by the
  user - the measuring, the start and the judging become three separate scripts.
## 2026-11-28 - the game test in three parts: measuring, starting the program, judging (game tests 13:07, 13:26)

- ExCorvus: the measurements and the program start separately. scripts\measure_test.ps1 measures the copy and starts
  nothing (only when what the measurements read has changed); scripts\run_program.ps1 starts the program and nothing
  else, where it can be seen, and writes run.txt beside the run's log (build, commit, times, whether the game folder
  stayed unchanged, the key of the measurements of that moment); scripts\game_test.ps1 -Run <folder> starts nothing
  and judges a finished run, against measurements whose key is the run's (taken again when what they read changed).
  Without -Run it does all three, starting run_program.ps1 as a process of its own. What the three share is in
  scripts\test_common.ps1. A run you start yourself is one Windows lets come to the front.
- Found while doing it (two faults of the scripts, not of the program): Start-Process -Wait waits for every process
  the started one starts, and the live log window never ends - the first game test waited after the program had
  ended (it is now waited for as one process, and the log window closes 5 s after the program ends; 46 log windows
  of earlier runs were still open). And the verdict's "end" line has named the boot tool's first watchdog-state
  line since that reading came in (commit 968), not where the run ended: it now skips those lines.
- Run 13:07 (judged on its own) and run 13:26 (all three): PASS; the window came to the front, frameless at
  2560 x 1440 on DISPLAY1; the end is the fault at image+0x161b994, as before.
## 2026-11-28 - the console's rectangle list answered: drawn through a rectangle pipeline that adds the fourth corner (game tests 13:47, 13:50, 13:52, measured)

- Measured first (run 13:26, wants ledger): the program draws once per picture at one place (image+0xbff06), and
  before it sets the triangle list (0x4) and then the rectangle list (0x11); all 1,193 draws were held, none drawn
  with triangles. So every picture the program shows is that one rectangle draw.
- ExCorvus: "we need to make our weave answer correctly". The PC's drawing interface (Windows' Direct3D 12 as much
  as Vulkan) has no rectangle mode; the console's chip adds each rectangle's fourth corner. The weave now gives the
  same answer in its own words: weave/shader_dxbc.cpp rectangle_geometry_shader makes, from the vertex shader's
  outputs, a geometry shader (gs_5_1, forms measured from the system compiler's output) that passes corners 0 and
  1, adds corner 0 + corner 2 - corner 1 (the formula measured in the executable, FINDINGS 2026-11-27), and ends with
  corner 2, as two triangles; every value goes with its corner, integers from corner 0. weave/d3d12_xs.cpp keeps the
  stream of each triangle pipeline made at device slot 86 and, at a draw while 0x11 is set, makes once the same
  pipeline with that geometry shader, sets it around the draw and sets the program's pipeline back. The PC list is
  set to a triangle list for 0x11. Indirect executions while 0x11 is set stay held (not answered yet).
- Run 13:47: no rectangle pipeline - the pipeline set for the rectangle draws had not been kept. Run 13:50 measured
  why: it is described with primitive topology type 19. Correction of 2026-11-27: type 19 was inferred to be the
  quad list from its number; measured, it is the type of the program's rectangle pipelines. The 4 streams Windows'
  own Direct3D refused (0x80070057) while vkd3d made them were these. The weave now asks the PC for type 19 as a
  triangle pipeline (the type the chip draws rectangles with), and keeps those streams as well.
- Run 13:52 (with the Windows check): PASS. One rectangle pipeline made (932-byte geometry shader); 1,187
  rectangle draws drawn through it (3 corners, 1 instance each), none held. Windows' own Direct3D 12 accepts all
  4,276 pipeline streams now (none refused) and the program's 89 root signatures.
- Pointing forward (noted, not followed): the run still ends at the user-interface fault image+0x161b994 (~72 s),
  and after it the program's breakpoint image+0x344196 follows a texture the weave's texture library has no size
  for: 2560 x 1440 (the screen's size), format 115, flags 0xc00001. The window reports "not responding" from that
  moment (fullscreen.txt: 18.5 s after it appeared) until the process ends. The program's loading (its watch scope
  open) lasts from 3.2 s to 50.9 s of the process.
## 2026-11-28 - the screens plugged anew: the program's screen is taken from what the weave names to it (game test 14:08)

- ExCorvus plugged the screens anew: the 4K screen (U28E570, 3840 x 2160) now hangs on the RX 9070 XT and is the
  main screen, \\.\DISPLAY6; the ultrawide (CU34G4) is on the processor's graphics, \\.\DISPLAY1. Measured with
  Windows' DXGI: the card's only output is DISPLAY6 and lists 3840 x 2160. scripts\fullscreen_window.ps1 had
  DISPLAY1 written in: it would have put the program's window on the other card's screen.
- scripts\fullscreen_window.ps1 now takes the program's screen from the run's log (the output the weave names to the
  program, EnumOutputs(0)), else -Monitor, else the monitor Windows put the window on. ExCorvus: nothing else may be
  on the program's screen or in focus when it starts - the live log window (scripts\run_program.ps1) starts
  minimised and is shown on another screen without being made active, then the program's window is brought to the
  front. scripts\install_port.ps1 passes the port's log the same way.
- Run 14:08: "the program's screen, as the weave named it to the program: \\.\DISPLAY6"; Windows had placed the
  window at 5760 x 2190 (the program's own 3840 x 2160, scaled by Windows for a program that does not declare its
  own scaling, the screen being at 150 %); set frameless at 3840 x 2160 on DISPLAY6; the log window shown on
  DISPLAY1. "Brought to the front: Windows refused" (started from a console in the background, as at 12:43). The
  rectangle pipeline made, rectangles drawn; the end as before.
## 2026-11-28 - the shell's process tells Windows what it is: made for Windows 10/11, aware of each screen's scaling (game test 14:15)

- ExCorvus: "it needs to seem the same for Windows"; "the shell part of the software is where the weaver weaves
  from". Measured: the executable has no resource section, so no manifest of its own; the program runs in the
  process of boot_image.exe, and that process's manifest held only the execution level (asInvoker). So Windows took
  the process for an old program: no Windows version named as the one it was made for, and no word on screen
  scaling - Windows scaled the window itself (run 14:11: the program's 3840 x 2160 window placed at 5760 x 2190 on a
  screen at 150 %).
- weave/tools/boot_image.manifest (embedded by the linker, weave/CMakeLists.txt): supportedOS Windows 10/11, and
  dpiAware true/pm with dpiAwareness PerMonitorV2 (Windows hands the process real pixels, as nothing scales the
  program's window on the console). Read back from the built boot_image.exe with mt.exe: both are in it.
- Run 14:15: PASS. Windows placed the program's window at 0,0 3840 x 2160 on DISPLAY6 by itself - exactly the
  program's own size and the screen's; the swap chain 3840 x 2160; rectangles drawn; the end as before (fault
  image+0x161b994, then the breakpoint image+0x344196). Brought to the front: Windows refused (the run started from
  a console in the background).
## 2026-11-28 - the user: answered as Windows answers on an account with no Xbox user (game test 15:12, measured)

- Measured with Windows' own runtime, outside the program (local probes, not in the repository): both user
  interfaces the program asks for are handed out by Windows on every account, without a network connection. So
  the weave's earlier answer "this interface does not exist" was one Windows never gives. On the account that runs
  the weave they are not passed through: there, "add the default user" would be answered with that account's Xbox
  user (ExCorvus: no signing in while testing). On a second local account without an Xbox user, with the program's
  own configuration file present, Windows accepts "add the default user silently", its completion comes, and the
  result is 0x89245106 with no user. Without that file the result is 0x80070002 (the identity is missing).
- The program asks for the user once at start (fn 0x5bb5390 -> fn 0x1dbc550, option 1 = silently, only when it has
  no user); the answer comes back through its own queue, which it pumps itself; the callback (fn 0x2219490) reads
  the result and, with no user, lets the block go and notes that it has none: no sign-in window, no retry.
- weave/xgameruntime.cpp: the user interfaces are the weave's own objects. "Add a user" is begun on the program's
  own block with Windows' base object and completed with 0x89245106; the result is read back through Windows. Every
  other method is logged once and answered "not implemented".
- Run 15:12 (PASS): the program asks for the user interface, registers for user changes (method +0x108, not
  measured, answered "not implemented"), adds the default user silently (begun: 0), and its own queue delivers the
  completion: it reads the result 0x89245106, no user. It asks nothing more of the user. The program opened no
  network connection (net watch: tcp 0, udp 0). Windows' own gaming services connected to Microsoft once at the
  start (gamingservices and the Xbox app, 15:12:21-23), as on the probe account; whether the run caused that is not
  measured.
- Unchanged: the steady rhythm (90 presents a second from 59.6 s to 67.6 s), the rhythm stopping at about 69 s and
  the fault at image+0x161b994. The user was not what the user interface element waits for.
## 2026-11-28 - the second part of the sampler: Windows' sampler heap, indexed directly (game tests 15:21, 15:23, measured)

- weave/d3d12_xs.cpp, a measurement only: for every sampler the shader's own tables name in a root parameter that
  is a table of resources (the 29,195 refusals "a sampler named as root parameter 0, which is 'T'"), the weave logs
  the root signature's parameter letters, its flags and its fixed samplers, and what else the shader reads from the
  same table; for every call of device slot 61 (the program's only sampler maker, answered "not implemented") where
  its target lies among the descriptor heaps made here.
- Run 15:21: every refused sampler is in the same kind of root signature, 'Tc' (a table and root constants), with
  0 fixed samplers. The sampler is the one picked by a number computed at run time; the table holds textures 8 words
  (32 bytes) apart and a constant buffer after them. All 49 calls of slot 61 write into a descriptor heap of type 1,
  the sampler heap, as the program sees it (arguments 3 and 4: 1 and 1, 2 or 3).
- Run 15:23: those root signatures carry the flags 0x801: 0x1 (input layout) and 0x800, Windows' "the sampler heap
  is indexed directly by the shader". So the program's shaders pick their samplers straight from Windows' sampler
  heap by number, the same way Windows' own D3D12 allows it; the program writes them there through slot 61.
- What is missing, from this: the samplers are never written (slot 61 not answered), and the translator gives the
  sampler as part of root parameter 0 instead of the sampler heap the flag names.
## 2026-11-28 - device slot 61 answered: the program's samplers written into Windows' sampler heap (game test 15:35, measured)

- Read in the exe (docs/exe-map/DESCRIPTORS.md section A, one row corrected: description +0x40 is the record's
  byte +0x09 when the flags' bit 7 is set, else 1): the sampler record's flags word fits Windows' own filter number
  (default 0x15 = MIN_MAG_MIP_LINEAR, bit 0x40 anisotropic, bits 7-8 the reduction); fn 0x12b96b0 takes it apart
  into the description's fields +0x04..+0x14, and after slot 61 the program copies the place into its
  shader-visible sampler heap with the public copy (device slot 24, one descriptor, type 1).
- weave/d3d12_xs.cpp, device slot 61: the description is put back together into Windows' sampler description the
  way fn 0x12b96b0 took it apart, and Windows' CreateSampler writes it at the place the program names. Stated
  choices: a comparison sampler is told by its comparison function not being 1; an address mode 0 is given as 1.
- Run 15:35 (PASS): all 49 calls answered; every sampler lies in the sampler heap (type 1). Filters 0x15 (linear),
  0x14 (linear, mip point), 0x0 (point), 0x55 (anisotropic, 4 or 8); address modes 1-4; LOD 0..12, bias 0; no
  comparison sampler. No device removal. The shaders still take their samplers from root parameter 0 (the
  29,195 refusals remain), so nothing reads these yet; the fault at image+0x161b994 is unchanged.
## 2026-11-28 - sources: no leaked development kit

- First public reports that the console development kit was leaked: 28 November 2026 (news sites, citing
  Notebookcheck; no date of the leak itself is given). This project used none of it, before or after: nothing was
  downloaded, opened or read. Everything here comes from the program itself, from Windows on this PC and from public
  documentation, and each result in this file names where in the program it was measured.
- For the dates: the first commit of this repository is from 25 November 2026; the description of how the program
  makes its samplers (docs/exe-map/DESCRIPTORS.md, device slot 61 and the sampler records) is from 26 November 2026;
  the finding of today that the records carry Windows' own filter number builds on that description and on the game
  tests of today, all in the history.
## 2026-11-28 - the sampler heap reached: 37,138 of 37,833 pipelines made; the program builds on and lives past 120 s (game test 15:51, measured)

- weave/d3d12_xs.cpp: a program root signature that carries SAMPLER_HEAP_DIRECTLY_INDEXED (0x800) gets, in its PC
  form, one more parameter after the program's: a table of samplers over the whole sampler heap from its start
  (sampler registers of space 0, where the written shader names a sampler taken from the heap by number). The
  weave sets it to the start of the shader-visible sampler heap the list has, whenever the program sets its heaps or
  a root signature on the list. This is the same work as Windows' direct indexing in the older shader language the
  translator writes; the program never sees the parameter. If Windows' writer refuses the description with it, the
  description is written as before (logged; not seen in this run).
- Run 15:51 (PASS): of 37,833 pipeline requests 37,138 made (was 2,987 of 32,768), from 698 of 714 shaders. The
  29,195 refusals "a sampler named as root parameter 0" are gone. Left: 216 "a resource taken from the descriptor
  heap by number" (6 shaders), 312 "a texel read whose values go to an instruction the pass cannot type" (6), 156
  "MIMG 32, a sampler the pass cannot tell" (3), 11 vertex "s9 holds an address" (2).
- The ending changed. The program presents once at about 52 s, opens a watch scope at 50.3 s (300 s budget) and
  then keeps building pipelines, all made, about 170 a second on 5 threads, up to the end of the test at 121 s.
  No fault: the program is alive at the end ("still running after 120s"); no frame after the first; the progress
  stamp is unchanged from 51.6 s (inside the watch scope, the watchdog's budget is 300 s). The fault at
  image+0x161b994 did not come within 120 s. Before this, the refused pipelines cost almost no time, so the
  loading ended at once and the user interface came; now each is made by the PC driver. vkd3d's pipeline cache is
  filled in this run; whether the next run is faster is not measured yet.
## 2026-11-28 - second run with the sampler heap: the loading ends at 76 s, frames for 10 s, then the same fault (game test 15:55, measured)

- Same build as 15:51, 300 s allowed, vkd3d's pipeline cache filled by the run before (11 MB in two files).
- Pipelines: 40-60 s of the process 42,597 asked, 41,775 made; 60-80 s 10,556 asked, 7,744 made; from 80 s 4,151
  asked, 44 made. Up to request #53,656: 49,560 made, 4,096 not. The late refusals are new shaders meeting the
  translator's remaining gaps (vertex MUBUF 0, SOP1 15, SOP2 53, VOP1 53/54, reads s0 / v3 before any write; pixel
  VOP3 257/320/785, SOP1 11, a texel read whose values tell no kind of number, data after the end-of-program word).
- The watch scope opened at 50.6 s closes at 76.1 s: the loading ended, 25 s after it began (in the run before it
  was still open at 121 s). Frames from 77.9 s to 87.9 s, 883 presents; the watchdog's crash callback alternates
  with the run loop's marker as in the runs before 15:51. Then the fault at image+0x161b994 (read at 0x8), at
  about 89 s of the process.
- Correction to the entry of 15:51: there I wrote that the fault had probably followed from the refused pipelines.
  It did not: with the loading over, the program reaches its user interface and the fault comes as before. It is
  its own cause, after the loading.
## 2026-11-28 - the ray test is in the program's own compute shaders, not in its graphics pipelines (game test 15:59, measured)

- weave/d3d12_xs.cpp: the ray census (MIMG 0xe6/0xe7, the GPU's ray test against an acceleration structure) also
  reads every different compute shader of the program's own that device slot 62 is handed (all still answered "not
  implemented"), logged at every power of two with the process time; the graphics census is also logged every 8,192
  requests. Counting only.
- Run 15:59 (PASS, ended at the fault image+0x161b994 as before): slot 62 was handed 2,048 requests by 54.9 s, 2,041
  different shaders. 14 of them hold the ray test. 1,171 could not be read by the census (the container or its
  program was not found by the reader used for the graphics shaders; not looked into). Graphics, slot 86: after
  49,152 requests, 0 of 714 shaders hold the ray test.
- So the ray test the program uses sits in its compute work, which is the part still unanswered (slot 62, "a
  compute pipeline of a console shader"); its graphics pipelines have none. How many of the 1,171 unread ones hold
  it too is not known.
## 2026-11-28 - where the program's compute shaders cannot be read, and the shader store named by the translator (game tests 16:09, 16:14, measured)

- The program's compute shaders are Xbox DXIL like its graphics shaders (weave/shader_program.hpp): the public DXIL
  header, "NOBC" where Windows' DXIL has its LLVM code, and between them the directory with the packed module of
  the GPU's machine code. Packing and directory read fine for all of them.
- Run 16:09 (PASS), the 1,170 different compute shaders the reader could not read, by where the walk through
  their machine code stops: about 480 stop on a word of no known format, every one with top bits 0x3f, right after
  a VOP2 or VOP1 instruction (VOP2 28: 371 of them; VOP1 1: 40; VOP2 37: 36; VOP2 15: 20; others). About 700 reach
  the first end-of-program word with more code after it: in about 380 the rest walks on to 1 to 5 more
  end-of-program words and then only filler (programs with several ends); in about 300 the rest stops on a word of
  no known format.
- Inference (public instruction set of this GPU generation, not yet checked against the words): a VOP1/VOP2/VOPC
  whose first source field is 0xF9 (SDWA), 0xFA (DPP16), 0xE9 or 0xEA (DPP8) carries one more word, and a DPP word
  with row and bank masks 0xF starts with 0xFF, top bits 0x3f. The walk (weave/shader_walk.cpp) does not count that
  word, and the decoder (shader_isa.cpp) would read 0xF9/0xFA as an inline constant. Neither is changed yet: before
  the walk knows the word, the translator has to refuse such instructions.
- The shader store is now named by the translator's own code (weave/CMakeLists.txt: a hash of shader_*.cpp/hpp and
  inflate.*, plus kStoreCaller in d3d12_xs.cpp for the place that calls it), not by the whole library: a change
  elsewhere in the weave keeps it. AGENTS.md rule 5 says so. Run 16:14 (PASS) started the new store
  (translator-1468d784190cabc4-1.bin, 5.9 MB).
## 2026-11-28 - the code reader knows the extension word and programs with several ends: 69 of 2,041 compute shaders left unread, 55 hold the ray test (game test 16:31, measured)

- weave/shader_walk.cpp: a VOP1/VOP2/VOPC whose first source field is 0xF9 (SDWA), 0xFA (DPP16), 0xE9 or 0xEA (DPP8)
  is two words (public instruction set of this GPU generation). weave/shader_program.cpp: a module's program runs
  to the last end-of-program word that only filler follows (the walk goes on from each end). weave/shader_pc.cpp:
  the translator refuses such an instruction by name ("its cross-lane form (DPP)" / "its sub-word form (SDWA)"),
  since it carries one lane and the field is not an inline constant. Tests: test_shader_walk (the forms, a DPP
  word starting with 0xFF), test_shader_program (a program with a second end).
- Run 16:31 (PASS, the translator changed, so a new shader store): of 2,041 different compute shaders of the
  program's own, 69 are left unread (was 1,170); 55 hold the ray test (was 14 counted). The 69 reach a second end
  and then run out of words. Graphics, slot 86: after 49,152 requests 48,251 made, as before; some pixel shaders
  now stop one step later, in the decode ("the program ends at word N but there are M words after it": the
  decode does not follow several ends yet), the same shaders that were refused before.
- With vkd3d's cache the loading ended at 64.2 s; the fault at image+0x161b994 came at about 65 s, then the
  breakpoint at image+0x344196 on another thread, as before.
## 2026-11-28 - plan (not a finding): the program's own shaders unchanged to vkd3d-xbox; whibwhi-linux as a Proton fork

- Decided with ExCorvus: the weave should not stand between the program and vkd3d with shaders of its own. The
  program's Xbox shaders (Xbox DXIL: "NOBC" where Windows' DXIL has its LLVM code, the packed module of the GPU's
  machine code in between) go to vkd3d-xbox unchanged, through the D3D12 call the program makes; the shader
  translator of the dxil-spirv fork (dxil-spirv-xbox) recognises them and turns the machine code into SPIR-V where
  it turns every DXIL shader into SPIR-V. One translation instead of two (today: Xbox code -> DXBC in the weave ->
  SPIR-V in vkd3d). The reader of the machine code (weave/shader_program.*, shader_walk.*, shader_isa.*) moves
  there; it is this project's own code. Compute shaders first (device slot 62, not answered today, so nothing that
  works is touched); graphics later. Upstream will not take Xbox DXIL (PR #384, closed); that is fine: the Xbox
  parts stay in the forks.
- whibwhi-linux (ExCorvus/whibwhi-linux, not started): a fork of Proton with the weave woven in. Wine and Proton
  answer what Windows answers here; the weave adds only what is the console's; vkd3d-xbox in place of vkd3d-proton.
  To measure first: what Wine answers for the game runtime (xgameruntime) and GameInput, which Windows answers here
  with its own files. The forks are separate repositories (AGENTS.md rule 8); their licences (Wine LGPL, Proton
  mostly BSD) allow it.
## 2026-11-28 - the GPU on this PC answers in its own instruction words (measured with the driver, no game run)

- A small probe (local, not in the repository) asked the graphics driver on this PC (AMD Radeon RX 9070 XT, driver
  26.11.2, its LLPC compiler) for its own machine code of two small compute shaders, through VK_AMD_shader_info
  (disassembly with the instruction words, and the binary: an ELF file of 7,552 and 10,928 bytes).
- The driver's own words, set against the program's own GPU code as the weave reads it (581 modules, every walk
  ending on its end-of-program word, 2026-11-26):
  - end of program: the driver writes 0xBFB00000; the program's code ends on 0xBF810000.
  - waiting for memory: the driver writes separate waits per kind (s_wait_kmcnt 0xBFC70000, s_wait_loadcnt
    0xBFC00000) and an extra scheduling word (s_delay_alu 0xBF87....); the program's code has one wait instruction
    for all kinds.
  - scalar loads (s_load_b128: F4004000 F8000000) and buffer loads and stores (buffer_store_b32: C406807C ...)
    are laid out differently from the scalar and buffer loads of the program's code, which the weave reads by the
    public layout of the program's GPU generation (shader_walk.cpp: MUBUF/MTBUF of that generation).
  - cross-lane work is there in the driver's own code: DPP steps (v_add_nc_u32_dpp ... 0xFA), v_permlanex16,
    v_permlane64, v_readfirstlane; the compute shaders ran 64 lanes wide (exec as a 64-bit mask).
- So the GPU of this PC does not take the program's GPU code word for word: the end word alone already differs.
  What the GPU runs is written by its driver, from a shader the driver is handed (SPIR-V through vkd3d). Not
  measured: a full table of which of the program's instructions keep their words on this GPU.
## 2026-11-28 - every heap the shaders see is held twice, and the same slot holds two different things (game test 17:02, measured)

- weave/d3d12_xs.cpp `compare_heaps`: every 10 s, for each descriptor heap of type 0 and 1, slot by slot, what is in
  the memory the program sees (from the memory library) and what is in the driver's heap (the PC heap vkd3d made,
  on VK_EXT_descriptor_heap with 32-byte resource and 16-byte sampler descriptors, run 16:31), and the first slot of
  each kind of difference as words. Read only.
- At 64 s (one round before the UI fault): the large heap shaders see (1,245,184 slots of 32 bytes): 334,315 slots
  filled only in the program's memory, 0 only in the driver's, 0 the same, 61 different. The program's slots hold
  one small number in the first word and zeros after it (slot 0: 1; slot 17: 0x12) - not descriptors; read as the
  program's own list of the next free slot (inference, not read in the exe). In the 61 slots the driver has a real
  descriptor (eight words), the program's memory still holds such a number.
- The sampler heap shaders see (128 of 16 bytes): 43 samplers only in the driver's heap. The sampler heap shaders do
  not see: 85 slots with the program's numbers, 43 with a sampler in the driver's heap and a number in the
  program's. The small heaps of type 0 shaders do not see: 2 slots only in the driver's.
- So each of these heaps exists twice, and in every slot where a descriptor was made the two hold different things:
  the descriptor in the driver's heap, the program's own number in its memory. On the console there is one memory:
  the library's write of a descriptor lands in the slot the program sees. A raw copy the program makes of such a
  slot (DESCRIPTORS.md C.2) copies its number, not the descriptor.
## 2026-11-28 - the driver takes memory someone else chose as a descriptor heap (measured with the driver, no game run)

- A second small probe (local, not in the repository) on the RX 9070 XT, driver 26.11.2, with VK_EXT_descriptor_heap
  and VK_EXT_external_memory_host (no capture/replay feature enabled), on 1 MiB of plain CPU memory from
  VirtualAlloc (64 KB aligned, like the program's heaps):
  1. The driver writes a sampler descriptor straight into that CPU memory (vkWriteSamplerDescriptorsEXT, slot 3,
     16 bytes): result 0; the slot then holds 00000000 01800000 08500000 00000000 - the same shape as the samplers in
     the driver's heap in run 17:02.
  2. The driver imports that memory (host memory types 0xaaaa), a buffer with descriptor-heap usage accepts types
     0xa00 (types 9 and 11: host-visible and coherent, 11 also cached; alignment 4), the import as type 9 succeeds,
     the buffer is bound to it and gets a GPU address. The descriptor written before is still in its slot.
- So, on this PC, one memory can be both: the memory the CPU sees and writes, and the descriptor heap the driver
  reads, at the address the CPU chose. Not measured yet: a shader reading a descriptor through such a heap (no
  dispatch was made), and how vkd3d's own block in front of the slots (64 bytes, run 16:31) fits when the slots must
  start at the program's address.
## 2026-11-28 - vkd3d's heap safeguard switched off for two runs: the block in front of the slots is gone, the rest unchanged (game tests 17:37, 17:40, measured)

- vkd3d switches "descriptor heap robustness" on for every program when it runs on the driver's descriptor heaps
  (libs/vkd3d/state.c, "Too much content in the wild is just straight up broken"): shaders get the heap's size and
  a bad slot number is clamped to a null descriptor; for that vkd3d keeps a 64-byte block in front of the slots.
  The program's own GPU code reads its slots directly by place (its tables, shader_program.hpp). vkd3d's own
  switch VKD3D_CONFIG=no_default_heap_robustness was set for these two runs only (environment, no code change).
- Both runs: vkd3d logs "Disabling heap redzone."; the driver's heap shaders see now starts on a 64 KB boundary
  (earlier 0x40 after it). No device removal, no driver failure.
- Run 17:37 (120 s): the switch changes vkd3d's pipeline cache key ("Cannot load existing on-disk cache due to
  driver version mismatch"), so every pipeline was built anew; the program was still inside its loading watch
  scope at 121 s (about 270 pipelines a second), 1 present, no fault - not a result about the switch.
- Run 17:40 (300 s, cache written by 17:37): loading watch scope 59.3 -> 89.8 s, frames 61.6 -> 106 s (1,289
  presents), then the same fault at image+0x161b994 as in every run. The heap comparison is as before (slots of
  the program's memory hold the program's numbers, the driver's hold descriptors).
- Read in vkd3d (not measured in a run): its GPU handles for a heap are numbers it makes up (a heap number in the
  upper bits and the slot's place; device.c d3d12_device_get_descriptor_heap_gpu_va), not the GPU address of the
  heap memory; the heaps shaders do not see carry marks in their CPU handles' low bits and vkd3d keeps its own
  data for each slot beside them, which a raw copy of 32 bytes does not carry.
## 2026-11-28 - a Windows-native game read for comparison (one file, read only; not followed further)

ExCorvus's theory: on a PC, Windows is the fabric itself, so a program made for Windows should be woven into it
in the same way. One recent Windows-native D3D12 game from the user's own library was read as a file only
(nothing started, nothing written to its folder, no part of it kept). What the file itself shows:
- It names its own graphics runtime to Windows: it exports D3D12SDKVersion and D3D12SDKPath, so Windows'
  d3d12.dll loads the D3D12 core the program brings in its own folder. The program chooses its graphics runtime,
  and Windows weaves it in.
- It exports the two markers with which a program asks the AMD and NVIDIA drivers for the strong GPU.
- It does not import d3d12.dll or dxgi.dll: device, factory and root-signature functions come from a layer between
  the program and D3D12, which hands D3D12 back to it.
- Input: it loads GameInput.dll at run time (GameInputCreate) and knows gamepad types for both console makers'
  input libraries; the same middleware (sound, video, physics, an HTML-based user interface) as on consoles.
- Its engine compiles shaders for three targets: PC and the two current consoles.
- No text names a watchdog, hang detector or frame limiter.
ExCorvus decided not to follow this further now; it is written down as a hint.
## 2026-11-28 - one memory per heap, first run: the program stops in its own heap check, 5 s in (game test 18:03, FAIL, measured; not patched)

- Built (not committed: the game test failed): vkd3d-xbox gets the memory library for descriptor heaps
  (vkd3d_xbox_set_descriptor_heap_memory in d3d12core.dll; heaps of types 0 and 1 made on memory it returns; heaps
  shaders see are taken over by the driver as its descriptor heap, with no fallback to other memory); the weave
  hands it XMemAlloc with the heap attributes and sets VKD3D_CONFIG=no_default_heap_robustness.
- What happened: vkd3d asked the memory library for 39,981,056 bytes for the large heap shaders see (1,245,184
  slots of 32 bytes = 39,845,888, plus vkd3d's own pieces behind the slots: a null descriptor and 4,096 descriptors
  for itself, rounded to pages) and got 0x...47b30000; the driver took that memory over as its heap; the PC heap's
  start and the address the program sees were the same (one memory). Then the program stopped itself with its
  breakpoint at image+0x1cf336c, in its heap function fn 0x1cf3280: it compares the heap's start (method +0x48)
  with the address it chose and stops when they differ.
- Read with the earlier measurement of that function (d3d12_xs.cpp, "descriptor heaps"): for the length of the
  creating call the program's routine answers one request - the heap's size - with the address it chose. The
  request here was larger than the heap's size, so (inference) the routine did not answer it, the memory library
  gave other memory, and the program's check caught the difference.
- So the Windows console's graphics library asks for exactly the slots' size, and keeps nothing of its own inside
  that memory. vkd3d's own pieces (null descriptor, the descriptors it lends itself) do not fit into the program's
  memory as they are.
## 2026-11-28 - one memory for the heaps shaders see: both ways checked one after the other (game tests 18:07, 18:19, PASS, measured)

- Check 1, the weave's way (WHIWHI_ONE_HEAP_MEMORY=0: the weave gives the program its memory and moves every
  handle across to vkd3d's own heap; the new vkd3d-xbox library present but not handed the memory library): PASS,
  loading watch scope to 101 s, 1,222 presents, then the fault at image+0x161b994 at about 120 s. vkd3d-xbox
  behaves as before when it is not given the memory library.
- Check 2, one memory: vkd3d-xbox asks the memory library, inside the program's creating call, for exactly the
  slots (39,845,888 bytes = 1,245,184 x 32 for the large heap, 2,048 = 128 x 16 for the sampler heap) - the request
  the program's own routine answers - and the driver takes that memory over as its descriptor heap. vkd3d's own
  pieces behind the slots stay out (its null descriptor serves heap robustness, off; the reserved ranges are 0 on
  this driver; without descriptors to lend itself vkd3d uses its own existing fallback). Only the heaps shaders
  see; the others keep vkd3d's bookkeeping beside their slots and stay held twice. PASS: the program's heap check
  holds (start = the address it chose), the heap comparison reports "one memory" for both (334,365 and 43 slots
  filled at 64 s), no device removal, 1,228 presents, then the same fault at image+0x161b994 (about 72 s).
- Against the exe map (DESCRIPTORS.md C.2, C.3): the program chooses the address of all five heaps (only its
  staging sampler heap is made without one) and copies descriptors itself as 32 raw bytes unless the device
  object's byte +0x18 asks for the library's copy (the weave's device has 0 there). So in the program's shape every
  heap is one memory and a raw copy is a real copy. Still two memories: the heaps shaders do not see; a raw copy
  from one of them into a heap shaders see carries the program's own numbers, not a descriptor. Not seen as a
  failure in this run (no device removal), not measured further.
- weave/d3d12_xs.cpp: heap_memory (hands XMemAlloc to vkd3d-xbox, d3d12core.dll export
  vkd3d_xbox_set_descriptor_heap_memory; WHIWHI_ONE_HEAP_MEMORY=0 keeps the weave's way), slot 14 takes the
  memory the library gave, VKD3D_CONFIG=no_default_heap_robustness unless set, compare_heaps reads the PC handle
  without its low marks and reports one memory. vkd3d-xbox: libs/vkd3d (device.c, memory.c, resource.c,
  vkd3d_private.h) and libs/d3d12core (main.c, d3d12core.def).
## 2026-11-28 - the shell listens to the heaps at its own beat (game test 18:29, PASS, measured)

- weave/d3d12_xs.cpp `listen`: at a submission to a queue (at most one beat each 33 ms), on its own thread, the
  shell compares every heap of types 0 and 1 in the memory the program sees with a copy of it kept in memory (not
  on disk) from the beat before, and once a second writes per heap kind how many slots changed, how many got
  content, how many were emptied, and the most in one beat. Listening only. (Windows' write watch is for private
  memory; the large heap's memory is a mapped view.)
- Run 18:29 (one memory for the heaps shaders see): beats from 56.3 s on, 30 a second.
  - The resource heap shaders see: 56-59 s about 2,800 slots a second get content (up to 132 in one beat); from
    60 s a steady pulse of about 90 slots a second, 3 to 4 in each beat, all of them slots that already had content
    and get other content (none newly filled, none emptied); at 73.5-74.9 s a burst again (1,094 newly filled, 104
    emptied, up to 184 in one beat), then the fault at image+0x161b994 (the user interface building).
  - The sampler heap shaders see: 42 samplers get content in the first seconds, then nothing.
  - The heaps shaders do not see: in the memory the program sees, not one slot changes in the whole run (their
    descriptors are made in vkd3d's own memory for them, the weave moving the handles there).
- Not told apart yet: which of the changes the library makes (a view or sampler call) and which the program makes
  itself (its raw copies).
## 2026-11-28 - the shell speaks what the library writes into the heaps held twice (game test 18:36, PASS, measured)

- weave/d3d12_xs.cpp `speak_slots`: after every call that writes into a heap of type 0 or 1 that is still held
  twice (the heaps shaders do not see: a view, a sampler, the program's own sampler call slot 61, its view call
  slot 70, a copy through slot 23 or 24), the shell writes the same bytes into the memory the program sees, at the
  same place. vkd3d keeps its own memory and its bookkeeping beside the slots; the program's raw copies (DESCRIPTORS.md
  C.2) now read the descriptor itself. Heaps that are one memory are left alone. The listening line counts it.
- Run 18:36: about 270 slots a second spoken (9 in each beat); in the program's memory of the resource heaps
  shaders do not see, one slot changes in every beat (30 a second; it was not one in run 18:29). Heap comparison
  at 64 s: the sampler heap shaders do not see holds the same 43 samplers in both memories (run 17:02: 43
  different), the slots the program keeps its own numbers in (85) unchanged; the resource heaps shaders do not see:
  the same in both. The heaps shaders see: one memory, the pulse of 3 to 5 slots a beat as before; the burst
  before the fault (69-70 s: 1,262 newly filled, 60 emptied, up to 764 in one beat).
- The program: 1,300 presents, no device removal, then the same fault at image+0x161b994 (about 70 s), and after
  it the breakpoint at image+0x344196 on another thread again (seen since 2026-11-27 20:27).
## 2026-11-28 - the watchdog's and the frame pacer's last 10 s before the fault (game tests 18:45, 18:48, PASS, measured)

- weave/tools/boot_image.cpp keeps every progress report and every change of the watchdog's state in a ring in
  memory; weave/d3d12_xs.cpp keeps every frame call (interval, scheduled events, frame waits, statistics, with the
  answer) the same way (export whiwhi_d3d12_report_last_frames). The last 10 s of both are written at the first
  access fault. Run 18:45 wrote nothing: the program puts its own unhandled-exception handler in, so the run ends
  through Windows' error reporting and the boot tool's end-of-run step never comes; since 18:48 they are written at
  the fault itself.
- Run 18:48 (fault at image+0x161b994 at about 71.9 s of the process, on thread 6196):
  - The watchdog: progress reports every 0.01-0.10 s up to 71.734 s; no watch scope open; the run loop's crash
    marker switched in at 71.631 s (image+0x258b000; image+0x4380 between). Nothing stopped, nothing waited.
  - The frame pacer: one thread (44352, not the faulting one) makes all frame calls: per frame a wait for event 2
    with no time limit, a wait for event 0 that does not wait (flags 2), and the statistics of an earlier frame.
    886 frames in the last 10 s, the longest gap between two frame calls 119 ms (71.744 -> 71.863 s, just before
    the fault); no wait held longer than 23 ms. The statistics: 63 of 886 answered with a display time, 823 with
    the present time only, type 0x100 never.
  - Pipelines: the wave of requests at 71.5-71.9 s (about 970 asked, 36 made) as in earlier runs.
- So up to the fault the watchdog and the frame pacer run as they always do; neither stops or decides anything in
  the last second. The fault comes on another thread while the frames are still running.
## 2026-11-28 - the program's own compute shaders handed unchanged to vkd3d: refused at the shader; the program's lighting set up in one function (game tests 19:04, 19:07, measured; read in the exe)

- weave/d3d12_xs.cpp, device slot 62: the first three of the program's own compute shaders are also handed
  unchanged to the PC device (vkd3d-xbox), only to write down its answer. The program's answer stays the one it
  had ("not implemented"). The request goes as the program wrote it; only the root signature is exchanged for
  the PC one the weave made from the program's own.
- Runs 19:04 and 19:07 (the second with VKD3D_DEBUG=warn): 3 of 3 answered 0x80004005. vkd3d accepts the root
  signature and reaches the shader ("Ignoring DXBC checksum", then "Failed to compile shader, vkd3d result -4",
  "Invalid shader bytecode"). The place a door for these shaders would go is measured, not only read.
- This covers one of the ways the program hands over shaders. Slots 57 and 67, which the program asks first, hand
  bare code pieces and no container (2026-11-28 "what device slots 57, 61 and 67 are handed"). The builder
  library's shaders already go through as they should. The shaders do not all come the same way, and they are
  not to be treated the same (ExCorvus).
- Read in the exe: fn 0xcba630 sets up the program's passes one after another (about 50 calls). Those that load
  shaders by name include bvh_skinning, indirect_light_probes, indirect_diffuse_lighting, sr_tracing and
  sr_denoising, the reflection passes, weathering and the cascades. The lighting is one path in the program. Which
  of the ways each pass's shaders take is not read yet.
## 2026-11-28 - how the program's passes hand over their shaders: one effect loader, then by kind and by time (read in the exe, direct calls only)

- The passes set up in fn 0xcba630 load their shaders by name through one function, fn 0x1adcc20 (the effect
  loader). This is true of all the lighting passes (bvh_skinning, indirect_light_probes, indirect_diffuse_lighting,
  sr_tracing and sr_denoising, tiled and deferred lighting, the cascades, subsurface scatter, the environment map).
- From the loader there is one way, fn 0x247b530 -> fn 0x247b6c0, which splits by kind:
  - Graphics programs at load time: via fn 0x1d65750 and the job fn 0x24772f0 to device slot 57 (base pipelines).
  - Compute programs: via fn 0x247cfb0 and fn 0xf9f650 to fn 0x247fd30, which asks device slot 67 first
    (fn 0x2480050) and then slot 62 (at 0x247fe66). This is the order measured in the runs.
- The loader does not reach the slot 86 way by direct calls. Slot 86 comes at draw time (for example
  unlit_draw -> fn 0x1d655d0 -> fn 0xb5a5d0 -> fn 0x2479760): a pipeline derived from a base through slot 55, or,
  when there is no base, a whole stream through slot 86.
- The builder library for the acceleration structures is a way of its own: it calls slot 62 itself, with PC
  DXIL (2026-11-26).
- So the ways split by who loads (the program's effect loader or the builder library), by kind (graphics or
  compute) and by time (load time or draw time). The slot 62 and slot 86 ways the weave answers today are the
  program's fallbacks, taken because slots 57 and 67 are refused.
- Not read: inside fn 0x247b6c0, which programs of one effect go which way, and whether the ray-tracing and
  global-illumination compute programs are told apart there. Calls through tables are not in this reading.
## 2026-11-28 - where the pieces handed to slots 57 and 67 lie: two areas of the program's own memory (game test 19:35, measured)

- weave/d3d12_xs.cpp (code_place): for every piece handed to device slots 57 and 67, the weave writes down which
  of the memory library's regions holds it, with the type, protect and attributes words as the program gave them
  (not read further), or what Windows reports for the place. It also records when a region is first named.
  Counts only, no bytes.
- Run 19:35, slot 57 after 16,384 calls and slot 67 after 2,048: every piece lies in one of two regions of
  committed memory the program asked the memory library for (XMemVirtualAlloc). Both regions are first named at
  54.9 s, with the first slot 67 call.
  - The pieces that walk to an end of program (slot 57 pairs 2, 4 and 6; slot 67 pair 2) all lie in one region of
    0x89800000 bytes (type 0x20003000, protect 0x2404, attributes 0x283).
  - The pieces around them (slot 57 pairs 0, 1, 3, 5 and 7; slot 67 pairs 0, 1 and 3) all lie in another region
    of 0x49400000 bytes (type 0x20003000, protect 0x22004, attributes 0x183).
- So the code handed to slots 57 and 67 is already lying in the program's own memory, in one region of its own,
  and the program only names where it is. No piece lies in a loaded file or in memory the library does not hold.
  Not measured: when the program writes the code there, and where the containers handed to slots 62 and 86 lie.
## 2026-11-28 - where the parcels lie: in fresh blocks the program takes when the first way is refused, apart from its code region (game test 19:41, measured)

- weave/d3d12_xs.cpp (code_place::count): the place of every container handed to device slots 62 and 86 is
  counted by slot and stage, and written at every power of two from 8.
- Run 19:41, set against the pieces of slots 57 and 67 in the same run:
  - The 53 PC containers of slot 62 lie inside the loaded file XboxBvhBuilder.dll (from 2.9 s).
  - 10 vertex containers of slot 86 lie inside the program's own image (from 4.7 s). The exe holds 10 DXBC
    containers in .data (survey 2026-11-28).
  - All the program's other containers, compute at slot 62 (1,108 counted) and graphics at slot 86 (65,536
    counted), lie in ordinary Windows memory that the memory library does not hold: private memory in 1 MiB
    blocks next to one another (8 blocks for compute, 5 for graphics, each used about evenly).
  - The pieces of slots 57 and 67 lie in the two regions of the memory library, as in run 19:35.
- Timing: the first slot 67 piece at 53.275 s; the first compute containers of slot 62 at 53.280 to 53.300 s,
  in the blocks named one after another in that order; the first graphics containers of slot 86 at 54.99 s.
- So the two solutions use separate memory. The code the program has prepared lies in its own region from the
  memory library. The parcels lie in a few blocks of ordinary memory, named for the first time milliseconds after
  the first refusal on the first way, and each block is used again and again.
  Not measured: who takes those blocks (the program's allocator, the C runtime or Windows directly), and how what
  is in a parcel relates to the code in the region. The programs inside the parcels are not the same as the
  pieces handed to slots 57 and 67 (2026-11-28 "the code handed to device slots 57 and 67 is not the code inside
  the containers").
## 2026-11-28 - the parcels are put together on the stack of the thread that asks (game test 19:47, measured)

- weave/d3d12_xs.cpp (code_place::count): a container's place is first compared with the stack of the thread
  that hands it over (GetCurrentThreadStackLimits).
- Run 19:47: every one of the program's own containers lies on the stack of the thread that asks. That is 1,995
  of 2,048 at slot 62 (the other 53 are the builder library's, in its own file), and 65,526 of 65,536 at slot 86
  (the other 10 are vertex containers inside the program's image). The "1 MiB blocks of ordinary memory" of run
  19:41 are these threads' stacks.
- So the parcel is not something kept anywhere. It is put together in the moment, on the asking thread, after
  the first way (slot 57 or 67) is refused, and handed over from there. The program's prepared code stays in its
  own region of the memory library. Not measured yet: which code on that thread writes the parcel, and from what.
## 2026-11-28 - correction: the compute parcel is put together before the first way is asked, in a scratch area on the stack (read in the exe)

- fn 0x247fd30, the compute way, takes 0x32080 bytes of stack. At its start it names 0x32000 bytes of it, from
  rsp+0x80, as the thread's scratch area: it writes the size and the start into the thread's own block (thread
  storage +0x770 and +0x778). Then fn 0x86f8e0 fills the compute description on the stack, and the shader
  container with it, into that scratch area. Only after that does the function ask slot 67 (through fn 0x2480050,
  and only when the object at 0x75ddb90 exists), and then slot 62 with the same description when slot 67 gave
  nothing.
- So the parcel is not put together after the refusal, as the entry "the parcels are put together on the stack"
  said for compute. It is made first, every time, and it is only handed over when the first way gives nothing.
  The few milliseconds measured are the time between the two asks.
- Graphics (slot 86, built by fn 0x86f090 at draw time) is not read in this way yet.
## 2026-11-28 - the installation's FidelityFX library names the first compute way; which pass asks cannot be seen on the stack (read in the files; game test 20:00, measured)

- Read in the installation's files only: amd_fidelityfx_upscaler_xbox.dll holds FSR 4 alone (providers
  ffxProvider_FSR4_Common and ffxProvider_FSR4_Int8, the passes of its network model by name). A denoiser is
  named only in its list of effect names; it has no denoiser of its own. amd_fidelityfx_loader_xbox.dll also
  names amd_fidelityfx_framegeneration_xbox.dll, which is not in the installation. The program's own
  sr_denoising is an effect it loads itself through its effect loader.
- In that library, fn 0x4aa0 calls the device's method at +0x218, which is device slot 67, and on failure writes
  "DeserializeComputePipelineStateX FAILED ... -- falling back to NewBE". Its other texts: "compute PSO created
  via ACO ('ACCC')", "no usable 'ACCC' part ... falling back". So the library's own text names slot 67: a compute
  pipeline made from code already compiled for the GPU, with a fallback when it fails, the same pattern as the
  program's (2026-11-28 "correction: the compute parcel"). That slot 57 is its graphics twin is an inference.
- weave/d3d12_xs.cpp (lighting_map): at each request of slots 57, 67, 62 and 86, the thread's stack is walked by
  the image's unwind data (Windows' own walk stops at the image's first frame, run 19:57), and the frames are
  checked against the pass functions that fn 0xcba630 calls.
- Run 20:00: no request has a pass on its stack. All of slots 57 and 67, the program's own slot 62 requests, and
  almost all of slot 86 come from one job worker (frames image+0x221c29c <- image+0x2215eca, the program's thread
  start). A few slot 86 requests come through a draw chain (image+0x2479a8d <- 0xb5ac30 <- 0x19f51fc <- ...
  <- 0x23cf00a). So the passes hand their pipelines to jobs, and which part of the lighting asks has to be found
  through what the job carries, not through the stack.
## 2026-11-28 - the FidelityFX import answered by Windows' own AMD library (game test 20:10, measured)

- weave/host_libraries.cpp: the image imports amd_fidelityfx_loader_xbox.dll (ffxCreateContext,
  ffxDestroyContext, ffxDispatch, ffxQuery). Windows on this PC has the PC's FidelityFX library from the AMD
  driver, amd_fidelityfx_dx12.dll in System32, with the same exports (ffxConfigure, ffxCreateContext,
  ffxDestroyContext, ffxDispatch, ffxQuery; version 1.0.1.39157, the active driver package also carries
  amdxcffx64.dll 2.4.0.4541). The import is now answered by that one when it is there (ExCorvus: "direct swap").
  This is the same pattern as GameInput (2026-11-27).
- Run 20:10 (PASS): "[libraries] amd_fidelityfx_loader_xbox.dll: loaded from C:\Windows\SYSTEM32\
  amd_fidelityfx_dx12.dll". The run ends at the same fault in the user interface (image+0x161b994), 83 s.
  Whether the program calls the FidelityFX functions in this run is not written down: the calls go straight to
  Windows' library.
## 2026-11-28 - the program does not call FidelityFX before the fault (game test 20:21, measured)

- weave/d3d12_xs.cpp `ffx_border` and weave/host_libraries.cpp: the image's FidelityFX imports (ffxCreateContext,
  ffxDestroyContext, ffxDispatch, ffxQuery; ffxConfigure is not imported) now go through the weave's border, which
  hands each call on unchanged to Windows' own AMD library and writes down which call it is, the types in its
  description chain, an upscaler's flags and its largest render and output sizes, and the answer. The objects
  handed over are not looked at.
- Run 20:21 (PASS, the fault in the user interface as before): the border wrote nothing. The boot tool's own count
  of every import agrees independently: all four FidelityFX imports were called 0 times. Up to the fault the program
  makes no upscaler, so FSR plays no part in what happens before it. The border stays in place for runs that get
  further.
## 2026-11-28 - the GPU device lost at the eighth picture, once (game test 20:44, measured; written first, rule 7)

- Build: format 115 given 16 bits in weave/xg_xs.cpp (the program's own table, measure/texture_formats.py); the
  program did not ask for that texture in this run, so the change was not exercised.
- About 52 s into the process, right after the eighth present and a rectangle draw, vkd3d reports
  "d3d12_command_queue_execute: Failed to submit queue(s), vr -4" (Vulkan's device lost), then failed semaphore and
  fence waits; the program reaches its own fatal stop for graphics errors (breakpoint image+0x2474606, in fn
  0x2474500, MAP.md section 2.1). No present, no frame wait and no submission after it. The user-interface fault
  of every earlier run did not come (the run ended before that point).
- Windows' system log shows no display driver event in the 15 minutes around the run (no reset recorded). The run
  before (20:21, same weave apart from the FidelityFX border and this format line) had no device loss.
- Not followed yet; whether it repeats is not known.- After the run the process did not end: the boot tool's end after 120 s and the test's own end (Kill after 180 s)
  failed, and a forced end from outside (Stop-Process) did not end it either. Ten minutes later one thread was
  left, waiting in the kernel ("Executive"), with about 10 GB still held. Windows lists the RX 9070 XT as working
  (status OK). The next game test refused to start while it was there (one run at a time).- Repeat after a restart of the PC (game test 20:56, same weave, committed as 04f693b): no device loss, the process
  ended normally, and the run ended at the user-interface fault image+0x161b994 as before. The device loss of 20:44
  did not repeat; its cause is not known. The texture of format 115 was not asked for in this run either.
## 2026-11-28 - the user answered by Windows itself, on a local account without an Xbox user (runs 21:04 and 21:06 as that account, measured)

- weave/xgameruntime.cpp: on the local account named in WHIWHI_XUSER_ACCOUNT, and only when the process runs as
  that account, the user pairs go to Windows' own runtime like the other pairs, and every answer of its user object
  is written down. On every other account the weave's own object answers as before, and nothing of the user reaches
  Windows. The weave's own object now also takes the program's request to be told when a user changes (+0x108,
  gives a token, never calls back) and its end (+0x110), instead of answering "not implemented".
- scripts/run_program.ps1 -Identity: the installation's MicrosoftGame.Config lies beside the process's file for the
  run and is removed afterwards (Windows' runtime takes the program's identity from it).
- Run 21:04 (fresh account, nothing in its shader store or vkd3d cache): the program translated pipelines for the
  whole run and presented once; it did not reach the user step.
- Run 21:06 (same account, store filled): Windows' own runtime answered the program's three user requests:
  be told when a user changes (+0x108) 0x0; add the default user silently (+0x38) 0x0; its result (+0x40)
  0x89245106, no user. These are the answers the weave's own object gives. The run ended at the user-interface
  fault image+0x161b994 as on the other account. No connection of the process (net watch 0 TCP / 0 UDP).
- So the answer to the user is right, and the fault in the user interface does not come from it.
## 2026-11-28 - the user is there: the local Windows user (game tests 21:12 and 21:16, measured)

- ExCorvus, 2026-11-28: "the answer needs to be 'someone is there' but needs to refer to it being locally logged
  in". weave/xgameruntime.cpp: adding the default user now completes with success and hands over the user signed in
  to Windows on this PC: its name is the Windows account's name, its local number 1, its id a number of the weave's
  own made from the Windows account's security id (this PC only, the same on every run), state signed in, not a
  guest, age group unknown; privileges (the online service's) not had, reason restricted (nothing online, rule 3).
  Every repeated question is answered the same way. Nothing of the user reaches Windows' Xbox side.
- Run 21:16: the program takes the user and asks: its id, its local number, a second handle and its close, its name
  (room 21), guest, age group, and 15 privileges (185, 188, 189, 190, 196, 198, 203, 207, 208, 209, 220, 247, 252,
  254, 255). It asks nothing else of the user. No method of the user is left unanswered.
- The run still ends at the user-interface fault image+0x161b994 (flash.display.Sprite, empty script value), after
  the user's questions, and a breakpoint of the program at image+0x14a6390 follows (new since the user is there; not
  followed). So the user is not the empty value either.
## 2026-11-28 - saves: kept on the T: drive, as on the Windows console (game test 21:28, measured)

- The program asks for the save interface right after the user. Until now the weave answered "does not exist",
  which Windows never answers (a probe that only asked for it got Windows' object). Windows' save service needs an
  Xbox user and keeps the saves in the cloud, so it is not used (ExCorvus): the weave keeps the saves itself, on the
  T: drive (ExCorvus: "it's the T: partition"), in users\<the local user's number>\saves\<the program's save
  configuration>\<container>\<piece>. WHIWHI_SAVE_ROOT names another place. The method places are Windows' own
  (named by its texts, the rest in the public order between them); the program's bytes are kept unchanged and not
  read; the asynchronous calls finish through Windows' base object, as adding the user does.
- T: was cleared first (ExCorvus): the program's own file from earlier runs was removed; Windows' system folder and
  the empty wastebasket folder of the second local account stay (Windows does not let them be removed).
- Run 21:28: the program opens a save provider asynchronously (configuration ...-000000000001), and asks for the
  container 'Player' - not there on a first start, so no call back. It asks nothing more before the fault. The
  fault is the same as before, followed by the breakpoint at image+0x14a6390.
## 2026-11-28 - the places the program names on its drives (read in the exe; game test 21:38)

- Read (texts and the functions that use them): on T: the program names its cache ('T:\' + 'studiocache'), its
  telemetry file, its crash log ('<name>.crash.log' on t:\) and its crash dumps ('.dmp' on T: or D:\LocalDumps); on
  D: a folder 'decorations' with 'presets' and 'presetgroups' (and 'compressed_textures'), read in the same start-up
  part as adding the user; on G: 'settings'. It names no 'users' or 'saves' folder on any drive (the save folder is
  the weave's, as written above). The installation has no 'decorations' folder, only the characters' decoration
  texture databases under data\ttdb\peds: the D: folders are developer folders, not there on a Windows console sold
  to players, so "not found" is their true answer.
- ExCorvus: the developer folders are left out; the rest made. scripts/install_port.ps1 makes T:\studiocache when it
  installs (made on this PC too). Run 21:38: same fault and breakpoint; studiocache stays empty before the fault.
## 2026-11-28 - two runs: the weave only answering, and measuring (game tests 21:45 and 21:46, measured)

- ExCorvus: "the test script might introduce delay too"; "we need to make 2 runs all the time". The notes in
  weave/d3d12_xs.cpp that only measure (where a pipeline request comes from - a hand-walked stack -, where its
  pieces lie, the shapes of its code, the request flow and its keys, the rhythm, the heaps compared and listened to,
  the frame ring, the ray census, the picture numbers) ran on the program's own threads at every request, several
  of them behind one shared lock. They are now on only with WHIWHI_MEASURE=1. scripts/run_program.ps1 -Measure sets
  it and records it in run.txt; scripts/game_test.ps1 makes both runs one after the other and judges each.
- Run 21:45 (only answering): ended after 64 s, frame token 1,628, the progress reports from 53.5 s of the process.
  Run 21:46 (measuring): ended after 80 s, frame token 1,906, the progress reports from 52.1 s. Both made the same
  pipelines and end at the same fault in the user interface, followed by the breakpoint at image+0x14a6390.
  Without the notes the program reaches the fault sooner, on its own way: the fault is not caused by the delay the
  notes add.
## 2026-11-28 - a run without the window script (run 21:50, measured)

- ExCorvus: corrections were built "as a way back" instead of at the source; the window script is one (it changes
  the program's window from outside and sets it back every half second). scripts/run_program.ps1 -NoWindowScript
  leaves the window as the program and Windows made it; run.txt records window_script.
- Run 21:50 (only answering, no window script): ended after 69 s, frame token 1,536, the same pipelines made, the
  same fault in the user interface. The breakpoint at image+0x14a6390 that followed the fault in the runs with the
  script did not come. The fault itself is older than the script (since 2026-11-27 19:37).
## 2026-11-28 - the program's window made at its source (runs 21:55, 21:57, 21:58, measured)

- weave/console.cpp: the program's one CreateWindowExA (fn 0x2478440; its window function only hands every message
  to DefWindowProcA) is handed to Windows in the console's shape: no frame (WS_POPUP, its other style bits kept),
  over the whole main screen in its pixels. Only a top-level window with a frame is made so. The window script
  (scripts/fullscreen_window.ps1, which changed the window from outside and set it back every half second) is no
  longer started by scripts/run_program.ps1 or by the port's start.ps1.
- Run 21:55: asked style 0xcf0000, 3840 x 2160; made with style 0x80000000 over \\.\DISPLAY1 at 0,0, 3840 x 2160 -
  the same screen the weave's adapter names as the program's output. Same fault in the user interface.
- Correction to the entry above: the breakpoint at image+0x14a6390 after the fault came in run 21:55 too, without
  the script. It comes in some runs and not in others: not the script's.
- The game test's two runs (21:57 only answering, 21:58 measuring): both PASS, same fault.
- Also found: scripts started by hand beside the runs (the network watch) were still running, two at once; stopped.
## 2026-11-28 - the pictures the program shows, read back and counted (game test 22:09 / 22:11, measured)

- weave/d3d12_xs.cpp PresentX, measuring run only: the pictures whose values are counted (the first three, then at
  every power of two of presents) are also copied, in the same list as the copy to the window, into a buffer the CPU
  can read, and counted once that copy has finished (the picture lies in the graphics library's memory, so it could
  not be counted before). Numbers only; nothing of the picture is kept.
- Run 22:11 (measuring): every counted picture, from present 1 to present 1,024, is 3840 x 2160, format 28, and holds
  ONE value: 0x00000000 in all 8,294,400 pixels - black with alpha 0, nothing in it. The window never had the focus.
  Both runs PASS, same fault. Whether the program checks the values of its own picture is not read.
## 2026-11-28 - the video's layers in the program's memory: the public way is refused (game tests 22:26 / 22:28, measured)

- The two textures the program asks to write into (FINDINGS above: the refused Map) are the layers of its intro
  video (ExCorvus: "it's drawing the video ... layers of the same video"): 2048 x 2048 and 1024 x 1024, one channel
  (format 65), one level, placed in the program's memory; Map with the range 0..0 (it writes, it does not read). The
  program's own texture-open function (fn 0x5121690) lays out their rows as the texture layout library told it
  (XGCreateTextureComputer from fn 0x5121980: the untiled layout, rows of 2048 / 1024 bytes, nothing between) and
  quietly gives up when Map is refused.
- A probe on this PC's driver (no program, nothing drawn): a one-channel texture in rows can live on memory the
  driver imports, with rows of exactly 2048 / 1024 bytes, offset 0; imported and bound: success for both sizes.
- weave/d3d12_xs.cpp texture_in_program_memory: a texture placed by the program that can lie in rows (two
  dimensions, one level, one slice, not drawn into, a row a multiple of 256 bytes, on a 64 KiB boundary) is placed
  in the program's memory opened as a heap, in the public row-major layout. Runs 22:26 / 22:28: vkd3d refuses it
  (0x80070057) for both layers, and for the other candidates; the program's memory is still not the texture, the
  pictures are still empty, the same fault. Read in vkd3d (device.c, OpenExistingHeapFromAddress1): memory opened
  that way is a heap for buffers only, CPU-visible (custom, write-back), and vkd3d's own rules refuse a row-major
  texture in a CPU-visible custom heap (resource.c). That is the public D3D12 rule too. Left as it is: the weave
  falls back to a texture of the PC's own, as before.
- So the public D3D12 way does not exist for this. What the probe measured (a texture in rows on imported memory)
  is possible in Vulkan; it has to be offered by the fork (vkd3d-xbox), as for the heaps.
## 2026-11-28 - the video's layers lie in the program's memory, through the fork (game tests 22:45 / 22:47, measured)

- vkd3d-xbox (ExCorvus/vkd3d-xbox, branch whibwhi-own, 0b0f8611): a new export vkd3d_xbox_texture_on_memory - a
  texture in rows on memory the caller already has: a linear Vulkan image on that memory, imported as it is (no
  copy, no fallback), handed back as a D3D12 resource. Refused unless two-dimensional, one level, one slice,
  row-major, not drawn into, on a 4 KiB boundary, and unless the driver lays out its rows exactly as the description
  says (rows of the width times the pixel size, from the address). Its first use keeps what was written there before
  (the first transition starts from the preinitialised layout). When the resource is let go, its image and the
  imported memory go with it; the caller's memory stays the caller's.
- weave/d3d12_xs.cpp texture_in_program_memory asks for it instead of the refused public way.
- Run 22:47 (measuring): both video layers (2048 x 2048 and 1024 x 1024, format 65) now lie in the program's memory
  in rows of 2048 and 1024 bytes. The program no longer asks for Map on them (no refusal): it opens them for writing
  at their memory directly. The pictures are still one value (0x00000000) in all pixels, and the same fault in the
  user interface follows. Whether the program writes into the layers, and whether the layers are drawn into the
  picture, is the next measurement.
## 2026-11-28 - nothing is written into the video's layers; no compute work at all (game tests 22:52 / 22:54, measured)

- Measuring run only: the bytes not zero in each texture that lies in the program's memory are counted at the
  picture count, and the rhythm line counts draws and dispatches recorded on the PC lists and those held because no
  pipeline of this library was set.
- Run 22:54: both video layers stay all zero from present 2 to present 1,024 - the program writes nothing into
  them. Per second: as many draws recorded as presents (about one each), none held; NO dispatch at all, recorded or
  held. So the compute shaders that are not made are not what keeps the video out here: no compute work is asked
  for. Same fault in the user interface.
- Open: what makes the program write a video frame. Not measured yet; noted from the record: the program's sound
  output is not running yet (no voice, stream or page, Current state), and a video player commonly takes its clock
  from the sound it plays.
## 2026-11-28 - which runtime interfaces the program asks for, by name; the screenshot feature is not among them (probe, measured)

- A probe of Windows' own runtime (no program; it asks for each pair the weave passes to Windows and calls no
  method) named each object by the source paths Windows' library carries inside its methods: the system; the
  PACKAGE interface (package and install monitor - the weave's log calls this one "state reporting", which is a
  wrong label, not a wrong answer: Windows answers it unchanged); the display mode (with game events);
  accessibility; process launch. One pair Windows refuses itself. With the user, the saves and networking (held)
  that is everything the program asks for before the fault.
- Windows' runtime also holds the screenshot and recording feature (AppCapture). The program does not ask for it,
  and the executable holds no text naming it. So no check of the program goes through that feature.
- The Current state block and docs/INDEX.md were brought up to date with this evening's entries (the user, the
  saves, the window, the two runs, the video's layers, what is on screen).
## 2026-11-28 - which files the program reads from: its video archive never (game tests 23:04 / 23:05, measured)

- weave/xcrdapi.cpp, measuring run only: per file, the reads and bytes the program asked of the storage library,
  written at every power of two of a file's reads (the place in the log gives the order against everything else).
- Run 23:05: the program reads from shaders.rpf first (the most reads), then audio.rpf (the most bytes, about 140
  MB), then data, textures, common, script, levels, packs, anim, the texture database files one after another, and
  the two pack archives. It never reads from movies.rpf (opened at the start, not one read), nor from appdata0.rpf
  or navmeshes.rpf. It is still reading data.rpf, textures.rpf and common.rpf just before the fault in the user
  interface: the program is still loading when it falls over.
- So the program has not started on any video. The two one-channel textures that now lie in its memory are ready
  but nothing has asked for a video frame; the sound question (does a video wait for its sound) does not arise
  yet. The program loads about 140 MB of sound data and starts no voice.
- Both runs PASS, the same fault.
## 2026-11-28 - the video decoder is set up and never asked to open a video (call ledger of run 23:05; read in the exe)

- The program's videos are decoded by a library of the installation itself, Bink2Scarlett.dll (23 functions
  imported, loaded from the installation; the weave has no part in it). In run 23:05 the program set it up: its
  memory, its file callbacks and its sound system once each, its platform information and four decoder threads.
  Every other function was called 0 times: no video was opened, no frame asked for.
- Read backwards from the import (texts and callers only): the set-up is one function (fn 0x577f500, which names
  'bink_script_utils'); a video is opened from two places, one reached through a texture named with 'TXT_' (fn
  0x199ef20), and the file names are built as 'movies/' + name + '.bk2'. Behind that the callers carry no texts;
  not read further.
- So nothing is wrong at the video decoder's border: it is ready, and the program has not got to the point where
  it asks for a video. It is still loading when the fault in the user interface comes (entry above).
## 2026-11-28 - which texture views the program asks for: nearly all in layout number 0x105 (game tests 23:17 / 23:18, measured)

- weave/d3d12_xs.cpp device slot 70, measuring run only: each different texture view asked for is written once
  (the texture's description, the view's dimension, whether its address lies on a 4 KiB boundary). None is answered
  yet (as before).
- Run 23:18: 256 texture views before the fault, more than 96 different kinds, every address on a 4 KiB boundary.
  The first ones are small default textures (1 x 1 in several formats, as a cube, as arrays, as a volume, one
  256 x 128) with layout number 0: for these the program asks the layout library to suggest the number, the library
  refuses, and the number stays 0. One kind has 0x100. All others - 83 kinds, nearly every texture that comes from
  the archives - have layout number 0x105: with up to 12 levels, block-compressed formats, cubes, arrays of up to
  53 slices, volumes.
- The program asks the layout library for a "computer" only for the few textures it fills itself (layout numbers
  0x100 and 0x10a, entries above). For the 0x105 textures it asks nothing: their bytes are read from the archive
  into its memory and viewed at their address as they are. Its own code treats 0x105 as "not linear"
  (docs/console-libs/xg-xs.md 2.1).
- Public source, not the program: AMD's address library (MIT licence, part of AMD's open-source Vulkan driver)
  numbers its swizzle modes 0 linear, 2 "256B_D", 5 "4KB_S", 10 "64KB_D". The program's layout numbers 0x100, 0x102,
  0x105 and 0x10a are 0x100 plus exactly these. Inference, not proven: the layout number is 0x100 plus AMD's
  swizzle mode, and the textures in the archives are stored in the console GPU's 4 KiB "standard" block
  arrangement. The proof is still to do: one texture rearranged by that rule, in memory, becomes a picture.
- If so: a PC driver chooses its own arrangement of a texture and cannot be told to read this one, so the same
  pixels have to be put into the PC's arrangement. That is the "console texture layout" the weave's comments have
  named as not answered since 2026-11-26.
## 2026-11-29 - the first textures: found by the page record, whole by AMD's rule (measuring runs 00:16 to 00:35, measured; the picture seen by ExCorvus)

- The question: the program asks views of its archive textures at device slot 70 (unanswered so far) and names for
  nearly all of them the layout number 0x105 (run 2026-11-28 23:18). Where are their bytes, and how do they lie?
- AMD's public address library (addrlib, MIT, from AMD's Platform Abstraction Library; NOTICE.md) is built on the
  PC by scripts/setup_addrlib.ps1, with the weave's own small interface to it (weave/addr_bridge.cpp ->
  whiwhi_addr.dll). Not in the repository. Its public source builds as it is only with GNU-style compilers; the
  script makes the Windows compiler's choice in a copy. Asked as chip family 0x8F: two revisions and three address
  configurations give the same place for every element (mode 5, 8- and 16-byte elements, eight levels). In that
  arrangement the elements do not lie in rows, and the largest level lies last, after the small ones.
- weave/tools/texture_proof.cpp, and `texture_proof` in weave/d3d12_xs.cpp (measuring run with
  WHIWHI_TEXTURE_PROOF set): up to four textures of slot 70 (two-dimensional, layout number 0x105, block
  compressed) are handed, as their bytes lie, to a helper process that asks the library for each arrangement and
  shows the texture in a window, as the bytes lie and rearranged. In memory only; numbers to a file.
- Runs 00:16, 00:19, 00:22 - the failure, left standing: at the address the program names nothing can be read.
  Windows calls it reserved, without memory, inside a range of several GiB. These views are asked for less than a
  second before the fault at image+0x161b994.
- Looked up, not measured again (docs/exe-map/MAP.md 1.1-1.4): the program keeps its streamed memory as one pool of
  pages and looks at it through two views of the same size, one of them for the graphics side only, in which the
  CPU never has memory. Its page mapper says through queue slot 31 which pool page shows at which page of that
  view. The weave has recorded this exactly since 2026-11-26, and nothing read the record.
- Run 00:35: read by that record, all four textures are there - the record names every page from each texture's
  address on, the pool pages follow each other, and most bytes are not zero. So the address named at slot 70 lies
  in the view filled through slot 31, and the bytes are in the pool where the program's own record says.
- The picture (the proof window of run 00:35, seen and sent by ExCorvus; described here, not stored - rule 2).
  Upper row, as the bytes lie: all four are horizontal stripes and broken bands, nothing recognisable. Lower row,
  rearranged by the library's rule for mode 5 (layout number minus 0x100): four whole textures without a seam -
  1: large connected shapes on a dark ground (256 x 256, format 98; its blocks shown as one colour each);
  2: a soft cloud pattern in greys (512 x 512, eight levels, format 71);
  3: a round bright glow with a dark, fibrous centre (256 x 256, seven levels, format 71);
  4: scattered light patches and small dots on an even ground (512 x 512, eight levels, format 83).
  ExCorvus: "they are very obviously textures"; water or an effect, normals and masks.
- Why there is no screenshot here, although one exists: the textures are the game's, and so its publisher's. A
  picture that shows them whole is a copy of them, in whatever size or file type, and one blurred until they are
  no longer recognisable would prove nothing. This repository holds nothing of the game (AGENTS.md rule 2) - only
  our own code, measurements and words about what the program does - and that line is kept here too. Anyone can
  have the picture on their own screen: the steps in docs/BUILD-AND-RUN.md, "The texture proof", show it from
  their own copy, in memory only.
- So: the layout number 0x105 is the library's mode 5, and the levels lie where the library puts them (2 and 3
  have several levels and are whole). A rough statistic of the helper (how much neighbouring blocks' raw bytes
  differ) had preferred another mode for 2 and 3: it is no judge for smooth textures, the picture is.
- Not done by this: nothing reaches the program's screen. The proof looks from the side; slot 70 texture views are
  still unanswered and the program's question for an arrangement (XGSuggestSwizzleMode) is still refused. The
  fault at image+0x161b994 is unchanged.- A failure of the test itself, 00:48, left as it was: the game test started nothing. The proof window of run 00:35
  was still open (it stays 15 minutes), its helper holds its files in the work folder, and the build could not be
  put there; both runs ended before the program was started, and the test only said that a run folder had no
  record. scripts/run_program.ps1 and scripts/game_test.ps1 now say it by name before anything is touched: "a
  helper of an earlier run is still open ... close its window first - nothing was run".
## 2026-11-29 00:52 - the graphics device was lost again, in the first frames (game test, plain run; rule 7: written down first)

- Run 2026-11-29 00:51 (run-20261129-005140, the plain run of a game test; the measuring run was not started).
  After the fourth picture was presented, vkd3d reports "Failed to submit queue(s), vr -4" (the driver's "device
  lost"), then the same for its waits and its swap chain; the program stops itself at image+0x2474606, its own
  stop for a lost device. The process then stays: one thread, about 10 GiB, not ending. ExCorvus at the PC: "it
  walled against the driver again".
- The same picture as run 2026-11-28 20:44 (device lost after the 8th present, same stop, process stuck until the
  PC was restarted). Twice now, both in the first frames, both in a plain run; every other run on these builds
  passed this point.
- The last lines before the failed submission, as logged (not a cause, only what stood there): the swap chain had
  just been made again ("Got 3 swapchain images"), a render target cleared, a pipeline set, and "rectangles: draw
  4 through the rectangle pipeline"; then the submission of two command lists failed.
- What was different before this run, as facts: the texture-proof helper of run 00:35 had ended about seven seconds
  earlier (a window of its own, no graphics device); the game test had been started once at 00:48 and had started
  nothing. The build is the one of run 00:35 (which ran through to the usual fault) plus two script lines.
- Not known: the cause. Not done: nothing changed to make it pass.- The same test again on a clean PC, 01:08 (after a full restart with the power cut for a while, ExCorvus: "we
  need to test it again first, because that might have tainted the last result"): both runs pass, no failed
  submission, each ends at the usual fault image+0x161b994, nothing left running. Same build, nothing changed.
  So the loss does not come with every run of this build. Compared in the logs: the two runs that lost the device
  and four good plain runs (2026-11-28 23:04, 23:17, 2026-11-29 00:15, 00:18) do the same steps in the same order
  in their first frames - the weave's log does not tell them apart. Two of 94 runs since 2026-11-28. (Correction:
  the run of 2026-11-28 20:44 was before runs were split into a plain and a measuring one; it ran at plain speed.)
- ExCorvus's reading, noted as an open lead, not measured: the shape is that of the copysign fault of 2026-11-27 (a
  value never written, the driver reads whatever lies there) - the same work mostly goes through and sometimes
  does not; and afterwards the program "sits in the GPU without leaving". Way to check it, as then: one run with
  Vulkan's validation layer between vkd3d and the driver. Not done yet.
## 2026-11-29 01:19 - who else is there in the first frames: both cards' drivers, AMD's hook, and the window not in front (game test 01:19 / 01:20, measured)

- Why: the two runs that lost the device do the same steps as the runs that go through; this library's log does not
  tell them apart. ExCorvus: "we already know the failures somewhere but we need to attach the failures correctly";
  her lead: "the amd driver said yes and showed the radeon logo, but then it was missing the textures things".
- weave/d3d12_xs.cpp `attached`: at pictures 1, 2, 4, 8, 16 of every run, and at the moment the PC device is found
  lost (asked of the device after every picture), the run writes down which libraries are in the process that are
  neither Windows' own files nor the weave's, which came in since the last look, and where the program's window
  stands. Read only; nothing is switched off.
- Registered on this PC to attach themselves to any program that draws through Vulkan (read in the registry, not
  from a run): AMD's own layer for each of the two graphics cards, a game shop's overlay and shader recorder, a
  recording program's capture hook.
- Both runs, the same: nine such libraries, all there at the first picture, none coming in later up to picture 16.
  Three are the installation's own. Six are AMD's: the Vulkan driver of BOTH graphics cards (the RX 9070 XT's and
  the processor's built-in one), a video encoder library twice (once from each card's package), a library named
  amdihk64.dll from the built-in card's package, and amdxc64.dll from the RX 9070 XT's. What each of them does in
  the process was not read. The shop's overlay, its recorder and the capture hook are NOT in the process.
- The window: over its whole screen, without a frame, and NOT in front at any of the five pictures - in front is a
  terminal window of another process (runs started by the agent from the background; Windows refuses them the
  front, FINDINGS 2026-11-28). The Radeon sign was seen when ExCorvus started a run herself and the window came in
  front (2026-11-28 12:58).
- Both runs go through to the usual fault; no device lost. So this is the picture of a run that goes through. The
  two lost runs were made before this note existed: what was different in them is still not known.- Run 01:25, started by ExCorvus herself (plain run): the window is IN FRONT, over its whole screen, at all five
  pictures. The run goes through to the usual fault; no device lost. The same nine libraries; one difference in
  time: amdxc64.dll (from the RX 9070 XT's package) is not there at picture 1 and comes in before picture 2, where
  in the two runs started from the background it was there at picture 1. The swap chain is made and made again
  twice, as in every run. So the window being in front does not by itself lose the device (one run).
## 2026-11-29 02:29 - the weave's libraries carry their own C++ runtime; the run script made bare (game test 02:29 / 02:31, measured)

- Decision (ExCorvus, 2026-11-29): "could it be just that... we need to use the original executable of the game?"
  and "not the executable is the web, the entire software is. the executable is the key". The original executable
  is to be started itself, as the process's own program, from a full second copy of the installation on the PC
  with the weave's libraries beside it; the boot tool stays as what it was built as, a measurement tool ("it
  wasn't wasted at all, it was a measurement tool"). Not built yet; this entry is the first step towards it.
- Read in the file: the executable is an ordinary 64-bit Windows program file (subsystem: Windows GUI). It names
  68 libraries: Windows' own, the installation's own (video, http, the builder, the upscaler's loader) and seven
  system libraries of the Windows console, which are the ones the weave builds under those names.
- Why the runtime had to change first (FINDINGS 2026-11-26): the installation ships its own copies of the
  Microsoft C++ runtime beside its executable (14.29); the weave's libraries were built against the PC's (14.52)
  and faulted when the older copies were found first. Since then test folders left the installation's copies out,
  so the program itself has been running on the PC's runtime instead of its own. Started from its installation,
  the program finds its own copies again, so the weave's libraries must not need any.
- ExCorvus: "our libraries. our runtime". weave/CMakeLists.txt builds every weave library with the runtime inside
  it; scripts/setup_addrlib.ps1, scripts/setup_opus.ps1 and the vkd3d fork's build line (scripts/install_port.ps1,
  docs/BUILD-AND-RUN.md: -Db_vscrt=mt) do the same. Checked with dumpbin: none of the 15 libraries in the build
  folder names a C++ runtime library any more. Between the weave's libraries only plain C functions cross.
- scripts/run_program.ps1 written new and bare (ExCorvus: "is it your script, are you applying fixes backwards
  instead of the root again?"): it places the build, starts the boot tool, waits, writes the record. Gone: two
  environment variables that switched other programs' overlays off (set since the first run script of 2026-11-26,
  never measured, so 'nothing else is in the process' was not a clean result), minimising all windows, the
  separate log window, the refusal on leftover helpers. scripts/install_port.ps1 lost the same lines.
- Game test 02:29 / 02:31 on this build: both runs PASS, the same fault at image+0x161b994, no device loss, the
  game folder unchanged. The runtime change and the bare script change nothing that is measured.
- On this PC: a Windows firewall rule blocks every connection, in and out, of the executable in the second copy
  (ExCorvus: "add the firewall rule"), as a net under the weave's own refusals.
## 2026-11-29 02:40 - the first start of the executable itself (measured, on a local account with no Xbox account)

- Before the start (read in the files): every library the executable names was checked against the file Windows
  would find for it. The seven system libraries of the Windows console (the weave's), the installation's own five
  (among them its own copies of the C++ runtime) and Windows' own: each exports everything the executable asks of
  it. The weave's 14 libraries were put beside the executable in the second copy of the installation; no file of
  the installation was changed (109 files, same names and sizes as the original; the executable's hash the same).
- Why on another account: the weave's runtime library hands some questions on to Windows' own runtime. In every
  run so far the process sat in a test folder without the installation's identity file. Started from the
  installation, that file lies beside the executable, so Windows' runtime would see the title for the first time
  on an account that is signed in to Xbox. That is measured only on a local account without one, so the start was
  made there (ExCorvus's decision).
- Result: Windows started the executable and connected every library, without an error box. The program ran for
  about a second through the weave's libraries in its usual order (memory set-up, the runtime, the user, the
  storage factory) and then ended by itself with exit code 0x80000003, a breakpoint.
- Different from every run under the boot tool: it did not open its archives after the storage set-up, and it
  asked the runtime for provider {b884675d-b738-4a9c-815d-9a9a1e0c6c9b}, which no run under the boot tool has asked
  for (the weave answered "no such interface"). docs/console-libs/xgameruntime.md 3.11: one entry point, a
  method that fills a buffer of the caller; in fn 0x2478440 it is called only when the byte at 0xa9438f4 is 1.
- Not measured: where the breakpoint is. The boot tool wrote the fault report; started by Windows, nothing did.
  Known answers the boot tool gave while it connected the executable, and which a start by Windows does not have
  yet: the package drive G: for the program's own file calls, the breakpoint stubs (rule 4), the window without a
  frame, VirtualFree, the newer GameInput, the network refusals.
- weave/xcrdapi.cpp: the installation's folder is the folder of the process's own program file (the boot tool
  still names it); a fixed path was the default before.

## 2026-11-29 02:56 - the weave's early placeholder of the builder removed; the fault report moved into the weave (game test 02:56 / 02:57)

- ExCorvus: "nothing of that day must stay that we wrote. all needs to be current." The weave still built a
  library named like the installation's ray-tracing builder: a placeholder of 2026-11-26 whose functions all
  answer failure, written when the installation's builder was believed not to load on a PC. That was disproven the
  same week (the program runs with the installation's builder in every run), and run scripts had been leaving the
  placeholder out ever since. Removed: weave/xbox_bvh_builder.cpp and .h, its build target, its part of
  tests/test_gfx_stubs.cpp. The weave now builds 14 libraries, none with a name the installation ships.
- weave/fault_report.cpp (new): the fault report (place, registers and what they point at, stack words pointing
  into code, the unwound calls, what a C++ throw carried), moved out of the boot tool so that there is one. The
  boot tool uses it as before. weave/xmem_start.cpp (new): the memory library's start-up moment, which Windows runs
  before the program's first instruction when the program is the process's own program; it attaches the report
  there, and attaches nothing when the boot tool says it writes the report itself. Only writing.
- Game test 02:56 / 02:57: both runs PASS, the same fault (the unwound calls are those of 2026-11-27), the game
  folder unchanged.
- Seen in these logs, and already in the logs of 02:29: lines of different libraries run into each other. Each
  weave library now has its own C++ runtime and so its own error stream; a line written in several pieces can be
  cut by another library's line. The verdict is not affected; the record is harder to read. Open.
## 2026-11-29 03:09 - the executable runs as the process's own program (second and third start; game test 03:22 / 03:23)

- Second start (03:01): the weave's fault report, attached by the memory library before the program's first
  instruction, wrote the stop down: a breakpoint at image+0x2237178, one second into the process. That is the
  package check measured on 2026-11-26 (fn 0x2236e00 requires at least one mounted package and asks for
  `G:\appdata0.rpf` first). Windows has no drive G:, and started by Windows nothing answered for it.
- Who answers G: (ExCorvus, 2026-11-29): the weave, as under the boot tool - "it's not doing it instead of
  windows, it is giving the correct answer in a different language"; "it could very well be the shell code who
  decides where the drive goes to". It stays read-only for now, and every refused write is written down
  (ExCorvus: "we need to test 1 first, because they might have changed it since").
- weave/console.cpp: one list of what the weave answers itself although Windows has a function of that name (the
  package drive's file calls, the window as on the console, VirtualFree through the memory library, the network
  refusals). The boot tool connects it as before. weave/own_process.cpp (new): when Windows has started the
  program, the same list is written into the program's import address table - the table Windows itself fills -
  in the memory library's start-up moment; no instruction of the program is changed. Also there: the program's
  own allocation routines are handed to the memory library, GameInputCreate goes to Microsoft GameInput 4.0 when
  it is installed, the FidelityFX calls go through the weave's border, and Windows is told that the process counts
  in the screen's own pixels (the executable has no manifest; without it a 3840 x 2160 screen at 150 % scaling was
  seen as 2560 x 1440). weave/xmem_start.cpp attaches all this only in a process whose own program exports
  `__XMemAllocationHooks__`, which marks a program made for the Windows console; in the boot tool, a test or a
  helper nothing is attached.
- Not attached: the breakpoint stubs of rule 4. The executable's load configuration has no dynamic relocation
  table, so Windows' loader rewrites none of those places; in the third start none was reached.
- Third start (03:09), on the local account without an Xbox account: 66 entries of the import table answered by
  the weave. The program passed the package check and went on as it does under the boot tool - archives, runtime,
  user, saves, window, graphics device, descriptor heaps on one memory, the builder's compute pipelines, pipelines,
  the first picture - for 56 seconds. No write to G: was tried, the graphics device was not lost.
- Where it stopped: a breakpoint at image+0x14a6390 on a job thread, the one that followed the user-interface fault
  in some runs under the boot tool and had not been followed. Read now: the lighting set-up (fn 0xcba630) calls
  fn 0x56fffa0, whose own texts are "shadowZCM" and "shadtexture_ld"; five calls further fn 0x14a62e0 gets nothing
  back from fn 0x5204e60 and stops. The weave's line before it: device slot 133, a placed texture 768 x 768 with
  six faces, format 53, clear value in format 55 (16-bit depth), flags depth-stencil and unordered access
  together (plus console bits), refused by the PC device with 0x80070057. Direct3D 12 on a PC does not allow that
  pair; the Windows console does. It is the lighting's shadow depth cube map. It was the only texture refused in
  the run. What the program does with unordered access on it is not read.
- The user-interface fault at image+0x161b994 did not occur in the third start. Whether it is gone is not known:
  under the boot tool the two stops come within the same seconds (game test 03:22 / 03:23: the fault as before).
- Correction to the entry of 02:40: provider {b884675d-...} is asked after the stop (the second last line of the
  log, followed by a refused WinHttpOpen): it is the program's own crash reporting, which collects system
  information and tries to send. It is not a different road at start. Under the boot tool the tool ended the
  process before that.
- The fault report writes each line with one write, and so does the storage library's log line: with a C++ runtime
  in each library, a line written in pieces was cut by other libraries' lines (entry of 02:56).
- Game test 03:22 / 03:23 (the boot tool's way) on this build: both runs PASS, the game folder unchanged.
## 2026-11-29 - the first way: the program's finished shaders, accepted and read (single measuring runs 03:52, 04:00, 04:24; game test 04:33 / 04:34 with the switch off: both runs pass, the weave answers as before)

ExCorvus, 2026-11-29: "some of the things that are compute shaders really are just little files with 'go ahead'
written onto them and we are translating them in and out of spirv"; "maybe we don't need to do anything with them,
but literally just hand them on unchanged from the install files right into the gamecode"; "if it is a shader
something that our driver refuses, we need to make the weave accept it, but also not make it have a different
shape when it gets handed back".

- The program's own road (docs/exe-map/GRAPHICS-CALLS.md, device slots 55 / 57 / 67): while loading, a job asks
  device slot 57 (graphics) or 67 (compute) with a root signature and pieces of finished code with small notes; a
  result goes into the program's own table; at draw time it takes a stored one as it is or asks device slot 55 for
  a variant; only when nothing is stored does it put whole shader containers together for device slots 86 / 62.
  Until today the weave answered 55, 57 and 67 'not implemented', so every run went the second road.
- weave/d3d12_xs.cpp `first_way`, behind a switch (WHIWHI_FIRST_WAY=1; without it the weave answers exactly as
  before): slots 57 and 67 keep every piece byte for byte in memory and hand back an object of the weave's own;
  slot 55 keeps the stored pipeline and the records. No PC pipeline stands behind such an object yet: every draw
  with one is held, counted and said in the log. Nothing is shown as drawn.
- Run 03:52 with the switch on: slot 57 kept 21,302, slot 67 2,689, slot 55 asked for the first time in any run
  (41,545 variants). The second road nearly vanished: slot 86 asked 11 times (containers that lie inside the
  image), the program's compute at slot 62 not at all. Frames ran from about 62 s to 106 s (before: about 14 s of
  frames). All 4,459 draws use only TWO pipelines. The run ends at the same two stops as every run, later.
- The two pipelines (run 04:00, the look at the first different pipelines drawn with; of code only what the
  weave's readers make of it is written): each is a pixel program and a vertex program of 18 to 60 instructions
  without branches; the weave's walk and instruction reader read all four whole. The writer stops on each at its
  first step - the registers the program starts from - because it is given no tables.
- What the pieces are (run 04:24, a census over 16,384 pipelines; values of the descriptions and counts):
  * pairs 2 / 3 the pixel program and its note, pairs 4 / 5 the vertex program and its note, pairs 6 / 7 a third
    program in about a quarter of the pipelines (not read).
  * a note = four header words and records of eight words with a tag: 0x41 one resource the program reaches, laid
    out like an entry of the module's second table in a container (weave/shader_program.hpp: class, how it
    arrives, offset in the table, shader register, descriptor size, scalar register, root parameter) - checked
    against what the code of the two pipelines does, six of six; 0x42 one declared resource with class and kind in
    the public DXIL numbering; 0x43 a 16-byte fingerprint. All of about 32,000 notes have only these, in this
    order.
  * pair 1 = a word that differs in nearly every pipeline, then the input layout in the public form (names,
    public format numbers, offsets).
  * the vertex program fetches its own input, which a container's vertex program does not: s0 holds the address
    of a table whose first four words describe vertex buffer 0, the element number is v0 plus s2, and each load
    reads exactly one element of the layout note (three floats at 0, four bytes at 12, two floats at 16).
  * pair 0 = the pipeline's fixed state as values of the graphics chip's registers: 380 bytes, then one word for
    each interpolated attribute, then three words. Read with AMD's public register definitions (GPUOpen-Drivers/pal,
    MIT, the same repository as the address library; not in this repository): the blend control of each of the
    eight targets (said a second time in the blend-optimisation registers, agreeing), colour control, target and
    shader masks, depth and stencil control, the pixel-input and vertex-output counts, and the mapping of pixel
    inputs to vertex outputs - attribute n takes parameter n in every pipeline. Every value seen at these places
    decodes without a bit left over. The last three words hold the number of render targets and a 5-bit colour
    format code for each (the counts equal those of the down-convert register one for one). Cull and fill mode
    are not in it; a variant's records bring raster and blend state as the public D3D12 structures.
    Not read: the head of the block, a few single words, the depth format, and the larger block of pipelines with
    a third program.
- Inference, not measured: the number type of each target (three bits each in the first of the last three words).
- The driver's side (FINDINGS 2026-11-28, the GPU probe) stands: the PC's driver writes its own code, so the
  finished code is not handed to it as it is; the weave writes PC shaders from it with the reader and writer it
  has, when the program asks (decided by ExCorvus, with the PC's own input stage doing the vertex fetch). Not
  built.
- Fingerprints for comparing the two roads are written on the PC only (%LOCALAPPDATA%\whiwhi\fingerprints): the
  notes' 16 bytes and, in a measuring run, the 16 bytes of each container's 'HASH' part. Compared after the game test: of the first 1,024 different container fingerprints of the measuring run, 939 are among the first 8,192 of the notes - the note's 16 bytes are the container's own fingerprint of the same shader, so the two roads carry the same shaders in two forms (the lists are cut at a power of two; the rest was not compared).

## 2026-11-29 12:44 - a run hung before its first frame, right after the constants call was answered (written down first; cause not known)

Single measuring run 12:43 (boot tool, first way on), on a build that is NOT committed: the weave answers device slot 17
(CreateConstantBufferView) by naming the PC its own address for the constants, and vkd3d-xbox takes the view's size as
the program gives it. What the record shows:
- The two start-up calls of slot 17 came back (one with no constants, handed on as given; one of 128 bytes "made on the
  PC's address of the same bytes", written into the heap shaders see).
- The program went on loading as in every run (archive reads; the log's last line was written 35 s after the start).
  Nothing after that: no pipeline request, no present, no fault report, no "device lost" line, no line from vkd3d.
- Windows closed the process as not responding 63 s after the start (Application Hang, event 1002). No display-driver
  event in the system log. No process was left behind; the PC was not restarted. ExCorvus, at the PC: "bad crash".
- Not known: where the process stood. A hang leaves no fault report, and the boot tool does not write down where the
  threads are when a run ends without one.
What is new in this build against the run of 12:36, which went through: the slot 17 answer (with one PC buffer laid over
each opened span of the program's memory), the size rule in vkd3d-xbox (the graphics library was built again), and with
them the first constants that really reach the heap. Which of these it is, is not measured. Nothing was changed back.

## 2026-11-29 - correction: where the cull setting is in a stored pipeline's fixed state

The entry "the first way: the program's finished shaders, accepted and read" names +0x9c as PA_SU_SC_MODE_CNTL and says
the block holds no cull or fill setting. Measured since (run 04:44, every value decoded with AMD's public register
tables, no bit left over): +0x9c is PA_CL_CLIP_CNTL (0x00080000), and +0xa0 is PA_SU_SC_MODE_CNTL: 0x00201a40 no
culling, 0x00201a41 cull front, 0x00201a42 cull back. The cull setting is in the block. No list call between the
pipeline and the draw carries one.
## 2026-11-29 - the first way, step by step: PC pipelines from the program's finished code, its draws reach the graphics card, its constants are found (single measuring runs 05:05-12:49 with WHIWHI_FIRST_WAY=1; game test 13:02 / 13:03 with the switch off, measured)

Everything below is behind the switch WHIWHI_FIRST_WAY=1 except the answer of device slot 17. With the switch off the
weave behaves as before (game test 13:02 / 13:03: both runs pass, the usual fault at image+0x161b994, no device lost).

- **PC pipelines from the stored pieces** (weave/shader_pc.*, weave/d3d12_xs.cpp `first_way`). When the program asks
  device slot 57, the weave reads the pieces it is handed: the fixed state (the graphics chip's register values, read
  with AMD's public register tables), the input layout (public form), the pixel and the vertex program with their
  notes (the notes give the tables the weave's reader otherwise takes from a container). The pass that writes PC
  shaders learned what these programs do that container programs did not: a vertex program that fetches its inputs
  itself through a table of vertex-buffer records (handed to the PC's own input stage: each fetch becomes the layout
  element it reads), the 64-bit copy of an address pair, attributes that are not interpolated, and a sampler whose
  four words the program's code writes itself as constants. Whatever a pipeline has that the weave cannot read stays
  kept without a PC pipeline, with its reason counted; its draws are held and said so.
- Run 05:05, before any of this could be made: 24,656 asked, 0 made, 59 different reasons (the largest: a third
  program in place of the vertex program 9,640; stencil on 1,460; colour formats other than 8-8-8-8 unorm about
  4,600; input layouts of another form 1,114; depth test on 811; more than four targets 722). Run 05:43: the two
  pipelines the program draws its frames with are both made and accepted by the PC device; 8 made of about 16,000.
- **A sampler written into the code** (run 05:31). The second frame pipeline's pixel program samples with a sampler
  that comes from no table: its four words are constants in the code. Read with AMD's public sampler fields they say
  wrap / wrap / wrap, anisotropy 4, linear mips, levels 0 to 12, no comparison. Four pipelines use this program; three
  name a root signature with no fixed sampler, one names a root signature with 22 fixed samplers, and that one's
  sampler number 2 (the number the shader's note names) is field for field the same. So for this sampler the shader
  compiler wrote the fixed sampler into the code, and the truth is in the code, not in the root signature the
  program names. The weave gives such a pipeline its own PC root signature: the program's, plus that sampler. Fields
  with no public twin (the Windows console driver's tuning: anisotropy threshold, performance numbers) are left out;
  a stated choice.
- **The draw** (run 05:58). Device slot 55 (a variant of a stored pipeline: records of kind 1 = public rasteriser
  description, kind 2 = public blend description) makes a second PC pipeline from the stored one's shaders. At the
  draw the weave sets the pipeline's own PC root signature and hands on again the root arguments the program set
  (the program sets its pipeline before its root signature and tables, so the draw is the moment). List slot 48
  (vertex buffers, public 16-byte records) is answered. 4,290 draws passed on, none held, no device lost.
- **What the graphics card does with them** (runs 06:06 and 12:49, PC pipeline-statistics queries around sampled
  draws). Each frame is two draws of one full-screen rectangle. Draw 1: corners (-1,1) (-1,-1) (1,-1), blending off.
  Draw 2: corners in pixels (0,0) (0,2160) (3840,2160) with texture coordinates, one picture sampled, blending
  ONE / ONE_MINUS_SRC_ALPHA. At 06:06 draw 2 reached no pixel: nothing was left after clipping.
- **Why: its constants were not there** (runs 12:25, 12:36). The weave notes which device call wrote each place of
  the heaps and looks at the tables at the draw, at list close and at submission. The place of each draw's constant
  buffer was empty. The program asks device slot 17 (constant-buffer view) for it, about 6,500 times in a run, with
  the constants in its own memory (a part already open on the PC device) and a size of 128 bytes. The weave had
  handed the description on unchanged; vkd3d-proton writes nothing when the size is not a multiple of 256 (Windows'
  rule) and treats the address as its own.
- **The answer of device slot 17** (weave/d3d12_xs.cpp `w_device_slot17`, not behind the switch): an address in the
  program's memory that is open on the PC device is answered with the PC's address of the same bytes; the size is
  asked as the next multiple of 256 (the whole rounded range must be open). Stated choice: the PC's view covers up
  to 255 bytes more than the program named. An address in the graphics-only view is refused and said. Run 12:49:
  the place is filled, both draws now cover every pixel (8,294,400 pixel-shader runs each).
- A first try put the size rule into the vkd3d fork instead (taken as given for a caller that hands in its own heap
  memory): that run hung (entry 12:44 above). The fork is back at its pushed state. Why it hung: not measured.
- **The picture is still one value, 0x00000000, in every pixel** (read back at every counted picture, run 12:49).
  Both draws run on every pixel and the result is black. Inference, not measured: the target is cleared to zero,
  draw 1 writes its constant colour and draw 2 adds its picture times a colour; black is what comes out when the
  colour or the picture is zero. Whether that is what the program means at this stage or an error of the weave is
  open. The two video layers in the program's memory are still all zero, and the program has not asked its video
  decoder to open anything (BinkOpenWithOptions 0 calls in every run).
- Read in the exe: set-up fn 0x15e3c10 hands the decoder four of the program's own file functions
  (BinkSetOSFileCallbacks: fn 0x1946220, fn 0x92ebc0, fn 0x442e890, fn 0x1a400f0) and two memory functions
  (BinkSetMemory). The decoder library also imports CreateFile2 and ReadFile from Windows itself. The weave counts
  neither the decoder's calls into the program nor plain Windows file reads; "nothing is read from movies.rpf" is
  measured only for reads through the storage library. Open idea (ExCorvus): the program does not go and read the
  video files, it expects them to be given from somewhere. To be measured by listening at the decoder's border.
- Still unanswered on the frame's list: slots 44, 47, 70, 71, 72, 74, 75, 126, 142, 146.
## 2026-11-29 - the black frame is the program's own, and nobody has asked for the video (measuring run 13:14, game test 13:18 / 13:20)

ExCorvus's idea, 2026-11-29: "maybe it asks for the video from the other direction ... it doesn't want to read this
video files, it expects them to be given from somewhere". Open as an idea until measured; this entry is the first
measurement of it.

- Built (measuring runs only): `weave/decoder_border.cpp` listens at the border between the program and the
  installation's video decoder. It counts each call of the decoder into the file and memory functions the program
  hands it at set-up (through pass-throughs that touch no argument), each file the decoder opens or reads through
  Windows by itself, and each time the program asks the decoder to open a video. It also counts the program's plain
  Windows reads per file, which nothing counted before (only the storage library's reads were). In
  `weave/d3d12_xs.cpp` the table looks at a sampled draw now say what the call that wrote each place was told: for
  constants their size and the numbers lying there in the program's memory, for a shown resource its description.
- Run 13:14 (the first way on, 110 s, ended by its time limit, no fault, no device lost):
  - The decoder. At about 65 s the program hands the decoder four file functions and two memory functions, once.
    Until the end of the run the decoder called the file functions 0 times, the memory functions 4 times, opened no
    file through Windows and read nothing; the program asked it to open a video 0 times. The door exists and
    nothing has gone through it from either side. The idea is neither shown nor refuted.
  - Plain reads. Every archive and every texture database file gets a few plain Windows reads (their beginning),
    among them the three archives the storage library never reads from: movies.rpf 5 reads, 36,864 bytes;
    appdata0.rpf 5; navmeshes.rpf 3. So the video archive's beginning is read, no video's bytes.
  - Draw 1. Its constants are 96 bytes at one fixed place of the program's memory; the first 80 bytes are zero at
    all 60 looks (record, list close, submission; draws 1 to 3,008). The colour its pixel program exports is the
    four words at byte 0x20: (0, 0, 0, 0). The program itself gives this draw that colour.
  - Draw 2. Its constants are 480 bytes: an identity matrix and a matrix that turns pixel coordinates into the
    screen's own (2/3840, -2/2160, moved by -1 and 1), which fits its corners given in pixels. The picture it
    samples is a resource of 3840 x 2160, one level, format 28, flags 0x1 (a render target), in the PC library's
    memory: one of the program's own full-screen targets, not a file texture and not a layer of the video.
  - Draw 1 is drawn with a colour target and a depth target bound, draw 2 with a colour target only (both format
    28, 3840 x 2160). Whether the target draw 1 fills is the one draw 2 samples is not identified (inference: yes).
  - Every picture read back is still 0x00000000 in every pixel. With the above this is what the program asks for at
    this stage: an empty layer laid onto the picture. What would put content into it has not started.
  - Pace. From about 78 s on the program presents about 75 times a second and waits 0 to 27 ms a second for its
    frame event. In the game test's measuring run of the same build (13:20, the first way off, draws held) it
    presents 90 times and waits about 940 ms a second. With the two draws really done the program is slower than
    its own frame clock. The cause is not measured.
- Read in the exe (read only; stopped where no texts are left): the video has its own thread. The set-up function
  fn 0x15e3c10 makes it through the thread factory with start function fn 0x442fa80; that function takes commands
  off a queue and switches on six kinds, one of which calls the opener fn 0x442ea70. A video is opened only when a
  command is queued. The first file function handed to the decoder (fn 0x1946220) builds '%s.bk2' / '%s.bik'
  names. A second opener, fn 0x442efe0, is called from fn 0x199ef20 (text 'TXT_'): a video shown as a texture by
  name. Its callers lead through fn 0x3a18620 to fn 0x2257700 and fn 0x2611090. Inference, not measured: the video
  is asked for by a later part of the start-up (the user interface or a script), which no run has reached; the
  user-interface fault at image+0x161b994 lies before it.
- Game test 13:18 / 13:20 (the first way off): both runs pass, the usual fault at image+0x161b994, the decoder's
  counts the same (nothing asked).
## 2026-11-29 afternoon - the user-interface fault read to its root, the controller border, the title's number, and where the loading minute goes (runs 13:48, 14:03, 14:26, 14:36; game test 14:55 / 14:56, measured)

**ExCorvus's note for this commit:** the Radeon sign (the AMD driver's own sign that it takes the window for a game)
now shows up regularly when the program's window comes. The weave does not log the sign itself. What the log of
these runs has beside it: since the run script was written bare (2026-11-29, nothing switched off any more), the
process holds AMD's libraries of both graphics cards and the capture hook of a recording program
(`graphics-hook64.dll`), which the older script had kept out without that ever having been measured. The sign had
been seen once before (2026-11-28 12:58).

**The fault at image+0x161b994, read step by step in the exe and in memory** (read only; correction of 2026-11-27:
fn 0x161b950 reads its SIXTH argument, the parent's holder, not a part at +0x128):
- The program's user interface is a tree of nodes; each node has a holder (class 0x61b1ce0) for one script value:
  +0x20 the movie the value lives in, +0x28 its kind, +0x30 the object. fn 0xeadcd0 makes a node under its parent
  and calls fn 0x161b950, which reads the PARENT holder's +0x20 and then through it, without looking at the kind.
- The parent is node number 1, the root of a top-level piece of the user interface. The root's holder is filled
  exactly once (fn 0x40420f0 -> fn 0x124a200 -> fn 0x124a6d0): right after the piece's movie is made and stepped
  for the first time, the program asks the movie for its variable "_root" and copies the answer.
- Measured in memory at the fault (the fault report's new look, measuring runs only): the root holder's kind is 1
  and it has no object. The movie exists, is an ActionScript 3 movie (script kind 2), its stage has one child - the
  main timeline - and that child's two script-object words are both 0. The movie's method (fn 0x124a7b0 ->
  fn 0x1be55b0) finds the child by the name "root1" and hands back its script object: a null. So the movie answered
  "yes: nothing", the program kept that, and the first piece that is built under this root reads through it.
- The movie is the user interface's host movie: its owner names "generic_movie" and "input_icons", the movie itself
  "platform_xbsx.generic_movie"; two instances exist, both with the same answer. The piece being built under it at
  the fault hangs on texts of a sign-in host panel.
- Not known: why the main timeline has no script object when the program asks. That is decided inside the
  user-interface middleware's first step (its source is not public and is not used, rule 12).
- The program's own readiness check (fn 0x530d6f0) tests that the root node and its holder exist, not that the
  holder has a value.

**The controller border** (ExCorvus: the first thing the program wants is the A button, shown as an input icon):
- Read in the exe: the one input import is called from fn 0x59258a0 only; the program uses seven methods of the
  input object (current reading, device registration with a callback, a device by its id); the shapes fit the
  public GameInput interface.
- A probe on this PC (no game involved): Windows' in-box GameInput.dll hands back an object whose methods lie in
  the installed GameInputRedist.dll 4.0 - the in-box library passes on to the installed one by itself. Correction
  of the 2026-11-27 entry: loading the installed library directly ends in the same object as Windows' own way; it
  did not change which implementation answers.
- weave/input_border.* (measuring runs): a listener in front of Windows' input object, everything passed on. Run
  14:26: Windows reports the controller to the program 2.4 s after start (connected, family 1); keyboards and
  mice are registered at about 63 s; current readings are asked and given. No method is left unanswered. The
  controller side is whole.
- The last things the program asks before the fault, in this order: the title's interface, the save provider, the
  user's name, guest, age group, fifteen privileges, the save container 'Player' (not there), then the fault.

**The title's own number** (weave/xgameruntime.cpp `title`): the program asks one runtime interface for the
title's number and names its save folder after it. That question went to Windows' own runtime, which answers 1 in
a process that has no identity file beside it and the real number when the exe is started from the installation -
so the save folder's name depended on the way of starting. The weave now reads the number from the installation's
identity file (MicrosoftGame.Config) and gives it itself; the rest of that interface stays Windows' own object.
Run 14:36: the number is given, the save folder carries it, the fault is unchanged - the number alone is not what
the host movie misses.

**The program's own crash logs on T:** the three starts of the exe by Windows itself (02:40, 03:01, 03:10) left the
program's own crash logs and memory dumps on T:. ExCorvus had them removed together with the save trees of the
tests (T: holds only the empty studiocache folder now), so that no later start can read an earlier crash.

**The watchdog in run 14:36:** the loading scope is open from 3.2 s to 61.1 s (58 s of its 300 s). After the window
comes the program is below its frame clock for about 13 s (1 to 77 pictures a second where 90 are due), then
steady. No run ended at the watchdog's place.

**Where the loading minute goes** (weave/xcrdapi.cpp `spent`, measuring runs; game test 14:56):
- Between about 6 s and 59 s of a run the log holds almost only the storage library: one thread asks for about
  3,700 pieces of the shader archive, each 64 KiB when unpacked.
- The counter: by the end of that stretch 55.3 s were spent inside the weave's storage library, of which reading
  the file took 0.08 s and DECODING took 55.15 s. The program's own time between two requests: 0.01 s together.
  The first 523 pieces (34 MiB unpacked) took 0.07 s to decode; the next 3,676 (230 MiB unpacked from 128 MiB)
  took 55 s. Over the whole run: 57.5 s in the library, reading 0.8 s, decoding 56.0 s.
- So the long start is neither the program, nor the disk, nor vkd3d: it is the weave's own decoder
  (weave/inflate.cpp), which is slow on these pieces - about 4 MiB a second. On the Windows console this decoding
  is the storage system's job and costs the program nothing.
- This was stacking, and is written down as such: the storage answer was built in the first days, the long start
  was taken for "loading", and the shader store, the vkd3d cache and the measurement cache were added around it
  without anyone measuring where the start's time went. The decoder is not changed in this commit.

**The whole run on one page:** after every run a page is made from its log (key moments, who spoke in each
stretch, pictures a second, long silences) and read before anything else (ExCorvus's rule of this day). The first
page showed the 55 s stretch with one speaker at a glance.

Game test 14:55 / 14:56: both runs PASS; the fault at image+0x161b994 at 70 s (plain run) and 91 s (measuring run).
## 2026-11-29 - the loading minute is gone at its source; the user-interface movies and what they depend on (measuring runs 15:05, 15:23, game test 15:27 / 15:28)

**Why decoding was slow: the place, not the pieces (run 15:05, measured).** In a measuring run every 64th
decoded piece was decoded a second time into ordinary memory, and both were timed (all 64 pairs gave the same
bytes). The first 523 pieces go into memory Windows names read-write (protection 0x4): about a tenth of a
millisecond either way. The 3,676 pieces after them go into memory the program asked for write-combined
(protection 0x404; the memory library passes the program's wish on to Windows): 15 to 25 ms each there, against
half a millisecond in ordinary memory - about thirty times. A zlib decoder copies its matches by reading back
what it has just written, and write-combined memory is made for writing in order, not for reading back.

**The answer (weave/xcrdapi.cpp).** A piece is decoded into the storage library's own memory and the decoded
bytes are handed to the program's destination in one copy. The decoder itself (weave/inflate.cpp) is unchanged.
Game test 15:28 (measuring run): the same 4,199 pieces take 2.3 s in all (reading 0.5 s, decoding 1.7 s, handing
over 0.03 s); it was 55 s. The window is made after about 3 s, the first loading stretch ends at about 7 s (was
61 s), the first pictures come at 11 s (was about 64 s). In the plain run of the same test the program reaches
its usual stop 10.5 s after it started.

**What it does not change.** The fault at image+0x161b994 is the same, only sooner (10.5 s in the plain run, 33 s
in the measuring run, where the measuring notes slow the program's worker threads). It was never a consequence
of the slow loading. This also settles the order of things as ExCorvus suspected ("i am still wondering if you
are stacking fixes or applying them in the correct order"): the shader store, vkd3d's cache and the measurement
cache were each built around a start that was slow for another reason.

**The other side, read by a helper (read only, in the executable; its own marks kept).** A second agent with a
fresh context read the program's side of loading and of the user-interface movies; ExCorvus: "it's like
encountering a wall from 2 sides - we should get a subagent to check the other side of the picture while you
check this one". What it read about storage is now in docs/console-libs/xcrdapi-dstorage.md section 9 (the
request's options word has a decode bit; the program does call Submit; three request shapes; five batches). The
weave's logs agree where they can (five batches of 42, 6, 1, 474 and 3,676; every piece with the decode bit;
method +0x30 after each status entry). About the user interface it read:
- A user-interface movie is an entry of a streaming module of its own (the program's name for it is
  "ScaleformStore"; the object at image+0xab42f70). Its place method fn 0x4033bd0 is handed the movie's bytes
  already in memory, names them "memory:$<address>,<size>,0:str:<number>(<streaming number>)", asks the
  user-interface loader for a movie definition under that name on the calling thread, and keeps it in the
  movie's record. So a movie's own content is whole before it is called loaded.
- A movie's one declared dependency is an entry of the texture module ("TxdStore", object at image+0xab42e88):
  its texture set. The streaming code tests that the dependency is loaded before it places the movie.
- Parts a movie takes from other movies are found by name through the program's own name translator
  (fn 0x1a30040; it adds a fixed platform suffix, the text "_xboxseriesx", set by fn 0x5b3a660 - a text fixed in
  the program, not asked from the system) in the loader's list of entries: another movie is found only when it
  has an entry and was placed before. Nothing orders the movies among themselves.
- The start of a movie (fn 0x590d60) tests only its own entry; there is no timer and no frame count on the way.
  What the texture module's place method does with what it gets back: not read.

**Which movies there are at the fault (weave/fault_report.cpp, measuring runs, read only).** At the fault the
report now walks the movies' store the way the program finds a record (fn 0x1722fb0 -> fn 0x3b530: records at
[store+0x38], each of the size at [store+0x40], one in-use bit per number at [store+0x60]). Run 15:28: among
numbers 0 to 86, 85 are in use; five have a definition and a name, the other 80 have neither and no dependency
(0x3fffff). The five: number 0 (183,623 bytes; depends on 0x1000000), number 4 (926,563 bytes; no dependency),
number 46 (28,148 bytes; none), number 47 (777,092 bytes; depends on 0x1000028) and number 49 (314,641 bytes;
depends on 0x1000029). By the names the deeper look of earlier runs showed, 49 is the host movie
("generic_movie") and 47 the input icons. So the host movie and the input icons are both placed, with a
definition, and each depends on a texture set of its own (the low part of the number, 0x29 and 0x28; what the
bit above it stands for is not read). Two things noted and not followed: numbers 4 and 47 carry the same memory
address in their names (taken to be a buffer given on after the first was placed: not measured); from number
132 on the walk reads past the store (small numbers where pointers would be) - those lines mean nothing.
- A mistake of mine, kept here because it cost a run: the first build of this walk (run 15:23) listed only
  numbers 0 to 7 and missed the host movie. The cause was in the look, not in the program: its helper for "may I
  read here" answers no for any address that is not a multiple of 8, and the walk asked it about the second byte
  of the in-use map. It ended there without a line. The walk now says where it ends.
- The texture sets could not be looked at: the guess that their store is laid out like the movies' store was
  wrong (the report says "not readable that way").

**Where this points (ExCorvus's idea, not yet measured).** ExCorvus, before the helper's page came in: "i think
i know what it expects ... it expects the textures we decoded, somewhere in the video". The two meet at one
place: the host movie's one dependency is a texture set; the program asks views of its file textures (device
slot 70) less than two seconds before the fault in every run, and the weave does not answer them yet (the
arrangement of their pixels was proven on 2026-11-29 with AMD's address library, but only from the side).
Whether those views are the user-interface movies' texture sets, and what the program does when a texture set
comes back without them, is not measured. About the intro itself ExCorvus: "the entire intro video is a huge
puzzle of normal things that are rendered in a weird way".
## 2026-11-29 - file textures answered on the PC's card; and what the "kinds" of textures really are (measuring run 15:41, game test 15:49 / 15:50)

**The answer for file textures (weave/d3d12_xs.cpp, `file_textures`).** ExCorvus, on the flow: "let's weave it as
it expects"; and on the second copy of the bytes: "that the game as well as the graphics card hold them might
just be another discovery we made". When the program asks the view of a texture it keeps in its own memory in
the Windows console's arrangement (device slot 70), the weave now finds the bytes through the program's own page
record, puts each level into rows by AMD's rule (whiwhi_addr.dll), makes a PC texture of the same description,
fills it over a queue of its own and waits for that, and writes the view the program described at the
descriptor it named. Answered: two-dimensional textures with one slice and layout number 0x105 - what was proven
by the picture. Every other kind is refused by its name and counted, and stays unanswered as before. Before a
level is handed over, the rows the address library counts are compared with the rows the PC device counts.
- Run 15:41: by the 256th view 75 were answered: 75 PC textures made and filled, 15 MB in rows, none asked a
  second time; finding the bytes and putting them into rows took a few thousandths of a second together, the
  PC's card a quarter of a second (the wait for each filling). The program took no page away under any of them.
  No device was lost. The game test 15:49 / 15:50 passed with it.
- What did not change: the fault at image+0x161b994 comes at the same place, about a second after these views
  (11 s after the start in the plain run). The flat file textures alone are not what the host movie misses.
- A switch exists for comparing: WHIWHI_FILE_TEXTURES=0 leaves these views unanswered as before.

**What the kinds really are (measuring run 15:50, read only).** ExCorvus: "even the descriptions of the kinds of
textures are wrong. like some of the shaders, i think they are also not what they say they are ... we need to
analyze what these liars really are". The measuring run now writes for each kind of view: how often it is asked,
from where, where its bytes lie and what they hold when first asked. Measured:
- Every view, of every kind, is asked from one place in the image (the call returns to image+0x4ecc821): one
  door for all of them.
- Of 96 kinds, 83 have their bytes behind the page record (the archive textures) and 13 in ordinary memory of
  the process. Those 13 are the ones the program makes itself, from the very start of a run, and they are not
  what their descriptions suggest:
  - one-pixel stand-ins in every shape: a white one described as flat, a white one described as
    three-dimensional (the kind asked more than a hundred times - I had reported it to ExCorvus as "volume
    textures are by far the most"), an opaque black one, a zero in a floating-point format, a black one
    described as a cube (asked with a cube view and with an array view), a white one described as a cube array,
    and a two-slice one holding the colour of a flat normal;
  - tables: a strip of 256 white values and a strip of 128 values rising evenly, both described as
    one-dimensional textures; a 256 x 128 sheet of single bytes with no two neighbours alike;
  - two empty canvases the program fills later (128 x 72 with seven levels in a floating-point format, layout
    number 0x100; and 1280 x 720).
  So a description names a shape that fits what a shader declares, not what the thing is: these are stand-ins
  (what a shader reads when nothing real is bound) and tables.
- All of them carry layout number 0 because the program asked the layout library for the number
  (XGSuggestSwizzleMode) and the weave gives no answer there yet.
- For the one-pixel ones the log also shows who put the pixel there: the program itself, through the weave's
  layout library ("copied subresource 0 (4 bytes) ... into texture memory"). Their bytes already lie the way the
  weave's library laid them. An answer for them must therefore not rearrange anything.
- The 1280 x 720 canvas is one address with two descriptions: the program placed it (device slot 133) as a
  texture of one 32-bit number per pixel that a compute shader may write, and the weave made a PC texture for it
  then; the view asks for the same address as a colour format of the same size per pixel. On the Windows console
  a view is an address and a description, so both are the same memory; on the PC the view has to attach to the
  texture that already exists, not to a new one.
- ExCorvus asked at this point: "we're not giving the fixes tasks that the exe already does, right?" - for the
  archive textures no (the program never rearranges them; the Windows console's chip reads them as they lie);
  for these thirteen kinds that is exactly the danger, and nothing is built for them until the program's side is
  read (a helper is reading it) and each one's existing PC texture, if any, is known.
## 2026-11-29 - a shader is a rule and what completes it; the layout question answered "rows"; the program's own textures handed on as they lie (game test 16:12 / 16:13)

**The paragraph this entry is for.** In this program a shader is not one finished thing. It is a rule (its code)
and what completes that rule when it is loaded: tables the program bakes itself, volumes other shaders fill, file
textures used as numbers, and stand-ins for everything that is not bound, found by number in the table of views at
run time. Our own counts: about a thousand different shaders arrive, and over fifty thousand different pipeline
requests are made from them. If every completed combination is taken for a finished shader of its own, every
combination has to be stored, and the pile grows without end. Understood as a few rules, each completed as it is
loaded, the pile stays small. ExCorvus's observation on this, as her own: "people were building terabytes of shader
libraries because of these errors". This entry gives no verdict on anybody's work; it says what this program does.

- **ExCorvus, in order (2026-11-29):** "even the descriptions of the kinds of textures are wrong. like some of the
  shaders, i think they are also not what they say they are" - "we need to analyze what these liars really are" -
  "we're not giving the fixes tasks that the exe already does, right?" - "the erroring shaders are running through
  the code and get completed as they are being loaded. folded together with the texture-proof textures" - "the
  shaders are made of 2 parts and the weave completes them as they are getting loaded."
- **What follows from it for the weave** (stated, so that later work is held to it): a description names a shape a
  shader declares, not what a thing is. The weave's "errors" on such shaders are the holes of one part seen alone.
  A fix must not be given a task the executable already does. For a texture the dividing line is who laid the
  bytes: an address the page record shows is an archive texture in the Windows console's arrangement (AMD's rule);
  an address in ordinary memory was laid by the program itself through the weave's layout library, in rows.

**What the program's own textures are (read in the exe by a read-only helper, its page kept on the PC).**
- One start-up function (fn 0x5bfe430, called once from fn 0x374f390) makes about 23 one-pixel textures whose
  pixels the code writes itself: white, white with alpha 0, black, black with alpha 255, all zero, grey, 0.0 / 1.0
  as floating-point numbers, the flat-surface colour; as a flat picture, a volume, a cube, a stack of 6, a cube
  stack of 12, a stack of 2; and a line of 256 white pixels. They are made through the program's texture maker
  (fn 0x34beb0): a description, memory, and the layout library's computer copying the pixels in. There is no
  resource object; the only thing asked of the graphics side is the view (device slot 70).
- Six of them are kept as view positions and used wherever something is not bound (fn 0x39c50: a material without
  a texture gets the flat-surface position; the white one is read by 93 functions, the black one by 116). They
  are stand-ins.
- Others are tables: 26 curves computed point by point (fn 0x1dda8b0) and baked into lines of 128 pixels; thirteen
  volumes of 33 x 33 x 33 created empty and filled later on the graphics side. A cube is not a kind of description:
  it is a two-dimensional texture of 6 or 12 slices, and "cube" exists only in the view.
- **Why the program asks the layout question (XGSuggestSwizzleMode):** a texture record has a layout byte; 0xff
  means "let the library choose" (338 of 540 places that fill such a record). The rule in fn 0x4ecc940: byte 0 ->
  0x100; any other byte -> 0x100 | byte (the archives' 0x105 is byte 5); 0xff -> ask. While the weave refused the
  question nothing was written, and the field kept whatever lay on the stack.

**What was built.**
- weave/xg_xs.cpp: the layout question is answered 0x100. Why this is the true answer and not a made-up success:
  the question is "you choose"; the one that lays the pixels is this same library, and it lays rows; the PC's card
  reads rows; 0x100 is the program's own number for rows. The choice, the laying and the reading now say the same.
  Game test: asked 10 times, the field held 0 each time before the answer.
- weave/d3d12_xs.cpp (`file_textures::own_rows`): a view of a texture in ordinary memory (not shown by the page
  record) with layout number 0 or 0x100 is answered: the layout is taken from the weave's own layout library, the
  rows are copied as they lie into a PC texture of the described shape (line, flat, volume, stack; a cube only as
  a view), checked row for row against the PC device's own count. Nothing is rearranged: the executable already
  did that work. The same memory viewed in two kinds is one PC texture. Refused by name: any other layout number
  in ordinary memory. The archive path (0x105, AMD's rule) no longer falls back to ordinary memory.
- Game test 16:12 / 16:13 (both runs pass): of 256 texture views asked before the fault, 136 are answered (75
  before): 76 archive textures and 60 of the program's own, 14 of those all zero when asked (possible canvases:
  whether the program writes into them after the view exists is not measured). No graphics device lost. Still
  refused by name: volumes and stacks from the archives.
- **The fault did not move:** image+0x161b994 in the user interface, at 12.2 s in the plain run and 39.2 s in the
  measuring run, then in the measuring run the breakpoint image+0x14a6390 after the refused shadow depth cube map.

**The late wave of refused pipelines, looked up again and held.** In the measuring run of 15:50 the pipeline
requests that are not made and were first seen in the last four seconds before the fault are about 3,300: vertex
programs that fetch their inputs themselves (1,451), a shader stage the pass does not write (628), and smaller
groups of single instructions and of programs with words after their end. This is the wave the entry of 2026-11-28
set aside when it called the user-interface fault "its own cause". It fits ExCorvus's reading above; it is not
proof (with the program's first way switched on these requests were never made and the fault came later, in runs
that were also slower). Two pieces that would answer part of it exist only on the first way so far (the vertex
fetch, the samplers written into the code). Held on ExCorvus's word until the picture is clearer; nothing built.

**Not built:** views of textures the program placed itself (a PC texture already stands for those; one address was
seen with two descriptions, a canvas placed as one format and viewed as another), the empty volumes, and archive
textures with slices or depth.
## 2026-11-29 evening - the player, the start, the real boot, and two places the program now has (game test 19:11 / 19:12; runs 16:55, 17:06, 18:40 x2, 19:05)

All runs end at the same fault as before (image+0x161b994, the user-interface host movie answers 'null' for its
root). What follows is what was tried against it and left standing, and what the weave gives now.

**What the program asks about its own start** (read in the executable, read only). Almost nothing: the command
line only for three memory switches and one argument ('-skipToIIS', sets a flag at image+0x74fc238; not used by
us); it ignores the show value, asks nothing about front window, focus or activation, reads no environment. It
registers for 'held / woken' and 'made small / full' notifications (fn 0x1d10a30) and keeps its own life state
(byte image+0x71b9048).

**The player table.** The program keeps its players itself: a table at image+0x9ab3020 (the context of its
gamepad registration): slots of 0xa0 bytes from +0x28 (user handle +0x08, controller count +0x24), copies from
+0x2a8, the controllers of nobody at +0x564 / +0x568. The binder fn 0x6aeb00 takes the first slot with a user and
no controller and binds the first controller nobody owns whose current reading has ANY button held. The program
never asks the system which controller belongs to its user (none of its 21 user calls does).

**The runs with the A button** (ExCorvus's idea: "does the game expect the player to hammer A"). weave/
input_border.cpp (measuring runs) now logs each look of the program at the controller with the buttons held, and
reads the player table 50 times a second (read only). Two runs started by ExCorvus's own hand at 18:40:
- Windows reports the controller at about 3.5 s. The program looks at it ONCE before the fault (about 13.7 s).
- Run 1: no button held at that look: no tie. Run 2: A held: slot 0 gets the controller at once, the user joins a
  second later. The press arrives and the tie is made as the code says.
- The fault still comes in run 2. 'The player has no controller' is not what the fault is made of.
- The table's copies are updated once more together with the per-tick loop's switch (bit 0 of image+0x7453ed4)
  going on for the first time; the fault follows within about 0.3 s: the program falls at the moment it goes over
  from loading to its running front end.
- On screen (ExCorvus's eyes, which the log cannot replace): the Radeon sign appeared in both runs and the window
  filled the screen.
Run 17:06 gave the weave's player every privilege ('an ordinary adult who may', weave/xgameruntime.cpp;
WHIWHI_PLAYER_MAY_NOT=1 gives the earlier answers): same fault. Four different players so far (no interface,
nobody signed in, a local user without rights, a local adult who may): one wall.

**What the program hands with each picture** (weave/d3d12_xs.cpp, measuring runs, '[present fields]'): 3840 x
2160, rectangle {0, 0, 3840, 2160}, sixteen bytes {0, 0, 1.0, 1.0}, the size again in the parameters. Taken to
mean 'the whole picture, at the corner, full size'.

**The video decoder is a filler of textures** (from the record, laid together; ExCorvus: "there still is a
'video player' in the files... another liar"): the program registers frame buffers with it and uses the result as
a texture by name; of it the program imports Wait, ShouldSkip, NextFrame, DoFrame: questions about time. It was
never asked to open a video in any run.

**The real boot** (ExCorvus: "what is missing is the real actual boot... it is not in the exe"). Read in the
installation's plain files, read only: the package names a dependency on the title's own operating system
('Microsoft.GameOs') and ships it as one sealed file; the application's entry point is a proxy of the system's;
the configuration has a section for a virtual machine and asks 2,048 MB of permanent local storage. The sealed
file was not opened and will not be (rule 3). The program file's own texts hold no boot, intro or front-end
words. ExCorvus's direction: this is not a new library to build; what the real boot would have handed the program
is attached to the weave that exists, piece by piece, like the title's number.

**Permanent local storage** (a correction first: the T: drive is the TEMPORARY local storage; the permanent one
is a separate place with no fixed letter that a title asks the system for; an earlier message of the agent mixed
them up). Read in the executable: the program asks once (fn 0x28cb050 through thunk fn 0x55e09a0, method +0x20,
room 0x100); with a path it builds '<path>settings/' (fn 0x22367a0); with none it falls back to a fixed
'G://settings/' marked with a flag. Windows' own runtime refuses the question in the program's process, so the
program had no settings place. Microsoft's public documentation: "For PC devices, we provide access to a local
storage folder's location on the PC". The weave now answers it that way (weave/xgameruntime.cpp, `permanent`): a
folder in the user's local application data, named after the title's number, made before it is named. Game test
19:11 / 19:12: asked once, given; the program made three folders there by itself (settings, cloudcache,
cloudpers).

**The drive called Player** (ExCorvus: "the T: drive is called 'Player'"; asked whether to rename the drive or
to make the box the drive: "both"). 'Player' is the program's own word for the save container it asks for. The
save drive's label is now 'Player', and in the weave the container that carries the save drive's own name IS the
drive (its pieces lie at the drive's root; no name is written into the weave, it asks Windows for the drive's
name). Game test 19:11 / 19:12: 'Player' asked for, answered 'there'; the program then asks the box's
description and nothing more of the save service.

**Left standing.** In run 19:05 and in the plain run of the game test the fault comes BEFORE the program has
asked about 'Player' at all: the player questions and the user-interface fault run on two threads side by side,
and 'the last thing before the wall' was only the order they happened to have. Neither the controller tie, nor
the player's rights, nor the save box, nor the permanent place moves the fault. No device was lost in these runs.
## 2026-11-29 - the exe map is locked and will be made again from the program file (no run; read in the repository's own history)

- ExCorvus: "i think people overwrite the exe map. it is meant to be a map of the original executable", then: "we
  need to redo the exe map. completely. and write protect the folder".
- What the repository's history shows: docs/exe-map/MAP.md and CHANNELS.md came in with the first commits
  (2026-11-25 23:59), MAP.md as a finished text of about 280 lines. It was not read from the executable for this
  project: it was carried over from the time of the earlier attempt (it says "our layer" and "our runtime", names
  that attempt's own switch, and points at listing files that are not in this repository). Since then it was
  patched seven times (the word for the weave renamed, two numbers corrected by measure/watchdog.py, a section
  about what the weave does added). The other five pages were written on 2026-11-26 and changed 2 to 14 times
  each; every page also holds lines about the weave or about runs. Rule 9 says the earlier attempt is not a
  reference, and the page used as the reference for the program file came from it.
- What this does and does not say: parts of the map were measured again in this project (measure/ holds the
  scripts) and may all be true. What cannot be told from a page is which of its sentences were checked and which
  were only inherited. That is the reason to make it again, not to trust it line by line.
- Done today: every page of the folder got one notice at its top (being redone; read as questions, not answers);
  AGENTS.md has rule 13 (the folder holds only what the executable does; nothing in it changes without
  ExCorvus's word); the folder is write-protected on the PC where the work is done, and the tool that makes the
  commits refuses files from it without her word.
- How it will be made again: from the program file only, outside the repository first, chapter by chapter, each
  statement with a script in measure/ that repeats it on anyone's own copy; nothing about the weave and nothing
  about runs. A finished chapter replaces the old page when ExCorvus says so.
- Found on the way, by reading our own record on the watchdog, the frame pacer and the runtime again in full:
  the record is a diary, and read again it rebuilds a tower (ExCorvus: "you were weaving a tower instead of a
  web"; "the entire process is one single startup sequence, it just doesn't happen with 1 double click"). A page
  that lays the start-up out as one sequence with its strands side by side is being written and checked against
  the record before it comes into the repository.
## 2026-11-29 - docs/SEQUENCE.md: the start-up as one sequence, strands side by side (no run; checked against the record by a second reader)

- The page is in the repository. It lists, beat by beat and strand by strand (runtime, storage, graphics, time,
  sound, player, network, user interface, video, what comes from outside), who answers each thing and how: whole,
  the weave's own choice, refused, idle, or never coming. AGENTS.md names it as the first page to read.
- Before it came in, a second, read-only reader checked the draft against this diary, the index, the library
  pages and the weave's comments. What the check corrected: the package is three neighbouring things (the
  program's own "am I packaged" probe, the G: drive, and the runtime's package interface, of which only the third
  is refused); the display-mode interface, the screen's mode list and the setting of the frame clock are one step
  the program does three times; four runtime interfaces are refused in the program's process, not three (the
  fourth, permanent local storage, is answered since this evening); not every run ends at the user-interface
  fault; Windows' controller report and the player's presses do come from outside; several answers first marked
  whole are the weave's own choices (the timing of the sound answers, the user and the saves, the heaps held
  twice, the constants' size, the format the mode list is asked in).
- Measured for the page, from the measuring run of 19:12: the colour-space number the program hands over with
  each picture is 0 and does not change. The weave does not use it.
- Stale places the check found in other pages (the Current state block of this file, lines of docs/INDEX.md,
  docs/console-libs/xgameruntime.md, docs/BUILD-AND-RUN.md) are listed for correction; the exe-map pages are
  locked and count as questions until they are made again.
- A lead written down and not followed: at its start the program tells the runtime whether it is a packaged
  program (inferred from its start flags in docs/console-libs/xgameruntime.md); the small test program that is
  handed the refused interfaces did not start the runtime that way. Whether that is why Windows refuses them
  inside the program's process is not measured.
## 2026-11-29 night - the port's first stop: the shadow textures, and a log file of the weave's own (game test 21:20 / 21:21)

- **The goal, in ExCorvus's words (2026-11-29):** "the currect goal is to create a local port of the game. with the
  weave applied. that is the only test that counts now. the game exe is the correct one." The port is the
  installation's second copy with the weave's libraries beside its program file, started by that file itself.
- **Her start of the port at 21:02.** The program wrote its own crash note and a dump on T: (game state 'Game
  Init', frame 0). Read from the dump's exception record: a breakpoint at image+0x14a6390 - the program's own
  stop after the refused shadow texture (2026-11-29 03:09: device slot 133, 768 x 768 with six faces, format 53,
  marked both 'depth target' and 'writable by compute'). Started by itself the program reaches this stop first; in
  the game test's runs the user-interface fault usually comes first. The weave's own words of that start are lost:
  a process started that way has no standard error to write to.
- **Who refuses the texture** (ExCorvus: "we have done a lot of things to vkd3d" - so the fork was asked first). A
  second, read-only reader went through the fork: vkd3d refuses the pair of marks in one check of its own
  (libs/vkd3d/resource.c, the flag check of a resource description) and would otherwise ask the driver for one
  image that is a depth attachment and a storage image. The driver was then asked directly, a query only (local
  probe, nothing made): on the AMD Radeon RX 9070 XT the depth formats can be a depth target and can be sampled,
  and cannot be a storage image; for a six-face picture with both uses it answers no for every depth format; a
  16-bit number format can be a storage image and cannot be a depth target. Lifting the fork's check would not
  have helped: a PC's card has no such texture.
- **The answer, and what it leaves undone** (weave/d3d12_xs.cpp). A texture marked both ways is made as a depth
  target, the other mark is remembered, and the first state the program names is passed on unchanged (vkd3d keeps
  such a texture in its general layout at every state). A writable view asked of it is made of no resource, said
  in the log and counted: writes through it are NOT done.
- **ExCorvus: "have to keep in mind that they might lie"** - nothing is taken at its word, not the marks' names
  and not a yes; what counts is what the program does next. The measuring run shows it. The breakpoint is gone, no
  texture is refused, no device is lost, and the program goes on - and it USES the mark: it asks writable views of
  these textures at device slot 19, more than 256 in the last seconds, all from one place (returns to
  image+0x1647616), in view format 56 (a 16-bit one-channel number format, not a depth format), as flat views and
  as stacks. So in the program the same memory is a depth target and a 16-bit number picture that compute shaders
  write into. The hole the weave leaves is a real one.
- **One slot, three shapes.** The textures lie 8 MiB apart, and the same address is described three ways in a row:
  six faces of 768 x 768, one face of 2048 x 2048, three layers of 1024 x 1024, all format 53. The weave makes one
  PC texture per description; whether those of one slot have to share what is in them is not known.
- **After it** a new wave of pipeline requests comes (about 1,500 in three tenths of a second, 3 made) with
  reasons not seen before in that number ('the program ends at word N but M words after it', an output of a kind
  the pass does not carry, a root signature not made by the program's own code): the next group of shaders. Not read.
- **The plain run** falls at the user-interface fault (image+0x161b994, about 13 s) before the shadow textures are
  asked; the measuring run has the fault at 38.4 s and the textures after it. The fault is unchanged.
- **A log file of the weave's own** (weave/xmem_start.cpp, weave/own_log.hpp). When the process has no standard
  error, the memory library - the first of the weave's libraries the program file names - opens a file under
  %LOCALAPPDATA%\whiwhi\port-logs\ and makes it the process's standard error before the other libraries start.
  A library's C runtime takes its standard error once, at its own start, so the lines of the memory library's own
  code (the fault report among them) would still go nowhere: those places now write each line with one write to
  the handle asked for at that moment. vkd3d's own log file setting stays unset.
- **Read on the way, conclusion withdrawn.** The runtime interface this log called 'accessibility' is, by what the
  program does with it, a speaker: one object, made on first use, that lists voices, makes and closes a
  synthesizer, picks a voice, turns a text (or a marked-up text beginning with '<') into a sound stream, reads its
  size and data, closes it - ten functions, by shape the runtime's public speech synthesizer (names from memory of
  the public documentation: inference). The colours question ('try to enable HDR') has two callers; a refusal
  takes the same branch as 'no HDR'. I had sorted both as harmless. ExCorvus: "we cannot test it with a no" - a
  refused question is a missing thread, and a run with a missing thread proves nothing about it. Both stay
  unanswered, to be answered under their right names through what Windows has.
## 2026-11-29 night - the port runs twelve seconds: the save side is read, the stop is a depth format; and the lens (port start 21:25 by ExCorvus, measuring run 21:48, game test 21:52)

- THE PORT, started by ExCorvus herself at 21:25 (the installation's second copy, its own program file, the weave's
  libraries beside it; the weave's log file of this start has 1,141 lines from every library): the program's own
  crash note says game state "Game Running", frame 6, twelve seconds (its start of 21:02 said "Game Init", frame
  0). 512 pictures were presented. The user-interface fault image+0x161b994 did not come in these twelve seconds.
- New on the save side in that start: the box 'Player' is there, and the program reads it: it asks for the piece
  'Save Game Header' (not there; answered "not found") and then for a box 'SettingsProfileSettings' (not there).
- The stop: device slot 133 asks a texture 1024 x 1024, one level, format 118, marked depth target; the Direct3D
  layer (vkd3d) says "Invalid format 118"; the program then stops itself at image+0x131a2ad on a job thread.
  Public names (Microsoft's DirectXTex, MIT, DirectXTexP.h; the Windows SDK's dxgiformat.h): 53 R16_TYPELESS, 55
  D16_UNORM, 56 R16_UNORM; numbers only the Windows console has: 116 and 117 two 10-bit float colour formats, 118
  D16_UNORM_S8_UINT (16-bit depth with 8-bit stencil), 119 R16_UNORM_X8_TYPELESS (its depth part read as
  numbers), 120 X16_TYPELESS_G8_UINT (its stencil part). The PC's card (RX 9070 XT, vulkaninfo of 2026-11-28)
  lists FORMAT_D16_UNORM_S8_UINT among the formats it makes images of. So the format is missing only in the
  Direct3D layer's list of names, in a gap of the public numbering that layer calls invalid (116 to 129). Not
  answered yet.
- ExCorvus: "we need to analyze what these bastards really are" - the textures that are called one thing and act
  as another. A second reader read the program file for it (read only; from the file alone):
  - The shadow slots are one memory used three ways. Blocks of three sizes are made once at lighting start-up, and
    each is described three times on the same bytes (six faces, one large face, a stack of three), by the kind of
    light. The program's own size formula gives the shapes and the address steps the runs showed.
  - "Depth target" is honest: there is a depth view per face and the program draws depth into them. It reads them
    only as plain 16-bit numbers.
  - "Writable by compute" is a copy: every writable view is the "numbers" view of the depth part, and one compute
    job copies, per frame and for up to twenty lights, one block of a light into the light's other block. By that
    reading the program skips the job itself when its compute pass is missing (not measured).
  - Format 118 is read as 119 and 120 and written as 56 and 62 in the program's own code, which agrees with the
    public names. The 1024 x 1024 one is made at lighting start-up; three render functions read it and each puts
    a stand-in in its place when it is missing. Both textures of that format come from a shared pool that a
    one-time job builds later, which is why the stop is on a job thread.
  - Open, not measured: the program's own table says 16 bits per pixel for 118, and the weave answers that; the
    public library counts 24. What the size answer has to cover is not established.
  - In the same start the weave's log says "a dispatch asked with no pipeline state set - NOT DRAWN": the
    program's own compute shaders are not carried to the PC yet, so that copy would not happen today whatever the
    view is. The same hole seen from two sides.
- THE LENS. ExCorvus: "in a way, what this texture proof is only a decoder- i think it reveals what these idiots
  lie about". The texture proof's helper now also shows, in a measuring run with WHIWHI_TEXTURE_PROOF set, every
  texture the weave answers as a picture, with its numbers in a file (weave/tools/texture_proof.cpp, a second
  message kind; weave/d3d12_xs.cpp `lens`): archive textures after the rearranging by AMD's rule, textures the
  program made itself and the weave handed on as they lie, textures the program writes in its own memory (looked
  at again when their bytes change), and the bytes at the address the program chose for a texture the card
  holds. A copy is taken only after the PC texture was made, by one sending thread, with limits; no program
  thread waits for the helper; Windows is asked before every read of the program's memory. The plan was read by
  a second reader before it was built. The game test never switches it on.
- Measuring run 21:48 with the lens: 336 pictures. 240 archive textures after rearranging (2 all zero, 5 of one
  value); 74 made by the program itself (28 all zero, 1 of one value, 45 with content); the two large one-channel
  textures the program writes in its own memory (2048 and 1024 square) all zero, as before; 20 "bytes at the
  address of a texture the card holds". ExCorvus, looking over the window as a whole: "i didn't check them
  individually but there were clear traces of everything". No tile was judged one by one.
- An expectation of ours that was wrong: for a texture the card holds, we expected no bytes at the address the
  program chose. For most of them that address is committed memory of the program's own pool, readable, and all
  zero at the look (the screen-sized ones, the 1280 x 720 ones, the 128 x 72 ones); a few have no bytes there.
  So these drawing targets exist twice: the program's own memory, zero, and the PC texture the card draws into,
  which the lens does not see. Whether the program ever reads or writes those bytes itself is not known.
- A mistake of the work, written down: a try of the lens's helper with four hand-made pictures flashed up on
  ExCorvus's screen and looked like a result of the program to her. A test window on her screen is announced
  beforehand or kept hidden.
- Game test 21:52 (two starts, lens off): both pass; the plain run reaches the user-interface fault
  image+0x161b994 at about 12 s, the measuring run at about 35 s; no device lost.

## 2026-11-29 night - format 118 gets its name in the fork; the program's own compute shaders; a watched run is started by the player's own hand (game test 22:26 / 22:27)

- **The flow, written and read by a second reader before anything was built.** The program asks a depth texture
  in format 118 (16-bit depth with 8-bit stencil; 119 is its depth part read as numbers, 120 its stencil part).
  The PC's card makes that format (D16_UNORM_S8_UINT in its own list). Only the Direct3D layer in between had no
  word: vkd3d's check of format numbers accepts 0 to 115 and 130 to 191, and the Windows console's 116 to 120 fall
  into the gap. So the fork is taught the three numbers; nothing is converted; a card without the format is
  refused, with no stand-in.
- **What the second reader corrected** (read only, against the fork's source): all three rows need two planes,
  or the views 119 and 120 fail on a texture that is not marked as a depth target; the names belong into the
  fork's private header, not the public one; vkd3d picks the part a read view shows from the texture's format and
  the view's plane number, not from the view's format; the fork's list of compatible formats decides nothing here
  and is left alone; the list of depth formats asked for their copy features is decided by what the driver says.
  Not measured: the program's read-view step has two ways out (device slot 18 and device slot 70); through which
  the views of a format 118 texture come will show in the port's log.
- **Built in the vkd3d fork** (four commits on its branch, e46c32a4, 53526d8c, ba07c84f, 76457a35): names for
  118, 119 and 120; the three numbers pass the check; three rows in the depth format table (made as
  D16_UNORM_S8_UINT, aspects depth and stencil / depth / stencil, two planes, footprints of 2 and 1 bytes); the
  format added to the list asked for copy features; one line in the fork's README. No change in the weave.
- **A hand-made probe** (nothing of the program; rule 11: it shows that the word is known, not that the weave
  works with the program). The driver gives D16_UNORM_S8_UINT exactly the features of the 32-bit depth with
  stencil. Through the fork: 118, 119 and 120 are answered, 116, 117 and 121 still refused; a 1024 x 1024 texture
  of format 118 is made with and without the depth-target mark; a depth view, a read view of each part, and a
  pipeline with depth format 118 are made; cleared to (1.0, 0x5a), one triangle drawn at depth 0.5, both parts
  read back: depth 0x8000 everywhere, stencil 0x5a everywhere. The device was not lost.
- **Game test 22:26 / 22:27, both runs PASS** on the build with the fork's new library. Its runs end at the
  user-interface fault as before and do not reach the format 118 texture (no line about it, no texture refused,
  no device lost); only the port reaches it. The plain run took about 59 s to the fault instead of about 12, with
  one long loading scope: most likely vkd3d's pipeline cache made again for the changed library. Not measured.
- **The program's own compute shaders, looked up after ExCorvus's objection** ("but we solved the shaders too, we
  have also fixed stuff into dxil-spirv"; "basically we created copysign and return functions refusing LLVM, which
  was taken upstream, and you forgot to use it"). Both hold, and there are two kinds. The builder library's own PC
  compute shaders go through the dxil-spirv fork with those fixes: 53 pipelines made in tonight's test. The
  program's own compute shaders are containers holding the Windows console chip's finished code, with no LLVM
  code in them, so those fixes cannot act on them: about 2,700 are asked and none is made. The plan for them
  (entry of 2026-11-28, "plan (not a finding)": handed on unchanged, read in the dxil-spirv fork) was agreed and
  never built. docs/SEQUENCE.md said "which the weave translates; most are made" for both kinds: corrected.
- **The front.** ExCorvus: "it's not coming to the front by itself anymore, did you erase that fix?" and "we fixed
  it coming to the front by finding out a lot of the parts of the start are just hidden as a player". Looked up in
  our own notes of this afternoon: that fix was never a line of code. A start by the player's own hand is what
  Windows lets come to the front; a run started by the agent from its background shell stays behind. Tonight's
  game test was started by the agent again, and the question was answered as if it were new. Written down as a
  rule of how runs are started: a run that is watched is started by the player.
- **Not done:** the format 118 texture has not been asked for with the fork's new library by the program yet
  (the port's next start shows it). The 16 bits per pixel the program's own table gives for 118, against the 24
  the two parts take together, is an open point for the textures laid in the program's own pool; a texture the
  card holds has memory of its own.

## 2026-11-29 night - the port's next stop, the registration tried and undone, and the network part (port starts 22:44 and 22:56 by ExCorvus, game test 23:38 / 23:38 started by her hand)

- **The port's start at 22:44** (the program file double-clicked in the installation that holds the weave's
  libraries; the fork with formats 118 to 120 in it). The format 118 stop is gone: no format refused, no texture
  refused, the breakpoint image+0x131a2ad not reached, no device lost. The program's own crash note says "Game
  Running", frame 44 (the start before: frame 6). ExCorvus's eyes: "black picture. unchanged." New stop, 13.8 s, on
  the window thread: an access fault at image+0x13360a3 (two floating-point ones used as an address). The weave's
  line right before it: Map asked for a texture the program placed (256 x 1, format 2: four 32-bit floats a
  pixel), "its pixels are not in memory the image can read; refused". Why the weave's row-texture path did not
  take this one: not read yet. Also seen, not followed: three 3840 x 2160 one-channel textures in rows for which
  the driver did not take over the program's memory (0x8007000e), made as PC textures of their own instead.
- ExCorvus: "if the crashnotes are saying so and so much frames, but they aren't actually in the picture, how the
  hell is it supposed to CONTINUE WITH THE PICTURECHECK". What the record has for it: the program's drawing targets
  are held twice (its own memory, which stays zero, and the PC texture the card draws into: the lens run of 21:48),
  and the two refusals above are of the same kind. Open.
- **The installation registered with Windows, and undone.** ExCorvus: "you put in the shellcode but ignore the
  game around it" (the installation describes itself in plain files: identity, the package's list of parts, the
  manifest; the weave reads one number of them). The agent answered that with more weave code; she: "again"; that
  proposal was withdrawn. Her word then: "register it". Windows refuses an unsigned loose package without its
  Developer Mode (0x80073CFF: left standing); she switched it on herself. Then Windows took the port folder's own
  manifest without a change: a Start menu entry of its own, status Ok, and it did not ask for the title's own
  operating system package the manifest names. Her start from there (22:56): Windows ran the program inside an
  app container. Measured in that start's log: the weave was applied as before (66 import entries); the program's
  data went into the package's own folder; the T: drive was not readable for it (so no "Player" box); Windows did
  not take the statement about the screen's own pixels; Windows' runtime refused the same three interfaces as
  before (package, display mode, speech: 0x8924010d), so being registered did not change that; the same stop at
  image+0x13360a3. Something asked her to sign in online; what it was is not in any log (the agent's reading, not
  measured: Windows' own Xbox part, whose runtime is awake inside the process, now with a registered title and
  her account to hold on to). ExCorvus: "that smells like our runtime is missing"; "yes undo it". Undone: the
  package is gone, the port's files are untouched.
- **The network part.** ExCorvus: "we need to be precise. it only a singular thing here. we don't need to
  completely rework the runtime, only add some stuff to it"; "i specifically said the weave needs to answer 'yes i
  am logged in' at every step. saying it's offline is a no". Looked up in the 22:44 log: every question about the
  user is answered yes; the one "no" on that strand is the request for the program's network part (its own name:
  XNetworking), which the weave refused itself ("no such thing") since the first days.
  - Measured without the program (a hidden test of its own, nothing of the game): Windows' runtime gives that
    part. Its methods are named by Windows' own texts inside them (docs/console-libs/xgameruntime.md 3.17). "What
    is my connection" is answered at once: internet access, not metered, a cable, ready; the local port 3074. No
    new connection by any process while it answered.
  - Read in the program file: what it does with that answer, among it a wait without a time limit when the answer
    is "not ready", one caller of which is its own function around WSAStartup. (Same section 3.17.) ExCorvus had
    said before: "the original boot doesn't start when we expect it to ... it gets triggered by the runtime"; this
    wait has that shape; it is not claimed to be that place.
  - Flow, read by a second reader before building (changes taken: one object for the whole run, because the
    program asks for the part again for every single question; all questions about a server stay with the weave;
    Windows' answers are written into the log in the real start too).
  - Built (weave/xgameruntime.cpp, `network`): one object at Windows' method places, Windows' object behind it. The
    connection, its change notice and the local port are handed to Windows unchanged, both ways. Questions about a
    server are kept by the weave and finished, on the program's own block through Windows' base object, as a
    request that could not connect (0x80072EFD: the weave's own choice). Sending is closed as before.
  - One of the weave's own tests failed after the change: it still checked the old decision (the pair refused). It
    now checks the new one.
  - **Result (game test 23:38, both runs PASS; the same in both):** inside the program's process Windows' runtime
    does NOT hand out its object for the network part: 0x8924010d, the code it gives there for the package, the
    display mode and the speech interfaces. The program is told the same. So the "no" stands, now as Windows' own
    and no longer as the weave's. The program asks for the part more than 2,000 times in the measuring run. Nothing
    else changed: the usual user-interface fault at image+0x161b994 (12.6 s in the plain run), no device lost.
  - What this adds to the record: it is the fifth interface Windows' runtime refuses inside the program's process
    and hands to a small test program (package, display mode, speech, permanent local storage, network). The test
    program and the program differ in how they start the runtime and in what process they are; which of the
    differences decides is still not measured ("What 0x8924010d means was not found", 2026-11-27).
- Both runs of this game test were started by ExCorvus's own hand through a start file (the weave's log cannot
  say what came to the front; that is hers to say).

## 2026-11-30 - the start's packaged word: Windows' runtime gives four parts in the program's process (game test 00:04 / 00:05, started by ExCorvus's hand)

- **What decides it** (measured without the program: a test program on the PC that wakes Windows' runtime in one
  way per process and asks it only for its parts, calling none of their methods; nothing of the game). The
  program's start passes the flag word 0xa to `InitializeApiImplEx2`: 0x2, and 0x8, the bit its load step sets
  when it decided that the process is a packaged app (docs/console-libs/xgameruntime.md section 5). Woken with
  0xa, Windows' runtime refuses every part that hangs on a package: package, display mode, speech, permanent local
  storage and network (0x8924010d). Woken with 0x2, as an ordinary PC program, it gives package, display mode,
  speech and network, and refuses permanent local storage (0x80004005). For Windows the process is no package (the
  registration of 2026-11-29 22:56 was undone). This answers the open question of the entry before ("which of the
  differences decides").
- ExCorvus's word before it was built: "yes, build it please".
- **Built** (weave/xgameruntime.cpp, `InitializeApiImplEx2`): the weave keeps the program's bit 0x8 and wakes
  Windows' runtime with the rest of the word: the weave's choice (OWN). `WHIWHI_START_AS_PACKAGED=1` hands the
  word on as given. Each part Windows gives is logged under its own name, with its own count. Read by a second
  reader before the game test ("go with changes"; all taken: the per-part log, corrected comments, the header of
  weave/xgameruntime.h). Checked through the weave's new library with the same test program: the word 0xa wakes
  Windows with 0x2, the four parts are given, permanent local storage is refused with 0x80004005; with the switch,
  all five are refused with 0x8924010d as before.
- **Result (game test 00:04 / 00:05, both PASS on this build, both runs started by ExCorvus's own hand; the same
  in both runs):** the start line "the image's flag word is 0xa ... woken with 0x2"; Windows' runtime answered
  0x00000000. The package part was given at each of its three asks, the display mode part at four, the speech part
  at two; the network part was given, and Windows answered "what is my connection": internet (first number 3,
  then 1 and 6), the byte read as "ready" set. No question about a server was asked. The weave still refused the
  program's own network calls: getaddrinfo and HCInitialize in both runs, socket in the second. No import was
  missing. The same user-interface fault at image+0x161b994 (12.8 s in the plain run, 26.9 s in the measuring
  run). What Windows answers inside the parts is not logged; only the connection is.
- ExCorvus, asked whether anything looked different on her screen during the two starts: "no nothing looked
  different".
- Not run with this yet: the port (the program file started by Windows itself).

## 2026-11-30 - the shader store in both ways of starting (port start 01:06 by ExCorvus; game tests 01:04 and 01:31, started by her hand)

- **The port's start at 01:06** (the program file double-clicked; the build of the start's packaged word): the
  start line as in the game test (flag word 0xa, Windows woken with 0x2); the package part given at its three asks,
  the display mode part at four, the speech part at two; the connection "internet, ready". The same stop as at
  22:44: the weave's graphics library refused Map for a texture the program placed (256 x 1, format 2), and right
  after it came the access fault at image+0x13360a3 on the window thread; the program's crash note: "Game Running",
  13 s, frame 39. Just before it ExCorvus had started the game test (01:04, both PASS, the same user-interface fault
  as before).
- ExCorvus: "i started it, and it feels like progressing backwards again, i started it with the script first and
  then the exe. the script worked better than the one in the install"; "did you write the fixes into the script
  instead of the code again?"
- **What the two ways do differently** (read in weave/tools/boot_image.cpp, weave/own_process.cpp,
  weave/xmem_start.cpp). The scripts only set where a run's records go and the measuring switch. The boot tool gives
  the program the same answers as the port (the package drive, the storage folder, the screen's own pixels, thread
  storage through its own loader), measures (fault report, call ledger, watchdog read-out, time limit, end reports)
  and changes the breakpoint stubs in its own copy (rule 4). One piece of the program's own road lay only in the
  boot tool: the shader store, loaded by the boot tool's call before the entry thread. The program file started by
  Windows itself never loaded it. Counted by a second reader in the store file (record headers only): 8,509 records
  of 1,944 different shaders; the port's start of 01:06 added exactly 1,944 records, none of them new, so it wrote
  every shader again on its own clock. The boot runs of 01:04 wrote none. ExCorvus: "the shaders draw the first
  frame...". Whether the port's Map refusal and its stop depend on the missing store is not measured.
- Also found and left for later (ExCorvus decides): the boot tool's manifest tells Windows that the process is made
  for Windows 10 and 11; the program file started by itself says only that it counts in the screen's own pixels.
- **Built** (the flow read by a second reader before building, "go with changes", all taken; ExCorvus: "build
  it"): the graphics library loads its store when it starts (weave/d3d12_xs.cpp, DllMain). Windows' loader starts
  it before the program's entry point in the port, the boot tool's loader while it connects the program's imports.
  A failed load never stops the start, and the store's two locks are let go of on every way out. The boot tool's
  call and the library's export for it are gone: one road (a second load would have put every record into memory
  twice).
- **Result (game test 01:31, both PASS on this build, started by ExCorvus's hand):** in both runs the line
  "[shader store] loaded 8509 written shaders (4205 of them refusals ...) in 0.02 s, before the program starts"
  stands before the boot tool's "entry thread resumed"; the store file did not grow; the same user-interface fault
  at image+0x161b994 (13.9 s plain, 32.6 s measuring). The weave's own tests (27) passed; the one that loads the
  graphics library now reads the store as well.
- Not run with this yet: the port.
## 2026-11-30 - docs/exe-map deleted: the wrong place (ExCorvus's decision)

- ExCorvus: "delete it CREATE AND EMPTY EXE MAP AND WRITE RESTRICT IT"; "deny write, deny read when you look at this
  ... folder all you should find is that it is the wrong place"; "we have recompiled and mapped the entire original exe
  2x now and it's not meant to be the playground for you to 'correct' things into".
- The seven old pages were deleted. The folder holds one file, `THIS-IS-THE-WRONG-PLACE`. On the PC it is closed: its
  owner is the Administrators group, and everyone is denied reading the file, and writing, adding, deleting, renaming
  and changing the lock; only a process she confirms through a Windows prompt can open it again. Listing is allowed,
  so its one name is what anyone finds. Checked without elevation: listing shows the name; reading, writing, renaming
  and changing the lock are refused; git status is clean.
- The pages, scripts and notes outside this diary that pointed there were changed: AGENTS.md (rules 6 and 13, where
  things are), README.md, ATTRIBUTION.md, NOTICE.md, docs/INDEX.md, docs/SEQUENCE.md, docs/BUILD-AND-RUN.md,
  docs/EARLY-HISTORY.md, docs/RENDERING-PIPELINE.md, docs/SHADER-TRANSLATOR.md, docs/console-libs/acp-xapu.md and
  xcrdapi-dstorage.md, measure/README.md and five measure scripts (their text only, not their checks). One claim in
  docs/INDEX.md that rested only on an old page (device slot 55) is marked "not yet read again from the executable".
  The comments in weave/ and scripts/game_test.ps1 follow with the next tested build. Older entries of this diary
  still name the old pages: they are history, not a place to look.

## 2026-11-30 - the program's own root signatures in the port: the weave knew the program only when the boot tool placed it (game test 03:33 / 03:33, PASS, measured)

- Every port start that left a log (2026-11-29 21:25 and 22:44, 2026-11-30 01:06 and 01:35, all by ExCorvus's hand)
  made not one of the program's pipelines from streams: "device slot 86 #32768 ... the stream's root signature was not
  created by the program's own code; 0 made, 32768 not so far". The start of 01:35 had the shader store loaded before
  the program started (8,509 records), so the store is not the cause. The boot tool's runs of the same build (game test
  01:31) made the program's four root signatures with their parameters as register spaces and 49,560 pipelines. Both
  ways ask for these pipelines from the same place in the program (image+0x2479a8d); Windows placed the port's image at
  another address.
- Why (read in weave/d3d12_xs.cpp): device slot 16 took a root signature as the program's when the call returned to a
  place in no loaded module ("the image, placed by the weave"). That is true only when the boot tool places the image
  itself. In the port Windows loads the program as the process's own module, so every root signature of the program was
  made as a library's, without the layout the weave keeps for it, and every stream naming one was refused. The same
  empty layout also changed the sampler heap's table on the lists and the first way's roots in the port.
- Changed, at the source (how the weave knows the program): the graphics library notes the program's image when the
  program asks for its device (the allocation that holds the caller, its size from the image's header; once, a second
  request changes nothing), and slot 16 asks whether the call returns into that image. One line names the image's
  range, the caller's place in it and the file Windows knows there. A second reader checked the plan against the code
  and the logs first.
- Game test 03:33 (boot tool, both starts): "the program's image: 0x140000000 to 0x14b06d000 (184995840 bytes); the
  device was asked from image+0x24785bc; the file Windows knows there: none"; the four root signatures made as before;
  49,560 made and 4,096 not in both runs; the same key moments as 01:31 (the fault image+0x161b994 at about 14 s in the
  plain run). The measuring run still has the few pipelines refused for this reason that were seen on 2026-11-29 and
  not read.
- Not seen yet: the port way. It needs a port start.
- Also in this build: the comments in weave/ and scripts/game_test.ps1 no longer point to docs/exe-map (the wrong
  place); the game test compares a run only with docs/console-libs.
- The game test starts the program hidden unless it is given -Show; this one was started by the agent without it, so
  ExCorvus saw only a black window that did not come to the front, and no Radeon logo. Whether the logo is there in this
  build can only be told by her eyes, in a start by her hand.
- Open, ExCorvus's decision: whether the range is taken only when the image carries the program's own mark
  (__XMemAllocationHooks__, the mark the memory library already uses to know the program).

## 2026-11-30 - a texture the program places lies in its memory whatever its plain format; GetDesc keeps a texture's width (game test 03:53 / 03:53, PASS, measured)

- Port start 01:35: the run fell right after the weave refused Map for a texture the program had placed (256 x 1,
  format 2 = four 32-bit floats a pixel, no drawing marks; port log line 1117), with the fault image+0x13360a3 on the
  same thread (line 1118). The link between the two is not shown. The boot tool's runs never ask for this Map.
- Why it was refused (read in weave/d3d12_xs.cpp): a placed texture lies in the program's memory only when the weave's
  table knows its bytes per pixel, and that table knew only formats of one, two and four bytes. Format 2 got 0, so the
  texture became a PC texture of its own without a word in the log, and Map then refused it.
- Changed, at the placement: the bytes per pixel come from the texture layout library's own table, the one that told
  the program its rows, so the two cannot differ. 0 for block formats, depth formats and the numbers from 116 on; held
  back for now, the 12-byte formats (5 to 8), which the driver has not been asked to take in rows. When a placed
  texture does not lie in the program's memory, the placement says why, once for each reason and format.
- GetDesc (resource slot 10), read in the program at its call (image+0x501f80e, in fn 0x501f530): the program takes
  the answer as the texture's description for a view of it (device slot 70, through fn 0x4ecc800), and changes only
  the format and two flag bits. The weave told every resource over the program's memory its byte count as its width.
  That is right for a buffer; for a texture in rows it was a wrong width (the 2048 x 2048 video layer: 4,194,304). Now
  only a buffer is told its byte count. A second reader checked the plan against the code and the logs first.
- Game test 03:53 (both starts, the program's window shown): PASS. The same textures lie in the program's memory as
  before (the two video layers and three small tables); every other placed texture now says why it does not (most are
  drawn into; the others have levels, slices, several samples, or a third dimension). The 256 x 1 texture is not asked
  for in the boot tool's runs: whether Map now succeeds, and what the program does after it, needs a port start.
- Same step, not changed: in the port start of 01:35 the driver refused three 3840 x 2160 one-channel textures in rows
  (0x8007000e, lines 1107-1112), seen on 2026-11-29 night and not followed. Why: not read.
- Read in the port log, not changed yet: a view by address (device slot 70) of a texture the weave made as a PC texture
  of its own (one that is drawn into) copies the program's memory at that address into yet another PC texture, and
  that memory is empty (line 571: the 1280 x 720 texture placed at line 567, "all zero now"). GetDesc also tells such a
  texture the PC layout 0 instead of the program's 0x102 (line 568), and that answer comes back as the view's
  description. On the Windows console that view reads the texture the picture was drawn into.

## 2026-11-30 - the port start of 03:59 with both fixes: it runs on for minutes; on the screen nothing of the program yet (by ExCorvus's hand, measured)

- Started by ExCorvus's hand at 03:59 from C:\whiwhi-alpha\game, with the libraries of commit b5a82e8.
- The program's image: "0x7ff61dc50000 to 0x7ff628cbd000 (184995840 bytes); the device was asked from
  image+0x24785bc; the file Windows knows there: game_scarlett_master.exe". The program's four root signatures were
  made with their parameters as register spaces, and its pipelines from streams were made: the last count "49568 made,
  8192 not" (every earlier port start: 0 made).
- The 256 x 1 texture of the earlier stop "lies in the program's memory, in rows of 4096 bytes"; no Map was refused,
  and the program did not fall: no access fault, no crash note on T:. The driver still refused three 3840 x 2160
  one-channel textures in rows (0x8007000e), as before.
- The window was in front over its whole screen (pictures 1 to 16 checked by the weave's look). 13,304 pictures were
  presented in all. ExCorvus closed the window after a few minutes; the process went on presenting with no window
  ("the window is still hidden", status 0x087a0001) until the agent ended it at 04:04, as she had stopped the run.
- Her eyes: "it loads and the watchdog doesn't hang it anymore, but there is no actual video"; "no game, no first
  frame with the A button, nothing".

## 2026-11-30 - a view by address names the texture the program placed there (game test 04:38 / 04:38, PASS)

- What was measured before: the program places a texture at an address of its own (device slot 133) and later asks
  for a view of it by that address (device slot 70). For a texture it draws into, the weave had made a PC texture of
  its own, and the view copied the program's memory at that address, which nothing had written: port start 01:35
  lines 567-571, the 1280 x 720 texture of format 42 viewed in format 67, "all zero now". At 512 views asked, both
  port starts counted 108 views of textures the program made itself, 52 of them all zero (a second reader's count,
  night/CHECK-3).
- Built (weave/d3d12_xs.cpp): the graphics library keeps every texture the program placed, by its address (both
  kinds: a PC texture of its own, and a texture that lies in the program's memory in rows); the entry leaves the list
  when the texture goes. A view by address of such an address (not behind a page record) is made of that very
  texture, with the program's own view description, written where the program named; nothing is copied. Which
  format the view may name follows how the PC library makes the texture: one not drawn into as a target is made with
  every format of its size allowed (the vkd3d fork, resource.c 787-838), so any plain format of that size; one drawn
  into as a target only its own family; a depth texture only its read formats. Anything else is refused by name and
  counted. An address behind a page record is answered from the page record as before (counted if a placed texture
  lies there too: none in either run).
- Game test 04:38 (run-20261130-043817 / -043841) PASS on build F39A5EB69684FD0D51782D47E464B3BA5D5529E7DCCF1FC6BBDE59BF90062B19.
  Plain run: 8 views named the placed texture (six kinds: 1280 x 720, 2048 x 512, 2304 x 576, 1280 x 320 and
  768 x 192 of format 42 viewed as 67; 128 x 72 of seven levels, format 41), none refused. Measuring run: 43 named
  (14 kinds), 6 refused: "a view of format 67 on a texture drawn into as a target (read only in its own family) of
  format 42". Of the views of textures the program fills itself, 6 were all zero when asked (at 256 views). Both runs
  end at the same fault, image+0x161b994.
- Not to be expected from this step alone: a picture. The 1280 x 720 texture is placed writable, in the writable
  layout, so a shader writes it; in the port start of 03:59 the dispatches asked "with no pipeline state set - NOT
  DRAWN" passed 8,192, and the program's own compute shaders are not made (docs/SEQUENCE.md beat 3). The view now
  shows the right texture; what is pushed into it is the next strand.
- Open: a texture drawn into as a target and viewed in another family (format 42 as 67) needs the castable formats of
  the public creation call; the weave passes none.
## 2026-11-30 - three night runs: vkd3d took the program's memory over, the user-interface stop follows the end of the loading, the refused 4K textures will say what memory they are (game test 05:02 / 05:03, PASS)

- Read in the fork (libs/vkd3d/memory.c, vkd3d_import_host_memory): where the weave opens the program's memory as a
  heap (the page pool of device slot 74, each span of device slot 133), vkd3d falls back to memory of its own when the
  driver does not take the memory over, and says so only at its warning level, which is not printed by default. One
  plain run with that level on (04:55): no fallback. The page pool (6,236 MiB, more than the driver's largest single
  allocation of 2 GiB, which vkd3d warned about) and the 182,452,224-byte buffer were taken over. Nothing changed.
- Two plain runs started by scripts/run_program.ps1 alone (04:55, 04:57): alive after 60 s, still inside "I am
  loading". A third of 300 s (05:00): the loading ran from 7.7 s to 92.9 s (and once more 94.3-95.1 s), and at
  98.7 s the program stopped at image+0x161b994. The game tests' runs stop there a few seconds after their much
  shorter loading too (for example loading ended at 25.1 s, stop at 26.9 s). So in the boot runs looked at, the stop
  at the user interface follows the end of the loading; how long the loading takes varies from 3 s to 85 s, and why
  is not measured. The port start of 03:59 ran for minutes without that stop; whether its loading had ended is not
  known.
- The three 3840 x 2160 textures of format 61 that the PC device refused in the port start of 03:59 (0x8007000e)
  are not reached in boot runs. weave/d3d12_xs.cpp now adds a line to that refusal: what Windows answers for the
  memory (state, type, protection, the size of the piece, whether the texture goes on past it) and which region of
  the memory library holds the address, with the program's own words for it. Only read; nothing else changed.
- Game test 05:02 / 05:03: PASS on build 9BF869B6116C6891AD0FBDDADAB06DA31AB14A05A4A550EF8D57200A309B1F54; both
  runs end at image+0x161b994 (the plain one after 19 s, the measuring one after 54 s).
## 2026-11-30 - a texture in rows: how long a row may be is the driver's answer, no longer a rule of the weave's own (game test 05:30 / 05:31, PASS)

- Port start 03:59 (by ExCorvus's hand): next to the three 3840 x 2160 one-channel textures the driver refused at the
  import (0x8007000e), a 1920 x 1080 one-channel texture (format 61, flags 0, 8 MiB after one of them) was refused by the
  weave itself before the driver was asked: "its rows are not a multiple of 256 bytes" (rows of 1920 bytes). The rule came
  with the first version of the path (2026-11-28, the way through a heap that vkd3d refused). The fork's way
  (vkd3d_xbox_texture_on_memory) asks the driver how it lays out the rows (vkGetImageSubresourceLayout) and goes on only
  when they are the program's rows, from offset 0. Because reasons are written once per reason and format, more format-61
  textures may have been refused there without a line.
- AMD's public address library for this GPU generation (gfx12addrlib.cpp, the source of the weave's whiwhi_addr.dll): the
  rendering pitch of a linear image is aligned to 128 bytes; the slice size is counted as if it were aligned to 256. That is
  AMD's library, not a measurement of the driver on this PC; rows seen passing so far were all multiples of 256.
- weave/d3d12_xs.cpp texture_in_program_memory: the 256-byte rule is gone, and the comment no longer describes the old way.
  vkd3d-xbox (libs/vkd3d/resource.c, memory.c; fork commits 2927b1f9, 73007e6d): every refusal of a texture on memory (its
  shape, its format, the driver refusing the image, the driver laying the rows differently, with its numbers) is written at
  vkd3d's normal level (ERR, as its refusal to take memory over already was), and the two that were silent at every level
  now say so too (the driver not binding the memory to the image; the image not made a resource).
- Game test 05:30 / 05:31 PASS: no texture of the boot runs met the old rule; the same five textures lie in the program's
  memory as before; no new vkd3d-xbox line; the same stop at image+0x161b994 (59.9 s plain, 38.9 s measuring).
- What a port start will show for such a texture: "lies in the program's memory, in rows of 1920 bytes" - then that row
  length is the driver's own answer too, since the fork goes on only when the driver's rows are the program's, and Map gives
  the address - or a refusal with the driver's numbers. It lies between the textures the driver refused at the import, so
  the same import refusal is the likely answer (INFERENCE). Not measured: whether the program took its rows from the layout
  library for that texture, or a decoder writes rows of its own. The fork takes over whole 4 KiB pages (for this texture
  3,072 bytes past its last row, before the next texture); the 64 x 150 table already lies in the program's memory that way.
## 2026-11-30 - when the driver will not take over the program's memory, the fork writes the driver's own answer; two small pieces were two memories without a word (game test 05:54 / 05:55, PASS)

- Until now the fork turned every refused take-over of the program's memory into "out of memory" (0x8007000e):
  vkd3d tries each memory type the driver offers, writes the driver's own result only as a warning, which is not
  printed at the normal level, and returns "out of memory" for any refusal (E:\vkd3d-fork\libs\vkd3d\memory.c,
  vkd3d_try_allocate_device_memory). And when the memory of a heap over the program's memory is refused, vkd3d takes
  memory of its own for the graphics side, again with a warning only: the program then writes into its memory and
  the graphics side reads the other one.
- vkd3d-xbox d5ecb017 (memory.c, one file): a refused take-over of host memory is said at the normal level, once for
  each memory type the driver refused ("the driver refused memory type M for host memory P (N bytes): vr R"; a later
  type can still take it). The two "did not take over memory" lines (a texture in rows, a descriptor heap's memory)
  also give the size the object needs and the three memory-type masks as numbers (the object's, the memory's, both).
  vkd3d's own fallback is said too ("... was not taken over ...; memory of vkd3d's own is used for the GPU side
  instead, so the given memory and the GPU's memory are two"). Nothing else changed: no answer, no fallback, no retry.
- Game test 05:54 / 05:55 (run-20261130-055405 / -055515, shown on the screen) PASS on build
  300E95398CCFA59DAF28A67795C0944363E4B26610DDDCDEEDD5C92176C701E3.
  - Plain run: no such line. Loading 5.7-52.2 s and 52.2-55.4 s, the fault at image+0x161b994 at 58.8 s.
  - Measuring run: the fault at image+0x161b994 at 39.5 s; the program's other threads go on. At about 45 s, on
    thread 0x1234 (vkd3d's number for it; which thread of the program that is, is not known), two pieces of the
    program's memory, 65,536 bytes at 0x1f78c420000 and 131,072 bytes at
    0x1f78c430000, were each refused by the driver for memory types 3 and 7 with -1000072003
    (VK_ERROR_INVALID_EXTERNAL_HANDLE in the public Vulkan header), and vkd3d gave them memory of its own: two
    memories. They were opened through the weave's span_heap (weave/d3d12_xs.cpp, a buffer the program places at
    device slot 133, a buffer view at slot 70, or an address the program names), which prints nothing about it.
    Which of these it was, and what memory it is, is not measured. Until this run nothing said it.
- The driver's result is its word, not the cause.
- Only the port start reaches the three 3840 x 2160 textures; their refusal now also gives the driver's word.
## 2026-11-30 - what Windows says about memory the driver refused: the two small pieces are reserved memory with nothing behind it (game test 06:17 / 06:18, PASS)

- vkd3d fork 2f0934f2 (libs/vkd3d/memory.c, vkd3d_xbox_log_host_memory_pieces): after the driver refused to take
  over the program's memory (vkd3d's own memory instead for a span, the descriptor heap's memory, a texture in rows),
  one line says what Windows (VirtualQuery) reports for the pages of that range, piece by piece: how many pieces
  (counted up to 4,096), and for the first four and the last their start, length, state, type, protection, and the
  allocation they belong to with its protection, as raw numbers. A measurement only: no answer changes. For free
  pages the allocation, its protection, the protection and the type mean nothing, for reserved pages the protection
  (public documentation of MEMORY_BASIC_INFORMATION); they are printed as Windows gives them. The line cannot show
  whether the driver had taken some of these pages over before. Plan WORK night FLOW-7, second reader CHECK-7 (GO
  WITH CHANGES, all taken).
- Game test 06:17 / 06:18 (run-20261130-061747 / -061858, started by the agent in a visible window, -Show): PASS on
  build 6C6BBCDA9672E3BC6A2784C823FC50151077B7FA8C21B194055153BE3591CE7C.
  - Plain run: no such line. Loading until 53.1 s and 53.2-56.1 s, the fault at image+0x161b994 at 60.0-60.5 s.
  - Measuring run: loading until 33.7 s, the fault at image+0x161b994 at about 35 s. Between 40.1 s and 41.3 s, on
    thread 0x9bb8 (vkd3d's number for it), the same two sizes as at 05:55, side by side again: 131,072 bytes at
    0x14521b70000 and 65,536 bytes at 0x14521b60000, each refused for memory types 3 and 7 with -1000072003, and
    vkd3d gave them memory of its own (two memories).
  - What Windows says about both: one piece each, state 0x2000 (reserved), type 0x20000, running on to
    0x146e1990000, in an allocation that starts at 0x140e1990000 with protection 0x1 (no access): 24 GiB from the
    allocation's start to the piece's end. There is no memory behind those addresses for the processor.
- Read with the record (2026-11-29 "the first textures"): the program looks at its pool of pages through a view for
  the graphics side only, several GiB, in which the processor never has memory; its page record says which pool
  page shows at each page of that view. INFERENCE: the two pieces are a buffer or a view the program placed in that
  view. The weave's span_heap asked vkd3d to take over the processor's range there, which has nothing behind it; the
  driver refused, and the graphics side got memory of vkd3d's own instead of the pool pages the record names. Which
  call placed them is not measured (span_heap prints nothing).
- Corrected with this entry: the entry of game test 05:54 / 05:55 and docs/SEQUENCE.md said "one of its worker
  threads" for vkd3d's thread 1234; that is vkd3d's number for a thread (0x1234), and which thread of the program it
  is was not measured.
## 2026-11-30 - the user-interface wall stands only in the test tool's way of starting (read from the recorded logs, no run)

- Read from the logs already recorded, nothing run for it. Every run of the test tool recorded since 2026-11-28 21:28 that comes
  as far as the program's question for its save container 'Player' falls at image+0x161b994: 88 runs, 77 of them just after
  that question and 11 just before it. Among them are the two measuring runs ExCorvus started by her own hand on 2026-11-29
  18:40 and her game test of 2026-11-30 00:04 / 00:05. None of the 88 reads the save before the fault.
- All five port starts (the installation started as itself, by her hand: 2026-11-29 21:25 and 22:44, 2026-11-30 01:06, 01:35
  and 03:59) ask the same question, then take the container, read it (no piece 'Save Game Header', 0x80830008), close it and
  ask for 'SettingsProfileSettings'. None of them has the fault at image+0x161b994. Three stopped later at image+0x13360a3
  (the refused Map of a small texture, answered since the game test of 03:53); the start of 03:59 ran on for minutes.
- So the wall does not depend on who starts the program but on the way it is started: with the test tool every time, started as
  itself not once. What in the test tool's way brings it is not known. Differences between the two ways found so far (not
  measured which matters): the test tool runs its own copy of the program with 79 stubs changed in memory (AGENTS.md rule 4),
  answers GetModuleHandle(NULL) with that copy, sets up the copy's thread-local storage and exception table itself, and has a
  manifest of its own.
- Consequence: what comes after this point (the save, the video's frame textures, all that followed in the port start of 03:59)
  is reached only in a port start; the game test cannot reach it.

## 2026-11-30 - who asks for the two small pieces: two buffer views of the program's, at addresses in its view for the graphics side only (game test 07:03 / 07:04, PASS)

- weave/d3d12_xs.cpp, measuring runs only: when span_heap is about to open a new part of the program's memory on
  the PC device, a line "[spans] a new part of the program's memory is opened on the PC device" gives the range, the
  thread (in hexadecimal, as vkd3d writes it), which of the program's calls asked (a note per thread, set at device
  slots 133, 70 and 17 and command list slot 48, with the address that call returns to; a walk of the thread's stack
  only when no such note is there), Windows' own words for the first page, and whether the program's page record
  names that page. Every part whose first page Windows does not call committed is written (up to 32), and the first
  8 others. Second reader: WORK note CHECK-9 (go with changes, all taken).
- Game test 07:03 / 07:04 (run-20261130-070350, run-20261130-070413), started in a visible window: PASS, build
  01A29D44A7DADC1E21DE506ED754169FD9765DDDA869CA645D66DF22CC7ECC03. Plain run: the user-interface fault at
  image+0x161b994 at 12.3-12.7 s. Measuring run: the same fault at 39.0 s.
- In the measuring run, between 43.2 s and 44.3 s of the process, on thread 0x827c: "118064 bytes at 0x24240000000
  (as a part from 0x24240000000, 131072 bytes) ... asked in device slot 70, which returns to image+0x4ecc821;
  Windows says of its first page: state 0x2000, type 0x20000, protect 0x0, allocation from 0000023DFFE20000; the
  page record names its first page: yes (pool page 14348)", and the same for 44048 bytes at 0x2423fff0000 (pool page
  14350). The fork's lines right after, on the same thread 827c: the driver refused memory types 3 and 7 with
  -1000072003 for each, vkd3d used memory of its own, Windows says reserved memory in one piece of the 24 GiB
  allocation. So the two pieces are two buffer views (device slot 70, block A type 1) that the program asks at
  addresses in its view for the graphics side only, where its page record says which pool pages show. The weave's
  view_buffer handed the empty reserved range to span_heap, which asked the driver to take it over.
- In the same code, a constant view (device slot 17) at such an address is refused with a word: "its constants lie
  in the view for the graphics side only (resolving that through the page record is not built)". The buffer views
  of slot 70 had no such check.
- The other parts opened in this run (8 written): the 182,452,224-byte buffer from device slot 133 (returns to
  image+0x1e86853), buffer views of slot 70 (all returning to image+0x4ecc821) and one placed buffer of slot 133
  (returns to image+0x6dd8b), all in memory Windows calls committed.
- Not measured: whether the second page of the 118,064-byte view follows the first in the pool; whether the
  program changes the pages of the view under these buffers later (in this run no page under a texture made from
  the record was taken away or shown anew, by the "[file textures] so far" line).

## 2026-11-30 - buffers named in the view for the graphics side only lie on the pool's own pages (game test 07:20 / 07:20, PASS)

- weave/d3d12_xs.cpp (record_road): before span_heap or view_buffer opens a part of the program's memory on the PC
  device, the weave asks the program's page record (kept from queue slot 31) whether it names the 64 KiB pages of
  that range. If it names none, the road is as before. If it names every page and the pool pages it names follow each
  other inside the page pool, the buffer is placed on the page pool's own heap at that pool place: one memory,
  nothing copied, nothing opened over the reserved range. If it names only some of the pages, or pool pages that do
  not follow each other, or the pool is not open on the PC device, or the range would run past the pool's end, the
  buffer is refused by name ("[page record] ... are not placed: <why> - no memory is opened for them"). view_buffer
  keeps such views by their pool place, so a view asked after a change of the record gets the pages the record then
  names. When the program later takes a page away from under such a buffer or shows another pool page there, the
  weave counts it and says so ("a page under a buffer placed through the record changed"); the PC buffer stays on
  the pool pages it was placed on (not followed). Constant views (device slot 17) in that view take the same road
  instead of the earlier refusal ("resolving that through the page record is not built"). Second reader: WORK note
  CHECK-10 (go with changes, all taken).
- Game test 07:20 / 07:20 (run-20261130-072000, run-20261130-072024), started in a visible window: PASS, build
  F2BD36D6CECCC65628A6C557C86B10623AC0338F53D71903B77B79821665B168. Plain run: the user-interface fault at
  image+0x161b994 at 12.9-13.2 s. Measuring run: the same fault at 34.5 s.
- In the measuring run only (the plain run fell at the fault before it got there), after the save questions (which
  in this run came after the fault): "[page record] 118064
  bytes at 0x1e15ea70000, in the view for the graphics side only, are the pool's own at 0x2250c150000 (pool page
  14348, 0 bytes into it): a PC buffer is placed there - one memory, nothing copied", and the same for 44048 bytes at
  0x1e15ea60000 (pool page 14350). The larger one covers two pages, so the record named pool page 14349 for its
  second page (not printed: the weave places a buffer only when the pages follow each other). In neither run a refusal of the
  driver, memory of vkd3d's own, or a part opened over the reserved range; no page under the two buffers changed.
- Not measured: what the program pushes into those buffers and when; whether a constant view or a placed buffer ever
  names that view (no run has shown one).

## 2026-11-30 - a review of the night's work: two mistakes fixed at their place, the record made exact (game test 07:48 / 07:48, PASS)

- A read-only reviewer went through the night's changes (weave bd0b268..2ace1f3, vkd3d fork 76457a35..2f0934f2) and the
  record against the logs (WORK notes REVIEW-NIGHT, CHECK-11). Two of the night's changes were wrong:
  - The page-record road of 07:20 walked every 64 KiB page of a range whose size comes from the program (64 bits at
    device slots 70 and 133), under the record's lock: a very large or wrapping size would have held the lock for
    ever, and the program's own page calls (queue slot 31) with it. Now the weave keeps the lowest and highest view
    page the record has ever named and walks only where a range overlaps them, stopping once a named and an unnamed
    page are both seen (the answer is then "only some" whatever the rest holds); the end page and the pool-end check
    cannot wrap. The answer for every range is the same as before.
  - A view by address of a placed texture not drawn into as a target was let through in any plain format of its size.
    That is how the PC library makes its own textures; a texture in rows on the program's memory is made by the fork
    with no other format allowed. Now such a texture is viewed only in its own format, one plane, never typeless,
    and otherwise refused by name. No view of a texture in rows in another format was seen in any log.
- The comment at device slot 70 now says which parts of the call's shape come from the old map (not read again,
  repeated by no script) and which were measured since.
- Record made exact: the Current state's shaders line and docs/SEQUENCE.md beat 3 say that the port start of 03:59
  made 49,568 of the program's pipelines; the 07:20 result of the page-record road was seen in the measuring run only
  (after the user-interface fault), and pool page 14349 follows from the weave's rule, not from a printed line.
- Game test 07:48 / 07:48 (run-20261130-074822, run-20261130-074847), started in a visible window: PASS, build
  5697AF2F5DA0E029C6A933F183F2E67B022D29F326773C8C3E67FB17C086A270. Plain run: the fault at image+0x161b994 at
  12.9-13.2 s. Measuring run: the fault at 40.3 s; afterwards the same two buffers on pool pages 14348 and 14350,
  no driver refusal.
- Left for ExCorvus (the review's other points, none of them seen to fail): a view refused at a placed texture
  leaves the program's descriptor place unwritten (before the night an empty texture was there); three of the
  night's measurements at a refused take-over also run in plain runs and in the port; a texture the program places
  and fills with the processor is no longer copied at its view; a placed buffer whose pages the record names out of
  order now fails at the program's call; constant views in the view would each get a buffer of their own.
## 2026-11-30 - the test tool hands each thread's start and end on to the program's own per-thread callbacks; the user-interface wall stays (game test 08:10 / 08:10, PASS)

- Read in the program file (read only): its thread-local storage has two callbacks (list at 0x6791a18). fn 0x55dd4f4
  acts only when a thread starts (reason 2): unless the thread's byte at block+8 is set, it sets it and calls 15
  functions (list 0x6791968..0x67919e0, named nowhere else in the program) that build per-thread objects in the
  thread's block and put their destructors on the thread's list at block+0x10 (through fn 0x55dc7f4). fn 0x55e2ebc
  acts when a thread or the process ends (reason 3 or 0) and runs that list. The program's start code (fn 0x56a1d54)
  runs its two constructor lists first, then calls fn 0x55dd4f4 itself for its first thread (at 0x56a1e11), and
  registers fn 0x55e2ebc for the end (at 0x56a1e34). By Microsoft's public documentation Windows' loader calls the
  callbacks of a module it loaded for every thread's start and end; for the program file started by Windows that
  module is the program (not measured in a port run).
- In the boot tool the program is placed by the weave, and Windows' loader does not know it. weave/tls_seat.cpp
  called the callbacks once, with reason 1 (both ignore it), and never for a thread's start or end. The first block
  library (commit 7a4eed3, 2026-11-26 00:36) did hand on reasons 2 and 3; the move of the block into the exe
  (f1f46af, 2026-11-26 04:10) lost that, while weave/thread_block.h kept promising it. So in every boot-tool run since
  then, every thread of the program but its first ran without its 15 per-thread objects.
- Built: tls_seat.cpp has a thread-storage callback of the exe's own (section .CRT$XLB) that hands Windows' calls for
  each thread's start and end on to the program's callbacks once the program was started. The program's first thread
  (made by the tool, named before it first runs) is given only its end, as Windows' loader gives a process's first
  thread no thread start; its id is then forgotten, because Windows gives the same id to later threads. The process
  end (reason 0) is not handed on (the program's runtime runs fn 0x55e2ebc itself at exit); that is ExCorvus's
  decision. boot_image.exe now has one thread-storage callback (describe_image; its copy of 2026-11-27 has none).
  test_thread_storage: a plain thread's callbacks see 2, then 3; the first thread only 3; nothing before the start or
  after the release. The port's libraries do not contain this code; the port is unchanged.
- Game test 08:10 / 08:10 (run-20261130-081022 / -081048) PASS on build AE6A6AE9FD4CD27205CDE73B6BAB2CD0C669C6E58B30ECB8CA0353A2C327B05A:
  both runs say the calls are handed on; both end at the same fault image+0x161b994 (13.6 s in the plain run, 34.6 s
  in the measuring run, after the loading as before). So the missing per-thread objects are not what brings the
  user-interface wall in the test tool. Left standing; which difference of the boot tool's way does, is still not
  known.
- Written down, not patched: at the very end of a run, a thread still inside its end call can be running the program's
  code when the image is given back (weave/loader.cpp 604-611).

## 2026-11-30 - the port start of 10:14 with the night's fixes: it runs for almost two hours, and ExCorvus sees the first piece of the program's own picture (by ExCorvus's hand, measured)

- Started by ExCorvus's hand at 10:14 from the installation, with the weave at 99cae2d and the fork at 2f0934f2 (the
  build of game test 07:48). The weave's log (1,490 lines) ends at about 12:06 with ordinary lines: no fault, no
  breakpoint, no crash note on T:. How the run ended is not in the log.
- On the screen (ExCorvus's eyes, the only confirmation): "it showed the background of the spot where the A button
  sits at the start". The start of 03:59 showed nothing of the program.
- In the log: the program's image noted when its device is made; its four root signatures made with their parameters
  as register spaces; pipelines from streams 49,568 made and 8,192 not; the two buffers named in the view for the
  graphics side only placed on the pool's own pages (pool pages 14351 and 14353), the first time this road ran in the
  port; the 256 x 1 texture of four 32-bit floats in the program's memory; views by address naming textures the
  program placed (the 1280 x 720 one, a 128 x 72 one of seven levels, and eleven more of format 42 read as format 67),
  six refused (format 67 on a render target of format 42); 512 texture views from the archives asked, 362 answered;
  at least 524,288 pictures presented; to the end, dispatches "with no pipeline state set - NOT DRAWN" (the program's
  own compute shaders are not made).
- Nine textures in rows of one channel, three times one 3840 x 2160 and two 1920 x 1080 (by their shapes the video's
  frames: inference), placed at addresses in the program's view for the graphics side only (the memory library's
  region of 24 GiB, reserved, no access for the processor): the driver refused every memory type with -1000072003,
  and the weave made PC textures of their own instead, which nothing fills. Since 05:30 the 1920 x 1080 ones reach
  the driver as the 3840 x 2160 one does.
- Which change since 03:59 brought the piece of picture is not measured. New in the port since then: views by
  address name the placed textures (04:38), buffers named in the view lie on the pool's own pages (07:20), and the
  review's two fixes (07:48).
- Next, planned and being checked by a second reader: a texture placed in the view for the graphics side only takes
  the road the buffers take - the page record names the pool pages behind it, and the texture is made on the pool's
  own pages.

## 2026-11-30 - a texture in rows at an address the page record maps onto the pool is made on the pool's own pages (game test 13:24 / 13:25, PASS)

- What was there: in ExCorvus's port start of 10:14 nine one-channel textures in rows (three times one 3840 x 2160
  and two 1920 x 1080; by their shapes the video's pictures, an inference) lay at addresses in a 24 GiB range the
  program had reserved with no memory behind it (the memory library's region: kind 2, type 0x20402000, protect
  0x801, attributes 0x3, no pages mapped there by the memory library). The fork asked the driver to take that empty
  reservation over; the driver refused every memory type ("invalid external handle"), and the weave made PC
  textures of their own, which nothing fills. The program's page record maps the pages of that range onto its page
  pool, which the PC device already holds as one memory (device slot 74).
- Built in the vkd3d fork (vkd3d-xbox): a heap made on host memory marks when the driver took that memory over as it
  is; vkd3d_xbox_texture_on_heap makes a texture in rows on such a heap at an offset (linear, the rows as the
  program was told, refused with the driver's numbers when the driver lays them out otherwise, needs memory of its
  own, or the texture would run past the heap), and the texture holds a reference on the heap. Exported from
  d3d12core.dll.
- Built in weave/d3d12_xs.cpp, device slot 133: for a texture in rows the weave first asks the page record (the same
  look-up the buffers take since 07:20). When the record names its pages in a row on the pool, the texture is made on
  the pool's own pages at that place: one memory, nothing copied. When it names only some, or not in a row, the
  texture is refused by name and a PC texture of its own is made, as before. When the record names none of its pages,
  the earlier road is taken, and its refusal line now also says that the record names none. Map on a texture made on
  the pool's pages is refused, as before. A later change of the record under such a texture is said and counted, not
  followed.
- A hand-made probe (raw Vulkan on this PC, local only, not proof for the program by rule 11): the driver takes 64
  MiB of ordinary memory over, binds a 3840 x 2160 and a 1920 x 1080 one-channel texture in rows inside it at page
  offsets (alignment 256, no memory of their own needed), and a copy by the card lands in that same memory.
- Game test 13:24 / 13:25: PASS on that build. Both runs as before: the user-interface stop at image+0x161b994 (the
  plain run at 61 s, after a loading that ended at 57.7 s); no line of the fork's at the error level; no texture took
  the new road, because the boot runs do not reach those textures. So the new road is NOT yet seen with the program;
  only a port start can show it. Its page record may name the pages of such a texture not in a row (in the start of
  10:14 two neighbouring pages of the view were named in descending order); then it is refused by name, and what would
  follow is a placement page by page (reserved resources on the PC side), which has never run on this driver and is
  ExCorvus's decision.

## 2026-11-30 - the frame clock hands each "now" a new frame: the program goes round once in each frame, 30 pictures a second as its pacer asks (game test 13:39 / 13:40, PASS)

- ExCorvus: "we need to apply the clock" - the change proposed on 2026-11-29 after the time strand was read, and
  put on hold by her then.
- Measured first, in the frame ledger of the measuring runs of 2026-11-30 00:05, 05:03, 08:10 and 13:25 (497 of 497
  rounds each, read by a second reader): one thread makes every frame call, and a round goes: "which frame is now"
  (event 0, flag 2, no waiting) -> the frame statistics of the token four rounds back -> its lists to the queue with
  its own token -> a wait for event 2 of the token it got two rounds earlier -> the picture handed over with its own
  token. Until now the weave's clock answered "now" with the frame the clock was in, so three rounds in one frame got
  the same token: per frame of the clock 3 pictures, 6 frame waits, 6 submissions, 9 command lists (2026-11-28,
  "a steady 30-frame rhythm").
- Changed in weave/d3d12_xs.cpp (w_wait_frame_event): "now" hands out the next frame not handed out yet, or the
  current one when the program has fallen behind the clock (the rule the other waits already had, without their
  sleep). No token is handed out twice; the frame handed out may not have begun yet, which is the weave's own choice
  (what the Windows console answers there is not public). Nothing else changed: the event-2 rule of 2026-11-27, the
  hand-over of the picture, vkd3d.
- Game test 13:39 / 13:40: PASS. In the measuring run, once the frame loop runs steadily (from about 20 s): 30
  pictures, 60 frame waits (about 983 ms of each second spent waiting), 60 submissions and 90 command lists a second
  - one round in each frame, where it was three. 275 of 275 "now" answers in the ledger are different tokens, about
  three frames ahead of the clock; each event-2 wait holds about 33 ms. SetFrameIntervalX three times, as in every
  run before (the program did not set its interval again). No line at the error level. The loading (12.5-36.2 s) and
  the user-interface stop of the boot runs (13.0 s plain, 38.7 s measuring) as before.
- What this does not show: that the program meant exactly this (one round in each frame follows for any distance of
  its event-2 wait; the ledger order above is the evidence); the display time in the frame statistics (still the
  GPU copy finishing, not the screen). The "token advanced 171 per 512 presents" measure of 2026-11-28 means
  something else from now on: there is one token per picture.
## 2026-11-30 - the executable is the weaver; the weave is our own version of the system under it (ExCorvus, no run)

- Read together from the record first: the program does by itself what a runtime does. Its own allocation routines
  answer XMemAlloc; it chooses where its descriptor heaps lie and checks that they lie there; its own page list ties
  the addresses of its second view to the pages of its pool (queue slot 31); it has its own pacer and its own
  watchdog; its own shader manager keeps the pipelines it made in a table of its own and carries finished code for
  the chip; it makes its own stand-in textures and tables and lays their pixels itself; it copies descriptors itself
  (measure/descriptors.py) and waits on a fence by watching an address.
- ExCorvus: "is it possible, that the lying exe is really a very elaborate runtime, and we are making our own?" -
  "the weave theory still stands, i think... you read it, i think this is big.. we have to create our own version of
  it". Asked which "it" was meant: the layer under the program on the Windows console, the title's own operating
  system that the installation ships sealed (entry of 2026-11-29 on the real boot; not opened, rule 3), with the weave
  as our own version of that layer, made only from what the program asks of it and with Windows answering whatever it
  has. ExCorvus: "i was wrong, the watchdog isn't the weaver. the executable is. and not the key. your deduction is
  correct. we did build a library, but it was not a wrong one".
- This corrects the entry of 2026-11-27 ("The watchdog is the weaver") and the decision of 2026-11-29 02:29 ("the
  executable is the key"); both stay as written, as the diary of their day. README.md ("In more depth") still calls
  the program file the key; how the public page says it is ExCorvus's decision.
- What follows from it, stated so that later work is held to it: the program weaves; the weave stands where the
  system under the program stands, never where the program stands. A place where the weave does a task the program
  does itself is the weave weaving in the program's place. Candidates from the record, not yet looked at one by one:
  the weave's own present pacer (removed on 2026-11-27, the program has its own); the boot tool as a loader (the
  user-interface wall stands only in its way); the device object's byte +0x18, set to 1 by the weave so that the
  program hands its descriptor copies to the device instead of copying them itself (entry of 2026-11-26 on the
  game's shaders and textures); a command list's write position kept equal to its end, so that the program hands
  every command to a method (same entry; that the program otherwise writes the chip's command words itself is an old
  reading, not read again).

## 2026-11-30 - the port start of 13:44: the one-channel textures on the pool's own pages and one picture in each frame; the picture still black (by ExCorvus's hand, measured)

- ExCorvus started the port at 13:44 with the build of the game test of 13:39 (the weave at 7393094, the vkd3d fork
  at 9e3048b2); its program file is her original one (the same SHA-256). It ran until 13:51 without a stop and
  without a fault; the program's own crash notes on T: are still only those of 01:06 and 01:35.
- Measured in its log: the nine one-channel textures in rows that the program places at addresses its page record
  maps onto the pool (three of 3840 x 2160, six of 1920 x 1080; at 10:14 all nine were refused) now "lie on the
  pool's own pages ... made there", none refused. The two buffers named in the view for the graphics side only lie
  on the pool's own pages. The frame tokens rise by about one with each picture (picture 128: token 1651; picture
  2048: token 3610). 49,568 pipelines from streams made. The program's own compute shaders: "not covered yet";
  every dispatch came "with no pipeline state set - NOT DRAWN" (8,192 by the end).
- ExCorvus: "it runns but still a black picture".

## 2026-11-30 - the program's own compute shaders are handed back unchanged, with nothing behind them; nothing runs when the program runs one (ExCorvus's decision; game test 14:49 / 14:50, PASS)

- ExCorvus: "i know what is it with the shaders. the ones we didn't find out yet belong unchanged into the game
  logic". Asked what should happen when the program runs one: "i think nothing should happen, it will kinda sort
  itself now. but we also have a better picture now on what to do if that isn't case". Asked whether that means all
  of its own compute shaders: "yes, we found out the shaders that create the first frame, but the rest are the rea
  actuall shaders of the game OR the raytracing is being done by the weave and the GI by the game or vice versa,
  which is the reason that the agents who want to port the raw game had issue implementing raytracing". Written into
  AGENTS.md rule 4 as its one exception.
- Read in the executable first (measure/compute_objects.py, 17 checks): fn 0x247fd30 asks its pipeline store first
  (fn 0x2480050) and only when that gives nothing asks device slot 62, with the compute object's +0x120 as the place
  for the answer. A negative answer releases the object's root signature and makes the function return false; on
  both roads it then calls fn 0x2a1fb0 with the object (what that does is not read). The program sets such an object
  on a command list in one function, fn 0x248c6b0: it reads +0x120 without a check for null, and when it differs
  from the last one it copies the 16 bytes at +0x10 and at +0x20 of that object into the command list (+0x544,
  +0x554), then writes a command record itself when the list has room, else calls the list's slot 25; the root
  signature goes to the list's slot 33. fn 0x248cd20 calls it and then the list's slot 61 (an indirect dispatch,
  count 1).
- What the weave does now (weave/d3d12_xs.cpp, `unchanged`): device slot 62 answers a container of the program's own
  with success and an object of the weave's that has nothing behind it (no PC pipeline), and keeps its own copy of
  the container's bytes. When the program sets it on a command list, nothing is set on the PC list, and a dispatch,
  an indirect dispatch or a draw that would run it is held and counted; the log says so at powers of two ("held:
  nothing run (ExCorvus's decision, AGENTS.md rule 4)"). The object's 16-byte blocks at +0x10 and +0x20, which the
  program's setter copies, hold zeros: the weave's own. In the ledger each one stays "not made".
- Game test 14:49 / 14:50, PASS (run-20261130-144941 plain, run-20261130-145006 measuring): in each run the program
  asked for 2,689 compute shaders of its own (from image+0x247fe6d), all handed back; the builder library's 53 PC
  compute pipelines made as before. No dispatch came before the user-interface stop in either run (the measuring
  run's rhythm lines: "dispatches 0 recorded, 0 held"), so the test tool has not run one yet. Both runs ended as
  before, at image+0x161b994 (13.3 to 13.8 s plain, 36.3 s measuring).
- Not known: what the program does when its dispatches run nothing, and whether the picture changes. Only a port
  start reaches the dispatches (13:44: 8,192 by the end). ExCorvus's picture, not measured: 55 of the program's
  2,041 compute shaders carry the Windows console chip's own ray test (entry of 2026-11-28 "69 of 2,041 compute
  shaders left unread, 55 hold the ray test"), and the installation's builder library brings 53 PC shaders that
  build the structure such a test reads; which side does the rays and which the light is not known.
- ExCorvus, on the two ways the program's code reaches the graphics card: "that's also how we're gonna be able to
  achieve DX12 and vulkan in one" (docs/CODEWEB-THEORY.md, "Two solutions, two languages, one fabric").

## 2026-11-30 - the port start of 15:03, by the agent with ExCorvus's word: the program takes its compute shaders back unchanged and runs them, and every such dispatch is held; nothing else in the log changes (measured; nobody looked at the screen)

- ExCorvus: "afterwards you can test the port yourself, i am not home for a few minutes and that is ok". The agent
  started the installation's own program file at 15:03:27 with the build of the game test of 14:49 (the weave at
  e5225e6, the vkd3d fork at 9e3048b2), no WHIWHI, VKD3D or DXVK variable set, its log shown live in a window of its
  own, and ended it after six minutes (15:09:31). No stop, no fault, no new crash note on T:. Nobody looked at the
  screen; the weave's window lines say a terminal window was in front, as in every start that is not the player's
  own.
- Measured in its log: the program's own compute shaders handed back unchanged (the count lines reach 2,048; they
  are written at powers of two). Every dispatch the program recorded then came with one of them and was held, 8,192
  by about 290 s; at 13:44 the same dispatches came "with no pipeline state set - NOT DRAWN", 8,192 by the end. So
  the program now sets its compute shaders on its command lists and runs them, and nothing runs. No indirect
  execution and no draw came with one (each kind has its own count and its first is written). 8,192 pictures were
  presented by about 280 s, the frame token rising by one with each picture (picture 256: token 451; picture 8,192:
  token 8,387). The nine one-channel textures lie on the pool's own pages, as at 13:44.
- Against the log of 13:44, kind by kind: the only new kinds are the hand-back lines, the held dispatches instead of
  the dispatches without a pipeline state, vkd3d's own pipeline cache lines (at 13:44 it threw its cache away for a
  driver version mismatch; now it promoted the cache written then) and the order in which a few refusal reasons came
  first. The program asked for nothing new.
- Not known: what was on the screen.

## 2026-11-30 - four port starts the same; a measuring port start: every picture read back is black and the video's pictures stay empty (by the agent with ExCorvus's word, measured; nobody at the screen)

- ExCorvus, on the white window at the start of every port start: "when the program starts ut is always white for a while
  and shows "not responding" but only for a bit, then it really opens and that was the first thing i saw when the game fully
  started" - the piece of the program's own picture of 10:14 was the first thing after the white phase. By the record the
  program collects its window's messages itself in its end-of-frame step (fn 0x24846d0, entries 2026-11-26 and 2026-11-28
  "the window in front"), so until its first frame ends nobody answers Windows for the window, and Windows (by its public
  documentation) shows a window that answers nothing for a few seconds as "not responding". Not measured in a run.
  ExCorvus: "this window thing is behind us when we start it. it does make issues on the road ahead tho".
- The installation's own description file names a start picture for the title in its shell visuals (SplashScreenImage, on a
  black background colour); Microsoft's public documentation of that element: "The SplashScreenImage is the image used when
  your title is launching". A port start is started like any plain program, so nothing shows it.
- Four port starts by the agent, three minutes each (15:50, 15:53, 15:57, 16:00; weave e5225e6, fork 9e3048b2; nobody at the
  screen or the controller; the agent's own log window lay in front of the program's window): the same in every start. 67
  kinds of refusal lines, each the same number of times in all four; the program's pipelines from streams 49,568 made and
  8,192 not; its compute shaders handed back; every dispatch of one held; the nine one-channel textures on the pool's own
  pages; no fault, no stop, no line from the driver's side about an error. Only two counting lines differed, by when they
  were written. ExCorvus: "the errors point away from the cause".
- A measuring port start by the agent (16:11, five minutes, WHIWHI_MEASURE=1 for that start only, the same conditions):
  - Each picture the program handed over that was read back (presents 1, 2, 3, 4, 8 and every doubling up to 8,192; 15
    pictures) is one value, 0x00000000, on all 8,294,400 pixels.
  - The textures that lie in the program's memory, read at the same presents: the two video layers (2048 x 2048 and
    1024 x 1024, format 65), three small tables and the nine one-channel textures on the pool's pages held no byte other
    than zero (the nine read from present 512 on); the two 256 x 1 textures of format 2 held 1,928 bytes that are not zero.
    So in those five minutes nothing wrote into the video's pictures.
  - The same read-back in the test tool's measuring runs (08:10, 13:40, 14:50: presents 1 to 1,024) also gave one value,
    0x00000000; those runs end at the user-interface wall, before the start screen.
- What this does not show: only pictures at doubling numbers were read back, and after the third all of them have an even
  number, so if the program hands over its two display surfaces in turn they may all have been the same one; the program's
  window was not in front and nobody pressed anything, unlike ExCorvus's starts; a measuring start runs with other timing.
  The port start of 10:14, in which ExCorvus saw the piece, had no measuring.

## 2026-11-30 - the memory insight, corrected by ExCorvus: it does not matter whether the two chips share one memory, because the processor does all the work (ExCorvus, no run)

- ExCorvus: "the unified memory insight needs to be updated, because what i realized was not that they share a memory
  pool, but that it doesn't matter that they don't share one, due to the cpu doing all the job anyways". Earlier the
  same day: "a pc graphics card can't draw anything. the cpu pushes it into it".
- ATTRIBUTION.md item 3 said, since the earlier attempt: "The Xbox shares RAM and VRAM; some addresses the game uses
  belong to system RAM, which a discrete PC GPU cannot see unless they are shared." It now holds her words, and the
  old text as what it said before.
- Entries of this file that rest on the older reading stay as they were written: 2026-11-26 "loader stub patch" ("APU
  side, per ExCorvus's point that a PC's memory is already unified") and 2026-11-26 "which memory the program holds
  for the graphics side" ("free on the console's shared memory, a property of the memory on a PC"). The comments of
  weave/acp_hal.h, weave/acp_hal.cpp and weave/tests/test_acpxapu.cpp say the same ("A PC already has the unified
  memory the console's APU shares"); they follow with the next tested build. README.md, "What earlier attempts got
  wrong", point 3 ("it expects one memory that both chips see"), is ExCorvus's to decide.
- Decided by ExCorvus the same evening ("your entire recommendation is granted"): point 3 now carries her words.
  The section's opening said "Before this weave there was an attempt built on top of another project's runtime
  (Leonida, by NotRexed). ... The mistakes described are our own." ExCorvus: "the earlier attempts aren't our earlier
  attempts, but attempts to port xbox games or emulate them". It now says so, with Leonida as one of them, and keeps
  that the first work here began inside Leonida and followed its way at first (docs/EARLY-HISTORY.md).
## 2026-11-30 - the port start of 16:50: for the first time a sound stream opens and the video's pictures are asked for; it falls at both, about fifteen seconds in (by ExCorvus's hand, measured)

- ExCorvus started the port (the build of the game test 14:49: weave e5225e6, fork 9e3048b2). Her eyes: black. The
  weave's log (on the PC, 1,344 lines) and the program's own crash note on T: ("Game Running", 14 s, frame 49).
- For the first time in fourteen port starts the stream channel was asked to open a stream ("[xapu] open: stream 0,
  +0x18 = 1 (0x1), answered opened"), and the program asked to write into the video's pictures: eight times Map of a
  texture placed on the pool's own pages, returning into the program's texture-open function fn 0x5121690, refused
  as before (the weave answers Map only for a texture in the program's own memory).
- Then two faults. At 14.993 s, on the thread of the sound engine's beat (unwind through fn 0x6d8da0 and the worker
  loop fn 0x221c1f0): a write at address 0 in memcpy, 160 bytes, returning to image+0x4f20b1c in the program's packet
  send fn 0x4f20ad0 (next entry). At 15.757 s: a write at address 0 inside the video's library Bink2Scarlett.dll.
  That the video's library wrote where Map gave no address is an inference; nothing is changed for it yet.
- The graphics side as in the starts of 13:44 and 15:03: the same refusals, the picture black.

## 2026-11-30 - the sound area: the slot is the program's, the area the library's (game test 18:26 / 18:28, PASS)

- Read in the program file (measure/audio.py, 13 new checks, 69 of 69 the same): the program copies its stream
  channel's descriptor to 0x9ae9890 at start-up from its constants (.rdata 0x617c360: 1, 0x100, 2, 0x104000; fn
  0x5a87480), and the same function zeroes an 8-byte slot at 0x9ae98a8 (0x5a8797c), the slot's only writer in the
  program. The slot is read three times: added to an input slot's place, slot + index x 640 (0x4f20afe); for an
  output area's place, slot + 0x14000 + index x 0x1e00 (0x4f20b64); where the decoded samples are taken back (fn
  0x4e64b10, 0x4e64b45). The descriptor and the slot's address are handed to XApuConnect (fn 0x43aee50, called once,
  from fn 0x43ad8b0, which stops at its own breakpoint 0x43ad94e when the connect fails). So the slot is the
  program's, and what it holds is the area's address, which only the library can write. The index comes from a free
  list that stops at 0x80 (fn 0x4f20a60), so it is never negative; 128 input slots of 640 bytes and 128 output areas
  of 0x1e00 bytes after 0x14000 end at exactly 0x104000, the descriptor's fourth word (inference: the area's size).
- Corrected readings: the entries of 2026-11-27 placed the input slots "at 0x9ae98a8 + index x 640" and the output
  areas "at 0x9ae98a8 + 0x14000 + index x 0x1e00", and said "the payload area 0x9ae98a8 is used by four functions";
  the list of held claims of 2026-11-28 names "the audio areas 0x9ae98a8 and 0x9ae9908". 0x9ae98a8 is the slot that
  holds the area's address, not the area. docs/console-libs/acp-xapu.md section 5.1 said the same and is corrected.
  Also corrected there: the count the device reports (in bytes) is taken whatever it is - a multiple of 32 takes the
  fast copy, others the slower one; 0 skips the copy, but the stream's state is set to 4 and its index freed.
- The change (weave/xapu.cpp, xapu.h): XApuConnect takes memory from Windows (zeroed) of the size the descriptor's
  fourth word names, writes its address into the program's slot, and writes the client handle as before. It refuses
  (E_INVALIDARG, nothing written) when an argument is missing or the size is 0, and answers E_OUTOFMEMORY when Windows
  gives no memory; the area stays until the process ends. weave/tests/test_acpxapu.cpp checks all of it.
- Planned by the planning agent, checked twice by a second reader against the record and the program file;
  ExCorvus: "you can start the sound, yes".
- Game test 18:26 / 18:28 (PASS): in both starts "the sound area: 1064960 bytes from Windows, zeroed, at ..., its
  address written into the program's slot"; both end at the boot tool's wall image+0x161b994 before any stream opens.
  Whether a stream plays now can only be seen in a port start.
- A mistake of the work, left standing: measure/README.md was edited 90 s after the game test began. The test saw a
  file it measures change while it measured, said so, and measured again before it judged the runs.
## 2026-11-30 - the rules rewritten; the weave attached instead of refusing (ExCorvus's word)

- ExCorvus: "yes, it is the game's pieces, yes. it is the entire game that we want to port, can we stop with all this
  stupid measuring and INSTALL THE ENTIRE GAME. i want to make it playable. i don't want to test if it is, i want to
  see it", then: "why do you REFUSE to attach it correctly, why do you talk me into building things that do the game's
  job ... rewrite the entire rules. the goal is to port the game with the weave applied and commit our findings what we
  already did but you refuse to actually implement it in a way that it has merit, measure measure i am so fed up".
- AGENTS.md and CONTRIBUTING.md rewritten around that goal: attach every call to its correct answer (Windows', the
  installation's own libraries', the weave's only where the Windows console alone has one); never refuse; never do the
  game's job; implement with merit; install the entire game; seeing is the proof. The safety rules stayed. The game
  test is no longer a condition for a commit; docs/HOW-AGENTS-ARE-USED.md has the new order of a step.
- The port holds every file of the installation (109 of 109, 208.6 GB) and the weave's libraries.
- Three places where the weave stood in front of the game's own pieces or refused, attached (weave/console.cpp,
  own_process.cpp, host_libraries.cpp, d3d12_xs.cpp; the sample tests pass, 27 of 27):
  1. The network: the program's imports from Windows' socket library (17), Windows' web library (8) and the
     installation's own web library libHttpClient.GDK.dll (23) are no longer answered by the weave's refusals
     (offline.cpp, kept unconnected). Windows and the installation answer them. What the program sends is stopped by
     Windows itself: the firewall rule on the port's program file (in and out), which stays on. ExCorvus's words for
     it, 2026-11-29: "saying it's offline is a no"; "ok, we need to make windows answer yes". Names the program looks
     up are asked by Windows' own name service, which is not the program's process.
  2. FidelityFX: the program's four imports of the installation's own loader (amd_fidelityfx_loader_xbox.dll) are no
     longer re-pointed to the AMD driver's PC library; the installation's own loader answers them.
  3. Map of a texture on the pool's own pages (the video's layers, 2048 x 2048 and 1024 x 1024 in rows): answered with
     the address of the texture's bytes on those pages, which are the texture (the fork made it there in the program's
     own rows). Until now refused, and the installation's own video library then wrote at address 0 (port start 16:50).
- In the port (C:\whiwhi-alpha\game): d3d12_xs.dll and xmem.dll copied; 14 of 14 of the weave's libraries equal the
  build; the four firewall rules on. Not started yet.

## 2026-11-30 - the textures streamed in tiles: the port starts of 19:19 to 19:40, the number Windows answers, and what was built (ExCorvus's word)

- ExCorvus started the port six times (19:19, 19:20, and four times from 19:39 to 19:40, "to build the pipelines and
  the shadercache, but still nothing"). All six ran about 18 to 19.5 seconds and ended at the same place: the
  program's own breakpoint at image+0x4ffd879. Before it, in each: 256 pictures handed over, the window in front, the
  sound area given and one sound stream opened (eight Opus packets decoded), the eight Maps of the video's layers
  answered with their bytes on the pool's own pages and no fault in the installation's video library.
- Where they stop (read in the program file): fn 0x4ffd520 builds the storage requests for a range of a resource
  (the storage device's method +0x228) from the archive's table of packed pieces, and stops the program itself when
  the range asked does not fit the pieces; at image+0x4ffd879 when a packed piece is asked for less than its whole.
  In all six starts: a range of 8 KiB whose first 4 KiB were a whole packed piece and whose rest ended inside the
  next packed piece (16 KiB). The stop comes before the next request.
- The texture layout library's part: for each texture it streams in 64 KiB tiles the program asks the library
  (fn 0x3441f0) for the texture's tiles, the object's method +0x50, with exactly the seven arguments of the public
  ID3D12Device::GetResourceTiling without the resource, and packs what it reads back into 4 bytes a level. In the
  start of 19:40 it asked this for 73 textures, all described with layout number 0x10a (which it writes itself: AMD's
  mode 10, an arrangement in 64 KiB blocks), one level each. The weave answered "not implemented" and wrote nothing:
  every count the program read was 0.
- The storage library's part: those requests name their destination by the program's own page-table entry when the
  destination lies in the graphics-only view (option 0x200000; +0x08 the entry's address, +0x10 the place in the
  page). The program writes each entry (image+0x55aa6a0, and the same in its page mapper fn 0xf2c470) as the number of
  the physical page it maps there times 16, the form in which the memory library hands out physical pages. The weave
  refused every such request.
- ExCorvus: "the number is what tells the game 'yes, i am what you are able to be played on, go ahead'"; "it will
  carry them out. why is it refusing it."
- The number Windows answers (ExCorvus's yes): the program asks Windows which device it runs on (fn 0x55deb88: the
  registry value 'ConsoleMode' under HKLM\Software\Microsoft\Windows NT\CurrentVersion\OEM; 0x64 is the public
  XSystemDeviceType 7, Xbox Series X; no value means a PC). It was read on 2026-11-26 ("measured on the way") and
  never answered. ExCorvus put the value 0x64 into her Windows at 19:38 with a file the agent made (and one that takes
  it out again). The four starts after it stopped at the same place: that number alone did not move the stop. It
  stays in.
- Built (ExCorvus: "go ahead"):
  1. The texture layout library (weave/xg_xs.cpp) answers a description in one of AMD's block modes (layout number
     0x101 to 0x11f) with the Windows console's own arrangement, from AMD's public address library for the console
     GPU's generation (whiwhi_addr.dll, two new functions: the arrangement as a whole, and rows put into it). On that
     generation a slice starts with one block that holds all its small levels and the larger levels follow, the
     smallest first. Method +0x50 is answered with the tiles; the layout block, the copies in and out, and the size
     and alignment the graphics library answers for such a description (device slot 25) follow the same
     arrangement. E.g. 512 x 512 in BC1 with one level: 2 tiles, 1 across and 2 down. A description the address
     library does not lay keeps rows, and the log says why. The answer to "you choose the arrangement" stays rows.
  2. The storage library (weave/xcrdapi.cpp) carries out requests whose destination is named by page-table entries,
     plain or zlib: it reads (and decodes) the bytes, and the memory library writes them into the physical pages the
     entries name (weave/xmem.cpp, whiwhi_xmem_write_pages), so every range those pages are mapped into shows them.
     The other kinds of packing stay refused: how they are coded is not known.
  3. The graphics library takes a flat texture in any of AMD's block modes for a view through the page record (until
     now only 0x105), and no longer reads a texture in a block mode as rows on the program's memory.
- The 27 tests pass (new in them: the tiles of a 512 x 512 BC1 texture in mode 10 with ten levels, rows in and out
  through the arrangement, writes by entry into physical pages, storage requests by entry, plain and zlib).
- In the port (C:\whiwhi-alpha\game): d3d12_xs.dll, xcrdapi.dll, xg_xs.dll, xmem.dll and whiwhi_addr.dll copied;
  14 of 14 of the weave's libraries equal the build. Not started yet.

## 2026-11-30 - ExCorvus hears the program: the A button and the intro music (port start 20:15)

- ExCorvus started the port at 20:15 with the build of the entry before (the Windows console's arrangement and tiles,
  requests by page-table entry carried out). Her words: "AUDIO!!!!"; "the sound i heard was clicking the A button and
  the intro music starting!"; "there is still not really a picture". The first time the program's own sound was
  heard on the PC through the weave: she pressed the A button on her controller (Windows' own GameInput answers the
  program), heard the button's sound, and the intro's music started.
- The run: 19.1 seconds. The program's own crash note: frame 172 at 17 seconds, "Conole Type: Anaconda" (the program
  reads the value 0x64 ExCorvus put into Windows as the Series X), "Streaming Requests: 18", "TileHeap: used (383Mb) -
  total (6236Mb)".
- The texture layout library's tiles were asked and answered (e.g. 512 x 512 in BC1, one level: 2 tiles, 1 across and
  2 down), and the storage library carried out the first request by page-table entry (904 packed bytes decoded to
  4096 into the physical page the entry names; refused in every start before). Right after it the program asked the
  same range of 8 KiB as in the starts before and stopped at the same check, image+0x4ffd879, with the same
  registers. So that range's length does not come from the tiles' answer: the inference of the entry before (that
  the tiles left at 0 made it) does not hold. Where the length comes from is not known yet.
- ExCorvus thinks it falls to the watchdog. What the log shows: the stop is the program's own breakpoint in its
  storage request builder, on a loading worker thread (its unwind ends in the worker threads' start function
  fn 0x2215ea0); the port's log does not record the watchdog's state.

## 2026-11-30 - where the length of the range at the stop comes from (read in the program file and in its own crash dumps)

- ExCorvus asked for this reading ("yes, let's go ahead"): where the program gets the length of the range it asks
  the storage library for at its stop, image+0x4ffd879.
- Correction to the two entries before: the range is not 8 KiB. In all eight port starts from 19:19 to 20:16 (with
  her second start of that evening, 20:15:57) the program's own crash dump holds the call's arguments where
  fn 0x1941b0 saved them on its stack, and they are the same every time: 4 KiB (one page) from the start of a
  packed piece of 16 KiB, for the same texture (place 609 of the program's texture table, image+0x9c46708). The
  whole packed piece of 4 KiB before it, carried out in the start of 20:15, was a request of its own.
- The program's texture table (image+0x9c3e1d0, 56 bytes a texture) is filled by fn 0x51fb680 when the program
  first meets a texture it streams, from the texture's two description words: for each level a start and a length
  in 4 KiB pages. Its texture streaming (fn 0x43c4850) asks the storage library for exactly that range, through
  fn 0x1941b0 and the storage device's method +0x228 (fn 0x4ffd520); fn 0x4ed31e0 gives a level's place.
- The lengths come from one of three places, chosen by bits of the description words:
  1. a texture streamed in 64 KiB tiles: the texture layout library's tiles (fn 0x3441f0, method +0x50), 16 pages
     a tile, so always whole 64 KiB steps;
  2. a texture whose description carries size codes: the program's own table of sizes (image+0x65352f0: 4 KiB up
     to 4 MiB and some sizes between), the smallest level first;
  3. any other texture: one piece, as large as the graphics device answers when it is asked how much memory the
     texture needs (fn 0x51fbd80, fn 0x343e80, device slot 25, the public GetResourceAllocationInfo). The program
     asks this with the arrangement left to the device: fn 0x4ecc940 leaves the description's layout at 0
     (D3D12_TEXTURE_LAYOUT_UNKNOWN; in Microsoft's public documentation the driver then chooses the layout).
- The weave answers that question for layout 0 with the size of plain rows (weave/d3d12_xs.cpp,
  weave_allocation_info; the entry "the textures streamed in tiles": "The answer to 'you choose the arrangement'
  stays rows"). The archive holds the texture's bytes in the Windows console's own arrangement, in packed pieces.
- So, inferred and not proven: the texture at the stop takes the third way. The weave answers one page where the
  Windows console's device answers the 16 KiB of its own arrangement, so the program asks for a quarter of the
  packed piece, and its own check stops it. The tiles cannot give one page. The program's own size codes could, but
  they come from the same tools as the archive's pieces, and the piece there is 16 KiB. The texture's own
  description words could not be read: the crash dumps do not hold the program's table.
- Proposed, waiting for ExCorvus's word: the graphics device answers "how much memory, you choose the arrangement"
  for a texture with the size of the arrangement the Windows console's device picks, chosen with AMD's public
  address library (its own function for choosing an arrangement), the library that already gives the tiles.
- The files of the start of 20:15:57 are in runs/2026-11-30-2016-port. The reading's scripts are in
  workbench/storage/ (scan_refs_range.py, table_writers.py, read_size_path.py, dump_texture_entry.py; they print
  instructions of the program file or numbers from its crash dumps, and their output is not committed).
## 2026-11-30 - the shaders: one road, through to the graphics card; the afternoon decision withdrawn (ExCorvus's direction; read in the log of 20:15, no new run)

ExCorvus, 2026-11-30 evening: "the first frame is meant to be drawn by shaders, but these shaders are not all of
them"; "I think I might have gone wrong with the shaders, with the direction we took with them. We split shaders
into two parts, but really they are only one. The thousands of tiny shaders are those that are in the frame in this
very moment, and the normal ones get thrown into the game, which then spits out these thousands of tiny ones with
every single frame it produces"; "that is why no frame appears... none of them are touching the game code, but are
pushed outside of it through the CPU into the GPU"; "the shaders get pumped into the game. The game decodes them and
throws the little calculating shaders at the frame, where they 'vanish' into a picture. It is a constant rotation of
that, following the beat of the heart".

- Her decision of the same afternoon is withdrawn: the calculating shaders the weave cannot make yet no longer
  "belong unchanged into the game logic". AGENTS.md now has rule 9, "Every shader goes through to the graphics card",
  and safety rule 4 no longer has that exception. Until the road is built, the weave still hands them back, and its
  log says so.
- Read in the log of her start of 20:15 (runs/2026-11-30-2015-port; no new run). The program asked device slots 57
  and 67, its first road, and was told "not implemented". On its second road it asked slot 86 57,760 times in about
  19 s: six times before the first picture (none made), about 33,000 times in one wave between the first picture and
  the first rectangle draw, and then a few dozen times in each frame until the end. Of those last ones nearly all were
  not made: the count of made pipelines went from 49,555 to 49,568 while the count of not made ones went from 2,048
  to 8,192. The shader store holds 1,944 different shaders of the program, 1,075 of them refusals, so the many
  requests are combinations of far fewer shaders. Every dispatch of a calculating shader was held; the first came
  between the 64th and the 128th rectangle draw.
- The record's reading that the black frame "is what the program draws at this stage" (Current state; 2026-11-29
  "the black frame is the program's own") was an inference and never measured. By ExCorvus's reading the frame is
  missing the shaders that never reach the graphics card.
- The flow for the one road is written for her to check, not built: the program's shaders go unchanged through the
  weave to vkd3d-xbox, where dxil-spirv-xbox rewrites the Windows console chip's code in the card's own words (the plan
  of 2026-11-28, "plan (not a finding)", agreed then and never built); the first road (57, 67, 55) is answered; the
  dispatches and draws run.

## 2026-11-30 - the size of a texture whose arrangement the device chooses (ExCorvus's word; built, in the port, not started yet)

ExCorvus: "let's do the textures, yes" - after the proposal: when the program asks how much memory a texture needs
and leaves the arrangement to the device, the weave answers the way the Windows console's own graphics device does.

- What the program asks: device slot 25 (and its twin 108) with a description whose layout field is 0, the public
  "layout unknown", in which the device chooses the arrangement (fn 0x4ecc940 leaves it 0 when its fourth argument
  is 0; the entry "where the length of the range at the stop comes from"). Texture 609, at which both starts of
  20:15 stopped, takes that way; its length in the archive is the answer's size in pages.
- What the weave answered until now: plain rows (the texture layout library's untiled layout), the PC's answer.
- What it answers now: the arrangement the Windows console's device chooses, asked of AMD's public address
  library's own chooser (Addr2GetPreferredSurfaceSetting), with the texture's shape, format (block-compressed or
  not) and use (render target, depth, unordered access, read by shaders) from the description, and the size of that
  arrangement as the texture layout library lays it (AMD's library again). New: whiwhi_addr.dll whiwhi_addr_choose,
  xg_xs.dll whiwhi_xg_device_layout; device slot 25/108 call it for layout 0. The chooser is asked without the
  256-byte blocks and without the blocks of variable size, as AMD's open driver for this GPU family asks it (Mesa,
  src/amd/common/ac_surface.c); the variable block's size depends on the GPU's number of pipes, which is not known
  for the Windows console. That the Windows console's device chooses the same is not measured: a start shows it.
- What the chooser picks, on made-up shapes (workbench/storage/choose_probe.py): one 4 KiB block for small textures
  (16 x 16 to 64 x 64 compressed with all mips: 4 KiB; 32 x 32 four-channel 8-bit with mips: 8 KiB); several 4 KiB
  blocks for larger small ones (128 x 128 BC1 with mips: 12 KiB); 64 KiB blocks from 256 x 256 on (512 x 512 BC1
  with 10 mips: 192 KiB, in rows 174,776 bytes; BC1 and BC7 the display type, uncompressed the render type), render
  targets and unordered-access textures 64 KiB render type, depth 64 KiB depth type. Three 32-bit channels stay in
  rows (the library allows nothing else).
- What a start shows: whether the stop at the program's own check (image+0x4ffd879) moves past texture 609. The log
  names the first 40 choices ("leaves the arrangement to the device: the Windows console's device chooses layout
  number ...; in rows it would take ... bytes").
- Not changed: the texture layout library's XGSuggestSwizzleMode, the same question asked of the library (about
  10 times a run), still answers rows (0x100). The bytes of such textures arrive in the console's arrangement while
  the PC's views of them read rows - for the picture, later.
- Built: weave\build.cmd, 27 of 27 sample tests (test_xg checks four choices and sizes). In the port:
  d3d12_xs.dll, xg_xs.dll, whiwhi_addr.dll (14 of 14 libraries equal to the build).
## 2026-11-30 - the first start that does not stop (port start 22:30:56, ExCorvus; and her start of 21:25)

- 21:25:57, the build before the texture answer (commit 0a24453): stopped at the program's own check image+0x4ffd879
  at 20.0 s of the process, frame 171, like the starts of 20:15 (runs/2026-11-30-2125-port).
- 22:30:56, the build with the texture answer (commit a110c4f; entry "the size of a texture whose arrangement the
  device chooses"): the program did not stop. It ran until ExCorvus closed it (log written at 22:33:08) and
  presented more than 2,048 frames to its window (frame token 2,241); no crash note (runs/2026-11-30-2230-port).
  ExCorvus: "it doesn't crash anymore. no picture, but the game keeps running with empy heaps, which is ok. that is
  what the next step will solve."
- The device's choices (46 of them logged; the program asked more than 2,048 times): render targets at the screen's
  size (3840 x 2160, four 8-bit channels, flags 0x300005) 0x11b (64 KiB render type); 2048 x 2048 targets 0x11b; a
  depth-stencil target (format 19) 0x118 (64 KiB depth type); small block-compressed textures with mips (128 x 64
  BC7, 64 x 128 BC1) 0x116 (one or a few 4 KiB blocks); 512 x 128 BC7 0x11a (64 KiB display type); 1 x 1 textures
  rows (0x100).
- As before: the sound chip started and stream 0 opened and closed; the program's calculating shaders were handed
  back (more than 2,048). Windows answered the network part's question what the connection is with "ready" (asked
  8,192 times).
- Next knot in the storage strand (not read further): 27 storage requests by page-table entry were not carried out
  (option bits 0x20000e: packing kind 7, which the storage library does not decode; it decodes plain and zlib
  pieces). That is a refusal (AGENTS.md rule 2): the storage library has to carry them out.
- ExCorvus on the logs (AGENTS.md rule 10, added at her word): "at each start the crashlogs showed thousands of heap
  errors which cluttered your contextes with nothing but numbers and fixes. they are the heaps that the game wants to
  throw at you when it rnders a frame. all multiple thousand of them. even tho reading them was never necessary. you
  were fixing the game frame by frame".
## 2026-11-30 night - the door for the program's calculating shaders (piece 1)

- ExCorvus: "go ahead" (the door, piece 1: the calculating shaders); "let's go and enter moria". Her picture of it:
  "the door needs to point inwards": the program's own shaders are read where they arrive, inside our dxil-spirv,
  not translated in front of it. While it was built: "the game itself is like a little software framebuffer"; "the
  software itself "prebuffers" the frames before they enter the gpu to create even more elaborate detail. this is
  art. it doesn't change it no, you can go ahead"; "i think the reason that the frames are thrown at the screen like
  this is so that they can fill up the cache of the cpu better and make it work like a small pre-gpu".
- Built (dxil-spirv-xbox 5bfd3ed9, vkd3d-xbox ec8b2ad8): a container whose DXIL part carries the four bytes "NOBC"
  (the GPU's own machine code) is read by dxil-spirv itself. xbox/ reads the container (the packed module, its
  program decoded to its last end word, its two tables, and from 'PSV0' the stage, the thread-group size and the wave
  lanes); bc/module_xbox_ir.cpp turns the program, instruction by instruction, into the same in-memory module that
  DXIL bitcode would have given, and dxil-spirv's own converter writes the SPIR-V. The wave is modelled the way the
  hardware runs it: every register a variable; the program's own branches the function's blocks (they depend on
  scalar values only, so the whole wave takes them together); EXEC a pair of registers like any other, each lane
  reading its own bit (a vector write keeps the old value where the bit is clear, a memory write is skipped there,
  a compare writes the wave's ballot); the lane functions on the PC's subgroup, with the wave size the program was
  made for. The root parameters arrive as the module's first table places them, and are named as the PC root
  signature the weave makes for the same program names them (parameter p = register space p; a descriptor is its
  table place, taken as a handle).
- What it reads: the scalar and vector arithmetic of the calculating shaders (with DPP and SDWA), the scalar loads
  of descriptors and constants, the group's shared memory (reads, writes, atomics, swizzle, bpermute), buffers by
  byte address (loads, stores, atomics), typed buffers by element number, images (load, store, size, atomics,
  samples with an explicit level or derivatives, gathers from the top level), barriers, s_getpc (its upper half is
  never read). What it does not read yet it refuses, naming the instruction or the missing fact (examples: a sample
  whose level of detail comes from neighbouring lanes, a buffer read by element number, a cube image, an offset
  register); the weave then hands that shader back unchanged, as before.
- Read from the container and checked before use, never assumed: the directory entry of kind 0x7 (28 bytes) read as
  the hardware words RSRC1, RSRC2, RSRC3 and the thread counts. The door uses that reading only when its thread
  counts equal 'PSV0's and every register the program reads at its start is one those words or the module's table
  name; else the shader is refused with the seven words written out. From RSRC2: the number of user registers, the
  group-number registers after them, the thread-number registers and the size of the group's shared memory. (This
  reading did not hold: the entry of kind 0x7 is the 'DXIL' part's program header; entry 2026-12-01 "the door's
  first start".)
- Weave, device slot 62: every calculating shader of the program's goes to the PC device. Made: the program gets the
  pipeline and its dispatches run. Not made: handed back unchanged; the door's line in the log says why.
- Checked offline, no game data, no graphics card (xbox/door_test.cpp; workbench/shaders/door_test_build.cmd): three
  containers built by hand. A wave64 program with group memory, a barrier, a swizzle, a lane mask and a buffer store,
  and a wave32 program loading and storing images, came out as SPIR-V that the Vulkan SDK's spirv-val accepts; one
  with s_sendmsg was refused with its reason. The test found two slips in the door's own bookkeeping (registers it
  counted as read that the instruction does not read), fixed before the build.
- In the port: d3d12core.dll (vkd3d-xbox ec8b2ad8) and d3d12_xs.dll. What a start will show, in the weave's log:
  "xbox door: N shaders of the program seen: M made, K not made yet; why: ..." (at 1 to 4 shaders and at every power
  of two), the first eight made with what the door read of them, the first 24 refusals one by one, and slot 62's own
  lines ("reached the graphics card through the door").
- Not changed: the graphics shaders (slots 86, 67, 57) do not go through the door yet; the storage library still
  does not carry out the requests of packing kind 7.
## 2026-12-01 - the door's first start (port start 00:02:50, ExCorvus)

- ExCorvus: "it started but still no picture." The program ran until she closed it (log written at 00:04:26),
  presented more than 1,024 frames and wrote no crash note (runs/2026-12-01-0002-port).
- The door was asked for more than 2,048 of the program's calculating shaders and made none: each was handed back
  with its reason, and every dispatch that ran one was held. The door's count at 2,048 shaders, its most frequent
  reasons: 144 "the program works lane by lane, and nothing says whether its wave has 32 or 64 lanes"; 105 "the
  program uses both 32-lane and 64-lane forms of its lane masks"; 39 and 30 "the program could not be found in its
  module" (after an end-of-program word, words of no known format, or something other than filler: code that keeps
  data or more code after an end word); 12 "a jump to an address held in registers" (s_setpc_b64); the rest the
  reading of the directory entry of kind 0x7, counted apart because each reason carried that shader's own words.
- The directory entry of kind 0x7 does not hold the hardware words. Its seven words have the same shape in every
  shader: 0x00050066, 0x8000xxxx (a number that differs from shader to shader), the letters 'DXIL', 0x106, 0x10, 4,
  the letters 'NOBC': the 'DXIL' part's own program header (compute, model 6.6, the bitcode 16 bytes after 'DXIL',
  4 bytes long) and the four bytes that stand where the bitcode would be. The door's check (those thread counts would
  have had to equal the ones 'PSV0' declares) caught it, and the door refused instead of using the reading. The
  reading in the entry before ("RSRC1, RSRC2, RSRC3 and the thread counts") is withdrawn.
- So where a shader of the program's states its hardware settings (its wave size; the registers the hardware fills
  at its start, among them its group's number; the size of its group's shared memory) is not known. Places not read
  yet: the module's record (its words other than the places of the code, the tables and the name), the words between
  the record and the code (shader_program.hpp: "the tables before the code"), and the directory entry of kind 0x12
  (16 bytes).
- The door's rule for the wave size counted a reference to vcc_hi or exec_hi as a sign of 64 lanes. In a program made
  for 32 lanes vcc_hi is free for other use, so it is no such sign; that the 105 "both forms" are programs made for
  32 lanes is inferred, not shown.
- Not changed by this start; the next step was put to ExCorvus.
## 2026-12-01 - the door reads no settings where a shader does not keep them; its readings on the PC (built 00:19)

- ExCorvus, after "what is the next step?": "go ahead and built it". Her second start at 00:13:38 ran the same build
  as 00:02:50 and showed the same count (runs/2026-12-01-0013-port).
- The door no longer reads the directory entry of kind 0x7. A register the program reads at its start is taken
  only from the module's first table (the root parameters' registers) or as a thread's number in its group (v0, v1,
  v2). A program that reads any other register at its start (its group's number, or another the hardware fills from
  the shader's own settings) is refused, by one reason, until it is known where a shader states those settings.
- A program that uses the memory its group shares gets the largest share a group may have on the PC, 64 KiB: it
  reaches no further than the share it reserved on the Windows console, which is not larger; how large that is, its
  settings will say.
- The wave size is taken from the program's own save-exec instructions and writes of EXEC (each in a 32-lane and a
  64-lane form), from a 64-bit scalar operation that reads EXEC or VCC as a pair, and from a write of exec_hi; a use
  of vcc_hi counts no longer.
- The door's reasons carry no numbers of the shader any more (they were counted apart); those go into the shader's
  own line and into the readings.
- Readings, on the PC only: for the first 64 shaders the door writes into %LOCALAPPDATA%\whiwhi\door\readings-<the
  process number>.txt what it reads where a shader may state its settings (the module's header, its record and what
  lies between the record and the code, the directory entry of kind 0x12, 'PSV0'), beside what the shader's own
  instructions show it expects (its wave forms, the registers it reads at its start, its thread numbers, whether it
  uses the group's memory or writes EXEC). Never committed: they hold words of the program's own shaders. What they
  show will be written here in words.
- Checked offline (xbox/door_test.cpp): five shaders made by hand; three made (spirv-val accepts each), one refused
  because it reads its group's number, one refused for s_sendmsg. Among the made: a program made for 32 lanes that
  keeps a value in vcc_hi.
- In the port: d3d12core.dll (vkd3d-xbox 0cd837e9, dxil-spirv-xbox 68963507); the weave's libraries unchanged.
## 2026-12-01 - the shader's setup words (port start 00:24:08, ExCorvus; built 00:34)

- ExCorvus's start at 00:24:08 with the door of 00:20: "no picture". The program ran about nine minutes (closed at
  00:33:28), presented more than 8,192 frames and wrote no crash note (runs/2026-12-01-0024-port). Sixteen of its
  calculating shaders reached the graphics card through the door, the first ever. Of the first 2,048 asked, 15 were
  made; 1,693 waited only because they read a register the hardware fills from the shader's settings (their group's
  number among them), 132 because nothing said how many lanes their wave has, 105 for showing both lane forms, 69
  because the module reader stops after an end word, 12 for s_setpc, a few for single instructions.
- The door's readings of 64 shaders (kept on her PC) were lined up with what each shader's code shows
  (workbench/shaders/door_readings.py):
  - Right after the record (0x70 bytes) and an eight-byte place, before the code, every shader holds four words:
    COMPUTE_PGM_RSRC2 in AMD's public layout, then the thread counts X, Y and Z, in all 64 equal to the ones 'PSV0'
    declares.
  - RSRC2's number of user registers equals the record's word at +0x14 (upper half) in all 64. Its group memory (in
    512-byte steps) agrees with the record's word at +0x4C, the bytes the shader uses: zero exactly for the shaders
    that use none. The registers the hardware fills after the user registers (the group number's x, y and z as
    switched on, then the group's wave count and place) are exactly the ones the code reads at its start beyond the
    table's: groups of 8 x 8 read x and y, some also z; groups of 64 x 1 read x.
  - The record's word at +0x40 is 0x00020306 and at +0x54 is 1 in all 64; +0x50 differs from shader to shader
    (perhaps register counts; not read). Where the lane count is kept is not seen yet: none of the 64 showed a
    32-lane form.
- Built (dxil-spirv-xbox 484e3bcf, vkd3d-xbox 69a8067c; in the port at 00:34): the door reads those setup words after
  three checks (the thread counts equal 'PSV0's, the user registers equal the record's, the group memory agrees). It
  puts the group number's parts, the group's wave count and place (bits 0-5 the number of waves in the group, bits
  6-11 the wave's place, the waves formed from the threads in their order) and the thread numbers where the chip puts
  them, and reserves the group memory the setup words name. It refuses a shader that reads a user register its table
  does not name, or its scratch offset, or whose setup words do not hold up. Its readings now keep up to sixteen
  shaders of each kind of lane work (none, only 32-lane forms, only 64-lane forms, both, lane work without either),
  with the instructions that showed the lane count, to find where the lane count is kept.
- Checked offline (xbox/door_test.cpp): eight shaders made by hand; five made (spirv-val accepts each), three refused
  with their reasons (a user register the table does not name, setup words whose thread counts differ, s_sendmsg).
## 2026-12-01 - why no picture: what the frames ask for (port start 00:36:43, ExCorvus)

- ExCorvus's start at 00:36:43 with the door that reads the setup words (runs/2026-12-01-0036-port; ended at
  00:38:18, no crash note): "no picture, still. let's check why". Of the first 2,048 calculating shaders asked the door
  made 107, and 128 reached the graphics card in all. Its reasons at 2,048: 969 a user register its table does not
  name (they read s0 to s3), 311 a write to a hardware register other than the floating-point mode (SOPK 21), 132
  nothing says how many lanes, 105 both lane forms, 72 a sampler built in the code (a fixed sampler), 58 a register
  at its start that its setup words do not give it, 43 a buffer read by element number, 69 the module reader stops
  after an end word, 19 16-bit buffer data.
- What the frames ask for, from the weave's own counters (no frame lines read): one full-screen rectangle draw in
  every presented frame from the first on; from a little after the start, one or two calculating jobs a frame, held
  because their shaders are among those the door cannot read yet (1,024 held by the end). The record of 2026-11-29
  ("the black frame is the program's own") says what the rectangle draw does: it lays one of the program's own
  full-screen targets onto the picture, and that target is empty, "what would put content into it has not started".
- ExCorvus: "i think that not all of the shaders are utilized for the frames, there were 2 always 2 groups kinda";
  "there is a shader that is kinda oddly big. i i think it is only that one that is used for the frames. the other
  ones are still normal shaders. i don't quite remember but we found something the like.. the raytracing shaders and
  the GI? because they use the same lighting setting, but they work differently. we just didn't expect to what
  degree"; "can you analyze the code of these shaders what they really do, instead of thinking about them as shaders.
  probably not only the oddly big one in that group"; "if these ones are the normal shaders, they are the
  GI+raytraced local shadow lighting setting. then the other ones are the suspects".
- What the record already holds about it: the program's lighting passes, set up one after another and loaded through
  one effect loader, include bvh_skinning, indirect_light_probes, indirect_diffuse_lighting, sr_tracing and
  sr_denoising (2026-11-28); 55 of the program's 2,041 calculating shaders hold the chip's own ray test, and the
  installation's builder library brings the shaders that build what that test reads, the largest of them 74,508 bytes,
  made and never run (2026-11-30, her words of 14:40). The program's own two largest calculating shaders in the door's
  readings of this start are about 64 and 61 KB, made for 32 lanes, and wait for the four registers s0 to s3.
- Built for the next start (to be seen there), with the rule that the game's memory is not copied to disk: the door
  writes, for every shader of the program's, what its code does, counted - what it reads and writes (buffers,
  pictures, samples, ray tests, the group's memory, global memory), the kinds of its vector work (float, transcendental,
  conversions, 16-bit, integer and bits, compares, lane functions), its branches and loops, the resources it declares,
  and how it uses s0 to s3 where its table does not name them (by which instruction, as what) - into
  %LOCALAPPDATA%\whiwhi\door\analysis-<process number>.txt on the PC; never the code. The weave names in its log each
  calculating shader the frames' command lists run, by the door's fingerprint of its container and its size, with
  whether its job ran or was held and the size of its first job (weave/d3d12_xs.cpp, "the frame's calculating jobs").
  Together they say which shaders stand between the frame and the picture and what they do, and whether the group
  that reads s0 to s3 looks like the lighting (her test: GI and ray-traced local shadows), so that the frames' held
  jobs from the other group are the suspects.
- In the port: d3d12core.dll (vkd3d-xbox da234bb9, dxil-spirv-xbox da7cfed6) and d3d12_xs.dll; weave\build.cmd 27 of
  27; the door's test 8 of 8, spirv-val accepts the five made.
## 2026-12-01 - what the frames run (port start 00:57): the two groups, the cube shader, the lens on what the shaders write, and the driver's FSR (built, in the port, not started yet)

- **ExCorvus's start at 00:57:06** (runs/2026-12-01-0057-port; ended at 00:58:33, no crash note), with the build of
  00:53. The weave's "the frame's calculating jobs" (seven lines) name three different calculating shaders of the
  program's in about a minute and a half (1,024 frames presented):
  - one held in nearly every frame (512 jobs by the end): 8,332 bytes, 64 lanes, 8 x 8 x 1 threads, its first job
    5 x 5 x 33 groups, which covers a volume of 33 x 33 x 33: the size of the thirteen volumes the program makes empty
    at start-up and fills "later on the graphics side" (format 10, four 16-bit floating-point values a point;
    workbench/liars/LIARS.md, the 33 x 33 x 33 volumes). That this shader fills them is an inference. By the door's
    count its code has 1,927 instructions and no loop, reads one declared read-only picture (two reads) and writes one
    writable one, with 1,394 floating-point and 191 transcendental operations. The door stopped it at an image read
    with 16-bit addresses or data (MIMG opcode 0).
  - two that ran on the graphics card (2,012 and 2,168 bytes, 128 threads a group, 32 groups at their first job), each
    writing one picture from its constants alone, reading no picture.
- **The two groups** (the door's analysis of 2,598 different shaders, on the PC only; grouped by
  workbench/shaders/door_analysis.py):
  - 1,240 read s0 to s3 at their start (the door's "a user register its table does not name"): median 56,826 bytes;
    773 of them with 32 x 1 x 1 threads; loops in 97 %, samples in 81 % (98 % of their samples at a level, none with
    derivatives); 4,307 compared samples (the chip's own shadow test) in 798 of them; ray tests in 47; lane exchanges in
    1,122; about 370 transcendental operations each. Their first use of s0 to s3 is mostly as the descriptor of a buffer
    load (821 of them).
  - the other 1,358: median 2,976 bytes; compared samples 410 in 119; ray tests 414 in 16; about 36 transcendental
    operations each.
  - ExCorvus's test ("if these ones are the normal shaders, they are the GI+raytraced local shadow lighting setting.
    then the other ones are the suspects"): by what their code does, the first group looks like lighting. The frame's
    held job belongs to the other group.
- **The oddly big ones** are the four largest (107,872, 98,880, 94,664 and 82,564 bytes; 8 x 4 x 1 threads; 72, 72, 72
  and 36 ray tests; 268, 269, 269 and 136 branches back to an earlier place); the door stops them at a jump to an
  address held in registers. They are the ray tracers. The frames did not ask for them in this start.
- **A mistake of the agent's analysis, corrected:** its line for s0 to s3 listed every read the table does not name,
  also after the shader had filled the registers itself (shaders the door made showed such lines too). Since this build
  it lists only reads of what the registers hold at the start. The first uses counted above come from the old line:
  likely, not certain.
- **A correction of the entry "why no picture: what the frames ask for":** it quoted the reading of 2026-11-29 "what
  would put content into it has not started" without the record's own withdrawal of 2026-11-30 (an inference, never
  measured; by ExCorvus's reading the frame misses the shaders that never reach the graphics card). Measured on
  2026-11-29 was only that the full-screen target read back as zero in a measuring run.
- **ExCorvus, in order:** "ohhh... it is not only the frame ALL is drawn entirely as lying shaders" - "that is probably
  also how the lighting path works. i knew it. the textureproof textures are sorta like a negatives and the shady liars
  run through them to create" - on the 40 storage requests not carried out in each start since 2026-11-30 22:30: "don't
  get thrown off by the filereads, they probably just couldn't get carried out beause the start sequence wasn't fully
  done yet", "some of the threads weave in lightspeed", "it's not a euphemistic literally, it is literally, literally" -
  "it's the intro video. but it is foldet into a cube and put VERYYY far in front of the hardware" - "prebuffer, how
  that works, i don't know, what the code equivalent for a lense is" - "i think we made an error along the way. i am
  not sure. we need to test an idea." - "the intro video isn't a file. it is the shader. all of it. it sends data into
  the cpu and creates the entire scene in it" - "that is the missing piece... where is the intro video. it's not there,
  it gets created live in the most interesting way i have ever seen" - "and the reason it's a shader is because the
  cpu will just accept them as is" - "can you test it by kinda extracting a frame from them?" - "let's bet ... that it
  is the folding pieces of the intro video. and the video shows them by turning around instead of folding them" - "my
  deduction is that it is also why the programm doesn't flatten. once the code is in the cpu, it has no way to send an
  "ok" back" - "relax, it is just fsr4 that does it" (the agent had read the every-frame asking of the held job as a
  retry; withdrawn) - "is FSR4 the lense? is fsr drawing it? that is why it is in the cpu, fsr does it's magic there" -
  "do not adapt the inside FSR, weave in the driver FSR" - "your recommendation is granted".
- **What the record holds about the intro being a file** (looked up for her idea): the two one-channel textures were
  named "the layers of its intro video" on 2026-11-28 from her words then, and the nine one-channel textures "the
  video's pictures" on 2026-11-30 by their shape, an inference; from then on the record and the weave treated them as
  the video. In every boot-tool run that listened at the video library, the library was set up and never asked to open
  a video, and the video archive was read only at its beginning. ExCorvus on 2026-11-29: "the entire intro video is a
  huge puzzle of normal things that are rendered in a weird way". Against it: in the port start of 2026-11-30 16:50
  the program asked eight times to write into those textures, and the video library wrote at address 0 shortly after
  (that it wrote where Map gave no address is an inference). In a port start it has never been seen whether the
  program opens a video.
- **Said before seeing** (to be held against what the window shows): ExCorvus, that the volume the held job fills holds
  "the folding pieces of the intro video", shown "by turning around instead of folding them"; the agent, smooth colour
  fields (a colour cube: red growing one way, green the other, blue from slice to slice).
- **FSR, from the record and this PC:** the installation's upscaler holds FSR 4 alone (providers FSR4_Common and
  FSR4_Int8) and makes its pipelines through device slot 67, the first road, with a fallback when that fails
  (2026-11-28). The first road is answered only with WHIWHI_FIRST_WAY=1, not in the port; the start of 00:57 asked
  slots 67 and 57 six times each. The AMD driver on this PC carries FSR 4 itself: amdxcffx64.dll 2.4.0.4541 in the
  driver store names the providers FSR4, FSR4_Common, FSR4_Int8, FSR4_Int8_Navi2 and FSR4Lite_Int8 (and frame
  generation); System32 holds the driver's FidelityFX library amd_fidelityfx_dx12.dll 1.0.1.39157. ExCorvus decided:
  the driver's FSR, not the installation's adapted (her words above).
- **Built** (her "go" for the test was her bet; for FSR, "your recommendation is granted"):
  - dxil-spirv-xbox, the door: image accesses with 16-bit addresses and data (a16, d16). One map says where each
    address value lies: two to a register, each derivative's values packed together and the place packed together
    with what follows it, each group padded to whole registers; the offset and the z-compare stay whole (AMD's RDNA2
    instruction set, "A16"; LLVM, packImage16bitOpsToDwords). Results go two to a register as halves, stored values are
    unpacked from halves; a size query or atomic with 16-bit data is refused by name. The door's test: 10 of 10, with
    two new hand-made shaders (a flat picture read and written with 16-bit addresses and data, a 16-bit store into a
    volume); spirv-val accepts all seven made. The analysis line for s0 to s3 as said above.
  - weave/d3d12_xs.cpp, the lens's eye on what the program's shaders write (`written_eye`): the PC textures of the
    weave's own that the program makes at device slot 133 with the mark 'writable by compute' or 'render target' are
    copied back from the card after a submission that ran one of its calculating jobs, on the same queue after the
    program's lists, at most every two seconds, six at a time, twenty times; their state followed from the layout the
    program names at creation and the barriers of list slot 26. Shown in the helper's window (texture_proof.exe): a
    volume as its slices side by side, a large picture every second or fourth pixel; each when first copied and again
    when changed, four times at most. In memory only. On when %LOCALAPPDATA%\whiwhi\lens-written exists.
  - weave/own_process.cpp and the FidelityFX border in weave/d3d12_xs.cpp: in the port the program's four FidelityFX
    imports go to the AMD driver's library (when Windows has it); each call gets a copy of its description chain in
    which every value that is one of the weave's live wrappers is that wrapper's PC object (the program's own memory is
    not written); after a dispatch the descriptor heaps the program last set on that list are set again. Log lines
    "[fidelityfx]": the call, the types in its chain, an upscaler's sizes, how many objects were swapped, the answer.
  - weave/xcrdapi.cpp: every read the program asks of the storage library from the video archive (movies.rpf) is
    written down ("the video archive:"), the first eight and then at every power of two.
## 2026-12-01 - the cube shader runs; the lens followed the wrong way to submit (port start 01:55)

- **ExCorvus's start at 01:55:21** (runs/2026-12-01-0155-port; ended at 01:56:56, no crash note), with the build of
  01:50: "it didn't crash earlier, but there was also still no picture".
- **The cube shader runs:** the calculating job the frames held in every frame before (8,332 bytes, first job 5 x 5 x 33
  groups) now ran on the graphics card in every frame, more than 1,024 jobs in about a minute and a half; the two small
  ones ran as before. The door made 123 of the first 2,048 calculating shaders asked (107 in the start of 00:36).
- **FSR:** the program's four FidelityFX imports were pointed at the border ("amd_fidelityfx_loader_xbox.dll: 4
  answered by the weave"), and the program made no FidelityFX call in this start: up to where it ended, it makes no
  upscaler.
- **The video archive:** the program asked no read of movies.rpf through the storage library in this start.
- **The lens made no copy. A mistake of the agent's wiring, left standing in this start and then fixed at its place:**
  the eye's trigger sat at queue slot 10, the public ExecuteCommandLists, and the program never calls it; it submits
  its lists through queue slot 35, its own way, which the weave's own comment at that slot says ("the public
  ExecuteCommandLists is never called"). So the eye never learned that a job had run, no round was copied and the
  helper's window never opened. Since this entry the eye follows slot 35 as well.
## 2026-12-01 - the lens shows the cube written, too dark to see (port starts 02:00 and 02:03); the lens made able to see it

- **Two starts by ExCorvus with the lens on the program's own way to submit** (whiwhi 939c5d1; runs/2026-12-01-0200-port
  and runs/2026-12-01-0203-port). Her words on the start before (01:55): "i did hear the video, yes. but it showed
  black" - the intro played while the program asked no read of the video archive through the storage library (the
  weave does not see plain Windows reads of it in the port; the intro's sound could come from the sound archive).
- **The start of 02:00:58 stopped after 65 seconds** (frame 1544, the program's own crash note in the run's folder): an
  access violation, a write at address 0 at image+0x3259358 (rcx 0), on one of the program's job threads (its unwind
  +0x3d95e49, +0x63e78, +0x4eaa05a, +0x221c29c, +0x2215eca). A place never seen before. Its crash note shows the program
  in its running state with one person in the world (the player, at 0, 0, 1; the camera 3 m behind, looking along y),
  233 streaming requests, 637 MB of its tile heap used. Left standing (one of two starts; the start after it did not
  stop). The lens only copies on the card and changes no answer; that it plays no part is not shown.
- **The start of 02:03:28** ran about 40 seconds and was closed; ExCorvus: "i started it. the lens showed black still."
- **What the lens copied (its numbers, both starts alike):** the volume of 33 x 33 x 33 the cube shader writes held
  bytes that are not zero (59 % of them) at its first copy, at 13 s; every other picture copied was all zero: small
  pictures (64 x 2, 64 x 64, three of 160 x 90) and volumes (8 x 8 x 40, 32 x 16 x 64, 40 x 23 x 32, 32 x 32 x 64,
  32 x 32 x 36, 80 x 45 x 64, 64 x 64 x 64, 64 x 64 x 32). The cube was copied once in each start: the lens went through
  the pictures it had not seen first. So it was written, and shown black: its colours lie far below the brightest the
  window shows, or in its fourth channel. The bet stays open.
- **Built (ExCorvus: "yes change it"):** weave/tools/texture_proof.cpp shows pictures of floating-point colours
  stretched from their darkest to their brightest red, green and blue, and writes each channel's smallest and largest
  value to its numbers (values that are not numbers are counted and left out). weave/d3d12_xs.cpp: a picture whose copy
  held content is copied again in every round and shown each time it has changed, up to twelve times; at most thirty
  rounds.
## 2026-12-01 - the door's layers: a register is given at the start only where no way has written it (ExCorvus: "it needs to 'filter' it by 'layers'"; built, in the port, not started yet)

- **ExCorvus:** "...they are missing the light, aren't they. there is another shader that is a real shader glowing
  sorta from iside the code.. it glows through the textureproof and the frames we see as black." Every lighting picture
  the lens copied is empty, and the 1,240 shaders whose code looks like lighting (entry "what the frames run") do not
  run: the door turns every one of them away, for reading s0 to s3 at their start.
- **Found in the door's own analysis** (the line for s0 to s3 corrected in the build of 01:50; the starts of 01:55 to
  02:03): of those 1,240 only 25 read s0 to s3 before writing them in the order their code is written; 1,214 write them
  first. The door's check counted a register as given at the start when ANY way through the code could reach a read of
  it before a write - also ways the program never takes (for example two divergent regions under the same lanes, the
  second skipped exactly when the first was). The group's shaders have many ends (one to six s_endpgm each) and no
  jumps to addresses. Where ways met, a register written on one way and never on another also made a descriptor
  "differ on the paths", so the same shaders would have been turned away a step later.
- **ExCorvus:** "yes, your recommendation is my idea too. it needs to "filter" it by "layers" sorry i am trying to
  explain the concept to you". Each way through the code is such a layer.
- **Built in the door** (dxil-spirv-xbox fdab0d52, vkd3d-xbox e24be546): besides the registers written on every way to
  a place, the door now also knows those written on some way. A register counts as given at the shader's start only
  where it is read and no way from the start has written it; a register written on some ways and not on others is no
  value the program expects at its start (its compiler leaves no read of a value it never set on a way that runs), and
  it starts at zero there, as every register does. Where ways meet, a register the program is not given takes nothing
  from a way on which it was never written. The registers named by the module's table and those the hardware fills are
  handled as before. The 25 that truly read s0 to s3 first are still turned away, by name.
- **The door's test, 12 of 12:** two new hand-made shaders of that shape (a register written inside a region the lanes
  may skip and read after it; a buffer's descriptor loaded only inside such a region and used after it). Checked the
  other way first: the door before this change turned both away, with exactly the reasons it gave the lighting group
  ("the program reads a user register its table does not name; s0", "... a register at its start that its setup words
  do not give it; s8 s9 s10 s11"). spirv-val accepts all nine shaders made. The shader that reads s0 before anything
  writes it is still turned away.
## 2026-12-01 - the tetromino: a loop with two ways in; each such loop gets a front door (port starts 02:13 and 02:22; built, in the port, not started yet)

- **The start of 02:13:30** (runs/2026-12-01-0213-port; the brightened lens, before the door's layers): the volume the
  cube shader writes holds red, green, blue and alpha from 0 to 1, with 59 % of its bytes not zero, and it was the same
  at every copy (shown once). ExCorvus did not say what she saw in it.
- **The start of 02:22:13** with the door's layers (runs/2026-12-01-0222-port): ExCorvus: "now it flatlined". The
  program stopped 57 seconds in, still in its start-up (its crash note: "Game Init", frame 0): a write at address 0x20
  at d3d12core.dll+0xC0E6D. Windows' system log has no event of the graphics driver. Read in our own built library at
  that place (REA with Ghidra; this PC has no symbols for it and no Windows debugger): dxil-spirv's structurizer, the
  part that turns the door's blocks into SPIR-V's structured loops, in `CFGStructurizer::enter_succ`:
  `find_scope_for_block(node)->visited_continue_block = true` for a block with a way back that belongs to no loop it
  knows (the record's flag lies at +0x20); called from `d3d12_pipeline_state_create` through
  `vkd3d_compile_shader_stage`. The door at 2,048 shaders: 126 made; "a user register its table does not name" no longer
  among the first reasons; new at their top: 207 "reads a thread number its setup words do not give it" (the vector
  side of the same every-way rule; not changed yet).
- **ExCorvus**, on the agent's proposal to fence the error in where it showed: "the errors point away from the cause
  and things that happen later might break the entire system early" - and: "hunt the tetromino, let's get get a
  tetris".
- **The hunt, without the game:** hand-made shaders with the shapes of the loops the lighting shaders are full of, in
  the door's test: a loop that runs lane by lane, an end of the program inside a loop, a skip to the loop's latch, a
  break when no lane is left, an inner loop jumping straight to the outer loop's start, two ways back to a loop's start,
  a jump into the middle of a loop, and the same inside another loop. In the first full run the test program died just
  after printing the name of the break shape; alone and in pairs that shape did not crash: the program's output was
  held in a buffer, and the crash came later. The jump into the middle of a loop crashed it alone, every time, at the
  same instruction of the same function as in ExCorvus's start (Windows' error report gave the place in the test
  program; read there the same way). The piece: **a loop with two ways in**. A program compiled from HLSL never has
  one; the Windows console chip's code can, and the structurizer has no way to place it. (Three of the shapes first
  stopped at the door because the tests themselves read a vector register before writing it; corrected.)
- **Built in the door** (dxil-spirv-xbox, vkd3d-xbox; ExCorvus: "let's get a tetris"): each loop the program can enter
  at more than one place gets one front door. Every way into the loop, from outside it and from inside it, passes
  through a block of its own that notes which way it came (a number in a variable of its own) and goes to the front
  door, which goes on there. The loop is then entered at one place; its blocks, their order of work and the values in
  the registers stay the program's. Found by the loops' strongly connected parts (Tarjan); the loops inside a loop are
  looked at again inside it (ExCorvus: "filter it by layers"). LLVM does the same for such loops (FixIrreducible).
- **The door's test, 20 of 20:** the old door crashed on both loops with two ways in (alone, every time); the new door
  makes them, and the made shader has one structured loop whose head is the front door. spirv-val accepts all 17
  shaders made.
## 2026-12-01 - the press-A screen and the addresses: the calls that name buffers by their address answered by Windows' library (port starts 02:26 and 02:50; built, in the port, not started yet)

- **The start of 02:26:01** (runs/2026-12-01-0226-port), the same build as at 02:22: the same fall inside the
  structurizer, after 12 seconds.
- **The start of 02:50:05 with the front doors** (runs/2026-12-01-0250-port): ExCorvus: "black". No crash: the program
  came through its start-up, and the cube shader ran in every frame. The door at 2,048 shaders: 126 made.
- **Two corrections of the agent's own words:**
  - After the start of 02:22 the agent said that almost no shader was turned away for the four registers any more: it
    had cut off the first line of the door's list. That reason is still the first: 718 of 2,048 (969 at 00:36). The
    entry "the tetromino" repeats the wrong reading ("no longer among the first reasons").
  - The entry "the door's layers" says that only 25 of the 1,240 lighting-like shaders read s0 to s3 before writing
    them. That count went by the order the code is written in, not by the ways it runs; the door's own layer-aware check
    is the right count. 718 shaders read s0 to s3 where no way has written them: they expect something there that the
    Windows console's graphics library puts there before each job and their table does not name. The layers freed
    about 250.
- **ExCorvus:** "why doesn't window's graphics library answer them?" - the agent: everything both libraries have
  already goes to Windows' library; the rest are the Windows console's own calls (its command lists also have a fast
  lane the program writes into, and about forty methods that write a record when it is full; the weave answers those
  shaped like the public calls); a few have a counterpart in Windows' library and name addresses in the program's own
  memory. ExCorvus: "you're fixing forward. the solution is to translate these adresses, isn't it?" - yes: the record
  had said so (weave/d3d12_xs.cpp, the list's slots 41 to 48 "are not answered until those addresses can be turned into
  addresses of PC buffers"), and the weave has turned such addresses into the PC's for constant-buffer and buffer views
  for some time. ExCorvus: "let's test it. hardest frame to draw ever".
- **ExCorvus:** "i have a kinda dumb question.- we are decoding the intro video right? where is the screen with the A
  button in it? that comes beforehand". The press-A screen comes before the intro: in the port start of 2026-11-30
  20:15 she heard the button's sound and then the intro's music, so the program showed that screen, black. It is the
  program's user interface, drawn with ordinary draws; the start of 02:50 shows three of the calls such draws need
  answered "not implemented" (list slots 44, 47 and 48: a drawing shader's root buffer, the index buffer, the vertex
  buffers). Which draws use them is not measured.
- **Built** (weave/d3d12_xs.cpp): the list's slots 41 to 46 (the root constant, read-only and writable buffers of
  calculating and drawing shaders, by address) are answered by Windows' library with the PC's address of the same bytes
  (pc_address_of: the program's memory opened on the graphics card as it is, nothing copied; a constant buffer taken
  as up to 64 KiB, the others as far as the committed memory there reaches, at most 256 MiB); slot 47 (the index
  buffer) the same way, with the length its view names; slot 48 (the vertex buffers) is answered always (until now
  only with the first way switched on). weave\build.cmd 27 of 27.
## 2026-12-01 - the follow: what the program writes into a texture after its view reaches the card's copy (ExCorvus: "a yes that turns into a no when applying the textures"; port start 03:09; built, in the port, not started yet)

- **The start of 03:09:53** (runs/2026-12-01-0309-port), the first with the buffers named by their address answered:
  ExCorvus: "no paint". It ran about 26 seconds; no crash note. The list's slots 44, 47 and 48 were answered with the
  PC's address of the same bytes (a drawing shader's read-only buffer of 128 bytes, an index buffer of 393,216 bytes,
  vertex buffers of 4,080 bytes with 24 bytes a corner); the cube shader ran in every frame, as before.
- **ExCorvus**, before that start: "we have found out so many weird weird that grapics are drawn that we have
  forgotten to include the normal road? xD" - the agent: yes; the drawing shaders were made all along (about
  forty-nine thousand since 2026-11-30), and the buffers they draw with were answered only in the first way's test
  mode.
- **ExCorvus:** "i think we somewhere weaved in a yes that turns into a no when applying the textures or smth". In the
  record: a view of a texture whose bytes lie in the program's memory (an archive texture behind the page record, or a
  texture the program made itself) is answered with a PC texture filled from those bytes at the moment the view is
  asked; whether the program writes into them after that was not measured (2026-11-29, and the weave's own comment at
  the program's own textures). The view is answered yes, and what the program writes later never reaches the card. In
  the start of 03:09 the weave filled 319 PC textures that way (59 the program made itself, 6 of them all zero when
  asked; 260 from the archives), 72.6 MB in rows.
- **ExCorvus:** "that is also what crashed the tool earlier, not? because it was meant to write something about the
  picture but this in't just black in code this is literal void". The record's fall of that kind: in the port start of
  2026-11-30 16:50 the program asked eight times for the place of the video's pictures (Map), the weave refused, and
  the installation's own video library wrote at address 0 shortly after (that it wrote where Map gave no address is an
  inference). Since that evening Map gives the place of those bytes on the pool's own pages, and the library has not
  fallen again. The fall of 02:00 tonight was also a write at address 0, on one of the program's job threads; what it
  was writing is not known.
- **A plain no in the same start:** 150 of the 512 texture views asked were not answered, each by name: 120 volumes
  from the archives (only flat ones were proven), 25 stacks and cubes from the archives (2 to 156 slices), 6 views in
  the shared-exponent colour format (67) of a target the program draws into as 32-bit whole numbers (42), whose PC
  texture allows only its own family, and 1 texture whose levels the address library and the PC device count
  differently. Those views stay empty: a shader reading one reads zero.
- **Built** (ExCorvus: "build yes"; weave/d3d12_xs.cpp, file_textures::follow): every texture the weave fills from the
  program's memory is followed. Once a second its bytes are read again, the way they were read the first time (through
  the page record, or in ordinary memory after Windows says they can be read), and compared with a print of all the
  bytes copied last. A texture whose bytes changed is put into rows again by the same rule and copied onto the card at
  the program's next submission to a drawing queue, on that queue, before the program's lists (list slot 35, and the
  public slot 10): after everything the program handed over before, before everything it hands over after. At most a
  gigabyte of the program's bytes is read in one look, at most 256 MB of rows go in one round. The log names the first
  sixteen textures that changed, each look that found changes (the first twelve) and every look numbered by a power of
  two, and the rounds copied. Nothing of the program changes. What is not the same as on the Windows console: the card
  sees a write up to about a second later, and a calculating job on another queue may read such a texture while the
  copy writes it. weave\build.cmd 27 of 27.
## 2026-12-01 - the archive's volumes, stacks and cubes answered by AMD's rule; the follow's first round (port start 03:31; built, in the port, not started yet)

- **The start of 03:31:25** (runs/2026-12-01-0331-port), with the follow: ExCorvus: "i only started it very quickly to
  collect a log". The follow read every texture filled from the program's memory again once a second: at 20.5 s, 325
  textures (73 MB) in 0.05 s, none changed. At 23.6 s, twelve archive textures that had been copied a moment before
  (at 23.4 and 23.5 s) while all their bytes were zero held their bytes: four of 4 x 4 in format 71, eight of 16 x 16
  or 16 x 8 in format 28. The follow's first round copied them onto the card at 23.7 s, on the program's drawing queue.
  So the program asks for the view of an archive texture before its bytes have arrived, and they arrive just after:
  ExCorvus's "yes that turns into a no", seen for those twelve. The other textures did not change while the start ran.
- **ExCorvus:** "let's build it" - the agent had proposed to answer the views still refused by name: the archive's
  volumes, stacks and cubes, 145 of the 150 refused views in the start of 03:09.
- **Built:**
  - weave/addr_bridge.cpp (whiwhi_addr.dll, rebuilt by scripts/setup_addrlib.ps1 from the same source as before): the
    library's own check also compares, element by element, the rows copied out of made-up volumes in the three kinds
    of layout a volume may have on this GPU generation (a thick 64 KiB mode, a thick 4 KiB mode, a thin 64 KiB mode)
    and out of stacks of three slices (a 4 KiB and a 64 KiB mode) with the place AMD's library names for each element.
    The check holds.
  - weave/d3d12_xs.cpp: a view of a texture behind the page record is answered for stacks (type 3 with more than one
    slice; a cube's six faces are six slices of one) and volumes (type 4) as for flat textures: each level of each
    slice, and each layer of each level's depth of a volume, put into rows by AMD's rule; a PC texture of the same shape;
    the view the program described, after its dimension, levels and slices were checked against that texture (the
    same check as for the textures the program places itself), written where the program named. The follow follows
    them too. The log names the first eight volumes and the first eight stacks answered; the summary counts both.
  - Still refused by name: a view in the shared-exponent colour format of a target the program draws into as 32-bit
    whole numbers (6 in the start of 03:09), and a texture whose levels the address library and the PC device count
    differently (1: the weave's bridge halves a block-compressed texture's blocks for each level, the PC device halves
    its pixels and counts the blocks after).
  - weave\build.cmd 27 of 27.
## 2026-12-01 - the program's picture of the game read as light, and views of no texture; where the program keeps FSR (port start 03:45; read in the program file; built, in the port, not started yet)

- **The start of 03:45:02** (runs/2026-12-01-0345-port), with the archive's volumes, stacks and cubes: ExCorvus: "black
  screen still, go ahead and read it". Of the first 512 texture views asked, 505 were answered: all 120 volumes (17 x
  17 x 17 in format 10, layout 0x105) and 23 stacks and cubes (among them 53 slices of 32 x 32 and 26 cubes of 32 x 32
  in format 98, and 32 slices of 64 x 64 in format 56). Still refused: six readings in format 67 of a picture of
  2560 x 1440 in format 42, and the one texture whose levels are counted differently. Later in the start four kinds
  were refused for the first time: views of no texture ("no address"), a texture the program made itself in AMD's
  arrangement in ordinary memory, a texture only part of whose pages the program had shown, and a texture of type 2
  (a line). The follow copied 15 textures again (12 of them all zero when first copied). No draw was held for a
  missing pipeline.
- **The picture of 2560 x 1440 in format 42** (32-bit whole numbers; marked render target and writable) is drawn into
  by the program and read as colours of light in format 67 (three 9-bit numbers with a shared exponent). 2560 x 1440
  for a window of 3840 x 2160 is the size FSR's "quality" ratio gives (inference). The weave made it as the PC device's
  own texture with no other format named, and Windows' library allows a view in another format only for the formats
  named when the texture is made; so the six readings were refused.
- **ExCorvus on FSR:** "i mean, are you not making FSR use the upscaling?"; "you potato included fsr without including
  fsr x)"; "it probably expects FSR to be running while the game starts..."; "FSR-FG. "make fsr"(normal frame) "run
  fsr on a frame"(frame consiting completely of fsr) "ask fsr questions" (to create this frame)"; "ah, we are just
  weaving in FSR correctly. good that we didn't start to create our own upscaler".
- **Read in the program file** (rule 7: the record did not say where the program makes its upscaler; the port's copy
  of the executable, read-only, with the record's own reader measure/pe_image.py). The four FidelityFX imports (slots
  0x6793fc8 create, 0x6793fd0 destroy, 0x6793fd8 dispatch, 0x6793fe0 query) are reached only through the jump pieces
  0x5f3ff90 to 0x5f3ffc0, from five functions that are entries 2, 3, 8, 12 and 13 of one table of methods at 0x6300b50:
  fn 0x28ef1d0 makes the upscaler (the public upscale description, type 0x10000, with a backend description 0x1000002
  holding the device), then asks the jitter phase count (0x10004) and loads the program's own effect "FSRCreateMasks";
  fn 0x28ef470 destroys it; fn 0x28ef560 asks the jitter offset (0x10005); fn 0x28ef700 runs the upscale (0x10001);
  fn 0x28f0610 asks 0x10008. Every type is of FSR's upscaling family, none of frame generation (the loader names
  amd_fidelityfx_framegeneration_xbox.dll, which is not in the installation; 2026-11-28). fn 0x28ef1d0 checks nothing
  before its create call, so the program never entered it in any start, and it never asked even the jitter question
  that comes before each frame drawn for FSR: its drawing with FSR never began. Nothing in the file names the table (no
  rip-relative reference, no address, no 32-bit number), so who builds the object cannot be read in the file.
- **Built** (ExCorvus: "build it, we're there soon, i think"):
  - weave/d3d12_xs.cpp, device slot 133: every texture the PC device makes for the program, except a depth texture, is
    made with every plain format of its size that the PC device has for textures (asked of Windows' library; typeless,
    depth and block formats left out), as the Windows console reads a texture in any format of its size. The view rule
    follows it: such a texture is read in any of those formats, drawn into as a target or not (until now a target only
    in its own family). So the six readings of the picture of 2560 x 1440 are answered.
  - A view of no texture is answered with Windows' public null view, whose reads give zero, written where the program
    named; until now refused ("no address").
  - weave\build.cmd 27 of 27.
## 2026-12-01 - what the frames run is complete, of the 64-lane kind; the rectangle look (port start 04:18; built, in the port, not started yet)

- **The start of 04:18:00** (ExCorvus: "back", read as black): every texture the PC device made for the program was
  made with its list of formats (none refused); 511 of the first 512 texture views were answered, the views of no
  texture with Windows' null view. FSR: no call. The lens copied 36 of the program's own pictures (the targets and
  writable textures it makes at device slot 133): 35 were all zero, only the colour cube held anything.
- **The four registers (s0 to s3):** ExCorvus: "we are throwing raw shaders at my gpu basically. you discovered that
  they are actually a pair of 2. one is 32bit and one is 64 bit. right?"; "the 64 bit ones are meant for amd and the
  32bit ones are the nvidia implementation"; "already woven in"; "no wait before going ahead. you are not looking at
  the full picture. you are reading it as an xbox program, in a way it is, but i mean that the nvidia implementation
  is already woven into it. even if the hardware doesn't utilize it-> to us it's useless".
  Counted in the door's analysis of that start: of the 851 calculating shaders turned away because they read a user
  register their table does not name, 696 read s0 and s1 together and are of the 32-lane kind, 24 of the 64-lane kind;
  a 32-lane shader keeps a lane mask in one register, so that pair is a 64-bit number (an address, by inference). Every
  shader of the program is AMD machine code for the Windows console's chip, of both kinds.
  The frames: the three calculating shaders the program runs in every frame (61950e6e1940cd3d, the colour cube;
  6d51d83449b86609; 5eaa4b9c0dbe2b24) are all of the 64-lane kind, made by the door, and run on the card; the frames ask
  for no other calculating job, none is held. So, as ExCorvus said, the refused 32-lane shaders are not what the
  frames wait for, and their four registers were left alone. (The door's own summary counts "0 made" since vkd3d's
  pipeline cache holds what the door made before: those shaders never reach the door again.)
- **Each frame is complete for what the program does:** three calculating jobs and one rectangle over the whole
  picture, nothing refused, nothing held; and the picture is black.
- **ExCorvus:** "yes, we should look at the rectangle".
- **Built** (weave/d3d12_xs.cpp, namespace look; on with the lens's eye, the file %LOCALAPPDATA%\whiwhi\lens-written):
  every view written through this library is noted by the handle the PC library was given (which picture: its size,
  format, the program's address, the way it was made - an archive texture, volume or stack, a texture the program made
  itself, the texture it placed at that address, a view of no texture, a view made at device slot 18 to 21; or a
  constant buffer with its address and size), and the program's copies of descriptors (device slots 23 and 24) carry
  the notes along. On each command list the render targets and the graphics root arguments are kept (tables, root
  constants, buffers by their address). At the rectangle's draw ("[rectangle look]" lines, the first four rectangles
  and every power of two up to 4096): what it draws into, and for each root parameter of its drawing shaders the first
  eight places of a table, the constants, or a buffer by its address, with the first numbers of constants as they lie
  in the program's memory then (read directly, or through the page record). Words only; nothing the program is
  answered changes. weave\build.cmd 27 of 27.
- **ExCorvus:** "are there things you can commit into measure still? i know we already have solved all of the issues,
  but we found approaches idfferently somewhere" - three readings of the program file are not repeatable from
  measure/ yet (where the program keeps FSR; where the length of the streaming range comes from, 2026-11-30; the
  program writes no hardware command words itself); to follow while ExCorvus starts the port.
## 2026-12-01 - three readings of the program file made repeatable (measure/), and one correction

- **ExCorvus:** "are there things you can commit into measure still? i know we already have solved all of the issues,
  but we found approaches idfferently somewhere"; then "ok write". Three readings of the program file had been made
  with tools that are not in the repository or print the program's instructions; each is now a script in measure/
  that checks the result on one's own copy of the game, read-only, and prints only what is the same or different.
  Each was run on the port's copy of the executable (1.0.2.1): all the same.
  - measure/fidelityfx.py (21 checks): where the program keeps FSR (this night's entry "the program's picture of the
    game read as light ... where the program keeps FSR"). Also checked: the backend description holds the device the
    program keeps at 0x8759d00, a third description of type 0x1000b is written in the same function (whether the three
    are chained is not read), and the eight-byte description types the five functions write are exactly 0x10000,
    0x10001, 0x10004, 0x10005, 0x10008, 0x1000b and 0x1000002.
  - measure/streaming_range.py (13 checks): the entry of 2026-11-30 "where the length of the range at the stop comes
    from". Also checked: fn 0x4ecc940 fills the texture description itself (dimension 3) and writes eight zero bytes at
    its +0x28, the sample quality and the layout (+0x2c): that is how the layout is "left at 0" before the device is
    asked; before it, the texture library's chooser (XGSuggestSwizzleMode) is asked.
  - measure/command_words.py (2 checks): the program's code holds none of the words that begin the commands of AMD's
    public command format that set a shader's registers or start work (SET_SH_REG, SET_SH_REG_INDEX, SET_CONTEXT_REG,
    SET_UCONFIG_REG, LOAD_SH_REG, DISPATCH_DIRECT, DISPATCH_INDIRECT, EVENT_WRITE), at any byte position; words of the
    shape of a few other kinds appear a handful of times (NOP 62, SET_SH_REG_OFFSET 3, DRAW_INDEX_AUTO, DRAW_INDEX_2 and
    WRITE_DATA once each) and are not read as commands. So what the Windows console's system puts into a calculating
    shader's first registers (s0 to s3) is not written by the program's own code.
- **Correction of the entry of 2026-11-30** ("the storage device's method +0x228 (fn 0x4ffd520)"): the method +0x228
  is fn 0x28c9730, the entry +0x228 of a table of methods at 0x62fc550; it calls fn 0x4ffd520, the function that builds
  the storage requests, which is named in no table of methods. Found when the script checked the sentence as written
  and it did not hold.
## 2026-12-01 - the rectangle look's first words (port start 04:47; built, in the port, not started yet)

- **The start of 04:47:07** (runs/2026-12-01-0447-port; about 54 seconds, no crash note), with the rectangle look. At
  every rectangle it reported (1 to 4, then every power of two up to 1024): the rectangle draws into a texture of
  3840 x 2160 in format 28 that the program placed at an address of its own (0x1f6cbf50000 at first; from about 26 s,
  0x23b40ad0000), as a render target made at device slot 20, with a depth target of 3840 x 2160 in format 19 (read as
  20, made at device slot 21). Its drawing shaders get one root parameter: a table in a heap of type 0. None of that
  table's first eight places held a view the look had noted. The look did not yet follow two ways of writing a place:
  the buffer views of device slot 70, and descriptors the program copies itself; so whether the places are empty is
  not known from this start.
- **The program's displayable surfaces** are made at device slot 127: two of 3840 x 2160 in format 28, each with a
  block of the memory library (0x2379da90000 and 0x2379fa40000). By their addresses they are other objects than the
  pictures the rectangle draws into. Which surface PresentX shows was not noted.
- **Built** (weave/d3d12_xs.cpp, the look): the buffer views of device slot 70 are noted too; for a table place with no
  note the look says whether the place's 32 bytes in the heap's memory (the program's own, which the card reads) are
  zero or not; and at the first four presents and every power of two up to 4096 it says which surface PresentX shows
  and whether it is the picture the last rectangle drew into. Words only. weave\build.cmd 27 of 27.
## 2026-12-01 - the press-A screen's background; one picture for one memory (port start 04:58; built, in the port, not started yet)

- **The start of 04:58:27** (runs/2026-12-01-0458-port), with the rectangle look comparing the presented surface:
  ExCorvus: "it started, i played it for a minute and at some point it showed the background of the screen with the A
  button". The first picture of the program's own on her screen.
- **What the look said:** every sampled present shows one of the program's two display surfaces (device slot 127,
  3840 x 2160, format 28; their blocks at 0x2159fa40000 and 0x215a19f0000, shown in turn), and none of them is the
  picture the last rectangle drew into: the rectangle draws into a texture of the same size and format that the
  program placed at an address of its own (device slot 133; 0x1d47df50000, from about 26 s 0x219292a0000). No copy of
  that picture onto a display surface was seen. The places of the rectangle's table hold descriptors (their bytes are
  not zero) written by a way the look does not follow - by the program's own copies, by inference. So the press-A
  background was drawn straight onto a display surface by another draw, and the rectangle's picture never reached the
  screen.
- **The addresses:** the program's page pool is at 0x215a6b50000 (6,236 MiB); the surfaces' blocks lie just below it;
  the rectangle's pictures lie elsewhere. By address none of them meet.
- **ExCorvus:** "could it be that you apply the fixes where the game stops or something? instead of at the source" -
  the agent: yes, that is the pattern: the weave keeps two of many things the Windows console has one of (the program's
  bytes and a copy on the card; a display surface and a separate picture to draw into) and the fixes then close the gap
  downstream (the follow is one of them). - "we have decoded that before. what the 2 parts are" - the record: the
  program's memory has two views and one page can be mapped at two addresses (2026-11-26/27); a view is an address and
  a description, "so both are the same memory; on the PC the view has to attach to the texture that already exists, not
  to a new one" (2026-11-29); the drawing targets exist twice (2026-11-29); the display surfaces' memory is a block the
  game budgets, requested and left unused by the weave (2026-11-26). - "they don't need to match at first glance, they
  need to match in the end".
- **Built:**
  - weave/xmem.cpp, xmem.h: whiwhi_xmem_page_number(address) names the physical page the memory library mapped at an
    address of a region physical pages are mapped into (or none). weave/tests/test_xmem.cpp: one page mapped at two
    addresses is named the same at both; none where no page is mapped or outside the library's regions.
  - weave/d3d12_xs.cpp (one_memory): the memory an address ends at - through the page record to the pool when it lies
    in the view for the graphics side, then the physical page behind it; an address with no physical page behind it
    ends at itself. Each display surface is noted with the memory its block's first and last byte end at
    ("[one memory]" lines). A texture the program places for drawing into whose first and last byte end at a surface's
    memory, with the same size and format, is handed that surface's PC picture: one picture for both names. The first
    twelve such textures say either way whether they met a surface's memory (device slot 133 lines).
  - weave\build.cmd 27 of 27.
## 2026-12-01 - one picture for one memory taken out again: a trap of our own (port start 05:15)

- **The start of 05:15:28** (runs/2026-12-01-0515-port), with one picture for one memory in the port. ExCorvus: "no
  picture". The weave's lines: both display surfaces' blocks end at themselves (no physical page of the memory
  library behind them), and every texture the program placed for drawing into ends at itself, where no display
  surface lies. Nothing was attached.
- **ExCorvus:** "i have read in your thoughts that you are confused about there being graphic memory heaps but what
  are the rules". The rules: [ATTRIBUTION.md](ATTRIBUTION.md) item 3, "what i realized was not that they share a
  memory pool, but that it doesn't matter that they don't share one, due to the cpu doing all the job anyways" and "a
  pc graphics card can't draw anything. the cpu pushes it into it"; item 4, the game's own code arranges its heaps;
  [AGENTS.md](AGENTS.md) rule 10, the heaps of every frame are the frames the program throws at the graphics card.
  The step asked whether two names share one memory, which by her correction of 2026-11-30 is not what counts: the
  agent's reasoning had sorted the program's memory and the card's memory into two places again.
- **ExCorvus:** "i suspected it. undo the last thing before we go along, it is a trap we built ourselves."
- **Taken out**, the files as they were before the step (whiwhi 3b10517): weave/xmem.cpp and xmem.h (the physical
  page behind an address), weave/tests/test_xmem.cpp (its check), weave/d3d12_xs.cpp (one_memory: the display
  surfaces noted with their memory, a texture placed for drawing into handed a surface's picture). The entry above
  ("the press-A screen's background; one picture for one memory") stays as it was written.
## 2026-12-01 - the frames on the screen's beat: attached to Windows' frame rate (built, in the port, not started yet)

- **ExCorvus**, after the agent's account of where the weave still answered in Windows' place on the way to the
  screen: "yes build the thing. attach it to windows framerate".
- **What was the weave's own until now:** the frame clock (device slots 78, 79 and 80) was a timer of the weave's, on
  Windows' clock but not on the screen ([docs/SEQUENCE.md](docs/SEQUENCE.md), strand T: OWN). The present went to the
  swap chain with sync interval 0, which the PC library shows at once, between two refreshes. The frame statistics
  (device slot 81) named a shown time only for the presents the swap chain reported as its newest when the next
  present came (SEQUENCE: NO).
- **Windows, on this PC:** the main screen, which the program's window covers, is on the graphics card the device
  runs on (Windows' output `\\.\DISPLAY1`, 3840 x 2160), at 60 Hz. The program sets an interval of 33,333
  microseconds: two refreshes.
- **Built**, weave/d3d12_xs.cpp:
  - the screen's beat: at the program's first SetFrameIntervalX the weave asks Windows for the output of the screen
    the program's picture goes to (the output the program names, else the main screen's output on the device's own
    adapter) and for Windows' refresh rate of that screen. A thread of the weave's waits for each refresh of that
    screen (IDXGIOutput::WaitForVBlank) and counts it; every n-th refresh begins a frame, n being the program's
    interval in whole refreshes (the nearest, at least one). WaitFrameEventX hands out the frames by the same rules as
    before, now as the screen begins them; an event comes its offset after the refresh that began its frame. Should
    the screen give no refresh, the next one is counted on Windows' refresh period; should no frame begin for four
    frames while the program waits, the wait begins the next one itself; both are said in the log. The weave's timer
    stays only for the case that Windows gives no output for the screen.
  - the present: sync interval 1, so the swap chain shows the program's picture at the screen's next refresh, as the
    Windows console's screen shows a presented plane at its next refresh.
  - the frame statistics: the swap chain's report of the presents shown is read at every refresh, so each present
    shown gets its time. Type 0x100 is still not answered.
  - new log lines: "the screen's beat: ..." (which screen, Windows' refresh rate for it, how many refreshes the
    program's interval is); "WaitFrameEventX: ... (on the screen's beat)".
  - weave\build.cmd 27 of 27.
## 2026-12-01 - the screen surface on its own block: no longer held twice (built, in the port, not started yet)

- **The rectangle look of the port start of 05:15:** the program draws its rectangle into a texture it places at an
  address of its own (device slot 133) and presents a screen surface it made at device slot 127; every present said
  "it is NOT the picture the last rectangle drew into". The program names that screen surface at its present itself.
- **ExCorvus:** "they aren't meant to be pushed into the different memoryheaps, not that the memory the game and the
  weave create independently aren't allowed to draw the frame together which then lands in the ram-vram
  memorypool". And on what fills the screen surface: "the calculating shaders are coming from the other part of the
  picture. it's drawn by thousands of tiny shaders. but let's build it".
- **What was held twice:** the program creates its two screen surfaces (3840 x 2160, format 28, flags 0x300005: drawn
  into and written by shaders, made in the writable layout) and the weave asked the memory library for each one's
  block, as the console's graphics library is inferred to, then made the PC surface in the PC device's own memory
  beside it. The block stood empty (listed since 2026-11-26 among the answers that say yes with less behind them).
- **Built**, the vkd3d fork (e9a1fc1e): a texture in rows on memory or on a heap may be drawn into and written by
  shaders, where its description allows it and the driver says it can for that format in rows (each "no" is said
  with the format); a depth target is still refused; and a texture on memory takes no memory past its own rows.
- **Built**, weave/d3d12_xs.cpp (d5ec459): device slot 127 asks for the block first, and the fork makes the screen
  surface on it, in rows, read through the page record first as every picture on the program's memory is. On its
  block it is what such a picture is: its address is that memory (Map, the GPU address), and a view the program asks
  for at that address names the surface. Where it cannot be made there, the log says why and the surface is the PC
  device's own as before. The block is given back only after the PC surface has let go of it.
- **Not known:** whether the program's picture reaches the screen surface once it lies on its block. New log lines:
  "device slot 127: the screen surface ... lies on its own block" or "... is NOT on its block ...: <why>"; the
  present look says "lying on" or "beside" a block.
- In the port since 07:02 (weave_files.txt). weave\build.cmd 27 of 27.
## 2026-12-01 - why FSR is never made: on a Series X the program takes its own upscaler (read in the program file)

- **The start of 07:04:27** (the screen surface on its own block): both screen surfaces lay on their blocks; no
  picture (ExCorvus). Each frame: one rectangle and three calculating jobs (61950e6e1940cd3d, 6d51d83449b86609,
  5eaa4b9c0dbe2b24), all run on the card, nothing held, no draw held, no indirect command of type 105 run. The list
  methods still not provided (slots 62, 70 to 72, 74, 75, 126, 131, 132, 142, 146), by their reports
  (workbench/refusals/refusal-reports, read for their program-file facts only): drawing settings, the program's own
  records, memory for the lists; none of them moves a picture. The program presents its two screen surfaces in turn;
  the rectangle draws into one and the same picture of its own every frame. So something takes that picture into the
  screen surface each frame, and that is missing from the frames. The first 47 seconds of this start went to the
  driver making the drawing pipelines again (most likely its cache belonged to the graphics library before).
- **A correction of the entry "the door's layers":** it said "a user register its table does not name" was no longer
  among the first reasons after the layers. The door's summaries of every start since say otherwise: about 1,040
  before the layers, about 716 to 760 after, and first in every start.
- **Read in the program file** (rule 7; the port's copy, read-only, with measure/pe_image.py; the agent's scripts
  stay on the PC because they print instructions):
  - The FSR object with the method table at 0x6300b50 is a global object (rva 0x7b98e08) built at start-up by a piece
    of code that the exception directory does not list (0x56d9c20; it writes the table's address at 0x56d9c3e). The
    entry of 2026-12-01 "where the program keeps FSR" looked only in code the directory lists, so it found no one who
    names the table.
  - A chooser (fn 0x7e93b0) hands out an upscaler by kind: kind 7 that FSR object (set up once by fn 0x56d9bc0), kind
    6 a second global object (rva 0x7b99040, method table 0x6300bf0, built by fn 0x56d9d80 through fn 0x7e9490),
    anything else none. The two tables have the same shape; FSR's "make" is entry 2 (fn 0x28ef1d0), kind 6's is fn
    0x13f3f60; FSR's per-frame upscale is entry 12 (fn 0x28ef700), kind 6's is fn 0x28f1ea0 (7,804 bytes, the
    program's own pass through its effect system).
  - The kind (fn 0x7e93f0): 7 only when fn 0x75140 answers yes and bit 0x40 of a settings word (filled once by fn
    0x56dcf00) is set; otherwise 6. fn 0x75140 asks the device type once (fn 0x55deb88) and answers yes when it is 6,
    the public XSystemDeviceType of the Xbox Series S (Lockhart). Windows answers 7, the Series X, from the value
    ExCorvus put into Windows on 2026-11-30 (the program's crash note: "Conole Type: Anaconda").
  - fn 0x575a080 makes an upscaler the active one: it keeps the kind (0x7b98498), sets a flag (0x7b98468), calls the
    object's "make" (entry 2) and keeps the object (0x7b98478). It is called from fn 0x290b210 and fn 0x290b2a0, both
    with the kind fn 0x7e93f0 gives.
  - So on a Series X the program makes and uses its own upscaler (kind 6), never FSR: FSR's "make" not being entered
    in any start is what the Windows console does in this machine's place. Small helpers call methods of the active
    upscaler (+0x28, +0x38, +0x40, +0x58, +0x70, +0x78, +0x80); none calls the per-frame upscale (+0x60) directly: it
    is called through the object handed on, which the file does not show.
- **Not known:** whether the program calls kind 6's per-frame upscale in the port's frames, and whether that pass is
  what writes the screen surface.
## 2026-12-01 - a Series S: the screen surfaces' block, and its size answered as the program was told (port start 07:29; built, in the port, not started yet)

- **ExCorvus:** "series S is fine". Windows' value ConsoleMode = 0x60 (the program's fn 0x55deb88 reads it as device
  type 6, the Series S), put into Windows by her with WORK\storage\"Windows answers Xbox Series S.reg" (the Series X
  file stays beside it to go back).
- **Her start of 07:29:02:** "it crashed straigh away". The program's crash note: "Conole Type: Lockhart", "System
  Init", frame 0. It stopped itself 2.6 s in at its own breakpoint image+0x247af2d, in fn 0x247ad10, the function that
  makes the screen surfaces. As a Series S it makes four (two of 3840 x 2160 with console flag bits 0xc00000, two of
  1920 x 1080), a Series X two. Before each it asks the graphics library for the surface's size (device slot 25,
  answered with the Windows console's own arrangement: 33,423,360 and 8,847,360 bytes) and sizes one block from it;
  read at the stop: after making them it adds what stayed unused in that block to a global word and stops when the sum
  is above 0x1fffff (2 MiB). The weave asked the memory library for each surface's plain pixel size (33,177,600 and
  8,294,400 bytes); as a Series X the rest stayed under 2 MiB, as a Series S it did not.
- **Built** (ExCorvus: "build it"; weave/d3d12_xs.cpp, c6ae2a1): device slot 127 asks the memory library for the size
  it answered for the same description at slot 25 (the surface's rows lie at the block's start); where that answer
  does not hold the rows, it says so and asks for the rows. weave\build.cmd 27 of 27. In the port (weave_files.txt).
## 2026-12-01 - the first FSR the program ever made, refused by the driver for one word (port start 07:33; built, in the port, not started yet)

- **Her start of 07:33:51** with the screen surfaces' blocks of the told size: ExCorvus: "nope, it's like our fixes from
  earlier are gone again". Measured: the program passed its block check, made its four screen surfaces, presented
  1920 x 1080 surfaces from 5.9 s, and at 14.6 s **made FSR for the first time in any start**: create #1, descriptions
  0x10000 (the upscaler: render size up to 1280 x 720, output 1920 x 1080, flags 0x29) -> 0x1000002 -> 0x1000b. The
  AMD driver's library (amd_fidelityfx_dx12.dll) answered 1 (FFX_API_RETURN_ERROR): no FSR was made. The program does
  not test that answer (fn 0x28ef1d0); it asked next for the jitter phase count (0x10004) of the FSR it was not given,
  and the driver's library read at 0 (amd_fidelityfx_dx12.dll+0x15c3): the fall, two steps after its cause. Nothing of
  the earlier work was gone: every library in the port was the build, only d3d12_xs.dll new. As a Series S the program
  walks the road of FSR, which no start had walked.
- **The one word:** AMD's public headers (FidelityFX SDK, ffx_api.h, dx12/ffx_api_dx12.h, upscalers/ffx_upscale.h):
  the PC's description of the graphics device is type 0x2 (FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_DX12), a header
  and then the ID3D12Device; 0x1000b is the public upscaler version description (FFX_API_CREATE_CONTEXT_DESC_TYPE_
  UPSCALE_VERSION; the program gives version 0x1001001). The program writes its device description as type 0x1000002
  with the same shape (fn 0x28ef1d0: header, then at +0x10 the device kept at 0x8759d00); in AMD's public numbering the
  top byte 0x01 is the Vulkan backend's.
- **Built** (ExCorvus: "build it"; weave/d3d12_xs.cpp, 91cbfb3): the FSR border hands a description of type 0x1000002
  on as 0x2, beside swapping the device for the PC's; the log line counts it ("device description(s) in the PC's
  word 0x2"). weave\build.cmd 27 of 27. In the port (weave_files.txt).
## 2026-12-01 - the driver's FSR and the port's device do not meet (port start 07:40)

- **Her start of 07:40:18** with the device description in the PC's word: "crash". The program's "make FSR" (fn
  0x28ef1d0, its call at 0x28ef2cc) went through the weave's border into the AMD driver's library
  (C:\Windows\System32\amd_fidelityfx_dx12.dll, 1.0.1.39157), which got past the descriptions this time and went on
  into amdxc64.dll (the AMD D3D12 driver's own extension library, DriverStore): an answer 0x80004005 in r8, then a read
  at 0x18 inside amdxc64.dll at 14.3 s; the call never came back, so no "[fidelityfx]" line. Crash note: "Game Init",
  frame 0.
- **Why:** the driver's FSR library works together with AMD's own D3D12 driver (it asks amdxc64.dll about the graphics
  device it was given). The graphics device of the port is vkd3d-proton's (vkd3d-xbox, D3D12 on Vulkan; its log:
  "vkd3d-proton - build: 1fa71c16"), not AMD's D3D12 driver's, and amdxc64.dll finds no driver of its own in it.
  Windows on this PC has only that D3D12 FSR library of the driver (no Vulkan one in System32). So the driver's FSR
  and the port's device do not meet; a word at the border cannot change that. Left standing; nothing built.
## 2026-12-01 - the program's FSR goes to AMD's Vulkan FSR (built, in the port, not started yet)

- **ExCorvus:** "vulkan FSR. the console fsr, might wall against the driver"; "go ahead".
- **AMD's Vulkan FSR:** AMD's FSR SDK release v2.4.0 (2026-10-28; FSR Upscaling 4.1.2 with FSR 3.1.6 where the card
  has not the newer, Vulkan at parity with D3D12), the signed amd_fidelityfx_loader_vk.dll and
  amd_fidelityfx_upscaler_vk.dll (Authenticode valid, Advanced Micro Devices), kept in E:\third_party and placed beside
  the program in the port; AMD's binary licence (NOTICE.md). Its public words (ffx_api_vk.h, ffx_api_types.h): the
  device description FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_VK (0x1000003: header, then VkDevice, VkPhysicalDevice,
  vkGetDeviceProcAddr); a picture FfxApiResource {handle, description of AMD's neutral format numbers, state}; a
  dispatch's command list a VkCommandBuffer.
- **vkd3d's interop device** (the fork's include/vkd3d_device_vkd3d_ext.idl, ID3D12DXVKInteropDevice1): the Vulkan
  handles of the device, the VkImage/VkBuffer and VkFormat behind a resource, and BeginVkCommandBufferInterop, which
  hands out the VkCommandBuffer a command list is recorded into after letting go of the state vkd3d tracks for it
  (libs/vkd3d/device_vkd3d_ext.c: decay of the tracked state, all state invalidated).
- **Built** (weave/d3d12_xs.cpp, weave/own_process.cpp; 5d163f4): own_process points the program's FidelityFX imports to
  the border when amd_fidelityfx_loader_vk.dll lies beside the program; the border loads that loader from the
  program's folder and hands it a copy of each description chain in which the program's device description (0x1000002)
  is Vulkan FSR's with vkd3d's Vulkan device, each picture or buffer of the weave's its VkImage or VkBuffer, the
  command list in a dispatch's own field its VkCommandBuffer (opened for Vulkan work, closed after the call), and
  anything without a Vulkan object behind it is counted and said. weave\build.cmd 27 of 27. In the port
  (weave_files.txt): d3d12_xs.dll, xmem.dll, and AMD's two libraries; the port's d3d12core.dll is the fork's e9a1fc1e.
- **The risk said before the start:** FSR records its work into the middle of vkd3d's command buffer; vkd3d tracks each
  picture's state one way and FSR another, and they may disagree.
## 2026-12-01 - FSR made: the Vulkan FSR's yes; the next wall is the program's texture pool (port start 07:52; built, in the port, not started yet)

- **Her start of 07:52:18:** "crashed". The weave's lines: AMD's Vulkan FSR loader loaded from the port; vkd3d's Vulkan
  objects handed out; at 14.5 s **create #1 answered 0 by AMD's Vulkan FSR** (the device description as Vulkan FSR's,
  render size up to 1280 x 720, output 1920 x 1080): the first FSR the program has ever had; query #1 (0x10004, the
  jitter phase count) answered 0. The program's crash note: "Game Running", frame 3, 15 s - the first Series S start
  in "Game Running".
- **The stop:** at 16.0 s the program's own breakpoint image+0x2473e88 in fn 0x2473e20, the texture pool's builder
  (workbench/bastards/BASTARDS.md: the one-time job fn 0x3239250 -> fn 0x2473850 makes the pool's textures through fn
  0x2473e20, which hands out 64 KiB pages over the frame's phases). Read at the stop: it asks fn 0x1a0da90 for the
  pool's need and stops when that is above its room, the global page count at 0x75eaeb8 x 64 KiB. Needed 0x14000000
  (320 MiB), room 0x12900000 (297 MiB). The room is written once by fn 0x5b056a0 from fn 0x1d488a0, one of the
  functions that ask fn 0x75140 (Series S or not): a Series S amount. fn 0x1a0da90 takes for each texture its size and
  alignment (fn 0x51fbd80 -> fn 0x4ecc7f0 -> fn 0x4ecc940, which asks the graphics device: the weave's answer at device
  slots 25 / 108, weave_allocation_info), rounds every size up to the largest alignment among them, and gives the
  largest sum of the textures alive in one phase of the frame. On the Windows console the pool fits its room; here the
  weave's answers make it about 8 % too large. Which answer: not known (the log keeps the first dozen; four 1 x 1
  textures answered in rows, as in the Series X start, are too small to matter).
- **Built** (ExCorvus: "builf it"; weave/d3d12_xs.cpp, cd72caa): weave_allocation_info writes, once for each
  description, "AN ANSWER OUT OF THE ORDINARY" when its alignment is above 64 KiB or its size more than twice its plain
  rows and at least 1 MiB above them (up to 128 descriptions). In the port (weave_files.txt).
## 2026-12-01 - no answer out of the ordinary; the pool's room is a Series S constant; the size readings (port start 12:53; built, in the port, not started yet)

- **Her start of 12:53:45:** "crash". Same stop (image+0x2473e88, need 0x14000000, room 0x12900000); FSR create and
  the jitter question again answered 0 by AMD's Vulkan FSR. **Not one "AN ANSWER OUT OF THE ORDINARY" line:** no
  texture answer had an alignment above 64 KiB or a size more than twice its rows. The agent's idea that one large
  alignment padded the whole pool does not hold (left standing).
- **The room, read:** fn 0x1d488a0 answers 0x1290 pages (297 MiB) when fn 0x75140 says Series S, 0x2c60 (710 MiB)
  otherwise; fn 0x5b056a0 keeps it at 0x75eaeb8. A fixed Series S amount, so on a real Series S the pool's textures
  fit 297 MiB. At the stop the pool holds 0x284 = 644 textures (r13).
- **ExCorvus:** "i think the textureproof textzres might be the key to this. let's test it"; then, to the agent's
  proposal of a readings file that names each texture's kind: "no, exactly let's buld it".
- **Built** (weave/d3d12_xs.cpp, a984077): every texture size answer of weave_allocation_info is written to
  %LOCALAPPDATA%\whiwhi\sizes\sizes-<process>.txt on the PC (never committed as it is; what it shows goes here in
  words): time, thread, slot, description, the arrangement the program named and the one answered, the kind (a block
  arrangement the program names = the texture proof's kind; the device chooses; rows), what it is used as, the
  program's flag bits, the size answered (rounded to its alignment), the alignment, the plain rows. In the port.
## 2026-12-01 - what the Series S texture pool holds: the size readings (port start 13:00)

- **Her start of 13:00:47** with the size readings: the same stop (image+0x2473e88, at 15.9 s). The readings file
  (on her PC) holds 3,531 size answers; 706 of them on the thread that stopped (the pool's job, 15.61 s to 15.87 s),
  645 at slot 25 = one per texture (the pool's 644 or 645 textures). As if all lived at once they would take 1,616 MiB;
  the program's need is the busiest phase, 320 MiB.
- **ExCorvus's test, the texture proof textures:** 339 of the 645 are of the texture proof's kind (a block arrangement
  the program names), but together 222 MiB, about 14 % of the pool; almost all are small textures written by shaders,
  and each answer is almost exactly its plain rows. They are not what makes the pool too large.
- **By size:** 3840 x 2160: 9 textures, 351 MiB (two depth targets in format 19 at 63.75 MiB; colour targets in formats
  87, 24 and 26 at 31.88 MiB); 2048 x 2048: 15, 318 MiB (eight of format 28 with 12 levels at 21.38 MiB); 1280 x 720:
  77, 310 MiB; 1920 x 1080: 14, 129 MiB; then 1024 x 1024, 1280 x 736, 640 x 360. The textures whose arrangement the
  device chooses are 1,390 MiB of the sum, those drawn into and written by shaders the largest use.
- **What stands out:** as a Series S the program renders at up to 1280 x 720 and has FSR make 1920 x 1080, yet its pool
  holds nine textures at 3840 x 2160, the size of the screen the weave reports (Windows' own: 3840 x 2160, 47 display
  modes, through the weave's display objects). Which screen size a real Series S tells the program is not known.
## 2026-12-01 - where the program's 4K comes from: not the window, not Windows' mode list, its own display object (read in the program file)

- **ExCorvus:** "i think we made it answer by force.. but let's check where it's from".
- **The window:** as a Series X the program asks CreateWindowExA for 3840 x 2160, as a Series S for 1920 x 1080; the
  weave (weave/console.cpp) makes it without a frame over the whole main screen, 3840 x 2160, in both (FINDINGS / WIN
  report). Read in the program's imports: it has no function that reads a window's size back (no GetClientRect, no
  screen metrics, no monitor questions; only CreateWindowExA, DefWindowProcA, ShowWindow). So the forced size reaches
  only the weave's own presenting, not the program's sizes.
- **Windows' mode list** (the weave's IDXGIOutput +0xa8, 47 modes from Windows): by the record (2026-11-27, fn
  0x2481ca0) the program reads it only for whether a mode has 120 Hz, to choose its frame interval.
- **The program's own modes:** one table in its data, 0x615c0c0: 1280 x 720, 1664 x 936, 1920 x 1080, 2560 x 1440,
  3840 x 2160, each at 60/1 (the only place holding the pair 3840, 2160). The constructor fn 0x5a38870 (method table
  0x61e0530, no class name kept) calls fn 0x5a38910, which first asks the runtime's display mode interface through the
  wrapper fn 0x55dcdfc (method +0x20, two arguments: by its shape the public "try to switch on HDR", which answers a
  result and three numbers; on the answer 1 it sets a flag 4 and keeps the three numbers), then fills the object's
  list with the five modes. The object's first method fn 0x2475c50 finds, for a wanted mode (width, height, refresh),
  the exact one or the closest by shape and size, else the nearest. Which mode is wanted, and what chooses 4K as a
  Series S: not read yet.
## 2026-12-01 - the 4K textures do not follow the screen (port start 13:12)

- **ExCorvus** set her main screen to 1920 x 1080 with the graphics card's scaling off ("i deactivated gpu scaling and
  set it to 1080p"); Windows' screen list then gave DISPLAY1 1920 x 1080. Her start of 13:12:13: "it fell flat again".
- The weave's window was 1920 x 1080 (the size the program asks for as a Series S). The same stop, image+0x2473e88 on
  the pool's job thread. The size readings of the pool (645 at slot 25) are the same as at 13:00 to the texture: 3840 x
  2160 nine, 351 MiB; 2048 x 2048 fifteen, 318 MiB; 1280 x 720 seventy-seven, 310 MiB; 1920 x 1080 fourteen, 129 MiB.
  So the program's 4K textures do not follow the screen's size; they come from inside the program (entry before).
## 2026-12-01 - the fold look (built, in the port, not started yet)

- **ExCorvus:** "they are not really 4k, isn't it... they are folded"; "the video is drawn with the textures, not with
  a video file... it continuously folders them to the front of the screen. we need to test it". Of the Series S pool's
  645 textures, 90 (592 MiB) carry the console-only flag bits 0xc00000, 19 (176 MiB, the depth targets) 0x800000, 8
  0x80300000, 523 0x300000; six of the nine 4K textures carry 0xc00000 or 0x800000. The weave has dropped these bits
  since 2026-11-26 ("not understood") and answers every texture as a plain one of its described size; their meaning
  is not in the record. 3840 x 2160 is two by two of 1920 x 1080, the size FSR makes as a Series S.
- **For the test** ExCorvus switched Windows back to the Series X (ConsoleMode 0x64), where the pool fits and the
  program draws for minutes, with the same 4K pictures.
- **Built** (weave/d3d12_xs.cpp, 96b75fc): list slots 21 and 22 (drawing area, cutting rectangles) keep their first
  area for the fold look and go on unchanged; at every draw into a picture of 3840 x 2160 or larger (its render or
  depth target, known through the rectangle look's notes, on with %LOCALAPPDATA%\whiwhi\lens-written) the weave writes
  "[fold look]" with the drawing area, the cutting rectangle and the draw's numbers, once for each combination (up to
  96), and the count at powers of two; at every copy into or out of such a picture, where it lands and the box it
  takes (up to 64). In the port.
## 2026-12-01 - the fold look's answer, and the depth pictures answered as one 64-bit picture (port start 13:28; built, in the port, not started yet)

- **Her start of 13:28:59 as a Series X** with the fold look: "the intro video played again" - heard, not seen
  (asked). Every draw into a picture of 3840 x 2160 was the one full-screen rectangle (three corners, one instance)
  over the whole picture: drawing area 0,0 3840 x 2160, cutting rectangle the same; 8,192 such draws in about fifty
  seconds into two different pictures (format 28, at the program's addresses, each with a depth target of that size);
  no copy into or out of such a picture. So the 4K pictures are not filled in quarters or tiles; whatever is folded is
  folded inside the rectangle's drawing (its shader reads a table of eight places, entry "the rectangle look's first
  words").
- **ExCorvus** on handing the program FSR: "the console's own upscaler is just renamed FSR4.1". Read before: which
  upscaler is the program's own choice (fn 0x7e93f0: the device type and a settings bit); as a Series X it calls no
  FSR, and as a Series S AMD's Vulkan FSR answered yes to its version. She chose the Series S road again.
- **Found in the weave:** the texture layout library (weave/xg_xs.cpp) answered formats 19 to 22 (32-bit depth with
  8-bit stencil, R32G8X24 and its views) as one plane of 64-bit elements. On AMD's GPUs depth and stencil are two
  planes, a 32-bit depth plane and an 8-bit stencil plane, each in its own arrangement (AMD's public address library
  lays a depth surface and its stencil surface apart): 40 bits a pixel. The Series S pool's 16 textures of format 19
  were answered 231 MiB (about 144 MiB as two planes); its two 4K depth targets 63.75 MiB each (about 40 MiB as two
  planes). The pool was 23 MiB over its room at its busiest phase.
- **Built** (ExCorvus: "let's go"; weave/xg_xs.cpp, weave/tests/test_xg.cpp, 14e8dcb): a texture of formats 19 to 22
  is planned as its depth plane (32-bit elements; plane 0, its mips and offsets, what the program can name) followed by
  its stencil plane (8-bit elements, the same kind of arrangement), aligned to the larger alignment; AMD's chooser is
  asked for the depth plane. whiwhi_xg_bits_per_pixel keeps 64 for these formats (the view's size). The test checks
  3840 x 2160 of format 19 in rows = 33,177,600 + 8,294,400 bytes, plane 0's rows 15,360 bytes, and format 10 (64-bit
  colour) one plane. weave\build.cmd 27 of 27. In the port (xg_xs.dll).

## 2026-12-01 - the Series S start plays the intro; the present's two planes laid as the display lays them (port start 13:43; built, in the port, not started yet)

- **Her start of 13:43:41 as a Series S** (ConsoleMode 0x60), with depth and stencil in two planes (14e8dcb): the
  program passed its texture pool and played the intro video - heard, not seen ("the good news, it now played the
  intro video with the xbox S arguement. bad news. no picture."). AMD's Vulkan FSR: create answered 0 (render size up
  to 1280 x 720, output 1920 x 1080), its query answered 0.
- **Found in our log:** at every present the program hands the present two planes, and the weave showed only the first
  ("PresentX: 2 planes given - only the first is shown"): plane 0 is the 1920 x 1080 surface the weave copied to the
  window. Public descriptions of this same program, version 1.0.2.1, started as a Series S (the projects VIctory and
  xcl; descriptions only, none of their code taken) tell the rest: plane 0 is the scene, plane 1 a 3840 x 2160 plane
  of format 28 that holds the menus, the loading art, the HUD and the intro video, laid by the display over plane 0
  with its own transparency; as a Series X the program lays that plane into its one plane with a draw of its own.
  ExCorvus: "all of these people basically applied microsoft's correct way to do it"; "if the answer is correct, we
  still have to use the correct answer xP".
- **Built** (weave/d3d12_xs.cpp, bbde99c): a present of more than one plane reads each plane record (0x48 bytes: token,
  resources, source rectangle, placement, colour space, scale filter, flags) and lays them into the window's picture,
  as large as the largest plane: plane 0 opaque over all of it, each further plane over it with its own transparency
  (colours taken as already multiplied by it), each through its source rectangle, linearly scaled. A small drawing pass
  on the graphics device does it (one triangle over the picture; its shaders compiled by Windows' own compiler,
  d3dcompiler_47.dll, checked to compile). The placement is used only when it reads as four parts of the screen; its raw
  words are written in the log ("placement words"), since its form is not confirmed. The first two presents of several
  planes write each plane's size, format, rectangles, colour space and flags. A present of one plane of the swap
  chain's size stays the plain copy. weave\build.cmd 27 of 27. In the port (d3d12_xs.dll).

## 2026-12-01 - the settings screen seen; a refused Map (port start 13:55; built, in the port, not started yet)

- **Her start of 13:55:09 as a Series S** with the present's two planes laid (bbde99c): the program's own screens were
  on the window. ExCorvus: "we're so close. i was there and i picked settings that i saw and read with my own EYES".
  The weave's log: both planes at every present, plane 0 1920 x 1080 and plane 1 3840 x 2160, both format 28, colour
  space 0, flags 0, no source rectangle given; the placement words 0, 0, 1.0, 1.0 (four floats: the whole screen, as
  read); the pass made by Windows' compiler; a swap chain of 3840 x 2160. Her settings were written
  ('SettingsProfileSettings', two pieces). runs/2026-12-01-1355-port.
- **The stop, 96 s in:** a write at address 0 at image+0x3259358 (fn 0x3259290) on one of the program's job threads -
  the same place as the stop of 02:00 (FINDINGS "the lens shows the cube written"). The line just before it is the
  weave's: "Map asked for the texture the image placed at 0x1f58cc0b000 (subresource 0, range 0..0, ...; dimension 3,
  128 x 72 x 1, 7 mips, format 41) - its pixels are not in memory the image can read; refused".
- **Read in the program (only this):** fn 0x3259290 asks the program's write request (fn 0x4db7900, a jump to fn
  0x5121550; the Map call itself returns into fn 0x5121690 - the step between them not read) for a place to write, then writes 72 rows of 128 numbers (36 rounds of two rows, 64 pairs each) at the
  pointer it got, with the row length it got. fn 0x5121690, for a texture: lays its own description through the
  layout block (fn 0x5121980; records of 0x70 bytes from +0x38: size, offset, rows), calls Map (resource slot 8,
  image+0x5121891) for subresource 0 with the range of the level it wants, and adds that level's offset to the pointer
  by itself. So on the Windows console Map answers the texture's start - the address the program placed it at, its own
  memory. The weave refused that answer for every placed texture with a PC texture of its own (one of more than one
  level, or drawn into): the pointer stayed 0 and the program wrote into it. The refusal stood against rule 2.
- **Built** (ExCorvus: "build it"; weave/d3d12_xs.cpp): Map of such a texture answers its address (for a subresource
  other than 0, the address plus that subresource's place by the layout library). From its first Map the texture joins
  the follow: its bytes are read again once a second in the layout the program wrote them in (the weave's layout library
  for its description and layout number, rows into the PC device's places), and a change is copied onto the card before
  the program's next lists on a drawing queue. A texture in AMD's arrangement (layout numbers 0x101 to 0x11f) is
  answered with its address too; that its writes are not carried yet is said by name in the log ("[file textures] Map:").
  The follow holds a reference of its own on each such texture for the rest of the run. weave\build.cmd 27 of 27. In the
  port (d3d12_xs.dll).

## 2026-12-01 - the intro empty, the loading stopped: a compressed texture one block high answered in rows; the program's drawing shaders refused (port start 14:06; built, in the port, not started yet)

- **Her start of 14:06:06 as a Series S** (0289297): "i heard the intro. i head all the soundeffects. i saw the prompt
  with A in the start. then the empy intro. afterwards the settings, everything has graphics. then the loading screen,
  visible too." The Maps of the 128 x 72 textures were answered with their addresses and five of them joined the follow.
  The program stopped itself 42.7 s in at its own check image+0x4ffd879 (0x80000003) in the storage request builder
  fn 0x4ffd520, the stop of the starts of 2026-11-30 19:19 to 21:25. runs/2026-12-01-1406-port.
- **The request at the stop**, read from the program's own crash dump with workbench/storage/dump_texture_entry.py:
  texture 757 of its table (until now 609), one page (0x1000) asked. The last size question of the faulting thread,
  0.0002 s before: a texture of 256 x 4, format 95 (BC6H), one level, layout left to the device - answered by the
  weave in rows, 4096 bytes; the two before it (4 x 4, formats 95 and 98) the same. Every larger texture of that thread
  was answered in AMD's 4 KiB block arrangement (layout number 0x116).
- **Why rows:** the weave's chooser (weave/addr_bridge.cpp, whiwhi_addr_choose) let AMD's address library consider rows,
  and the library drops rows only for a texture taller than one row of elements (gfx10addrlib.cpp, "Always ignore linear
  swizzle mode if ... height > 1"): a compressed texture one block high came out in rows. "The device chooses" is a
  tiled arrangement: AMD's open driver asks this chooser only "when expecting a tiled layout" (Mesa, ac_surface.c), and
  AMD's driver core keeps a compressed texture in rows only as a staging resource ("A linear block compressed image can
  only be used as staging resource", PAL, addrMgr2.cpp). In AMD's 4 KiB arrangement 256 x 4 BC6H is four blocks: 16 KiB,
  the shape of the 2026-11-30 stop too (one page asked of a packed piece of 16 KiB).
- **ExCorvus** read it with the intro: "i am remembering in the early attemps, when the intro was drawn it was always
  sorta like there are rows of picture that aren't in sync, and what you describe sounds like something that can cause
  that". Checked for the video's own layers (3840 x 2160 and 1920 x 1080, format 61, described by the program as rows,
  0x100): the row length the layout library gives the program and the rows the texture on the pool's pages is read with
  agree (3840, 1920). The open mismatch of the same kind stays: XGSuggestSwizzleMode answers rows while archive bytes
  arrive in the console's arrangement (entry "the size of a texture whose arrangement the device chooses").
  ExCorvus on the rules: "we have the weave to make the game actually run itself from the original exe now" - the
  program plays its intro itself (its video library, its layers, its shader); an empty intro is a call on that path
  without its answer.
- **The program's drawing shaders refused** (the weave's shader store of this start, translator 4e5065f695f03c87:
  2,082 different shaders, 1,202 refusals): pixel 920 (503 written, 417 refused), vertex 1,162 (377 written, 785
  refused). The largest reason by far: SOPK 21 (s_setreg_imm32_b32, a hardware register's field set to a constant
  word), 401 vertex and 105 pixel shaders; then MIMG 32 / 39 with a fixed sampler (96 pixel), SOP1 11 (44 pixel),
  vertex shaders reading v3 before a write (122) and s12 holding a binding's address read as a number (74). The log
  counted 49,569 drawing pipelines made and 16,384 not. Not shown: which of them draws the video; very likely among
  the refused (rule 9).
- **Built** (ExCorvus: "go ahead"):
  - weave/addr_bridge.cpp: the chooser forbids rows for a flat texture or a volume (forbiddenBlock.linear); a
    one-dimensional texture keeps rows. 256 x 4 BC6H is now 0x116, 16,384 bytes; 4 x 4 one 4 KiB block; larger
    textures unchanged. whiwhi_addr.dll rebuilt with scripts/setup_addrlib.ps1.
  - weave/shader_pc.cpp: SOPK 21 is still refused, its reason now names the hardware register, its bits and the value
    set ("hardware register 1 (MODE), bits a to b, set to 0x..."), so that the store of the next start lists what the
    program's shaders set. The translator's own hash changes: the next start writes a new store, every shader once on
    the program's clock.
  - weave/tests/test_xg.cpp: 256 x 4 BC6H 0x116 and 16 KiB, 4 x 4 BC7 0x116, a line in rows. weave\build.cmd 27 of 27.

## 2026-12-01 - the balanced flag; the setreg reason named where the refusal happens (port start 14:28; built, in the port, not started yet)

- **Her start of 14:28:36 as a Series S** (f1087f4): "i've played through until the point where it stops". Stopped at
  52.5 s, ten seconds later than 14:06, at the same check image+0x4ffd879. The crash dump: texture 29 of the program's
  table, 0x10000 (64 KiB) asked. The last size question of the faulting thread: 256 x 256, format 71 (BC1), one level,
  layout left to the device - answered 0x11a (AMD's 64 KiB block), 65,536 bytes, where its bytes are 32,768.
  runs/2026-12-01-1428-port.
- **Why:** AMD's driver core hands the chooser its tiling mode as flags. Its default mode is Balanced (PAL palImage.h
  TilingOptMode::Balanced = 0; AMD's Vulkan driver settings_xgl.json, ImageTilingOptMode default Balanced), which sets
  opt4space (PAL addrMgr2.cpp): a larger block only while it wastes at most half again the smallest arrangement's size.
  The weave did not set it, so the chooser took a block twice the texture's size.
- **ExCorvus:** "it has the hand amd the quality flag, because that is the setting. iirc." AMD's chooser has no flag of
  that name; the driver's modes are Balanced (the default), OptForSpace and OptForSpeed. Built with Balanced.
- **My mistake in the build before:** the naming of SOPK 21 was put into the translator's sopk(), but a gate of covered
  instructions (shader_pc.cpp, instruction()) refuses an instruction not on its list before sopk() is reached. The
  store of 14:28 (translator b5c712510b3a9656: 2,072 shaders, 1,196 refused) still says "not written: SOPK 21" with
  no detail, 401 vertex and 105 pixel shaders. Not checked before the start; that half of the start was spent for
  nothing.
- **Built** (ExCorvus: "let's go ahead"):
  - weave/addr_bridge.cpp: the chooser is asked with opt4space set. 256 x 256 BC1 one level: 0x116, 32,768 bytes.
    Unchanged: 256 x 256 BC1 with 7 levels and 512 x 512 BC1 (0x11a), 256 x 4 BC6H (0x116, 16 KiB), lines in rows.
    whiwhi_addr.dll rebuilt with scripts/setup_addrlib.ps1.
  - weave/shader_pc.cpp: the reason of SOPK 21 is written at the gate (setreg_not_written): "hardware register N, bits a
    to b, set to 0x..".
  - weave/tests/test_shader_pc.cpp: a made-up shader with s_setreg_imm32_b32 hwreg(MODE, 4, 4) = 0xf must be refused
    with "hardware register 1 (MODE), bits 4 to 7, set to 0xf" in its reason - passes. weave\build.cmd 27 of 27.

## 2026-12-01 - the balanced flag undone; the flat-scratch base is the driver's (port start 14:35; built, in the port, not started yet)

- **Her start of 14:35:37 as a Series S** (bab21e1, with opt4space): "ook it went worse now"; "A button was ther eiwth
  icon and all, but it fell right afterwards". The program fell 21.1 s in, frame 158, with an access violation: a read
  at 0x1e829e18001 at image+0x27d954 (fn 0x27d780: 16-bit values read four at a time and scaled into floats; rbx =
  0x1e800000000 + 0x29e18001), unwind +0x5151c7e +0x5151c05 +0x12381a +0x4fd1b8d. Not in the record. The storage
  library's refusals for page-table entries naming no handed-out page were there as in the starts before (15 here, 24
  in each of 14:06 and 14:28): not new. runs/2026-12-01-1435-port.
- **What that says about the flag:** it was the only change of answers between 14:28 and 14:35. The reading behind it
  tied the stop of 14:28 to the 256 x 256 BC1 texture by timing only (the last size asked on the faulting thread);
  texture 29's own entry was not in the dump. Not shown that the flag caused the fall; shown that with it the program
  fell before the point it had reached without it.
- **ExCorvus** on "quality": "i said it was quality, it's 720 upscaled to 1080" - FSR's Quality mode (1.5 x), the
  program's FSR create of 13:43: render size up to 1280 x 720, output 1920 x 1080. Not the chooser's flag.
- **What the program's shaders set with SOPK 21** (the store of 14:35, translator 862129b55f5c90aa: 1,936 shaders, 1,070
  refused): every one sets hardware register 20, bits 0 to 31, to 0 - 328 vertex and 105 pixel shaders. Register 20
  is FLAT_SCR_LO in AMD's public register list for RDNA 2: the low half of the flat-scratch base, where a shader's
  private scratch memory starts.
- **Built** (ExCorvus: "yes i think your recommendation is correct"):
  - weave/addr_bridge.cpp: opt4space taken out again. 256 x 256 BC1 one level is 0x11a, 65,536 bytes, as at 14:28; the
    rows fix stays (256 x 4 BC6H 0x116, 16 KiB).
  - weave/shader_pc.cpp: s_setreg_imm32_b32 into hardware register 20 or 21 (the flat-scratch base) writes nothing in
    the PC shader: on the PC the graphics driver gives each shader its scratch memory and sets its place. Any other
    hardware register is still refused, named. A read or write of scratch memory is its own instruction.
  - weave/shader_isa.cpp: the SOPK field of s_setreg_b32 (19) is decoded as its source and that of s_setreg_imm32_b32
    (21) as nothing, not as a destination (it wrote no scalar register).
  - weave/tests/test_shader_pc.cpp: a program that sets the flat-scratch base, then moves a constant into v3, is written
    and gives the constant. weave\build.cmd 27 of 27; whiwhi_addr.dll rebuilt.

## 2026-12-01 - the same fall without the balanced flag; the save drive emptied (port start 14:42)

- **Her start of 14:42:19 as a Series S** (b42fac1: opt4space out again, the flat-scratch base the driver's): the
  program fell 22.4 s in, frame 180, at the same place as at 14:35 - a read at 0x2163b20c001 at image+0x27d954, the
  same unwind. So the balanced flag was not the cause of that fall; the entry before ("the balanced flag undone") read
  it so and was wrong. runs/2026-12-01-1442-port.
- What stayed the same between the start that reached loading (14:28) and the two that fall: the saves (the last
  write, the container 'Player', was at 14:06:47, and the start of 14:28 read it). What changed: the translator (14:35
  only a reason's wording; 14:42 the flat-scratch answer) and a fresh shader store each time (as at 14:28 too).
- **The save drive.** The weave keeps the program's saves on T:, the container 'Player' being the drive itself (its
  root), where the program's own crash notes and crash dumps and its telemetry file land too. T: is a drive of about 2
  GB; it held 1.11 GB in 65 files, almost all crash dumps (about 40 MB each, from 2026-11-30 01:06 on), so the free
  space the program is told for its saves (method +0x38) was under half the drive. ExCorvus: "empty it i have thought
  from the start that it scews our results". Everything on T: (crash dumps, crash notes, telemetrycache.dat, the
  'Player' pieces in the root, users\ with 'SettingsProfileSettings', studiocache\) was moved to
  E:\whiwhi-T-drive-before-2026-12-01 (on this PC, not in the repository; the dumps are the only copies of some
  readings' sources). T: now: 1.98 GB free. The next start meets no saves, as a first start does.

## 2026-12-01 - the save drive emptied: the program reaches loading again; the archive's piece says 32 KiB (port start 14:47; built, in the port, not started yet)

- **Her start of 14:47:13 as a Series S**, the same libraries as 14:42, the save drive emptied: no fall after the
  press-A prompt. The program found no saves ('SettingsProfileSettings' not there), wrote its 'Player' save, went to
  the loading and stopped itself 59.5 s in, the furthest yet, at image+0x4ffd879. So the fall at image+0x27d954 (14:35,
  14:42) came from what lay on the save drive, as ExCorvus had thought, not from the weave's answers.
  runs/2026-12-01-1447-port.
- **ExCorvus:** "i see that something is different from the texture proof program that opens by itself. earlier they
  wer all black frames, but now some of them contain shaders." The first start with the flat-scratch base answered as
  the driver's after 14:42.
- **The request at the stop** (crash dump, dump_texture_entry.py): texture 29 again, 0x10000 asked from 0x4dd73000 -
  the same texture and length as at 14:28. **The archive's piece table** (the four 8-byte entries rdi points at in the
  fault report, decoded by the format in docs/console-libs/xcrdapi-dstorage.md section 10): the first piece starts at
  page 318835 (0x4dd73000, the start asked), kind 8, and the next at page 318843: the texture's level is one packed
  piece of 8 pages, 32 KiB. The next pieces (4 pages, then 64 pages, kind 8) are not this texture's. The weave had
  answered 64 KiB (AMD's 64 KiB block), the program asked 64 KiB, the range ended inside the third packed piece, and
  the program stopped itself. Shown by the archive, not by timing: the Windows console's device answers 32 KiB here.
  The last size asked on the faulting thread was a 256 x 256 BC1 texture of one level (32,768 bytes as such).
- **Built** (ExCorvus: "can you automatically move these dumps after each start. we made T: specifically so the game
  has a savefolder it expects, so that is ok"; "yes, let's try it"):
  - weave/xmem_start.cpp: when the weave attaches to the program, before its first instruction, the crash dumps and
    crash notes of earlier starts (*.dmp, *.crash.log in the root of the save drive) are moved to
    %LOCALAPPDATA%\whiwhi\crash-notes, with a log line; saves and the program's other files stay.
  - weave/addr_bridge.cpp: opt4space set again (AMD's Balanced mode). 256 x 256 BC1 one level: 0x116, 32,768 bytes;
    with 7 levels 0x11a, 64 KiB, unchanged. whiwhi_addr.dll rebuilt.
  - weave/tests/test_xg.cpp: those two. weave\build.cmd 27 of 27.

## 2026-12-01 - into the first mission; the texel place answered (port start 14:55; built, in the port, not started yet)

- **Her start of 14:55:45 as a Series S** (5da2374): "visibly unchanged, data will say what is up". The weave's first
  line: "the save drive T:\: 2 crash file(s) of earlier starts (42107836 bytes) moved to
  %LOCALAPPDATA%\whiwhi\crash-notes" - the mover works. The program did not stop at its loading check (texture 29
  answered 32 KiB, as its archive piece). It ran 107.9 s, the furthest ever: its crash note says frame 1733, "Game
  Running", a mission running (0x98c85f2a), five script threads, the player at (-1782.7, -1913.0, 5.0), the camera at
  (1847.0, 147.3, 5.4), 2,310 streaming requests, 2,463 MB of its tile heap in use. Nothing of it on the screen.
  runs/2026-12-01-1455-port.
- **The fall:** an access violation reading at 0x2066ecac001 at image+0x51df08a (fn 0x51df030). The function calls the
  texture layout library object's method +0x30 and reads a 16-bit value at the texture's address plus the answer,
  scaled into a float. The weave's library answered +0x30 "not implemented" (0x80004001, rax at the fault), and the
  program read at its address plus that. The log's note: "the texture object's method at offset 0x30 was called
  (returns to image+0x5151e81) - not provided, answered not implemented [texture 128 x 4, format code 11]". The record
  (docs/console-libs/xg-xs.md section 5) had +0x30 as never called by the four known users; fn 0x5151c90 (call at
  image+0x5151e7d) and fn 0x51df030 (at image+0x51df086) call it through the program's own wrapper (+0x08 the object,
  +0x14 the level, +0x1c the slice): plane 0, the level, x (64-bit), y, the slice or layer, a sample 0, a place for a
  bit position (none) - and use the answer as a byte offset. A table of curves, 128 x 4 texels of four 16-bit values,
  read by the processor.
- **Built** (ExCorvus: "yes, let's build it, woohoo"):
  - weave/xg_xs.cpp: the object's +0x30 answers the texel's place in the layout the library gives the program: in rows
    the level's start, the slice's (or a volume layer's) start, the row and the column; in AMD's block modes AMD's own
    library's place for the element; a block-compressed texel lies in its 4 x 4 block; a depth texture's plane 1 is its
    stencil plane after the depth plane; a bit position asked for is 0. A plane or level the texture does not have is
    answered 0 and said in the log.
  - weave/addr_bridge.cpp, addr_bridge.h: whiwhi_addr_place, AMD's library's place for one element
    (Addr2ComputeSurfaceAddrFromCoord, the call its self-check compares with). whiwhi_addr.dll rebuilt.
  - weave/tests/test_xg.cpp: in a 512 x 512 BC1 texture of 10 levels in mode 10, the place named for every third and
    fifth texel of level 2 holds the 8 bytes of its block as the copy method put them; a 128 x 4 texture of format 11
    in rows: texel 5 of row 2 at byte 2,088, texel 127 of row 3 at byte 4,088. weave\build.cmd 27 of 27.

## 2026-12-01 - a living world; the program's memory below 1 TiB (port start 15:07; built, in the port, not started yet)

- **Her start of 15:07:14 as a Series S** (5a61241): "it didn't get into game but i *felt* that it got further". The
  texel place was asked and answered (the 128 x 4 texture of format 11 lies in layout 0x105, AMD's mode 5: bytes 0,
  16, 32 for rows 0, 1, 2 of column 0). The program's crash note: 80 s, frame 941, "Game Running", the mission
  0x98c85f2a, the player healthy (130 of 130), in its pools 74 people (24 of the mission), 168 vehicles, 8,442
  buildings, 6,701 objects, 635 lights, 21,001 instance lists, 2,412 of grass. Nothing of it on the screen.
  runs/2026-12-01-1507-port.
- **How it ended:** no fault in the weave's report; the program's dump holds a C++ exception 0xe06d7363 thrown by the
  installation's XboxBvhBuilder.dll (the weave's note: "type .J value 0x80070057", from XboxBvhBuilder.dll+0xca0d,
  called from the program at image+0xfe4ff2 on its streaming path), not caught. The builder's own message beside that
  throw (its code at +0xc9cd..+0xca08, read-only from the port's copy): "D3D12 XDXR Error: DestAccelerationStructureData
  can not have more than 40b of address set". The destination of an acceleration structure must lie below 2^40 (1 TiB).
  The program's addresses in this start lie about 2 TiB up (for example its placed textures at 0x1ec3f880000, its
  pool at 0x2310ef70000): the memory library (weave/xmem.cpp) asked Windows for memory with no address limit, and a
  resource the program placed at its own address has that address as its graphics address (d3d12_xs.cpp, resource
  slot 11). So on the Windows console the program's memory lies within 40 bits: its own library refuses anything else.
- **Built** (ExCorvus: "build it"): weave/xmem.cpp asks Windows for every range for pages, every placeholder, every
  committed region and every XMemAlloc allocation below 1 TiB (VirtualAlloc2 with an address requirement,
  HighestEndingAddress 2^40 - 1; below_the_line). weave/tests/test_xmem.cpp: committed large pages, committed 64 KiB
  pages, a range for pages, a placeholder and an XMemAlloc allocation all end below 1 TiB. weave\build.cmd 27 of 27.
  Not covered: a resource not placed at the program's own address gets the PC graphics library's address.

## 2026-12-01 - DRIVER TIMEOUT at the port start of 15:17 (written first, safety rule 6; causes not established)

- **ExCorvus:** "careful, driver timeout." Her port start of 15:17:01 as a Series S, the build with the program's memory
  below 1 TiB (27e2d17). The graphics driver timed out; the machine stayed up. The program is not running; it left no
  crash note and no dump. The weave's log was last written at 15:18:37.
- **What the weave's log shows, in order** (runs/2026-12-01-1517-port when filed): at 78.0 s the program's first FSR
  dispatch ("[fidelityfx] 78.0 s: dispatch #1 ... 1 command buffer(s), 6 image(s) or buffer(s)", handed to AMD's
  Vulkan FSR) - no start before reached one. Right after it, the fork's import of the program's memory into the
  driver was refused: "vkd3d-xbox: the driver refused memory type 3 for host memory 0x89BB70000 (268500992 bytes): vr
  -1000072003" (VK_ERROR_INVALID_EXTERNAL_HANDLE), about 570 such lines, for memory now at low addresses (the build
  of 27e2d17 places it below 1 TiB). Then 341 times "Failed to submit command buffer, vr -2"
  (VK_ERROR_OUT_OF_DEVICE_MEMORY) and "the follow stops: the graphics device is gone (0x887a0005)".
- Windows' System log shows no display-driver event in that time (read without administrator rights).
- Not established: whether the timeout came from the FSR dispatch, from work referring to memory the driver refused
  to take over, or from something else. No other run is started before it is.
- **Read after it (no run):** the shader side of this start and of 15:07 (no driver trouble) is nearly the same: 16
  calculating shaders handed back unchanged in each, 38 and 39 shader or pipeline errors of the graphics library, 100
  and 110 calculating jobs held, 29 and 30 run on the card. The refusals to take over memory are the difference (0 at
  15:07, 971 at 15:17). ExCorvus had asked whether shaders reaching the driver in raw bytes killed it; by these counts
  they did not cause this timeout. Found on the way: the door's summary says "2048 shaders of the program seen: 0
  made" (107 at 00:36), while the slot-62 line counts 138 calculating shaders on the card - most likely those the door
  made before come from the graphics library's pipeline cache (not shown). The door's second reason (346 shaders) is
  SOPK 21, the hardware-register write the drawing translator now answers as the driver's (flat-scratch base).
- **Undone** (ExCorvus: "yes your recommendation"): weave/xmem.cpp and weave/tests/test_xmem.cpp are back as before
  27e2d17, with a note in xmem.cpp; the 40-bit line stays open until the driver's reason for refusing the memory at
  low addresses is known. Next: a small probe of the driver outside the program, with her word.
- **The driver probe** (weave/tools/vkhost_import_probe.cpp, three rounds, run visibly by the agent with her word:
  "yes", "yes", "let's try it"; only questions to the driver, nothing submitted to the graphics card). On this PC (AMD
  Radeon RX 9070 XT, host pointers aligned to 4096 bytes), each case high up (where Windows places memory by itself)
  and below 1 TiB, with the same answers in both places: a piece of 256 MiB taken over exactly - taken; the same piece
  and 64 KiB past its end into free address space - refused with VK_ERROR_INVALID_EXTERNAL_HANDLE (-1000072003), the
  code of 15:17; a range across two pieces side by side - taken; 256 MiB + 64 KiB from inside 1.25 GiB of
  write-combined memory (protect 0x404, as the refused ranges of 15:17) - taken; a second range 64 KiB earlier while the
  first is kept - taken; 64 overlapping ranges of 256 MiB + 64 KiB, 64 KiB apart, all kept - 64 taken. So the 40-bit
  line itself is not refused by the driver, and none of the shapes of 15:17 is refused on its own.
- **Read again in the log of 15:17:** Windows' own description of each refused range (the fork's line "what Windows
  says about memory"): one committed private piece, write-combined, inside an allocation from 0x880000000 of over a GiB -
  nothing past an end. After each refusal the graphics library used memory of its own for the card's side ("memory of
  vkd3d's own is used for the GPU side instead"), 256 MiB each time, 64 different ranges, many of them more than once:
  more than the card's 16 GB. Then the submissions failed (VK_ERROR_OUT_OF_DEVICE_MEMORY) and the device was lost. Not
  known: what started the first refusal, at 78 s, right after the first FSR dispatch.
- **Agreed (ExCorvus: "yes, i agree"):** no more probes for this; the 40-bit line stays undone. When it is taken up
  again, the weave says at the first refusal how much the driver has taken over and how much of the card's memory is
  free. Next: the door learns the flat-scratch answer.

## 2026-12-01 - the door answers the flat-scratch base as the driver's (built, in the port, not started yet)

- ExCorvus: "yes, i agree" (to: the door learns the drawing translator's answer). The door's second reason at 15:07
  and 15:17 was "a write to a hardware register other than the floating-point mode (SOPK opcode 21)", 346 of the
  program's calculating shaders at 15:17. The drawing shaders that write a hardware register all set register 20
  (FLAT_SCR_LO) to 0 (the store of 14:35); that the calculating shaders write the same register is not shown - the
  door's reason did not name it.
- **Built** in the fork's dxil-spirv (ExCorvus/dxil-spirv-xbox 21720afc; vkd3d-xbox 93dffe82):
  - bc/module_xbox_ir.cpp: s_setreg_b32 and s_setreg_imm32_b32 into hardware register 20 or 21 (the flat-scratch
    base) write nothing in the PC shader, as the floating-point mode (register 1) already did: the graphics driver
    gives each shader its scratch memory. Any other register is refused with its number ("a write to hardware register
    N (not the floating-point mode or the flat-scratch base)"), so the next start's summary names what is left.
  - xbox/shader_isa.cpp (the door's copy of the weave's reader): the hardware-register setters write no scalar register,
    as in the weave's reader.
  - xbox/door_test.cpp: the images shader with s_setreg_imm32_b32 hwreg(20, 0, 32) = 0 first is made; with register 2
    it is refused, named. The door test: all as expected (exit 0); spirv-val accepts all 18 shaders it wrote. (The
    test's build script returns 1 at its end from its own error check, not from the test or spirv-val.)
- In the port: d3d12core.dll of vkd3d-xbox 93dffe82.

## 2026-12-01 - the video draws into the shown layer; its layers' views took the archive road and were refused (port starts 15:40 and 15:42; built, in the port, not started yet)

- **The starts of 15:40:11 and 15:42:40** (runs/2026-12-01-1540-port, runs/2026-12-01-1542-port), with the door
  answering the flat-scratch base: both into the first mission (131 s, frame 1028; 81 s, frame 1055), both ended on
  the ray-tracing library's 40-bit address check, as at 15:07; the graphics driver stayed well. ExCorvus: still no
  intro video ("i think these new things may get triggered too late, or after the fact").
- **Withdrawn:** "the rectangle's picture never reaches the screen". The rectangle look compares only plane 0 of the
  present (1920 x 1080). The rectangle draws into the program's two 3840 x 2160 screen surfaces (device slot 127, on
  their blocks at 0x27637170000 and 0x27639150000), and those are plane 1, the layer laid over the scene. The
  picture and the screen were already one memory.
- **The video's layers:** the video is 3840 x 2160. The program places nine one-channel textures (format 61) in rows,
  three sets of one 3840 x 2160 and two 1920 x 1080 (brightness and the two colour layers), at about 13 s, in its view
  for the graphics side only; the weave made each on the pool's own pages the page record names (one memory) and
  answered the program's Map of each with those pool pages, where the processor writes the decoded frames.
- **The gap:** a view the program asks by address (device slot 70) at an address behind the page record went to the
  archive road even when a texture the program placed lies there; that road reads only AMD's block modes, so a view
  of a texture in rows was refused, "layout number 0x100 (not one of AMD's block modes)": 14,934 times in each start,
  from about 33 s on. The draw that composes the video never got its layers.
- **Built** (weave/d3d12_xs.cpp, whiwhi b7e21be; ExCorvus: "send those 4 preprocessed videolayers to the cpu
  unchanged. let it do the bink instructions that this code already carries by itself"): at such an address, when a
  texture in rows lies there on exactly the pool page the record shows now, the view names that very texture
  (named_placed, its own format only): one memory, nothing copied, nothing laid anew; the program's own shader does
  the rest. A texture whose page the record has since moved, and every texture in AMD's block modes there, take the
  archive road as before. weave\build.cmd 27 of 27. In the port.

## 2026-12-01 - the intro still empty; the planes the other way round, a switch for her eyes (port start 16:03; built, in the port, not started yet)

- **The start of 16:03:55** (runs/2026-12-01-1603-port), with b7e21be: the intro unchanged, empty. ExCorvus: "we did
  fix the video but now the order iss off, and it gets 'projected' behind the screen it is supposed to be shown in".
  82 s, frame 903, the 40-bit check of the ray-tracing library, as before.
- **Withdrawn:** that the 14,934 refusals "layout number 0x100 (not one of AMD's block modes)" were the video's layers.
  They came again, the same number to the last, all in one burst while loading (in the 16:03 log between its lines
  1847 and 1958), not frame by frame. What those views are is not known. b7e21be stays: a view of a texture in rows on
  the pool's pages names that texture, which is the right answer for any such view.
- **What the weave cannot say:** what the program draws into plane 0 (the two 1920 x 1080 screen surfaces); the weave
  notes no draw into them. The weave lays plane 0 at the bottom, opaque, and plane 1 (3840 x 2160) over it with its
  own transparency. A video drawn into plane 0 under a plane 1 that is not see-through there is hidden.
- **Built** (weave/d3d12_xs.cpp, PresentX): while the file %LOCALAPPDATA%\whiwhi\planes-other-way is there (looked at
  about once a second during a start), the planes are laid the other way round: plane 1 at the bottom, opaque, plane 0
  over it with its own transparency; the log says when it changes. Her eyes say which way shows the video. Nothing of
  the program changes. weave\build.cmd 27 of 27. In the port.

## 2026-12-01 - the planes swapped from the start (built, in the port, not started yet)

- ExCorvus, to the switch file of the entry above: "isn't this a patch, we should not reverse them, we should make them
  be swapped from the get go". The switch is gone (never started).
- Public sources looked at: no public source measured the order in which the Windows console's display lays the
  planes. Microsoft's public sample (DeviceResourcesGXDK) presents a second plane only with HDR, and there it is the copy
  of the frame for game recording. xcl and Xbox2Windows lay plane 0 at the bottom and plane 1 over it, by assumption;
  Xbox2Windows writes for a title as a Series S: "plane 0 at 1920x1080 stayed black and plane 1 at 3840x2160 held the
  picture, with alpha 255 wherever it drew". The weave's order until now came from those descriptions.
- **Built** (weave/d3d12_xs.cpp, PresentX): plane 1 lies at the bottom, opaque, and plane 0 is laid over it with its own
  transparency, at every present. weave\build.cmd 27 of 27. In the port (d3d12_xs.dll built 16:10).
- What her start can show: the intro behind the screen comes to the front if plane 0 holds it. If plane 0 is opaque
  everywhere, it also covers the menus and loading screens of plane 1.

## 2026-12-01 - what is wrong or missing: the very start of the display (port starts 16:09 and 16:12, read)

- ExCorvus: "there is something missing. i don't think you can ignore the HDR. and maybe the order is still wrong.
  also maybe you changed the order at the spot where we are stuck at rather than the very start". The intro stayed
  empty in the start of 16:09 (plane 1 over plane 0) and in that of 16:12 (planes swapped): the order alone is not it.
  The swap was made at the present, the last step.
- **The very start, HDR** (public: XDisplayTryEnableHdrMode, the Simple120Hz sample): the program asks the display mode
  interface {03f0fe74-...} its one method with (0, 0) - by the public order "try to enable HDR, prefer HDR, no
  information wanted" - and then the display's mode list (GetDisplayModeListX), as Microsoft's sample does to see what
  HDR changed. The first goes to Windows' own runtime (its answer is not written). The second the weave answers with
  two choices of its own: format 0 is asked of Windows as format 28 (8-bit colour), and every entry's console flags
  word is written 0. In every start both planes then come in colour space 0 (SDR). On a console with HDR a single
  plane in DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020 is shown, and the hardware makes the SDR picture for recording
  (public, Simple120Hz).
- **The very start, refusals of the weave's own** (rule 2): three of the program's runtime interfaces are answered "no
  such interface" by the weave, not by Windows ("not measured with Windows' runtime yet"): {b884675d-...} at log line
  81 of 16:12, before the graphics device, asked by fn 0x2478440 (graphics set-up), which fills a buffer through it
  and folds its fields into a 64-bit value; {8836fe87-...} (an "is feature N there" test); and XStore {0dd112ac-...}.
- **The rectangle that draws into plane 1** reads four places of its table that no view of the weave's wrote (the
  program wrote or copied them itself), at 15, 24 and 42 s as at 6 s; no view of the video's layers was answered by
  the weave.

## 2026-12-01 - HDR on, as on the Windows console; "not yet" instead of "no" (built, in the port, not started yet)

- ExCorvus: "it doesn't matter if my monitor uses it, the HDR is essential. it is the canvass probably. the weave is
  never supposed to give a clear no as a correct answer, it is supposed to say 'not yet'".
- **Built** (weave/xgameruntime.cpp, namespace display): the weave stands in front of Windows' display mode object
  {03f0fe74-...}/{35f07670-...} and answers its method +0x20, "try to switch HDR on", as the Windows console's display
  with HDR on: 1 (Enabled), and where a place is given the three numbers of Microsoft's public documentation of
  XDisplayTryEnableHdrMode, 0.01, 1000 and 1000 nits. Every other method is Windows' own. By the record (fn 0x5a38910)
  the program sets its HDR mark (4) and keeps the three numbers on the answer 1.
- **Built** (weave/xgameruntime.cpp, QueryApiImpl): a pair the weave does not answer itself is asked of Windows' own
  runtime; where Windows gives no object, the answer is "not yet" (E_PENDING), never "no such interface"
  (E_NOINTERFACE, until now). The store {0dd112ac-...} is answered "not yet" without asking Windows' store.
- **Built** (weave/d3d12_xs.cpp, PresentX and its pass): a plane in the HDR colour space (12, PQ in BT.2020) goes
  through the pass, one plane or more, and is made the plain picture for the PC's screen, as the console's hardware
  makes it for recording: PQ to nits, BT.2020 to BT.709, plain white at 200 nits with the display's 1000 nits kept
  apart (an extended Reinhard curve), the 2.2 curve. A plane of another format than the swap chain's is laid through
  the pass instead of "not shown". The pass's shaders compile with Windows' compiler (fxc 10.0.26100, ps_5_0, vs_5_0).
- weave/tests/test_gfx_stubs.cpp: "not yet" for a pair Windows has no object for and for the store; the display's
  "try to switch HDR on" through Windows' real object answers 1 and the three numbers. weave\build.cmd 27 of 27. In
  the port: d3d12_xs.dll (16:23) and xgameruntime.dll (16:22). The plane order stays swapped (entry above).
- Filed: the starts of 16:09 (ended at 6 s, before the intro) and 16:12 (the planes swapped, no video, 79 s).

## 2026-12-01 - HDR on changes the program's planes; the program's own memory plan for the large heap (agent's starts 16:30, 16:41, 16:43; read in the program file)

- ExCorvus: "can you start it without me. utilize a script with screenshots"; then "you are allowed to press A, you are
  just not allowed to rellace the controller input with keyboards altogether ... an A button Press is ok, but not
  create a new input method". The agent started the port three times (its window on her screen, the weave's log in a
  console window, a picture every 2 s kept on the PC only), nobody pressed A, and closed it each time.
- **HDR on (start 16:30):** the program answers the weave's "HDR on" by changing its planes: plane 0 is now 3840 x 2160
  in format 28, colour space 0, and plane 1 is 1920 x 1080 in format 24 (10-bit) in colour space 12 (HDR10). Laid with
  plane 1 at the bottom and plane 0 over it. The press-A screen comes at about 15 s: one flat colour over the whole
  screen (red 32, green 32, blue 44) with the account line; before it black. The program waited at the press-A screen
  for 3 minutes without stopping.
- **The rectangle's table (start 16:41):** the four places the rectangle reads, which no view of the weave's wrote, hold
  no image descriptions: their words are numbers -1, 1, 0 and 0xffffffff in the pattern of a rectangle's corners
  (position, white, picture coordinates), and one word of place 0 counts up by 0x20000 with every frame. Read as the
  console's image descriptor, the address in them is 0 or 0x3f80000000; no texture was placed there.
- **Where the table lies (start 16:43):** in the large heap shaders see (1,245,184 places, 39,845,888 bytes, on the
  memory library's memory), about 11.4 MiB in, moving 128 KiB a frame. From 11 MiB on (0xB00000), the heap's memory is
  also a region of the memory library (kind 2, 0x1b00000 bytes, ending where the heap ends), and the program placed its
  174 MiB buffer (182,452,224 bytes, device slot 133, read whole through a buffer view of format 39) at that same
  address, just before the heap was made; its vertex buffers lie there. The same 0xB00000 in the start of 16:12.
- **Read in the program file:** fn 0x2478440 (graphics set-up) asks the descriptor size of each heap kind 0 to 4 in a
  row and keeps only kind 0's (kind 4: vkd3d answers "unhandled", the answer is not used there; the agent's first
  reading that it sized the heap was wrong and is withdrawn). It then hands fn 0x5cabb00 a start and a size of its own
  (the sum of two numbers it keeps in its data at image+0x75df168 and +0x75df190; the start at +0x75df188); fn
  0x5cabb00 divides the size by kind 0's descriptor size for the count and calls fn 0x1cf3280, which registers the
  start with its own allocator for the creating call, makes the heap (shader-visible) and stops at image+0x1cf336c if
  the heap does not begin there. So the 38 MiB and its place are the program's own plan, an 11 MiB part and a 27 MiB
  part, and the program's 174 MiB buffer begins where the second part begins: the program shares that memory on purpose
  (AGENTS rule 11). Those numbers were not in the dumps (their data is not kept).
- **Open:** why the rectangle's table places hold rectangle corners when it draws - whether the program writes its
  descriptions there in a way the weave does not see, or the address of the table as the weave reads it is not the one
  the program meant.
- weave/d3d12_xs.cpp, the rectangle look: for a place no view of the weave's wrote, its words, the console descriptor's
  address in them and the texture placed there; for the table, its heap, its place in it and the memory there.

## 2026-12-01 - the program writes the Windows console's own descriptions into its table (agent's start 16:57)

- ExCorvus: "go on, find it". The rectangle look now also reads the rectangle's table again at the next present, after
  the program handed its lists over: the same words as when the draw was recorded. Not a question of time.
- **The weave's way back is right:** the program sets the table by a handle in the card's range the weave told it
  (e.g. 0x300b3ef60); the weave turns it into the place 0xB3EF60 bytes into the large heap, the place the program means.
  There, in the part the program shares with its 174 MiB buffer, the program keeps a ring: per frame, at the table's
  place, 16 zero bytes and then **a buffer description in the Windows console's own form (AMD's V#)**: base address
  0x2_03c9ff80 (moving forward 0x20000 with each frame), 256 bytes (word 2 = 0x100), word 3 = 0x30014fac, whose low
  twelve bits 0xfac are AMD's x, y, z, w selection of a buffer description. Right after it (48 bytes after the table's
  start) its vertex buffer begins (the rectangle's corners: -1, 1, 0, white, picture coordinates). The "places 1 to 3"
  the look printed are those vertices, not more of the table.
- So the program writes its descriptions itself, raw, in the console's form, into the memory the PC's graphics library
  took over as the GPU's descriptor heap (the record's "not established" of 2026-11-28 is now established for this
  table). The PC driver reads that memory in its own form. Where the address 0x2_03c9ff80 comes from is not known (not in
  the weave's log).

## 2026-12-01 - correction: the PC driver reads the program's buffer description where the program wrote it (read in the fork)

- ExCorvus: "the adress schould be valid on my card, they both are rdna"; then "one after another. go ahead" (to: the
  translated shaders read the descriptions themselves, constant buffers first).
- **Withdrawn before anything was built:** the agent's account that the PC driver reads a constant-buffer description
  at the start of a 32-byte place while the program wrote it in the second half. Read in the vkd3d fork
  (libs/vkd3d/resource.c d3d12_desc_create_cbv_heap / _embedded, libs/vkd3d/state.c): the graphics library itself
  writes every constant-buffer (and raw buffer) description at packed_raw_buffer_offset = max(the driver's smallest
  buffer offset, half the place) = 16 bytes into a 32-byte place ("RDNA2 consideration" in its own comment), the first
  half holding the typed part. That is where the program wrote its V# (16 zero bytes, then the description). So the
  driver reads the program's description where the program put it, in the AMD form the program wrote: both are RDNA,
  as ExCorvus said. The address in it (0x2_03c9ff80) is of the same kind as the card handles the weave gives (0x3_00...),
  not one of the program's memory addresses. Nothing to build for constant buffers in tables.
- What the rectangle draws with those constants is therefore not known to be wrong: the flat colour of the press-A
  screen (red 32, green 32, blue 44) over the whole plain plane may be its own picture.

## 2026-12-01 - through the lens: what the program's shaders write is empty, but one colour volume (agent's start 17:10)

- ExCorvus: "start it" (one start with the lens, to see the HDR scene plane on its own). The lens's eye now also
  watches the two kinds of screen surface (device slot 127), only looking (weave/d3d12_xs.cpp); the start script also
  photographs the lens's helper window. The lens was already on in the agent's starts of 16:30 to 16:57; their pictures
  of the helper window were not taken.
- **What the lens saw** (runs/2026-12-01-1710-port/lens-numbers.txt): 136 pictures the program's shaders write or draw
  into, copied back from the card between 13 and 60 s: every one ALL ZERO except one volume of 33 x 33 x 33 in format
  10 (16-bit float colour), 59% of its bytes not zero, shown as a cube of colours: by its shape a colour table of the
  kind used to grade a picture. The volumes of 32 x 32 x 32, 64 x 64 x 64, 8 x 8 x 40 and the rest: all zero. The screen
  surfaces did not get a turn among the six pictures a round in this minute.
- **The door's summary in the same start:** of 2048 calculating shaders seen, none made by the door in that summary
  line; reasons led by "the program reads a user register its table does not name" (761), "a buffer access by element
  number" (311), "a thread number its setup words do not give it" (222), "nothing says whether its wave has 32 or 64
  lanes" (134), "both 32-lane and 64-lane forms" (112), "a sampler from no sampler table" (94). 11 dispatches said held.
  So the pictures the program's calculating jobs should fill stay empty, and what is drawn from them is empty too
  (AGENTS rule 9 and 10: the shaders are the missing piece the frames wait for).

## 2026-12-01 - the vendor's lane form: the door runs shaders with both lane forms (built, agent's start 17:20)

- ExCorvus: "it works in 2 lane forms because the nvidia implementation is already in the game. woven in by the devs.
  focus, stop analyzing is in repeat. if the laneforms aren't adaptabley we have to introduce a switch between amd and
  nvidia, on the console that happens by default."
- **Built** in the fork's dxil-spirv (ExCorvus/dxil-spirv-xbox a4bfa95d; vkd3d-xbox 5d0ad611), bc/module_xbox_ir.cpp
  decide_wave: a shader with both 32-lane and 64-lane forms of its lane masks runs in the size it declares, else in the
  vendor's form; a shader with lane work and no form likewise. The vendor's form: AMD's 64 lanes by default, NVIDIA's 32
  when the file %LOCALAPPDATA%\whiwhi\lanes-nvidia is there (said once in the log). Until now both were refused ("uses
  both 32-lane and 64-lane forms", "nothing says whether its wave has 32 or 64 lanes": 112 and 134 at 17:10).
  xbox/door_test.cpp: a shader with both forms is made (in its declared 32 lanes); all 19 as expected, spirv-val
  accepts all.
- **The start of 17:20** (runs/2026-12-01-1720-port): the log says "AMD (64 lanes) - the default". After 2048 calculating
  shaders: 168 made (132 at 15:40), none refused for its lane forms; 188 reached the card (144 at 15:40). Reasons left,
  largest first: "a user register its table does not name" 808, "a buffer access by element number" 301 + 47, "a
  thread number its setup words do not give it" 208, "a sampler from no sampler table" 95, "a scalar load the door cannot
  trace to a root parameter" 45, "the container could not be read" 39. The lens: 22 pictures, 2 with content.

## 2026-12-01 - the console system's own table in s0:s1 (agent's starts 17:26, 17:27, 17:28)

- ExCorvus: "go on" (the door's largest reason, "a user register its table does not name", 808 at 17:20).
- **Built** (dxil-spirv 88141af2, vkd3d 33aca538): the door's refusal says what the program does with such a register: the first
  instruction that reads it, and the scalar loads through such a pair as an address, by place in bytes.
- **The starts of 17:26 and 17:27 stopped** at about 8 s, after the first present, both at line 736 of the log, without
  a fault: in both the weave's line "the program's window is not in front ... in front is another window (Windows
  Terminal)" at the first picture (the agent's log window); in every start that ran on, the program's own window was in
  front. The start script now brings the program's window to the front again whenever another took its place; at 17:28
  it ran normally. Not a change of the door.
- **What the unnamed registers are (start 17:28, 952 shaders refused for it):** s0:s1 is an address; the shaders load
  through it at fixed places: 16-byte loads at bytes 0, 16, 32, 48, 64, 80 (the size of AMD's buffer description), and
  single words at 4, 8, 12, 68, 76, 124, 328, 504, 1928 (counted over shaders: 744, 517, 515, 514, 514, 514 for the first
  six). Some shaders use s0 to s3 directly as a buffer description (90). Unnamed by the module's tables: so it is what
  the console's system hands every such shader itself, the same places every time, not something the program writes.

## 2026-12-01 - the fixed samplers arrive through s0:s1, as the module's own table says (built, agent's start 17:41)

- ExCorvus: "go on. we already found that the gane just closes itself when it's not in funus" (the program closing when
  its window is not in front is known; the entry of 17:26/17:27 above is not a new finding).
- **Read in the module (the door's readings, the bytes after the program):** after the code comes only the filler, then
  the module's own tables. A fixed sampler's entry (kind 4), e.g. 4 0 0 0x13 0x1500: shader register s19, and in its last
  word the low byte 0 (the register it arrives in: s0) and the second byte 0x15 (its number in the root signature's list,
  as the module reader's own note says). The numbers run 0, 1, 2, ... over registers 14, 6, 0, 16, 8, 18, ...; the
  shaders load 16 bytes through s0:s1 at 0, 16, 32, 48, 64, 80: fixed samplers number 0 to 5. So s0:s1 is the table of
  the root signature's fixed samplers, 16 bytes a sampler, named by the module itself; the door had taken a fixed sampler
  to "arrive in no register".
- **Built** (dxil-spirv a25e739c, vkd3d bdf04486; whiwhi weave/d3d12_xs.cpp): the door takes a kind-4 entry as naming the pair at
  its register, and that pair as the fixed samplers' table (a sampler table of space 1024, place k = fixed sampler k) when
  all fixed samplers name the same pair, every load through it takes one whole sampler at a 16-byte place, and the pair
  is read for nothing else; otherwise such loads stay untraced and are refused by name. The weave's PC root signature
  declares fixed sampler number k as register k of space 1024 (until now the space after the last parameter; the drawing
  pass refuses fixed samplers either way). Door test: a fixed sampler in s0 is made, its SPIR-V sampler in set 1024; all
  20 as expected, spirv-val accepts all. The door's readings also show the module after the program.
- **The start of 17:41** (runs/2026-12-01-1741-port): after 2048 calculating shaders, "a user register its table does not
  name" 160 (808 at 17:20); 159 made; 195 reached the card. The reasons now, largest first: a buffer access by element
  number 488 + 180 + 53, a register at its start that its setup words do not give it 293, a thread number its setup
  words do not give it 232, a user register its table does not name 160, a sampler from no sampler table 97, a scalar
  load the door cannot trace 51.

## 2026-12-01 - element size: the door reads buffers by element number (built, agent's start 17:54)

- ExCorvus: "go ahead element size".
- **Read in the module (readings of 17:41):** the second table's word 3 of each resource, marked "meaning not
  established" by the reader: 0 for a constant buffer, and for read-only and writable resources values like 48, 176, 12,
  68, 116, 28, 20, 16, 4 (and 1 or 2044 for some): the element size of a structured buffer, which the shader's compiler
  knows from its declaration and the program puts into the buffer's description from the same declaration.
- **Built** (dxil-spirv 5953cfa7, vkd3d 07330ddd): a description loaded from a table place carries that place's element size
  (and a root buffer its entry's); a buffer access by element number (MUBUF/MTBUF idxen) becomes element x size + the
  offsets (with offen as well, the offset in the register after the element number); with no whole-word size given it is
  refused, naming the size. Door test: read and write by element with size 16 made (the SPIR-V multiplies by 16), and
  refused with none; all 21 as expected, spirv-val accepts all.
- **The start of 17:54** (runs/2026-12-01-1754-port): after 2048 calculating shaders, none refused for an access by
  element number (about 720 at 17:41); 237 made (159); 279 reached the card (195). The lens: 70 pictures, 2 with content.
  The reasons now, largest first: a scalar load from an address the door cannot trace to a root parameter 374, a
  scalar register this door does not carry 314, a register at its start that its setup words do not give it 293, a thread
  number its setup words do not give it 231, a user register its table does not name 160, a sampler from no sampler
  table 128 + 45 + 31.

## 2026-12-01 - registers 102 to 105; a heap step built and withdrawn; ExCorvus's start of 18:29 back where it was

- **Registers 102 to 105** (dxil-spirv 74b6aabf, vkd3d 693f8330): on RDNA (GFX10) the scalar registers 0 to 105 are
  ordinary registers (the disassembler's largest scalar register there is 105); the door's instruction reader took the
  older generation's rule, 0 to 101, with 102 to 105 named flat-scratch and xnack-mask, and refused s104 as "a scalar
  register this door does not carry". Door test: a table address moved into s[104:105] and read from there is made.
  The weave's own instruction reader (weave/shader_isa.cpp, weave/shader_meaning.cpp) still has the older rule (101):
  noted, not changed.
- **The start of 18:04** (runs/2026-12-01-1804-port): that refusal gone (314 at 17:54); 236 of 2048 made, 280 reached
  the card; the untraced scalar loads 674 (374): the shaders that stopped at the register now stop at the next thing.
  The lens: 74 pictures, 2 with content.
- **Read in the door's words at 18:07:** the untraced scalar loads go through the register pair the module names as kind
  5, the resource heap itself, taken by number; the program builds the address itself, with the upper half set to 0,
  and reads each description from the heap at the place it computes. The program's root signature says the same: its
  shaders take their resources straight from the heap by number.
- **A heap step, built and withdrawn** (18:07 to 18:19, never committed): the weave gave the card its own table over the
  whole resource heap, in an extra space, set by the weave on every list, and the door followed it. Withdrawn
  (ExCorvus: "i am fairily certain that as soon as heaps entered your think, you stopped doing the correct thing.
  backtrack further"): it stood in front of Windows, whose graphics library answers "take from the heap by number"
  itself (rule 1); it did the program's own heap work on its lists (rule 3; ATTRIBUTION item 4); it was built on top
  instead of at the source, the shader's own way of reading the heap (rule 8); and it was never said to ExCorvus in plain
  words before it was built. It was modelled on the weave's older table for the sampler heap, which has the same form:
  noted, not touched.
- **The correct step, not built:** the door writes the shader's reads from the heap in the card's own form of direct
  heap indexing, so that Windows' graphics library answers them from the heap the program set; the weave adds nothing
  there. It waits for ExCorvus's yes.
- **The agent's starts of 18:07 to 18:19** (runs/2026-12-01-1807-port to -1818b-port): the pictures stopped at present
  64, at about 9 s (18:07 to 18:14), or after the first present (18:15 to 18:19), the program still running. In all
  but one another window was in front at the program's first picture (the log window, in Windows Terminal, and later a
  plain console window); the program stops when its window is not in front (seen at 17:26). The agent said at the time
  that these starts had the program's window in front; the logs say that only the start of 18:11 did, and it stopped at
  8.8 s all the same: its cause is not known. From 18:15 the graphics library's pipeline cache for the program was set
  aside as a test and the start script was changed between starts; with the log window in front, those starts show
  nothing about the cache. The cache files of those starts are kept, unused, in
  `%LOCALAPPDATA%\whiwhi\vkd3d-cache-set-aside-1815`.
- **Taken back to the state of 18:04** (ExCorvus: "undo it, undo it. undo it!"): the door at 5953cfa7 with the register
  fix, the weave at its last commit, the cache made while the heap step was in set aside too, so that the next start
  built it fresh.
- **ExCorvus's start of 18:29** (runs/2026-12-01-1829-port): "it was as it was when i left". The pictures kept coming
  (present 1024 at 88 s); 237 of 2048 made, 280 reached the card; the reasons, largest first: a scalar load from an
  address the door cannot trace to a root parameter 674, a register at its start that its setup words do not give it
  293, a thread number its setup words do not give it 231, a user register its table does not name 160, a sampler from
  no sampler table 137 + 48 + 31 (18:04: the same, the thread number 232). The lens: 58 pictures, 2 with content. The
  program ended at 18:31 on the C++ exception thrown by the installation's XboxBvhBuilder.dll, as before. Its log also
  holds 48 requests that the weave's xcrdapi says it did "NOT carry out (option bits this library does not carry
  out)", as in the starts of 15:42, 16:03 and 16:12: noted, not followed yet.
## 2026-12-01 - the resource heap taken by number, in the card's own words (built, in the port)

- ExCorvus: "yes, that is a good idea" (to: the door writes the shader's reads from the heap in the card's own form of
  direct heap indexing; Windows' graphics library answers them; the weave adds nothing; a plain read says "not yet").
- **What was there already:** the weave passes the program's root signature flags unchanged (d3d12_xs.cpp,
  program_layout_signature), so the program's CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED reaches the graphics library, and the
  library sets up the whole heap for such a root signature itself (vkd3d libs/vkd3d/state.c; libs/vkd3d-shader/dxil.c,
  dxil_resource_is_global_heap). dxil-spirv reads the shader language's own words for it (createHandleFromHeap,
  annotateHandle). The program and the library split a 32-byte place alike: a picture's description in the first half,
  a buffer's in the second (FINDINGS 2026-12-01, "correction: the PC driver reads the program's buffer description").
- **Built** (dxil-spirv 157c6a27, vkd3d 1e91b1e0; the weave unchanged): the register the module's first table names as
  the heap itself (kind 5) holds the heap's start; a description loaded from it is "view number n of the heap", n the
  shader's byte offset divided by 32, written as createHandleFromHeap(n) with annotateHandle (the kind of view, writable
  or not, the component type). Read-only or writable by what the instruction does, by Windows' own rules: a sample or a
  gather read-only, a write or an atomic writable. A plain read is refused by name: "a description taken from the
  resource heap by number and only read: read-only or writable is not known yet".
- Door test: four new shaders, all as expected; spirv-val accepts all. A sample and a write through the heap made; a
  plain read "not yet"; a write at a place the shader computes from its root constant made (the SPIR-V takes the
  constant as the heap's index); a buffer in the second half of a place made. For this the test answers a binding over
  the whole heap from the heap, the way vkd3d answers it in the port; every other binding keeps dxil-spirv's default.
- Not touched: the weave's own table for the sampler heap (same flaw as the withdrawn heap step), and the tables'
  road, which still refuses a sample through a table place whose class the table does not say.
## 2026-12-01 - looking for the video's shader; the storage reads the weave turns down (ExCorvus's starts 18:50, 19:02, 19:34; read, nothing built)

- **The starts** (runs/2026-12-01-1850-port, -1902-port, -1934-port): 18:50 before the heap build; 19:02 and 19:34 with
  it. All three the same as at 18:29: the pictures keep coming, the press-A background, no intro picture, the end on
  the XboxBvhBuilder.dll exception. ExCorvus at 19:34: "it looked the same". At 18:50 and 19:34 the door counted 0 made:
  the graphics library took the shaders it had made before from its pipeline cache and asked the door only for the
  ones not made (the same shaders, byte for byte, from start to start). At 19:02 the new door made the library make
  every shader anew: no present between 6 s and 55 s.
- **The heap build at 19:02:** 237 of 2048 made, as before; the untraced scalar load (674) is gone, and in its place
  "a description taken from the resource heap by number and only read: read-only or writable is not known yet" (591),
  nearly all of them scalar loads of words (SMEM opcode 9) through a description from the heap.
- **The light (ExCorvus: ray-traced global illumination and normal shadows):** about sixty of the program's calculating
  shaders send rays (the door's "ray tests"); none is made: most stop at the thread numbers or at a jump to an address
  held in registers, and the door would turn down the ray test itself ("a ray intersection test"), a no, not a "not
  yet". Nearly all of them read the resource heap; the heap is read by about three quarters of all calculating
  shaders. The light structure is first asked of the installation's XboxBvhBuilder.dll when the world loads, where it
  throws.
- **AMD's effects:** the program creates one FidelityFX context in every start: the upscaler (descriptions 0x10000,
  0x1000002 the backend, 0x1000b the upscaler version, by the numbering of AMD's SDK 2.4.0). No denoiser (ray
  regeneration, 0x50000) and no radiance cache (0x60000) is asked up to the end of the starts. The installation's
  amd_fidelityfx_upscaler_xbox.dll names every effect of the SDK in a list of names (FFX_EFFECT_DENOISER, _MLD, _NRC
  among them); its working parts are the upscaler's. AMD's SDK 2.4.0 ships the denoiser signed only for D3D12
  (amd_fidelityfx_denoiser_dx12.dll), not for Vulkan.
- **The video:** the installation's Bink2Scarlett.dll carries no shaders (its card-assisted decoding, BinkGPU, is named,
  not seen used). The program makes the video's nine one-channel layers (format 61, in rows, on the pool's own pages)
  after the press-A background is on the screen (19:34: background at 7 s, layers at about 20 s). From then on nothing
  new is drawn into the large 3840 x 2160 layer: the fold look sees two kinds of draw into it in the whole start, both
  the plain rectangle of the background (its table holds a constant buffer and the rectangle's corners, no picture).
  So no drawing shader puts the video into that layer; left is a calculating shader writing into it (the layer is
  made writable). Not established which one. Whether the views of the layers were answered is not in the log: the
  weave writes down new kinds of placed-texture views only up to 32, reached before the layers come.
- **shaders.rpf** (read-only, header and the order of its bytes only): it begins "RPF9"; the table after the header is
  as disordered as locked data (7.95 bits a byte, almost no zero bytes), the pieces further in are ordered (packed, not
  locked). It is not opened (safety rule 3): the program unlocks it itself and hands each shader to the device, where
  the door reads it.
- **The storage reads the weave turns down** (weave/xcrdapi.cpp, carry_out; the same in 18:29, 19:02 and 19:34, each
  kind written down at most 24 times): (1) packing kinds 0xe and 0xa (options 0x20000e, 0x20000a; the weave carries out
  only 0, a copy, and 1, zlib), all from one file the program opens after its first five, read into its graphics pages
  in pieces of 64 KiB; (2) zlib pieces into pages whose page-table entry is still 0 ("no page that is handed out"), from
  that file and from three others, two of them over 900 MB into the file. Against rule 2. Which files: not written
  down (the weave names only the first five files opened). A queue method +0x30 is answered "not implemented", 6 times.
## 2026-12-01 - the storage reads turned down: BCPack textures; each now names its file (built, in the port, not started yet)

- ExCorvus: "let's start with the step" (to: the weave names the file of every read it turns down and every file the
  program opens; the packing kinds looked up in Microsoft's public documentation).
- **Read in public documentation** (docs.xbox.com and learn.microsoft.com, the console's DirectStorage,
  dstorage_xs.h): DSTORAGE_REQUEST_OPTIONS is a set of fields: bit 0 ZlibDecompress (RFC 1950), bits 1-4 BcpackMode
  (1 BC1, 2 BC2, 3 BC3, 4 BC4, 5 BC5, 6 BC6H, 7 BC7), bits 5-20 SwizzleMode, bit 21 DestinationIsPhysicalPages, bit 22
  SourceType, bit 23 SourceIsPhysicalPages. The console's hardware applies zlib, then BCPack, then the swizzle, while
  reading. BCPack is Microsoft's own entropy coder for BCn texture data ("colour endpoints separated from palette
  indices and compressed using a rANS algorithm"); its format is not described in public. When zlib and BCPack are
  both asked, the request's IntermediateSize (+0x34) says the size between them.
- **So the reads turned down at 18:29, 19:02 and 19:34:** options 0x20000e = BCPack BC7 into physical pages; 0x20000a
  = BCPack BC5 into physical pages; no zlib in either. Compressed textures, unpacked by the console's hardware; not the
  video's layers (one-channel pictures in rows, filled by the processor).
- **Built** (weave/xcrdapi.cpp): every file the program opens is named (up to 64; until now 5); every read turned
  down says its file, its size and offset, and its options in the documentation's words ("no zlib, BCPack BC7 (mode
  7), into physical pages"); the packing case says "a packing this library does not carry out yet" (rule 2), until now
  "option bits this library does not carry out"; the zlib reads into pages with an empty page entry name their file
  too. Up to 64 such lines (until now 24). Nothing carried out differently. weave\build.cmd 27 of 27. In the port
  (xcrdapi.dll built 19:40); C:\whiwhi-alpha\weave_files.txt corrected for d3d12core.dll, d3d12_xs.dll and xcrdapi.dll.
- Still open and against rule 2: the queue's method +0x30, answered "not implemented" (6 times in each start).
## 2026-12-01 - the turned-down reads by file; the door names the colour turn (start 19:46; built, in the port, not started yet)

- **ExCorvus's start of 19:46** (runs/2026-12-01-1946-port), with the storage library naming its files: the program
  opens at least 64 files through it (the weave names 64, its limit; its twelve archives, the texture databases under data\ttdb, four packs). Turned down:
  BCPack BC5 (44 lines) and BC7 (20), all from ttdb_graphics.ttpf; zlib reads into pages whose page-table entry is
  empty, from ttdb_props (four parts), ttdb_graphics, ttdb_maps and ttdb_interiors. Nothing from movies.rpf or
  ttdb_ui.ttpf. So these are textures of the world and of general graphics, not the intro's or the menus'. Each kind
  stops at 64 lines; there may be more.
- ExCorvus, on a converter for BCPack: "we don't need to replicate it, or so, just weave in the way we're allowed to".
  Looked at, read-only: the texture converter in her Dalamud installation is DirectXTex (Microsoft's open-source
  library, through OtterTex); it converts between the PC's formats, BC5 and BC7 among them, and holds no console
  parts and no BCPack. The card reads BC5 and BC7 itself; what the console's hardware adds is the BCPack unpacking
  before them.
- **Built** (ExCorvus: "add the line and commit"; dxil-spirv a98d6803, vkd3d 85741454): the door names a shader that
  carries two or more of the numbers of the turn from a brightness layer and two colour layers to red, green and blue
  (BT.601, BT.709 and BT.2020, full and studio range) among the constant words of its code: in its analysis
  ("brightness and colour to red, green and blue: ...") and in the log ("xbox door: a shader that turns brightness and
  colour layers into red, green and blue (fingerprint): the numbers; how often it reads and writes pictures; made or
  why not"), up to sixteen. Nothing about what is made changes. Door test: the pictures shader with 1.402 and 1.772 in
  its code made and named; no other test shader named; all as expected, spirv-val accepts all. In the port
  (d3d12core.dll built 19:52; weave_files.txt updated).
- Not covered: a shader that takes the numbers from a constant buffer, and the drawing shaders (the weave's own
  translator), which this door does not see.
## 2026-12-01 - constants read through descriptions from the resource heap (start 19:55; built, in the port, not started yet)

- **ExCorvus's start of 19:55** (runs/2026-12-01-1955-port), with the door naming the colour turn: "i think the 'intro
  video' is really just a loading screen with an intro video laid over". The door named 16 shaders, each by two
  numbers only: about 0.213 with 0.714 or 0.165. 0.2126 and 0.7152 are BT.709's weights of the opposite turn, from red,
  green and blue to brightness, which lighting and exposure shaders compute; the check's rounding (0.0012) let them
  pass for the video numbers 0.213249 and 0.714136. No calculating shader carries a whole set of one standard (such as
  1.402 with 1.772, or 1.164 with 1.596 and 2.017). The named shaders are not the video's; the check is too loose.
- **ExCorvus:** "....are the heaps the block of constants?" The largest "not yet" group at 19:02 (591): a description
  taken from the heap by number, through which words are read with the scalar buffer load (s_buffer_load, SMEM opcodes
  8 to 12), the instruction the compiler uses for a block of constants. The program writes its constant blocks'
  descriptions into the second half of a heap place itself (the rectangle's table, 2026-12-01). A shader that takes
  its numbers from a constant block reads them on this road.
- **Built** (ExCorvus: "let's go"; dxil-spirv c6ed5079, vkd3d 07b9f18c): words read with the scalar buffer load through
  a description from the resource heap are read through a read-only raw buffer view of that heap place
  (createHandleFromHeap, annotated read-only raw buffer). The instruction only reads; the graphics library keeps a
  constant block's and a raw buffer's description in the same half of a place, the same bytes, so the view reads them
  whichever the program put there. Other plain reads from the heap (vector buffer loads, picture loads) still say "not
  yet". Door test: one word read from heap place 0 and written into a buffer of place 1, made; the SPIR-V reads the
  heap's read-only views and writes its writable ones; all as expected, spirv-val accepts all. In the port
  (d3d12core.dll built 20:02; weave_files.txt updated).
## 2026-12-01 - views of rows behind the page record take the rows road (built, in the port, not started yet)

- **The layer** (docs/SEQUENCE.md, "the layers, inside out", 3: views). ExCorvus: "build it, yes".
- **What was turned away:** a view by address behind the program's page record whose description says rows (layout
  0x100, or 0), where the program placed no texture, went to the archive road, which reads only AMD's block modes:
  "layout number 0x100 (not one of AMD's block modes)", about 14,900 times in every start, in the loading burst.
- **Read first:** "rows" is the program's own rule for untiled data (read in the image, xg_xs.cpp): a level's width
  and height shifted, tight rows with no padding, the levels one after another, the slices after them; the weave's
  layout library answers the program's layout question with it (XGSuggestSwizzleMode, about ten times a start). AMD's
  mode 0 in its address library pads every row, so the archive road would read such bytes at the wrong spacing.
- **Built** (weave/d3d12_xs.cpp, answer and own_rows): such a view takes the road of the program's own rows (own_rows),
  with its bytes found through the page record as the archive textures' are; the rows are handed to a PC texture as
  they lie, nothing rearranged; the follow reads them again through the page record (follow::Texture by_record), and
  their view pages are counted under a texture made here, as an archive texture's. The weave names up to 32 kinds of
  them ("a texture in rows behind the page record: type, size, levels, format ... found through the page record").
  Only part of its pages shown: "a texture in rows behind the page record, only part of whose pages the image has
  shown". weave\build.cmd 27 of 27 (no sample test reaches this road: it needs the program's page record and the
  device). In the port (d3d12_xs.dll).
## 2026-12-01 - AMD's arrangement in ordinary memory takes the archive road (start 20:17; built, in the port, not started yet)

- **ExCorvus's start of 20:17** (runs/2026-12-01-2017-port), with the rows behind the page record on the rows road:
  "something is still missing. BUT it does feel like this was the longest one so far". The program asked twice as many
  texture views as before (65,536 by the weave's last count) and the weave answered 50,089 (31,326 PC textures, 2.5 GB
  in rows); at 20:04: 12,507 of 32,768. The refusal "layout number 0x100" is gone. On the new road: one-row colour
  strips (format 29, type 2, 133 to 1025 pixels) and tables of 16 columns in 16-bit floating point (format 10). The end
  as before (XboxBvhBuilder.dll, about 90 s).
- **Still turned away:** "layout number 0x105 on a texture in ordinary memory (there the bytes lie in rows)", 11,146
  times; "a texture only part of whose pages the image has shown", 4,299 times.
- **Read first:** for a description in one of AMD's block arrangements (layout 0x101 to 0x11f) the weave's layout
  library answers the program with AMD's arrangement (xg_xs.cpp, make_tiled_plan, from the address library), so the
  program lays the bytes of such a texture in that arrangement, in ordinary memory too. The rows road (own_rows) read
  ordinary memory only as rows and refused it.
- **Built** (ExCorvus: "build it"; weave/d3d12_xs.cpp, answer): where the bytes are found and how they are laid are two
  questions. A view of a texture in ordinary memory whose description names a block arrangement takes the archive
  road, with its bytes read from that memory instead of through the page record, and is rearranged by AMD's rule as
  an archive texture is; the follow reads it again from that memory (follow::Texture in_memory). The weave names up to
  32 kinds ("a texture in AMD's arrangement in ordinary memory: ..."). weave\build.cmd 27 of 27 (no sample test
  reaches this road). In the port (d3d12_xs.dll).
## 2026-12-01 - the storage queue holds until the program's go; Windows' I/O ring reads (built, in the port, not started yet)

- **The layer** (docs/SEQUENCE.md, "the layers, inside out", 2: storage). ExCorvus: "read it", then "there has to be
  something in windows, that works this out by itself or not -> careful not to slop into console-PC logic again", and
  "yes, but it needs to replace the weave in these spots, not get it handed back by it".
- **Read:** the memory library numbers its physical pages from 1; an entry of 0 names no page, and the memory library
  noted no refusal of its own in the starts (only the 64 "entry 0 names no page" lines). The program writes each entry
  itself after it maps a page (fn at 0x55aa6a0). The storage library carried every request out inside EnqueueRequest,
  at queueing. The log shows, in every round: requests (+0x18), a status (+0x20), then +0x30, answered "not
  implemented", then IsComplete.
- **Public rule** (docs.xbox.com, IDStorageQueueX): "A DirectStorage queue holds entries until the title calls Submit
  on the queue, or one of the Enqueue methods fills more than half of the queue's capacity since last submission and
  triggers an automatic submission. All entries in a DirectStorage queue complete in the order they are enqueued."
  In Microsoft's public order +0x30 is Submit. The public DSTORAGE_QUEUE_DESC has no auto-submit field
  (docs/console-libs/xcrdapi-dstorage.md corrected).
- **Windows' own:** Windows 11's I/O ring (kernelbase.dll: CreateIoRing, BuildIoRingReadFile, SubmitIoRing,
  PopIoRingCompletion), on this PC up to version 4, 65,536 entries.
- **Built** (weave/xcrdapi.cpp, xmem.cpp/.h, tests/test_xcrdapi.cpp): EnqueueRequest and EnqueueStatus hold their
  entries (the request's 64 bytes copied); +0x30 is Submit; past half the queue's capacity the queue submits on its
  own. At the go each held read goes to the queue's own I/O ring of Windows, which reads the file bytes straight
  into their place: the program's memory, or the physical pages the program's page-table entries name, looked up at
  the go (new: whiwhi_xmem_page_memory names where a page lies). The weave keeps what Windows has no part in: which
  page an entry names, and unpacking a zlib piece (Windows reads its packed bytes into the weave's memory; the
  unpacked bytes go to their place). Then each held status is written, in order. Where Windows has no ring, its plain
  reads take the pieces. An entry still empty at the go: "the page-table entries name no physical page that is handed
  out, at the go". BCPack stays "not carried out yet".
- weave\build.cmd 27 of 27; the storage check rewritten to the public rule: nothing arrives before the go; an entry
  filled after queueing and before the go counts; the automatic go of a queue of 4 at its third request; failures in
  order through the status. Its log: "a queue's reads go to Windows' I/O ring: made". In the port (xcrdapi.dll,
  xmem.dll).
## 2026-12-01 - the storage tally without a cap (starts 20:24 and 20:48; built, in the port, not started yet)

- **ExCorvus's start of 20:24** (runs/2026-12-01-2024-port): "nothing is changed. did you do patchwork instead of
  working at the source for the screen layour, maybe? are you making it draw reverse and then flip?" Nothing is drawn
  upside down; the order of the present's planes is a rule of the weave's own ("the last plane at the bottom", set at
  16:10 before HDR was on; with HDR the program hands plane 0 as the 4K plain layer and plane 1 as the smaller HDR
  layer), not the display's: no public source gives this program's order. A texture in AMD's arrangement in ordinary
  memory: none answered, 3,430 times "whose bytes cannot all be read".
- **ExCorvus's start of 20:48** (runs/2026-12-01-2048-port), with the storage queue holding until the go: Windows' I/O
  ring read in every round; the program's Submit came each time, once the automatic go past half a queue's places
  (2,080 requests); over 8,192 reads into physical pages. The memory library still wrote 64 times "entry 0 (0x0) names no
  page that is handed out" when a zlib piece was to go into its page, after the go: for those reads the program had not
  filled its entries even at its go; the timing was not their cause. The storage library's 64 lines of requests not
  carried out all went to BCPack, and its statuses carry only the first failure of each round (BCPack), so the empty
  entries were counted nowhere.
- **Built** (ExCorvus: "do it"; weave/xcrdapi.cpp): the storage library keeps a tally of the whole start without a cap,
  every request not carried out under its reason and its file, every request carried out under its file and kind
  (plain or zlib, into the program's memory or into physical pages), and says it in full ("storage, the whole start so
  far: ...") whenever a reason and a file appear together for the first time and whenever the number not carried out
  reaches a power of two. Nothing carried out differently. weave\build.cmd 27 of 27. In the port (xcrdapi.dll).
## 2026-12-01 - the storage tally, one line a row (start 20:55; built, in the port, not started yet)

- **ExCorvus's start of 20:55** (runs/2026-12-01-2055-port): "just wondering if it's pcpack or those, can we not just
  fork them or so?" The tally reached the log, but each tally was one message, and the log takes 2,048 characters a
  message: the last rows (the texture databases, last in the alphabet) were cut off, and other threads' lines fell
  between its parts. As far as it reached: 58,221 requests carried out, 2,736 not; BCPack from ttdb_graphics, the maps,
  interiors, peds and decorations databases, octa_imposters, peds_loose, lighting and textures_loose. The memory
  library: 64 times an empty page-table entry for a zlib piece into its page at the go; no failure for plain reads
  into pages.
- **Built** (weave/xcrdapi.cpp): each tally is written as a numbered heading and one line a row ("storage tally N: ...").
  weave\build.cmd 27 of 27. In the port (xcrdapi.dll).
## 2026-12-01 - BCPack unpacked where the console's hardware does, by bcpack-rs (built, in the port, not started yet)

- ExCorvus: "can we not just fork them or so?"; "are we *allowed to* fork it? will it make issues for us?"; "yes, we
  will ofc say what methods we use, but we are not gonna release any of the data that is making issues for us"; "yes,
  your recommendation" (local, not a public fork); "maybe the new fork just takes it as is".
- **Read first:** the program file names BCPack nowhere (all 120 MB searched read-only for the word, in both kinds of
  text): it leaves the unpacking to the console's hardware. Handing it the packed bytes would give it noise where it
  expects texture blocks. Windows' storage library for PC games knows other packings, not BCPack. So it is a spot
  where only the console's own hardware answers (rule 1): the weave's.
- **The method:** bcpack-rs by Ahmet Dedeler (MIT OR Apache-2.0), at commit c23cf5ce, cloned locally to
  E:\third_party\bcpack-rs, not forked publicly; it decodes BC1, BC3, BC4, BC5 and BC7 (BC6H's blocks not yet), its
  entropy layer from Microsoft's MIT-licensed silicon-rans. Its code and tables are not in this repository; NOTICE.md
  and docs/BUILD-AND-RUN.md name it and how to build it. Microsoft's patent on the method (US 11,234,023 B2, EP 3 991
  303 B1) is named there too: the use is private, for interoperability, not commercial.
- **Built:** weave/bcpack_bridge (Rust, ours): whiwhi_bcpack.dll with one C entry, whiwhi_bcpack_unpack (the
  console's BcpackMode, the packed piece as it is, the size the program asked for); it calls bcpack-rs's decode_chunk,
  writes nothing on any answer but success, and says why ("not yet" for BC2 and BC6H). cargo test: the entry gives
  byte for byte what bcpack-rs gives for its own synthetic stream, and refuses a size of no whole blocks without
  writing. weave/xcrdapi.cpp: a request's options read as BcpackMode (bits 1-4) and zlib (bit 0); IntermediateSize
  (+0x34) the size between them; at the go Windows reads the packed piece as it lies, then zlib, then BCPack (the order
  of Microsoft's overview), then the bytes to their place (memory or physical pages). Without whiwhi_bcpack.dll beside
  it: "BCPack ... not yet". Swizzle modes and the other bits stay "not carried out yet". weave\build.cmd 27 of 27; the
  storage check run once with whiwhi_bcpack.dll beside it: found, the junk BC7 piece "did not unpack" with bcpack-rs's
  own reason, nothing written, all checks passed. In the port: xcrdapi.dll and whiwhi_bcpack.dll.
## 2026-12-01 - BCPack unpacked; the empty page entries counted (start 21:15)

- **ExCorvus's start of 21:15** (runs/2026-12-01-2115-port), with bcpack-rs through whiwhi_bcpack.dll: "BCPack:
  unpacked by whiwhi_bcpack.dll beside this library". About 800 BCPack pieces unpacked into physical pages (126 from
  ttdb_graphics; the rest from the props, terrain, maps, interiors, peds, vehicles, vfx, ui, weapons, decorations,
  octa_imposters, peds_loose and weapon_liveries databases); not one "did not unpack". One BC6H piece (mode 6, 669,735
  bytes from lighting.ttpf): not yet, bcpack-rs does not rebuild BC6H blocks.
- **The tally** (storage tally 2): 53,382 requests carried out, 2,067 not; besides the BC6H one, every one "the
  page-table entries name no physical page that is handed out, at the go", from 43 texture databases (octa_imposters
  397, the props 148 to 183 each, peds_loose 90, ttdb_weapons 74, the maps 22 to 55 each, the terrain 29 to 51 each,
  the interiors 15 to 22 each, the peds 21 to 27 each). Reads into physical pages carried out at the same time: about
  10,000 (zlib, BCPack and plain). So about one read into physical pages in six finds its first entry 0 even at the
  program's go; the memory library notes "entry 0 (0x0)" each time. The end as before.
- Next (layer 2): which part of the program sends those reads, and when it fills their entries, from the record
  first.
## 2026-12-01 - the reads wait for the program's page: who fills the page-table entries, and the go that does not wait (built, in the port, not started yet)

- ExCorvus after the start of 21:15: "no i always hear all the audio. just the texture is missing and the world breaks
  (i assume because vast parts of it cannot load yet)"; "read it" (the program file, for the one missing answer: who
  fills the page-table entries the storage requests name, and when).
- **Read in the program file** (the port's copy, read-only): the function that writes one page-table entry
  (image+0x55aa6a0, a small function without an entry of its own in the program's function table) puts a page number
  (21 bits) into bits 20 and up of the entry in the program's own table, and is called from three places, all in the
  page mapper fn 0xf2c470 (at 0xf2c68e, 0xf2c813, 0xf2c9d4). In each of its three loops the mapper takes a page from
  its own free list (the list's end 0x1fffff stops the program itself, int3 at 0xf2c680), writes the entry on the
  processor at once, and afterwards hands the mapping to the graphics queue (the call at 0xf2cc7f, queue slot 31). No
  loop writes a 0. The mapper is called from nowhere directly: no call, jump or address load of it in the code, and its
  address is stored nowhere in the program file's data, so it is reached through something filled at run time. The
  storage requests are built by fn 0x4ffd520, called once, from fn 0x28c9730 (the storage device's method +0x228).
- **What follows** (an inference, not seen): an entry that is 0 at the program's go is one the mapper has not filled
  yet; the program's streaming queues the read and gives its go, and its mapper names the page on its own path. The
  weave carried out the whole queue at the go, so it was earlier than the mapper.
- ExCorvus: "we mustn't imitate hardware we have, B": no worker of the weave's own standing in for the console's
  chip; the PC's own way of reading later is Windows'.
- **Built** (weave/xcrdapi.cpp): at the go the queue takes its requests apart and hands the reads to Windows' I/O
  ring, and returns without waiting. Windows' answers are taken when the program next asks a status (IsComplete,
  GetHResult) or enqueues: the program's own asking is the clock, no thread of the weave's. Each request whose reads
  Windows has answered is finished then, in whatever order Windows answered; a read into physical pages whose entry is
  still empty, at the go or after, is read by Windows into the library's own memory, unpacked, and placed when the
  program has named its page. Each status entry is written when every entry before it is finished (Microsoft's public
  IDStorageQueueX: entries complete in the order they are enqueued). A request that waits is said after one, ten and
  sixty seconds (file, offset, the entry's address), so that "later" and "never" can be told apart; the tally counts it
  under "began waiting for the program to name its page" (not a failure), and once more as carried out when placed,
  also under "placed after the program named its page". A released queue waits for Windows' reads on their way.
- weave\build.cmd 27 of 27. In the check, a read into a page whose entry is empty at the go: the status stays
  unwritten and the page untouched while the entry is empty, then the bytes are placed and the status says success.
  The check's own mistake on the way: it expected the start of the second page to be zero, where the first request's
  bytes run on from the first page; changed to "unchanged by the refused request". Run once with whiwhi_bcpack.dll
  beside it: all checks passed. In the port: xcrdapi.dll.
## 2026-12-01 - the second memory: the driver timeout of 15:17 came from the graphics library; the memory below 1 TiB back (built, in the port, not started yet)

- ExCorvus, taking up the layers again inside out: "we need to just do the layers accordingly. i need to see
  something"; on the graphics library's fallback: "this error is inside original VKD3D? let us fix it. we need to do it
  accordingly".
- **Read again in the record** (this file, "a living world" and "DRIVER TIMEOUT at the port start of 15:17"; the
  weave's logs in runs/2026-12-01-1507-port and runs/2026-12-01-1517-port): the start of 15:07 (memory about 2 TiB up)
  ended with the C++ exception of XboxBvhBuilder.dll at about 80 s. The start of 15:17 (memory below 1 TiB) has no C++
  exception in the weave's log, and it reached the program's first upscaler dispatch at 78 s, which no start before
  had. The refusals to take memory over and the device loss came after that dispatch.
- **Read in the fork** (libs/vkd3d/memory.c, vkd3d_import_host_memory, written in vkd3d-proton by its authors in 2021
  and 2022): when the driver refused to take over memory the program gave, the original made a host-visible memory of
  its own and gave that to the graphics card ("Generally the app will access the memory through the main host
  pointer, so it's fine"). That is two memories: the program writes into its own, the graphics card reads the other,
  which nothing writes. In the start of 15:17 that happened again and again, 256 MiB each time, until the device's
  memory was used up ("Failed to submit command buffer, vr -2") and the device was lost. The original also took the
  memory over as any memory type the resource allows (types 3 and 7 in the log), without asking the driver which
  types this memory can be taken over as (vkGetMemoryHostPointerPropertiesEXT); Vulkan requires one of the types the
  driver names (VUID-VkMemoryAllocateInfo-memoryTypeIndex-01744). The fork's own roads for buffers and textures in rows
  (vkd3d_import_internal_buffer_memory, vkd3d_import_image_memory) already asked first and had no fallback. The driver
  probe of the same afternoon chose its types the way Vulkan requires, and the driver took every shape over, also
  below 1 TiB. That the types not asked for are why the driver refused at 15:17 is an inference, not seen.
- **Built** (ExCorvus/vkd3d-xbox 581dfd5f): the driver is asked first; the program's memory is taken over only as a
  type that both the resource allows and the driver names; a refusal is the driver's answer and is returned as it
  is, with the types and Windows' own description of the pages in the log ("No second memory is made"). The
  host_import_fallback option, set by vkd3d-proton for some other games, makes no second memory either.
- **Built** (weave/xmem.cpp, weave/tests/test_xmem.cpp): the program's memory below 1 TiB again, as built at 15:16
  (27e2d17, e01fcda) and taken out at 15:24 (c13bc5f, 407edc1). weave\build.cmd 27 of 27. In the port: xmem.dll and
  d3d12core.dll.
- What the next start can show: whether the ray-tracing library passes without its exception, whether the driver
  takes the program's memory over, and if not, the first refusal with the types the driver named. A refusal now
  stands where it happens; the program gets the driver's answer.
## 2026-12-01 - four starts; the reads that waited were all placed; past the 40-bit line; the audio heap's room (built, in the port, not started yet)

- **21:37 and 21:48** (whiwhi fe83632, the go that does not wait; runs/2026-12-01-2137-port, -2148-port): by the last
  storage tallies 57,766 and 84,452 requests carried out, 1 and 2 not (BC6H pieces of lighting.ttpf, not yet). About
  1,900 and 3,700 reads into physical pages began waiting for the program to name its page; at 21:48 every one of them
  was placed after the program did (the counts by file are the same in "began waiting" and "placed after the program
  named its page"), and in neither start did a read wait a second (no waiting line). So the empty entries at the go
  were "later", not "never": layer 2 carried out, but for BC6H. Both programs' crash notes: "Game Running", 1 min 33 s
  and 1 min 49 s, the scene loading list fbk_stry000_FBK_STRY000_INTRO_min. Both ended on the XboxBvhBuilder.dll
  exception, as before.
- **21:58** (whiwhi 45bf2db with vkd3d-xbox 581dfd5f, the memory below 1 TiB and no second memory; runs/2026-12-01-
  2158-port). ExCorvus: "i think the first start flatlined because it wasn't able to create all the pipelines, but the
  second one worked". The weave's last line before the end: "[acp_hal] ApuCreateHeap(0xff00000, 0x226e00): no room
  below 4 GiB (error 487)"; the program stopped at 52.6 s on a breakpoint of its own (image+0x43ad94e, rax 0x80004001),
  in "Game Init". The audio heap (weave/acp_hal.cpp) is one stretch of 256 MiB below 4 GiB, so that the audio chip's
  addresses fit 32 bits; since the memory library asked Windows for the program's memory below 1 TiB with no lower
  end, Windows placed it from the bottom, in the lowest 4 GiB first. At 21:59 the heap still found room (at
  0x1E2B0000); at 21:48, with the memory 2 TiB up, at 0xFF000000. Our own doing, from the change of the same night.
- **21:59** (the same build; runs/2026-12-01-2159-port): no C++ exception of XboxBvhBuilder.dll, no refusal of the
  driver to take over the program's memory, no device loss. Crash note: "Game Running", 1 min 29 s, frame 865, the
  intro's loading list. Storage: 46,513 carried out, 1 not (BC6H); no read waited for its page. The end: the
  ray-tracing library called the command list's method slot 148 (offset 0x4a0; arguments 0x280, 0x10, ...), which the
  weave answers "not provided yet, not implemented"; the library wrote to that answer, 0x80004001, as to an address
  (access violation, called from the program at image+0xfe4ff2; the weave's one refused take-over in this start, of
  0x80000000, reserved and not committed, is the same answer taken as an address). The record names slot 148 "upload
  memory" (workbench/WHOLE-PICTURE.md) and marked it missing (workbench/rebuild/audit_2_device_descriptors.md, 38).
  Not seen: whether the memory types the driver names were why it refused at 15:17; nothing was refused here.
- **Built** (ExCorvus: "yes. but do them one after the other with reporting, before start"): weave/xmem.cpp asks
  Windows for the program's memory between 4 GiB and 1 TiB (LowestStartingAddress 2^32 beside HighestEndingAddress),
  so the lowest 4 GiB stay for what has 32-bit addresses, the audio heap. weave/tests/test_xmem.cpp checks every kind
  of memory the library hands out starts at or above 4 GiB and ends below 1 TiB. weave\build.cmd 27 of 27. In the
  port: xmem.dll.
## 2026-12-01 - the ray-tracing library's upload memory: cut out of the program's own frame memory (built, in the port, not started yet)

- ExCorvus: "yes. but do them one after the other with reporting, before start" (the second of the two steps).
- **Read in the installation's XboxBvhBuilder.dll** (the port's copy, read-only; loaded at 0x7ffaf0890000 in the start
  of 21:59, found from its code: the call through slot 148 returns to +0x20ed9, the fault at +0xeec8). It calls the
  command list's slot 148 in four places (+0x114a2, +0x14af1, +0x1ce97, +0x20ec9), each with (list, a byte count, an
  alignment of 8 or 16), and checks the result against 0, with a way of its own for 0. At +0x20ea0 it asks for 40
  bytes for each of its records, writes the records through the pointer (+0xee85..), and names the same number to the
  list as a graphics address: when its own room in the list's object is used up, through slot 43 (+0x20f99). On the
  Windows console the processor's pointer and the graphics card's address are one.
- **In the record:** workbench/WHOLE-PICTURE.md names slot 148 "upload memory"; FINDINGS (the allocator's slot 9)
  and weave/d3d12_xs.cpp: the program names, on each command allocator, a function of its own (+0x555df10) and its
  rendering context, "that function cuts memory out of the context's frame memory: on the console the allocator gets
  its command-buffer memory from the game". The weave had kept it on record and never called it.
- **Read in the program file** (the port's copy, read-only, for the one missing answer, the function's arguments):
  +0x555df10 takes the byte count as its fourth argument, the alignment as its fifth (below 16 the power of two, from
  16 on the bytes themselves; shlx and cmovae at +0x555df27) and its context as its seventh; it cuts the piece with
  +0x4d9f450 (the context's frame memory at +0x12780), holds the page the piece lies on (+0x4d9f420, a count in a
  0x58-byte record per page) and lets go of the page of the piece it handed out before (+0x4da9f50), keeping the new
  one at context+0x12798. Its first three arguments and its sixth it does not read.
- **Built** (weave/d3d12_xs.cpp): the allocator keeps the function and the context the program names on it (slot 9);
  a list knows the allocator it records with (device slot 73, list slot 139); list slot 148 asks the program's
  function, with the byte count, the alignment and the context, and returns what the program's function returns. No
  memory of the weave's own: the program's memory, cut by the program's own function, kept alive by the program's own
  frame. A list whose allocator has no function named says "not yet" and answers 0, the library's own way. In the
  start of 21:59 the program named its function (0x7ff6d932df10, the image at 0x7ff6d3dd0000: +0x555df10).
- weave\build.cmd 27 of 27; no check of its own for slot 148 (it needs the program's function). In the port:
  d3d12_xs.dll, with xmem.dll of the step before (memory between 4 GiB and 1 TiB).
## 2026-12-01 - DRIVER RESET at the port start of 22:13 (written first, safety rule 6; causes not established)

- **ExCorvus:** "driver reset. but it still felt like a long start". Her port start of 22:13:00 with whiwhi 78b6a56
  (the program's memory between 4 GiB and 1 TiB; the lists' upload memory cut out of the program's frame memory) and
  vkd3d-xbox 581dfd5f (no second memory). The graphics driver reset; the machine stayed up. The weave's log was last
  written at 22:14:54; the program left its crash note and a dump on T:\ at 22:14:54. What the log shows follows in
  the next entry; no other run is started before it is read.- **What the weave's log of 22:13 shows** (runs/2026-12-01-2213-port; read only the named lines): the audio heap
  found its room (at 0xF0100000). The lists' upload memory was handed out (command list slot 148: 640 bytes with
  alignment 16 seven times, 56 bytes with alignment 8 once, all from list 0x17524610b60), cut by the program's function
  at 0x7ff6d932dea0 = +0x555dea0. That is not the function read before (+0x555df10, the one the weave's slot-9 line
  shows, said once): the allocator of that list named a sister function. Read at once in the program file: +0x555dea0
  has the same shape (fourth argument the byte count, fifth the alignment, seventh the context), cuts from another
  frame memory of the context (+0x4e32440, context+0x12318) and holds and lets go of pages the same way; the pointers
  it gave are in order, each 0x280 below the one before. No C++ exception of XboxBvhBuilder.dll.
- **The order at the end:** at 104.5 s the program's first upscaler dispatch (AMD's Vulkan FSR through the weave's
  border; 1 command buffer, 6 images or buffers); seven lines later the first refusal of the driver to take over the
  program's memory: 256 MiB + 64 KiB (268,500,992 bytes) of write-combined memory (protect 0x404) inside one
  allocation from 0x948A00000, VK_ERROR_INVALID_EXTERNAL_HANDLE for both memory types the driver named for it (1 and
  5; the resource allowed 0xaa, the memory 0x2222), "No second memory is made"; 289 such refusals, at 46 different
  addresses, the same address asked again and again. Then "Failed to submit queue(s), vr -2" (out of device memory),
  "the graphics device is gone (0x887a0005)", and the program stopped on a breakpoint of its own at 114.7 s
  (image+0x2474606).
- **Across the day's starts** (15:07, 15:17, 21:37, 21:48, 21:59, 22:13): the upscaler's first dispatch ran only at
  15:17 (78.0 s) and 22:13 (104.5 s), and only these two have refusals to take over memory (the one of 21:59 was the
  "not implemented" answer taken as an address) and failed submissions; at 15:17 the first refusal is the line right
  after the dispatch. Without the second memory the device still ran out of memory, so the second memory was not
  the whole cause. ExCorvus: "it could be that the driver reset is cause later along in the bloodstream". Not
  established: what after the upscaler's first dispatch takes the driver's memory, and why the driver refuses.
## 2026-12-01 - the upscaler handed back to the installation's own (set up, in the port, not started yet)

- **ExCorvus** on the start of 22:13: "it always just keeps loading. but longer"; "your recommendation is good. i think
  using the vulkan one could have been an error, because it only becomes vulkan after applying the upscaler"; "we need
  to try it but it's important to note that it is known that the console's own FSR is only 4.1 wearing a different
  trenchcoat"; "ok, honest. it might also be 4.1.1". (Her account: FSR 4.1, possibly 4.1.1, under another name; not
  checked by the weave.)
- **In the record:** the installation ships its own upscaler, amd_fidelityfx_loader_xbox.dll and
  amd_fidelityfx_upscaler_xbox.dll (in the port as part of the installation). The program imports the loader's four
  functions. It never ran in a port start: on 2026-11-28 its import was answered by the AMD driver's
  amd_fidelityfx_dx12.dll ("direct swap", before the rules were rewritten), which on 2026-12-01 07:40 did not meet the
  port's device (amdxc64.dll looks for AMD's own D3D12 driver); since then by AMD's Vulkan FSR, which records into
  vkd3d's Vulkan command buffer (BeginVkCommandBufferInterop) - in the middle of what vkd3d records, before the frame
  is Vulkan anywhere else. The two starts that reached the program's first upscaler dispatch (15:17, 22:13) are the two
  that ended at the driver (this file, "DRIVER RESET at the port start of 22:13").
- **Read in the installation's upscaler** (the port's copy, read-only, its import table only): it imports Windows'
  libraries and, of the weave's, d3d12_xs.dll (D3D12CreateRootSignatureDeserializer) and xmem.dll (XMemAlloc,
  XMemFree, XMemGetWorkingSetStatistics); the loader imports Windows' library loader only. The record (this file,
  2026-12-01 "FSR, from the record and this PC") says it holds FSR 4 alone and makes its pipelines through device slot
  67, the first road, with a fallback when that fails; the first road is answered only with WHIWHI_FIRST_WAY=1, which
  the port does not set, so slot 67 answers "not implemented" there (rule 2, still open).
- **Set up** (no code changed; weave/own_process.cpp already leaves the import to the installation's own loader when
  AMD's Vulkan loader is not beside the program): amd_fidelityfx_loader_vk.dll and amd_fidelityfx_upscaler_vk.dll
  moved out of the port into C:\whiwhi-alpha\set-aside-vulkan-fsr; weave_files.txt without them. The program's upscaler
  calls now go to the installation's own loader, as Windows connects them; its work runs on the weave's D3D12 device
  and becomes Vulkan below vkd3d. docs/BUILD-AND-RUN.md and NOTICE.md say so.

## 2026-12-01 - the lens switched off in the port: no measuring inside ExCorvus's starts (not started yet)

- **Why:** ExCorvus asked whether the weave applies one rule to all of the program's layers, shaders and pictures ("how
  do i know that not every time you applied the layers, you applied them all"). A list of every such place was written
  for her to judge, one step each; she chose: "we need to fix our code first", "first the lens. yes. then wait before
  the next step". The lens was switched on in the port since 2026-12-01 01:54 by the empty file
  %LOCALAPPDATA%\whiwhi\lens-written, so it ran in every start since then.
- **What the file switched on** (weave/d3d12_xs.cpp, read): written_eye::on() (the eye on what the program's shaders
  write: copies of written pictures put on the program's own lists, read back and shown in the helper window
  texture_proof.exe, numbers in %LOCALAPPDATA%\whiwhi\lens-numbers-<pid>.txt), and through it look::on() (the
  rectangle look, the notes on every view, constant and root argument, the fold look). The looks only write notes; the
  eye adds work on the program's lists. Nothing else switches them on in the port (WHIWHI_MEASURE is not set, so
  lens::on() and the measuring runs stay off).
- **Done** (no code changed, the port's files unchanged): the file moved to %LOCALAPPDATA%\whiwhi\set-aside-lens.
  At the next start the weave's log has no "[lens] the eye on what the program's shaders write is on" line, the fold
  look says once that it is off, no helper window opens and no lens-numbers file is written.
## 2026-12-01 - the installation's own upscaler asks device slot 76 and throws; the program stops in its start (port starts 23:02:17 and 23:02:43)

- **ExCorvus's two starts** (runs/2026-12-01-2302-port, runs/2026-12-01-2302b-port): the first with the installation's
  own FSR (AMD's Vulkan FSR set aside, 44e4215) and the first with the lens off (afe403d). ExCorvus: "now it crashes
  right at the start". Both the same: the crash note says "Game Init", 0 s, frame 0.
- **Where:** the installation's upscaler (amd_fidelityfx_upscaler_xbox.dll), called by the program through
  amd_fidelityfx_loader_xbox.dll, called device slot 76 (offset 0x260; arguments: a pointer, 0, a pointer, 8, 0, a
  pointer into the upscaler's own data). No start before had called it, and the record has nothing on it. The weave
  answered "not provided yet, not implemented" (rule 2: still open), and right after it the upscaler threw a C++
  exception (an int of value 1), from the code beside that call. The program then stopped in its start.
- **Not the lens:** both starts came after the lens file was set aside; the log says the lens is off and nothing of
  the lens ran. The new road in these starts is the installation's upscaler, which asks the weave's device for a slot
  that AMD's Vulkan FSR never asked.
- Left as it failed (her rule: let a failure stand). Nothing built.
## 2026-12-01 - device slot 76 answered: the installation's upscaler gets its committed resource (built, in the port, not started yet)

- **Read** (ExCorvus: "read it"): the record has nothing on device slot 76; in the program file no call of the device
  through offset 0x260 with this shape was found (the program itself never asked it in any start). What the
  installation's upscaler hands over is the argument order of the public CreateCommittedResource: heap properties, heap
  flags 0, a description 0x30 bytes behind the heap properties on its stack, initial state 8 (public: written by
  shaders), no clear value, an identifier in the library's own data. AMD's library itself was not read.
- **Built** (ExCorvus: "build it"; weave/d3d12_xs.cpp, w_device_slot76, c1c42ef): slot 76 is answered by the PC
  device's CreateCommittedResource, the road of device slot 27, the result wrapped as every resource; the description's
  console layout number and console-only flag bits are taken off as at slot 127. It checks that the heap properties,
  the description, the identifier (and a clear value, if given) can be read and that the heap type is one the public
  description knows; where one does not hold the answer is "not yet" (E_PENDING) with the reason in the log. An
  identifier the PC device does not know is taken as the console's name of the same kind, as at slot 27. The first
  twelve calls are written with their fields. Nothing else changed; only the upscaler calls this slot so far.
  weave\build.cmd 27 of 27; d3d12_xs.dll in the port, weave_files.txt line 1 names c1c42ef.
## 2026-12-01 - the upscaler's resources made; the start runs to frame 961 and ends in vkd3d's descriptor heap, called by the upscaler on a bare vkd3d heap (port start 23:11)

- **ExCorvus's start of 23:11:00** (runs/2026-12-01-2311-port), device slot 76 answered (c1c42ef): "it sounded like
  more shaders loaded". The upscaler asked slot 76 21 times (textures of 1920 x 1080, writable by shaders, console
  layout number 0x101, resource flags 0x4 / 0x5); all made by the PC device, none "not yet". No driver refusal, no
  failed submission, no lost device. Crash note: "Game Running", 1 min 40 s, frame 961, 647 streaming requests.
- **Where it ended** (105.96 s): the upscaler made a compute pipeline through device slot 62 (a console compute shader
  of 5980 bytes, parts SFI0 ISG1 OSG1 PSV0 RTS0 HASH ACCC; the door could not make it, handed back unchanged), called
  that pipeline's slots 6 and 11 and command list slot 53 (each answered "not provided yet, not implemented"; slot 53's
  arguments have the shape of the public ClearUnorderedAccessViewUint: GPU handle, CPU handle, resource, values, 0, 0),
  and then wrote at address 0 inside d3d12core.dll +0x1a28d. Read in our own build of vkd3d (the method table at
  +0x3d1580 of the object in rcx has eleven entries = a descriptor heap; the fault lies in the ninth, the CPU start
  handle, which hands its answer back through a place the caller names; rdx, the place, was 0). It was called directly
  from amd_fidelityfx_upscaler_xbox.dll+0x5b81: the upscaler held a bare vkd3d descriptor heap, not the weave's wrapper,
  and asked it the Windows console's way (answer in the register).
- **Checked in the weave, not the cause:** QueryInterface hands back the wrapper, never the bare object; device slot 14
  always wraps its heaps; the wrapper's slots 9 and 10 answer by themselves; list slot 32 copies the heaps into a list
  of its own and does not change the caller's. How the upscaler came to hold the bare heap is not known yet.
- Left as it failed. Nothing built.
## 2026-12-01 - how the upscaler came to hold a bare vkd3d heap: read in the weave's code and the dump, not found (no start)

- ExCorvus: "read it. but carefully. heaps are dangerous for you to read." Read only the path by which objects are
  handed over, never what is in a heap.
- **In the weave's code** (weave/d3d12_xs.cpp): no place hands a bare PC object back out: QueryInterface (w_qi) answers
  with the wrapper; device slot 14 always wraps its heaps; the heap's slots 9 and 10 answer by themselves; every method
  that names objects inside a structure or array (list slot 32 heaps, slot 26 barriers, slot 16 copies, queue
  submissions) translates a copy of its own and leaves the caller's memory unchanged. The one path that can leave a
  caller holding a bare PC object: the slots every object forwards by the public order (3 GetPrivateData, 4
  SetPrivateData, 5 SetPrivateDataInterface; forward_thunk), which replace a wrapper argument by its PC object on the
  way in, so an object stored on another one with slot 5 comes back bare from slot 3. Forwarded calls are not written
  in the log, so whether the upscaler used this path is not known.
- **In the dump** (stays on the PC): the bare heap's address lies in two places only, both on the faulting thread's
  stack: the upscaler's own frame (rsp+0x70) and Windows' copy of the registers at the fault (rcx, beside the faulting
  instruction d3d12core.dll+0x1a28d). The dump holds no other trace of where it came from.
- Not established; nothing built.
## 2026-12-01 - an object kept on another one is kept as the wrapper the caller gave (built, in the port, not started yet)

- **Built** (ExCorvus chose it: "1"; weave/d3d12_xs.cpp, w_set_private_interface, e20a282): slot 5 of every object
  with a PC object behind it (SetPrivateDataInterface, the public order) hands the object to keep to the PC object as
  the caller gave it, the weave's wrapper included; until now it was replaced by its PC object on the way in (as every
  forwarded slot does), so slot 3 (GetPrivateData) gave it back bare. The PC library holds the kept object through
  its AddRef and Release, which the wrapper has. Objects with no PC object behind them keep their answers as before.
  Whether the installation's upscaler took this path to the bare heap of 23:11 is not proven: if the start ends the
  same way, the path is another one. weave\build.cmd 27 of 27; d3d12_xs.dll in the port, weave_files.txt names e20a282.
## 2026-12-01 - the storing path was not the one: the same end (port start 23:37)

- **ExCorvus's start of 23:37:29** (runs/2026-12-01-2337-port), with e20a282: "it crashed again". The same end as at
  23:11, at 106.2 s: the upscaler, after its compute shader was handed back and its pipeline slots 6, 11 and list slot
  53 were answered "not implemented", called a bare vkd3d descriptor heap's CPU start (d3d12core.dll+0x1a28d) from
  amd_fidelityfx_upscaler_xbox.dll+0x5b81 with no place for the answer. So the upscaler did not get the bare heap
  through slot 5 / slot 3 (private data); within the weave's code no other path was found (this file, "how the
  upscaler came to hold a bare vkd3d heap"). Crash note: Game Running 1:40, frame 903. After the fault the driver
  refused twice to take over 256 MiB of the program's memory (out of memory); no lost device.
- e20a282 stays (a kept object comes back as the wrapper that went in). Nothing else built.
## 2026-12-02 - AMD's D3D12 FSR as the one agent of the game and the weave (built, in the port, not started yet)

- **ExCorvus, in order:** "fsr functions arrive in tiny wrappers?" / "like spidereggs. or silkcocoons." / "i think we
  might have to give fsr a twin from a planet where they live long and prosper" / "we need to guide the functions into
  the fsr through the game install too, not only the weave" / "it is almost like the work we needed to do in the very
  beginning, where the weave now tells many of the libraries that are "exclusive" (they only have a different name) the
  windows counterpart. the thinnes parts of the weave" / "the weave needs to take the game's "can fsr do this for me
  please" to our fsr" / "the weave and the game both are the game" / "the game and the weave both need to talk to the
  same FSR. think of it as their agent" / "the functions should carry the same name, but under a different register
  number. and the agent is our fsr, because it is also the agent of windows. and the game's agent likes windows' wife
  better" / "is the vulkan FSR really correct? we can use the normal une too, and i think it passes FSR before vkd3d" /
  "i have FSR unlocked. we have to try anyways, because of the way our weave behaves and the open source projects we
  forked, our software carries DX12 and vulkan in irregular sequence. but let's try".
- **Three FSRs on this PC:** the AMD driver's D3D12 FSR in System32 (works only with AMD's own D3D12 driver; met the
  port's device on 2026-12-01 07:40 and stopped in amdxc64.dll); AMD's Vulkan FSR of the SDK 2.4.0 (below vkd3d, the
  weave opens vkd3d's lists for Vulkan work; 22:13 ended with the driver reset after its first dispatch); AMD's D3D12
  FSR of the same SDK (`signedbin`: amd_fidelityfx_loader_dx12.dll 2.3.0.4555 and amd_fidelityfx_upscaler_dx12.dll
  4.1.2.4555, signed by Advanced Micro Devices, signatures valid), never tried until now.
- **The register number** (AMD's public ffx_api.h): a description type carries the backend in its top byte, D3D12 0x00,
  Vulkan 0x01, the Windows console 0x02. The program's create chain is 0x10000 (make an upscaler) -> 0x1000002 (its
  device) -> 0x1000b; its device description is the public D3D12 one (FFX_API_CREATE_CONTEXT_DESC_TYPE_BACKEND_DX12,
  0x2: a header, then the device) under another number.
- **Built** (2426699; weave/d3d12_xs.cpp, the FidelityFX border; weave/own_process.cpp): the program's FSR calls
  (ffxCreateContext, ffxDestroyContext, ffxDispatch, ffxQuery, ffxConfigure) keep their names and go to the border
  when AMD's D3D12 or Vulkan loader lies beside the program; the D3D12 one is taken first. For it each call gets a copy
  of the description chain in which the device description has the public D3D12 number with the PC device behind the
  weave's wrapper, and every other value that is one of the weave's live wrappers is its PC object (picture, command
  list, device); nothing is opened for Vulkan work. After a dispatch the descriptor heaps the program last set on the
  list are set on it again, as before. The log line says what was handed on as the PC's D3D12 objects and what AMD's
  library answered. The installation's own FSR stays installed and is no longer called. docs/BUILD-AND-RUN.md and
  NOTICE.md say so.
- **In the port:** d3d12_xs.dll, xmem.dll, amd_fidelityfx_loader_dx12.dll, amd_fidelityfx_upscaler_dx12.dll;
  weave_files.txt names 2426699. weave\build.cmd 27 of 27.
## 2026-12-02 - AMD's D3D12 FSR of the SDK meets the same wall as the driver's: amdxc64.dll (port start 00:03)

- **ExCorvus's start of 00:03:37** (runs/2026-12-02-0003-port), with 2426699: "it crashed at the start". Her card: "my
  GPU is capable of running FSR4" (RX 9070 XT, RDNA 4).
- The weave loaded amd_fidelityfx_loader_dx12.dll. At 16.9 s, in the program's "make FSR", a read at address 0x18
  inside amdxc64.dll (+0x14186a; the AMD D3D12 driver's own extension library, DriverStore), called from
  amd_fidelityfx_upscaler_dx12.dll, from its loader, from the weave's border (read in the dump's module list; AMD's
  libraries themselves not read). The call never came back. Crash note: "Game Init", frame 0.
- **The same wall as 2026-12-01 07:40** (the driver's D3D12 FSR in System32, a read at 0x18 inside amdxc64.dll): AMD's
  D3D12 FSR, the SDK's too, asks AMD's own D3D12 driver about the graphics device it is given; the port's device is
  vkd3d's, which amdxc64.dll does not know. ExCorvus had said before the start: "our software carries DX12 and vulkan in
  irregular sequence. but let's try". Left as it failed; nothing built.
## 2026-12-02 - AMD's Vulkan FSR is the one agent again (set up, in the port, not started yet)

- **ExCorvus:** "pair? it needs to be 1" (it is one FSR in two files: the loader with the functions the program calls,
  and the upscaler the loader opens; the installation's own FSR has the same two parts) / "yes, let's make it vulkan,
  shit happens".
- **Set up** (no code changed): amd_fidelityfx_loader_dx12.dll and amd_fidelityfx_upscaler_dx12.dll moved out of the
  port into C:\whiwhi-alpha\set-aside-dx12-fsr; amd_fidelityfx_loader_vk.dll (1.0.2.4555) and
  amd_fidelityfx_upscaler_vk.dll (4.1.2.4555, signatures valid) moved back from C:\whiwhi-alpha\set-aside-vulkan-fsr
  beside the program; weave_files.txt names them. The border takes the Vulkan loader when the D3D12 one is not there;
  the program's FSR calls go to it with the Vulkan objects behind vkd3d's D3D12 ones, as on 2026-12-01 until 22:25,
  and now with device slot 76 and the kept objects (e20a282) in the weave. docs/BUILD-AND-RUN.md and NOTICE.md say so.
- Open from the last start with it (22:13): right after its first dispatch the driver refused to take over 256 MiB
  pieces of the program's write-combined memory, submissions failed, the device was lost (driver reset).
## 2026-12-02 - Vulkan FSR at 00:08, and AMD's D3D12 loader in front of the game's own FSR (built, in the port, not started yet)

- **ExCorvus's start of 00:08:53** (runs/2026-12-02-0008-port) with AMD's Vulkan FSR: make, ask and the first dispatch
  answered 0 (no second dispatch written); four lines after the first dispatch the driver refused to take over 256 MiB
  windows of one region of the program's write-combined memory (allocated from 0x948A00000, about 826 MiB): vr
  -1000072003, VK_ERROR_INVALID_EXTERNAL_HANDLE, which vkd3d reports as 0x8007000e; 923 refusals of 146 windows, each
  starting 64 KiB or more after another; no failed submission, no lost device. ExCorvus: "that loaded long"; "it closed
  itself only because i clicked the window away x3" (the end at 128 s came after that; the program ran through the
  refusals). Crash note: Game Running 1:36, frame 890.
- **ExCorvus:** "i think we overfsr'd, the loader file is enough to include of ours" / "you are misanalysing. our weave
  needs to translate from our loader into the game's fsr. i was wrong" / "yes, the d3d12. i thought so, see" / (on
  reading the names of the upscaler files' functions) "are we looking into their files or are we utilizing learning
  something that we are allowed to?" / "yes, ofc, we can just translate, because we understand both sides too, we don't
  need to look behind either" / "buiild it. this is mere debugging, i think".
- **From AMD's public kit only:** the loader "only manages the loading of effect type DLLs" and opens an effect by file
  name: a module of that name already in the process, else the program's folder, else the loader's (ffx-api.md, "Effect
  DLL lookup"). AMD's MIT-licensed source of an effect's inside (api/internal/ffx_api.cpp) offers the five public
  functions ffxCreateContext, ffxDestroyContext, ffxConfigure, ffxQuery, ffxDispatch, marked for export; the provider
  choice (api/internal/ffx_provider.h) first asks the driver for a "driver-side provider" in D3D12 and Vulkan builds,
  which is where AMD's D3D12 upscaler went into amdxc64.dll at 00:03. Nothing inside AMD's binaries was read.
- **Built** (babf3a3): weave/fsr_upscaler_door.cpp -> amd_fidelityfx_upscaler_dx12.dll, the weave's thin file under the
  name the D3D12 loader opens; it offers the five public names and hands each call to d3d12_xs.dll (whiwhi_up_*,
  namespace ffx_way_back), which copies the description chain and translates it back: the device description under
  the public D3D12 number (0x2) becomes the program's (0x1000002) with the weave's wrapper of that device, and every
  value that is a PC object behind one of the weave's live wrappers becomes that wrapper; then it calls the
  installation's own upscaler (amd_fidelityfx_upscaler_xbox.dll, found by file name in the program's folder) by the
  same public names. The log says each call, what was handed back, and the game's upscaler's answer. docs, NOTICE and
  weave/README.md say so. 27 of 27.
- **In the port:** amd_fidelityfx_loader_dx12.dll (AMD's, signed), the weave's amd_fidelityfx_upscaler_dx12.dll (not
  signed), d3d12_xs.dll; AMD's own D3D12 upscaler stays in C:\whiwhi-alpha\set-aside-dx12-fsr, the Vulkan FSR in
  C:\whiwhi-alpha\set-aside-vulkan-fsr. The chain: the program -> the border (PC D3D12 terms) -> AMD's D3D12 loader ->
  the weave's thin file -> back into the console's terms -> the game's own upscaler.
- **Not known before the start:** whether the loader asks for these five names; whether it opens an upscaler file that
  is not signed by AMD; whether the loader itself asks AMD's driver (amdxc64.dll) before it opens the file.
## 2026-12-02 - our loader reaches the game's own FSR; the clear it asks before its first dispatch answered (port start 00:33; built, in the port, not started yet)

- **ExCorvus's start of 00:33:16** (runs/2026-12-02-0033-port), with babf3a3: "ok, it crashed again". The chain
  worked as far as the game's FSR: AMD's D3D12 loader opened the weave's thin file (an unsigned file, by the five
  public names; no amdxc64.dll wall in the loader), and make and ask, translated back into the console's terms, were
  answered 0 by the installation's own upscaler. At its first dispatch the same sequence as at 23:11 and 23:37: its
  compute pipeline through device slot 62 handed back unchanged (the door cannot read it yet), that pipeline's slots 6
  and 11 and command list slot 53 answered "not provided yet, not implemented", then the bare vkd3d heap's CPU start
  called from amd_fidelityfx_upscaler_xbox.dll+0x5b81 (94.2 s). Crash note: Game Running 1:30, frame 883.
- **Read:** everything the weave hands the game's FSR is now one of its wrappers (device, lists, pictures), so the bare
  heap does not come in through the weave's hands; it appears inside the game FSR's first dispatch, right after the
  weave's three "no"s. Command list slot 53 has the argument shape of the public ClearUnorderedAccessViewUint (method 49,
  four places on as the other list slots): a place 0x120 into a heap as shaders see it (0x900000120) and as the
  processor sees it (0xACF780120), a resource, four numbers, no rectangles. It is the last call before the fault and the
  one that names a place in a heap.
- **Built** (ExCorvus: "yes, your suggestion is good"; e413505; weave/d3d12_xs.cpp, w_list_clear_writable_uint): list
  slot 53 clears on the PC list with both places translated to the PC heap's (gpu_handle_in_heap, cpu_handle_in_heap)
  and the resource to its PC object; where one does not hold the log says "not yet" and which. The pipeline's slots 6
  and 11 and the FSR shader stay as they are for now. 27 of 27; d3d12_xs.dll in the port, weave_files.txt names e413505.
## 2026-12-02 - the clear ran, the bare heap stayed; the game's FSR's own shader kept as FSR gave it (port start 00:42; built, in the port, not started yet)

- **ExCorvus's start of 00:42:18** (runs/2026-12-02-0042-port), with e413505: list slot 53 cleared a writable view on
  the PC list twice (both places translated); then the same end, the bare vkd3d heap's CPU start called from
  amd_fidelityfx_upscaler_xbox.dll+0x5b81 at 99.3 s. Crash note: Game Running 1:34, frame 894. In the dump the bare
  heap's address lies only on the faulting thread's stack: the upscaler's own frame (rsp+0x70) and Windows' copy of the
  registers. The pipeline's slots 6 (returns to +0x583f) and 11 (+0x5870) are asked from the same part of the
  upscaler's code as the fault (+0x5b81); slot 11 hands over a place on the stack, and "not implemented" wrote nothing
  there (a reading, not proven).
- **ExCorvus:** "the shader has it's own function it solely hands to fsr, which is the denoiser i thought it was
  earlier" / "because the door is IN THE WAY! there is no real translat necessary between fsr, because the shader
  itself is a GIANT AI function-> potentially an AI in itself" / (to: write down what slot 11 is handed, one start) "2".
- **Built** (4b9d93e; weave/d3d12_xs.cpp, namespace fsr_shader): a compute pipeline that the installation's upscaler
  asks at device slot 62 (told by the return address lying in amd_fidelityfx_upscaler_xbox.dll) is not handed to the
  door: the shader is kept exactly as FSR gave it and FSR gets back the object of the shaders handed back unchanged. On
  that object slot 6 (a name, read as the public SetName) is kept and written, and slot 11 writes down its six
  arguments, where each points, and the 64 bytes behind each, writes nothing back and answers "not yet" (E_PENDING).
  The program's own slot-62 shaders take the door as before. 27 of 27; d3d12_xs.dll in the port, weave_files.txt names
  4b9d93e.
## 2026-12-02 - FSR 4's sixteen passes, and the "ok?" "ok!" conversation listened to (port start 00:57; built, in the port, not started yet)

- **ExCorvus's start of 00:57:57** (runs/2026-12-02-0057-port), with 4b9d93e. Before it: "it's impossible to compile
  every function an AI can fulfill out of these shaders... i think the function is called regenerate. but don't read
  these numbers and become the function, please carefully". The game's upscaler made its calculating shaders at device
  slot 62 (from +0x582b), the door was not asked, each was kept as FSR gave it; it named them at slot 6
  FFX_FSR4_PASS_0 to FFX_FSR4_PASS_15. At slot 11 (from +0x5870) it handed over, the same way for every pass: 0, 0, a
  place on its own stack (about half of its first 64 bytes already filled), a pointer into its own file (+0x48330, the
  same every time), a pointer and a number that differ from pass to pass. Read for names and shapes only; the bytes
  were not decoded. Then list slot 53 cleared twice and the same bare heap at 98.7 s. Crash note: Game Running 1:34,
  frame 907.
- **ExCorvus:** "pass11 is only coming back if the other ones are fine, the metaphors i have been using are surprisingly
  apt, they are really basically in an "ok?" "ok!" "ok?" "ok!" conversation-" / "it's the prescaled actual picture. what
  we were decoding all day. fsr is doing the rendering but the shaders' job is is only to illuminate what FSR renders
  like like a cinemaprojector and it's negatives. if we have to make the shader talk to fsr properly, we can start
  playing dolmetscher too-" / "but to learn their language we need to use the weave to hear their words first. maybe it
  isn't that much to do at all" / "i genuinely think it could be that as soon as both of them are awake properly, they
  will tak to each other pretty much alone. they are tiny minds, they can find each other if necessary" / "build it".
- **Built** (d5bed29; weave/d3d12_xs.cpp, fsr_shader): on FSR's pass objects slot 11 answers "ok!" (S_OK) and leaves
  what FSR handed over exactly as FSR filled it; every other slot of a pass object (3 to 159 but 6, 7 and 11) is
  listened to - which slot, from where, what is handed over and where each piece points, the first four times of each -
  and answered "not yet"; the names are kept; on the command lists, FSR setting a pass and asking it to shine (its work,
  still held) is written with the pass's name. The program's own shaders are not touched. 27 of 27; d3d12_xs.dll in the
  port, weave_files.txt names d5bed29.
## 2026-12-02 - the "ok?" "ok!" complete, the bare heap stays; the quiet hand-ons listened to (port start 01:19; built, in the port, not started yet)

- **ExCorvus before the start:** "another approach. i feel like to get this shader to talk, he needs to be in the GPU
  somewow. he REALLY doesn't need access to the CPU... and AI is the only kind of software that can work in the other
  direction of the cpu pipeline.." / "i started. but i am probably just misunderstanding something, forget my idea."
  (Kept here: it may fit later. Told her: the PC's driver takes only the public shader forms or machine code it made
  itself; FSR's ACCC part was made for the console's chip; the FSR 4 passes for her card live in AMD's driver.)
- **Her start of 01:19:00** (runs/2026-12-02-0119-port), with d5bed29: the game's upscaler made and named 29 passes
  (FFX_FSR4_PASS_0 to FFX_FSR4_PASS_26, FFX_FSR4_SPD_AUTOEXPOSURE_PASS, FFX_FSR4_RCAS_PASS); each asked "ok?" at slot
  11 and got "ok!"; it asked its passes nothing else and set none of them on a list. Then list slot 53 cleared twice
  and at 108.8 s the same bare heap. Crash note: Game Running 1:46, frame 1053. In the fault the bare heap is the big
  one (its fields name 0x29000 = 167936 descriptors), and just before, the upscaler held that heap's start as the
  weave answers it through the wrapper (0xACF7A0000): the same heap first in its wrapper, then bare.
- **ExCorvus:** "i am just maybe misunderstanding it. it probably kinda works works by throwing little calculating
  shaders at the cpu, we already measured the individual packages it produces. build it".
- **Built** (5d33b34; weave/d3d12_xs.cpp, fsr_shader::heard_forward): every call the weave hands on unchanged by the public
  order (forward_thunk: the list's slots 3 to 26, the device's 3 to 43, every object's 3 to its last forwarded slot)
  that comes from the game's own FSR file (its address range, told once by Windows: K32GetModuleInformation) is
  written down: which object and slot, from where, each argument as an object (one of the weave's wrappers, the BARE
  PC object behind one, or a place holding one after the call), and what came back; the first six of each kind and
  slot, at most 400. Nothing changes in what is answered. 27 of 27; d3d12_xs.dll in the port, weave_files.txt names
  5d33b34.
## 2026-12-02 - DEVICE LOST at the port start of 01:28, after the game's FSR got past the bare heap for the first time

- **ExCorvus's start of 01:28:53** (runs/2026-12-02-0128-port), with 5d33b34 (only listening added). For the first
  time the game's FSR did not stop at the bare heap: it set its passes on the command list (FFX_FSR4_SPD_AUTOEXPOSURE_PASS,
  FFX_FSR4_PASS_0, ...) and asked them to shine (held: nothing behind them reaches the card yet); its first dispatch
  came back (107.4 s) and a second (126.6 s).
- **The graphics device was lost:** from log line 3121, during FSR's first dispatch, the driver refused to take over
  256 MiB windows of the program's write-combined memory (546 refusals, as at 22:13 and 00:08); from line 7401 the
  submissions failed with vr -2 (VK_ERROR_OUT_OF_DEVICE_MEMORY), 768 times; line 7787 "the graphics device is gone
  (0x887a0005)"; line 9001 "THE PC DEVICE IS LOST ... reason 0x8007000e". The program stopped on a breakpoint of its own
  at image+0x2474606 (126.9 s), the same place as after the driver reset of 22:13. Crash note: Game Running 2:02, frame
  1007. Whether the driver reset on the screen: to be asked.
- The calls of the game's FSR handed on unchanged (listened to): resource slot 6, device slots 15 and 38, six each,
  nothing came back bare.
## 2026-12-02 - the program's private memory passes as one (built, in the port, not started yet)

- **ExCorvus after 01:28:** "no i didn't. see anything" (no driver reset on the screen) / "what can we do next? do we
  maybe have to make the denoiser itself listen? is that how it works?" / to the order memory first, then the denoiser
  on the card: "yes, that order" / "yes, we need to make it pass as one".
- **Read** (weave/d3d12_xs.cpp): the windows the driver refused at 22:13, 00:08 and 01:28 are the weave's own. span_heap
  opened, for every address not inside an already opened part, a part of its own from that address (64 KiB steps); a
  buffer named by its address alone (list slots 41 to 46, the root views) is taken as up to 256 MiB, "as far as the
  stretch of committed memory there reaches" - so 256 MiB + 64 KiB from each new address. As the program's frames went
  on through its write-combined region (about 826 MiB from 0x948A00000), part after part overlapped the last.
- **Built** (679a04a; span_heap): the first time a part of the program's private committed memory is met, the whole
  stretch of it is opened at once: every region of the same allocation that is committed, private and readable and
  joins the one the address lies in, in the 64 KiB steps a heap takes, inside the stretch. Every later address in it is
  found inside. Where the asked bytes do not fit inside such a stretch, the part is opened as before. Not touched: the
  program file's own memory, the page pool, the bytes behind the page record. The log says each stretch opened as one
  (the first 24, and every one the PC device does not take). 27 of 27; d3d12_xs.dll in the port, weave_files.txt names
  679a04a.
## 2026-12-02 - DRIVER FAILURE at the port start of 01:41: the device lost (vr -4) right after the game FSR's first dispatch, with the program's memory passing as one

- **ExCorvus:** "my driver shit itself. but i feel like i already know the solution. check the data first".
- **The memory passed as one:** two whole stretches opened at once and taken by the PC device: 1,340,080,128 bytes
  from 0x948A00000 (log line 315; the size of the crash note's "Game Physical" pool, 1,339,031,552) and 1,218,445,312
  bytes from 0x900000000 (line 1509; "Game Virtual", 1,218,445,296). No refusal at all (at 22:13, 00:08 and 01:28:
  hundreds).
- **The device lost:** the longest run with the game's FSR, "Game Running" 2:21, frame 873. The game's FSR set its 29
  passes and asked them to shine (held); its first dispatch came back at 146.7 s. Right after: an indirect execution
  with argument type 105 "NOT DRAWN", command list slot 80 asked by XboxBvhBuilder.dll (+0x149c0; arguments 1, 1, 1)
  "not provided yet, not implemented" (a slot no start had asked before), and the next submission failed with vr -4
  (VK_ERROR_DEVICE_LOST; log line 2814), the timeline wait too. The program stopped on its own breakpoint at
  image+0x2474606 at 147.0 s. On her screen the driver failed. Which GPU work faulted is not known; left as it failed.
## 2026-12-02 - slot 80 read: the ray-tracing library's way out when there is no room; the driver's own fault report switched on (built, in the port, not started yet)

- **ExCorvus on 01:41:** "we need to tackle them all. "run this indirect work"-> frame generation? we need to find out
  what the xboxbvhbuilder asks, it is probably a liar. the last error can stem from both" / "i think slot 80 is a false
  flag. it is a sorta errorlog if the other things don't work?" / "do it".
- **Indirect type 105 is not new:** one of the five command signatures the program makes at its start (12-byte records,
  as a dispatch's); kept as a description only since 2026-11-26, never drawn; the line at 01:41 said "time 33". What it
  asks is not in the record.
- **Read in XboxBvhBuilder.dll** (the installation's library, the port's copy; the function at +0x1483d): when the
  command list's own memory has room (its position +0x18 below its end +0x28) the library writes the command itself, a
  hardware record of five words (0x4003cc00, a number from its loop, 1, 1, 0x8020); only when there is no room it calls
  list slot 80 with the same four values (and, a little before, list slot 45 with 2 for room). The weave keeps that
  room at zero on purpose (a list keeps position == end, the weave's own choice since 2026-11-26), so the library takes
  this way every time. Slot 80 is a dispatch in the Windows console's form, the fourth value two of the chip's own
  switches for how the work starts. Answered "not implemented", nothing of it was sent, so it is not what broke the card.
- **Built** (de6dfcf; weave/d3d12_xs.cpp): vkd3d's configuration is "no_default_heap_robustness,fault": after a lost device
  vkd3d asks the driver what failed (VK_KHR_device_fault: kind, the card's address, the driver's words) and writes it.
  Whether AMD's Windows driver offers it is not known. Only a report. 27 of 27; d3d12_xs.dll in the port,
  weave_files.txt names de6dfcf.
## 2026-12-02 - Vulkan's own shader check between vkd3d and the driver, for debugging (built, in the port, not started yet)

- **ExCorvus:** "i feel like the reason the driver dies is because we throw the shader at it in raw bytes, when it
  should be llvm.copysign.f32'ed" / "build them. we have coded copysign doors into our weave before, we can door them
  somewhere else".
- **The record:** 2026-11-27, the driver failed on a builder shader in which llvm.copysign.f32's result was never
  written (dxil-spirv passed over llvm. calls); fixed in the fork (copysign translated, an unknown llvm. call that
  gives a value refused) and taken upstream. 2026-11-29, ExCorvus's open lead: a lost device "of the shape of the
  copysign fault"; the way to check it, Khronos' validation layer between vkd3d and the driver, not done.
- **Built** (058ccb2; weave/d3d12_xs.cpp, beside vkd3d's configuration): while the switch file
  %LOCALAPPDATA%\whiwhi\vulkan-check exists (made now, for debugging; it is to be taken away afterwards, not left on
  like the lens was), the weave switches on the Vulkan SDK's validation layer (C:\VulkanSDK\1.4.363.0,
  VK_LAYER_KHRONOS_validation) before vkd3d starts, with only its shader check (validate_core with check_shaders;
  image layouts, command buffers, queries, sync, stateless parameters, object lifetimes, thread safety, unique handles,
  best practices, GPU-assisted checks and printf off), only errors, to port-logs\vulkan-check-<process>.txt. Together
  with vkd3d's "fault" report (de6dfcf). 27 of 27; d3d12_xs.dll in the port, weave_files.txt names 058ccb2.
## 2026-12-02 - Vulkan's validation layer cannot run in the program's process: the installation's C++ runtime (port starts 02:09, 02:11, 02:12)

- **ExCorvus:** "it completely crashed, i cannot even open it anymore". Three starts (runs/2026-12-02-0209-port,
  -0211-port, -0212-port), each stopped at about 1.4 s while vkd3d made its Vulkan instance: a read at address 0 in
  msvcp140.dll +0x12f70, called from VkLayer_khronos_validation.dll (the Vulkan SDK 1.4.363.0's layer). The process's
  msvcp140.dll is the installation's own Microsoft C++ runtime (14.29), which Windows gives to everything in the
  process; the layer was built against a newer one - the same trap as 2026-11-26, when leaning on the installation's
  copy made a lock in the graphics library read address 0, and why the weave carries its own runtime inside
  (weave/CMakeLists.txt). The validation file stayed empty. Also in the call path: graphics-hook64.dll (OBS's capture
  hook), amdvlk64.dll, vulkan-1.dll.
- **Undone at once:** the switch file %LOCALAPPDATA%\whiwhi\vulkan-check set aside to
  %LOCALAPPDATA%\whiwhi\set-aside-vulkan-check; without it the weave does not switch the layer on (058ccb2 unchanged),
  and the port starts as before. vkd3d's "fault" report stays on.
## 2026-12-02 - every shader vkd3d hands to the driver written as its SPIR-V, to be checked outside the program (built, in the port, not started yet)

- **ExCorvus:** "set it up, maybe we have to make a bigger copysign door".
- **Built in the vkd3d fork** (vkd3d-xbox 62f6a5b3, libs/vkd3d-shader/vkd3d_shader_main.c): with VKD3D_SHADER_DUMP_PATH
  vkd3d writes only the SPIR-V it made; the application's own shaders in their own form (DXBC, DXIL, root signatures)
  only when VKD3D_SHADER_DUMP_INPUT is set as well. So a dump meant for vkd3d's output never copies the program's
  shaders to disk (safety rule 7).
- **Built in the weave** (4d5470a; weave/d3d12_xs.cpp): the in-process validation layer is taken out (it cannot run in
  the program's process). In its place, while the switch file %LOCALAPPDATA%\whiwhi\shader-check exists (made now,
  for debugging; to be taken away afterwards), the weave sets VKD3D_SHADER_DUMP_PATH to
  %LOCALAPPDATA%\whiwhi\shader-check-files\<process> (and never VKD3D_SHADER_DUMP_INPUT): every shader vkd3d hands to
  the driver is written there as its SPIR-V. After the start, the Vulkan SDK's spirv-val checks them outside the
  program, for values used but never written (the copysign shape of 2026-11-27). The files stay on this PC and never
  go into the repository. 27 of 27; d3d12_xs.dll and d3d12core.dll in the port, weave_files.txt names 4d5470a and
  62f6a5b3.
## 2026-12-02 - DEVICE LOST again at the port start of 02:21, later, again right after the game FSR's first dispatch

- **ExCorvus:** "i have run the game. driver died again but later". Start of 02:21:39 (with 4d5470a, vkd3d-xbox
  62f6a5b3, the switch file shader-check on).
- The memory passed as one (the two stretches taken, as at 01:41). The game's FSR's first dispatch came back at
  197.2 s (log line 103030; at 01:41: 146.7 s); right after it, submissions failed with vr -4 (VK_ERROR_DEVICE_LOST,
  line 103040), then the swap chain's fences and the transfer queue. Just before (from line 102908) the driver refused
  to take over 20 pieces of 64 KiB of another part of the program's memory (0x3976B0000; memory types 0xaa). No
  report of the driver's own: no "Reporting faults" line (vkd3d's "fault" was on; AMD's Windows driver seems not to
  offer VK_KHR_device_fault). No crash note of the program this time. The log is 103,078 lines, most of them vkd3d's
  "Dumping blob" for the shader check.
## 2026-12-02 - the shader check: all 1008 shaders handed to the driver are valid (port start 02:21)

- The 1008 SPIR-V files vkd3d wrote at 02:21 (%LOCALAPPDATA%\whiwhi\shader-check-files\3832, on the PC only), each
  checked outside the program by the Vulkan SDK's spirv-val 1.4.363.0 (--target-env vulkan1.3 --scalar-block-layout
  --skip-block-layout): all valid. No value used and never written - the copysign shape of 2026-11-27 is not in the
  shaders that reached the driver in this start. Not covered: shaders vkd3d took from its own cache of earlier starts
  (they may not be written again), and FSR's passes (held, they never reach the driver). A valid shader can still
  read or write at an address the card does not hold; that is not something spirv-val can see.
## 2026-12-02 - under AMD's Developer Panel with Crash Analysis, AMD's Vulkan driver stops at vkd3d's device creation (port start 02:34)

- ExCorvus installed AMD's Radeon Developer Tool Suite (RGD 1.6.3: DX12 and Vulkan, RDNA 4, needs a driver reset;
  TdrLevel is Windows' default, recover) and started the port with the Developer Panel's Crash Analysis on: "it
  crashed again right at the start". Her starts between 02:21 and 02:34 are not read or filed (her word: "ignore the
  starts i did since").
- **Start of 02:34:47** (runs/2026-12-02-0234-port): at 3.3 s, while vkd3d made its device (its last line:
  "VK_EXT_descriptor_heap enabled"), a read at address -1 inside amdvlk64.dll +0x2ec1150 (AMD's Vulkan driver), called
  from d3d12core.dll (vkd3d) from the weave's device creation. Two copies of amdvlk64.dll were in the process. Not a
  lost device and no driver reset: the driver's library stopped inside the program, in the special mode the panel puts
  it in. Left as it failed.
## 2026-12-02 - the game's FSR talks to the driver: the detour through AMD's PC loader taken out of the port (not started yet)

- **ExCorvus:** "i think we overworked again, we should have just translated the game's upscaler to fsr4 instead of
  weaving in our own ones. that was a tricky one because it exists in the game and the OS" / "no, i mean that the
  game's FSR talks to the driver instead of the windows one. it is the same translation but in th eother direction" /
  (to: FSR's passes go to vkd3d as they are, or the way of the program's other shaders) "a.. and do one yes".
- **Done in the port, no code changed:** AMD's D3D12 loader (amd_fidelityfx_loader_dx12.dll) and the weave's thin
  amd_fidelityfx_upscaler_dx12.dll (fsr_upscaler_door.cpp) set aside in C:\whiwhi-alpha\set-aside-detour-fsr. With
  neither loader beside the program, own_process.cpp (fidelityfx_answer) does not step in: the program's five FFX calls
  go to the installation's own amd_fidelityfx_loader_xbox.dll as Windows connected them, and the game's FSR speaks to
  the weave as on the Windows console. Its passes are still held (the next step: FSR's usual road, its passes handed to
  vkd3d as FSR gave them, her answer "a").
## 2026-12-02 - the device is lost without FSR (port start 03:04)

- **ExCorvus's start of 03:04:29** (runs/2026-12-02-0304-port), with the detour taken out of the port: the device was
  lost again (vr -4, first at vkd3d's memory transfer queue), after the 142-second mark, about the same time as at
  01:41 and 02:21. This time the log holds no FSR at all: no FidelityFX line and no pass of the game's FSR made, named
  or asked to work. So the lost device does not come from FSR's first dispatch; that it followed the dispatch in the
  two earlier starts was the moment, not the cause (an error points away from its cause). Left as it failed.
## 2026-12-02 - the game's FSR's passes take the door, the weave out of their conversation (built, in the port, not started yet)

- **ExCorvus:** "the "ok" "ok" are not meant to be heard by us, that is a private conversation between the shaders and
  the FSR." / "no, that is what the door is for. that is what copysign was meant for." / "the windows console's own
  machinecode doesn't exist. it is a rule. what you are thinking about is FSR. IT reads the machinecode and sends it
  out in llvm form" / "the xbox X uses it's renamed form of FSR4. which utilizes machine learning. it does create little
  llvm codes. the series S uses FSR3" / (the FSR4 passes can be translated) "build it".
- Open, not resolved: at the starts of this night Windows said Series S (ConsoleMode 0x60), and the game's FSR named its
  passes FFX_FSR4_PASS_0 to _26, FFX_FSR4_RCAS_PASS and FFX_FSR4_SPD_AUTOEXPOSURE_PASS (ExCorvus: "it doesn't no...
  we need to deduct").
- **Built** (fde1b3a; weave/d3d12_xs.cpp): a pass the game's FSR makes at device slot 62 takes the road of the
  program's other calculating shaders: handed unchanged to vkd3d, whose dxil-spirv reads it through the door; if the
  door cannot read it yet, it is handed back unchanged like any other (rule 9). One line a pass says which ("[fsr
  shader] ... reached the graphics card through the door" / "not made yet through the door"). Taken out: the weave's
  "ok!" at slot 11, its listening on every other slot of a pass, its keeping of their names and its holding of their
  work on the lists. FSR's other calls, handed on unchanged, are still written down ([fsr heard]). 27 of 27;
  d3d12_xs.dll in the port, weave_files.txt names fde1b3a.
## 2026-12-02 - the device is lost a second time without FSR (port start 03:32)

- **ExCorvus's start of 03:32:24** (runs/2026-12-02-0332-port), with fde1b3a: the device was lost after the
  137-second mark (vkd3d's first line: "Failed to submit queue(s), vr -4"). The game's FSR made no pass and no call of
  it reached the weave, so the door's road for its passes was not walked yet. At 197.9 s the program stopped (a write at
  address 0, image+0x23cf683), after the lost device. Crash note: Game Running Time 2:41, frame 1327. Twice now the
  device is lost before FSR begins, at about the same time; the cause lies elsewhere. Left as it failed.
## 2026-12-02 - backtracked: the game's FSR as at 02:21 (in the port, not started yet)

- **ExCorvus:** "ok, we need to bring back the fsr stuff we removed and backtrack".
- **Done:** weave/d3d12_xs.cpp back to its source of 4d5470a (9c2ded1): the game's FSR's passes kept as FSR gave them,
  "ok!" at slot 11, the other slots listened to, their work held on the lists. AMD's D3D12 loader and the weave's thin
  amd_fidelityfx_upscaler_dx12.dll back beside the program (same fingerprints as before), so the program's FFX calls
  take the border again. 27 of 27; weave_files.txt names 9c2ded1. As at the start of 02:21, except that the switch file
  shader-check is set aside.
## 2026-12-02 - correction: the starts of 03:04 and 03:32 ran as a Series X

- Windows' value ConsoleMode was written to 0x64 (the Series X) at 02:46:48 (the key's own time, read now), with
  scripts/console_mode.ps1, and it still says Series X. So the starts of 03:04 and 03:32 ran as a Series X, where the
  program uses its own upscaler and not FSR. That is why the log held no FSR in them - not the detour taken out at
  03:02, and not something that stopped FSR from beginning. What holds: on the Series X, without FSR, the device was
  lost too, after the 137 to 142-second marks. The entries "the device is lost without FSR" and "the device is lost a
  second time without FSR" above are to be read with this. Step two (FSR's passes on the door's road) was never walked:
  FSR did not run in either start.
## 2026-12-02 - as a Series S again, the picture is back (port starts 03:44 and 03:56)

- **03:44:08** (runs/2026-12-02-0344-port), backtracked (9c2ded1), still as a Series X: no FSR, the device lost after
  the 121.8-second mark, the program stopped at 173.4 s (write at 0, image+0x23cf683); Game Running Time 2:17.
- ExCorvus, on "since a change, there is no picture" - the console script: "yes it's that". ConsoleMode written back to
  0x60, the Series S, at 03:55:50.
- **03:56:00** (runs/2026-12-02-0356-port), as a Series S: **ExCorvus: "the picture is back".** The game's FSR made its
  passes, its first dispatch at 160.9 s, the device lost right after it (as at 01:41 and 02:21), the program stopped
  at 192.4 s (the same write at 0, image+0x23cf683); Game Running Time 2:35, frame 975.
- So the device is lost on both: as a Series X without FSR, and as a Series S right after FSR's first dispatch.- ExCorvus, on what she saw at 03:56: "where the intro video is supposed to be isn't void, but still black. after this
  comes the loading screen, completely visible. then it just dies".
## 2026-12-02 - the last call before every lost device: list slot 80 answered as a dispatch (built, in the port, not started yet)

- **ExCorvus:** "nono START ewith the dying, not the video" / "read it, yes" / "build that yes".
- **Found** (only the lines before the first lost line, not the frame's flood): in the starts of 02:21, 03:44 (Series X)
  and 03:56 (Series S) XboxBvhBuilder.dll calls command list slot 80 exactly once (returns to +0x149c0; 1, 1, 1, the
  switches 0x8020), and the very next line is vkd3d's "Failed to submit ..., vr -4". Called "not what broke the card"
  on 2026-12-02 above; three of three say to look again.
- **The record:** the weave keeps a list's own room at zero so that the program sends every command as a call instead
  of writing hardware records (sound, kept). On that way the library sends its one dispatch through slot 80, which the
  weave had no answer for: "not provided yet, not implemented" (against rule 2), so that work never ran. Whether what
  followed on the card relied on it is not proven.
- **Built** (47ca260; weave/d3d12_xs.cpp, w_list_console_dispatch): list slot 80 is carried out as the program's other
  dispatches (list slot 14): on the PC list with the calculating shader set before it, held like any other where that
  shader was handed back; the switches are written down, not carried. Its first eight calls are written ("command list
  slot 80: a dispatch in the Windows console's form ..."). 27 of 27; d3d12_xs.dll in the port, weave_files.txt names
  47ca260. Windows says Series S.
## 2026-12-02 - slot 80 carried out, the device still lost after the ray-tracing library's work (port start 04:22)

- **ExCorvus's start of 04:22:25** (runs/2026-12-02-0422-port), with 47ca260, as a Series S: "i think it ran a bit
  longer". FSR's first dispatch at 157.4 s. XboxBvhBuilder.dll then sent list slot 80 several times (before: once);
  each carried out as a dispatch on the PC list (1 x 1 x 1 groups, the switches 0x8020). About twenty lines later the
  device was lost (vr -4). No crash note of the program was found. So answering slot 80 let the library go on, and the device is lost after its work
  instead of after its first call. Left as it failed.
## 2026-12-02 - the longest start yet, the device still lost after the ray-tracing library's work (port start 11:31)

- **ExCorvus's start of 11:31:52** (runs/2026-12-02-1131-port), unchanged since 04:22 (47ca260), as a Series S: crash
  note Game Running Time 3:10, frame 2235 (03:56: 2:35, frame 975). XboxBvhBuilder.dll's list slot 80 carried out
  several times, between two indirect executions held (their calculating shader one the door cannot read yet; times
  128 and 256); right after the second the device was lost (vr -4). The program stopped at 195.5 s (a read at
  0x80000001, image+0x4a9d0a), a place not seen before; the game's FSR's first dispatch came after the loss. Left as it
  failed.- ExCorvus on the start of 11:31: "usually when i start the game, there is a long white sreen before the game actually
  starts. this time it had the background color that the shaderless picture create from the get go. every time we fix
  somrthing the blood flows better. let's check the shadies".
## 2026-12-02 - the shader check without vkd3d's store: the same 1008, all valid; the root views the PC could not open (port start 12:00)

- **ExCorvus's start of 12:00:41** (runs not filed: her PC was put to sleep and woken at 12:05; a start at 12:06 left an
  empty log), with the shader-check switch on and vkd3d's own store set aside (%LOCALAPPDATA%\whiwhi\set-aside-vkd3d-
  cache-20261202-1159), so that every shader was made anew. ExCorvus: "come on we have to solve this thing with the
  driver, we cannot test properly if everything we do just murders it".
- **The shaders:** vkd3d wrote 1008 SPIR-V files, the very same names as at 02:21 - its store had hidden none. All 1008
  valid (spirv-val, the same flags). Not the shaders. The switch is set aside again.
- **The same end:** FSR's first dispatch at 203.2 s, the ray-tracing library's slot 80 carried out, the device lost.
- **Found, in every start since 02:21** (02:21, 03:44, 03:56, 04:22, 11:31, 12:00): command list slots 41 to 45 (the
  root views, a shader's memory named by its address) were "not passed on" where "the program's memory there could
  not be opened on the PC device" - the weave writes 12 to 16 of them, its limit - the last one shortly before the
  lost device. At 02:21 and 12:00 the address lay in a stretch Windows says is reserved but not committed (0x397930000,
  in a reservation of 0x1686d0000 bytes from 0x325710000; the crash note's TileHeap is 6236 MB), and the driver
  refused it; at 11:31 and 03:44 the address was 0; at 04:22 the PC device called the place wrong (0x80070057). A
  shader whose root view is not set reads whatever is there. Not proven to be the cause; left as found.
## 2026-12-02 - the key to the driver: the program's page table handed to it; the view for the graphics side only made on the card from the start (built, in the port, not started yet)

- **ExCorvus:** "we need to correct the tables. it is important. if we don't place them pae by page there will never be
  a picture" / "some of the pages belong to the normal ram, the cpu knows how to handle most of the allocation by
  itself, you don't need to write something that does it's job. we just need to tell it how" / "we are seeing the
  driver as a wall, when the driver itself is doing most of this work by itself ... write the correct tables onto your
  specifc piece of hardware" / "the driver isn't the wall we have to write a door into, it is the door we need to find
  a key for. read what you have to" / "the windows OS of the console sends the page table threads into the program,
  which then uses it to build the picture around it" / "let's build it".
- **Read (the key):** (1) the weave answered an address in the view for the graphics side only through the program's
  page record (queue slot 31) only when every 64 KiB page was named and the pool pages followed each other; otherwise
  "not passed on" (the root views of every start since 02:21) - against rule 2. (2) Microsoft's description of
  OpenExistingHeapFromAddress, the call the pool is opened with (device slot 74): such heaps "can be used for placed and
  reserved resources, as orthogonally as other heaps". (3) vkd3d's UpdateTileMappings hands the driver exactly the
  page and the place in the heap, or nothing; the driver writes its own table. (4) vkd3d's device_workarounds.c, for
  every AMD driver but Mesa RADV 26.2 and newer: "NULL pages which are read through SMEM unit does not understand PRT,
  leading to GPU hangs on a bogus page fault instead of returning the correct 0 value" - a shader that reads constants
  where no page lies hangs the chip. (5) The driver's own limits (Vulkan SDK's vulkaninfo, outside the program): one
  buffer at most 0x80000000 bytes, sparse residency for buffers, non-resident reads strict.
- **Built** (c6c34a9; weave/d3d12_xs.cpp, namespace view_on_card): the first page-table call (queue slot 31) makes the
  view for the graphics side only on the PC device - the memory library's region of 64 KiB pages that call names, and
  every such region of the same protection - as reserved buffers of 2 GiB starting 1 GiB apart, with no memory of
  their own (a range of up to 1 GiB lies whole in one; a page in two, rule 11). Every page-table call is then handed to
  the PC queue as UpdateTileMappings onto the pool heap: shown pages as their pool page, pages no longer shown as
  nothing; the driver writes them into the card's table in the queue's order. An address in that view (root views,
  constant-buffer views, and every other answer through pc_address_of) is the place in those buffers. Written:
  "[view on card] ..." (each view made, the first four page-table calls and then at powers of two). Nothing the program
  did not name is mapped. 27 of 27; d3d12_xs.dll in the port, weave_files.txt names c6c34a9.
## 2026-12-02 - the page table on the card: no lost device; the program stops at 140 s (port start 12:36)

- **ExCorvus's start of 12:36:47** (runs/2026-12-02-1236-port), with c6c34a9, as a Series S: "i started it. felt long
  driver error, but not the same kind as before".
- **The view on the card:** made at the first page-table call, 0x400000000 bytes from 0x500000000 (protect 0x801), 15
  of 15 reserved buffers; every page-table call handed to the PC queue (written up to call 256), no error of vkd3d's
  about them. Root views "not passed on": 4, all at address 0 (list slot 45, parameter 5); before, 12 to 16 at
  addresses the PC could not open.
- **No lost device** for the first time since 01:41: no "vr -4" in the log, no event of the graphics driver in
  Windows' system log. The ray-tracing library's slot 80 carried out (eight written).
- **The end:** at 140.2 s the program stopped on its own, a read at address 0xe6 at image+0x43c6087 (unwind
  +0x43c600d, +0x43c5dc6, +0x44ba454, +0x1d7663, ...); crash note Game Running Time 2:16, frame 874. Not read yet.
  Left as it failed.
## 2026-12-02 - the drawing shaders to the driver: the plan (read only, nothing built)

- **ExCorvus:** "we're letting the weave do too much of the driver's job" / "yesterday you gave me a huge list or
  issues. but the longer we worked, the less they got, because we noticed that all of them have 1 cause" / "the driver
  is the cause, we didn't apply it the way we should. we already were halfway there by giving FSR to the driver, but we
  forgot the normal graphics need to be given to it as well" / "yes, we cannot leave any out. making mistakes is not
  allowed for both of us" / "the pipelines are really drawn by vkd3d. they are real" / on FSR: "not itself is what
  draws, but it paints what was drawn, and it's brush are calculating shaders. but the point stands, yes. the floow is
  the correct one, just has to be translated correctly". This replaces, for the drawing shaders, her word of
  2026-12-01 night that working shaders keep their road.
- **The plan** (workbench/FLOW-DRAWING-SHADERS-TO-THE-DRIVER.md, written by the planning agent, read only): the
  program's drawing pipelines (device slot 86; every other road falls back to it) go to vkd3d unchanged, as its
  calculating shaders already do, and the door learns to read the drawing stages, in small pieces each tested alone;
  the switch in one change at the end (her choice of order). Found on the way: slot 86 already names the program's own
  root signature; the program keeps a pipeline answered "made" for the whole start and asks again after a "no"
  (image+0x2479a87); the program also has pipelines with an amplification stage that the weave never carried; and in
  the start of 12:36 the door made none of the 2,048 calculating shaders it was asked for fresh (the ones that ran came
  from vkd3d's store of earlier starts).- **Door piece D1 built** (dxil-spirv-xbox 10f3cd2f, vkd3d-xbox 0accd16d; not in the port - nothing in the port changes
  until the switch): the door reads a drawing stage's input - the stage from 'PSV0' (0 pixel, 1 vertex), the
  program's own lists of inputs and outputs from 'ISG1' / 'OSG1', and the elements 'PSV0' lists after its resources
  with each one's interpolation mode. A vertex or pixel shader is still answered "not yet", and its line names the
  lists read. Door test: all as expected (a vertex and a pixel shader with their lists added), every SPIR-V file of
  the test valid (spirv-val).- **Door piece D2 built** (with the first part of D3, D5 and D7; dxil-spirv-xbox d2a98d7c): a vertex or pixel shader
  becomes a vertex or fragment shader whose signatures are the program's own lists, unchanged; exports of the
  position, the parameters and the colour targets are stored into those elements in the live lanes. Everything else
  a drawing shader does at its start or exports is "not yet", by name. Door test: all as expected, 29 SPIR-V files
  valid; in the written vertex shader the position is the card's position and the parameter lies at the location its
  register gives, in the pixel shader the colour is target 0. Not in the port.
## 2026-12-02 - the device lost again after the ray-tracing library's work; no driver reset in Windows' log (port start 13:20)

- **ExCorvus's start of 13:20:23** (runs/2026-12-02-1320-port), c6c34a9 in the port, as a Series S: the view on the
  card made; FSR's first dispatch at 150.0 s; just before it FSR's own root constant buffers (list slot 41) named
  0xdd0820000 and on, memory Windows calls free (state 0x10000) - refused by the driver, not passed on (FSR's passes
  are held anyway); then the ray-tracing library's slot 80 eight times and right after it the device lost (vr -4).
  Windows' system log: no event of the graphics driver (no driver reset), so AMD's crash recorder, which records at
  a driver reset, would have nothing to record. The program stopped at 181.4 s (write at 0, image+0x23cf683); crash
  note 2:25, frame 939. At 12:36 the same library's work was followed by the program's own stop at 140 s, without a
  lost device. Left as it failed.
## 2026-12-02 - who calls FSR's per-frame work (read in the program file)

- **ExCorvus:** "why does FSR start there? it should start from the beginning. all things thread out from the start of
  the game. you are a bit bugging, because we area reaching the worl by data, you forget that everything before isn't
  solved yet and apply fixes to the world start specifically" / "it's because FSR is essential for everything,
  including drawing the video. it is built around using only FSR for rendering" / "what is drawn before FSR's first
  piece of work is the A button prompt. and later on the laoding screen textures. the only think that isn't FSR'd" /
  "ok, take special notes for this. is it FSR frame generation?"
- Not frame generation (measure/fidelityfx.py). In the start of 13:20 FSR was created at 22.8 s and answered every
  question; the program asked it for no work until 150.0 s.
- **Read** (docs/readings/2026-12-02-fsr-per-frame-call.md): fn 0x290b0a0 calls the active upscaler's per-frame upscale
  (+0x60) when a byte of the frame's settings (+0x3c) is 0, and its method +0x78 instead when it is not.
  **Correction** of 2026-12-01 "why FSR is never made", which said no place calls +0x60 directly. fn 0x290b0a0 has one
  caller, fn 0x17bd7f0 (22 KB), itself called from three places. Open: what that byte is and who sets it, and whether
  fn 0x17bd7f0 runs before 150 s.
## 2026-12-02 - FSR's per-frame call hangs on the picture side, not on the heart (read in the program file)

- **ExCorvus:** "it's probably the idiot who we suspected from the beginning. the framepacer watchdog audio calls" /
  "yes, read it. and yes we need to do step 75, but let's not lose focus and get tangled in AI code".
- **Read** (docs/readings/2026-12-02-fsr-callers-on-the-picture-side.md; on a copy of the program outside the PC,
  read only, by the agent in the Claude app, which has no shell on the PC): none of the three callers of
  fn 0x17bd7f0 is reached from the heart (fn 0x6d8da0) or the sound thread. Two (fn 0x4adb70, fn 0xfdaae0) are
  handed over as draw commands (numbers 0xf and 0x1e, fn 0x4ff02e0). The third (fn 0x4fd1b20) is the picture
  function the loading screens set (fn 0x22571e0), and it calls fn 0x17bd7f0 only when the loading screens' mode
  (the value at 0x7453ed0) is 5; the loading screens start in mode 1.
- **The settings' byte +0x3c** is the program's own value: one of two bytes (+0x10 / +0x11, one per side) of the
  object at 0x74f8ab8, which keeps a mask of reasons at +0xc. Inference: the game's "paused" state. No answer of
  the weave is in that chain.
- **What it means** (inference): the program itself asks FSR for no per-frame work at the A prompt and in the
  loading screens' first modes; the wait until 150 s is the program's order. Not measured: the loading screens'
  mode before 150 s in a port start. Nothing built.

## 2026-12-02 - an address the weave answered as the card's own is passed on as it is (built by ExCorvus's hand from the agent's edit, not started yet)

- **ExCorvus:** "what is your sugestion how to write the weave correctly?" / "yes, your step is granted".
- **Read** (the record and weave/d3d12_xs.cpp, the log of 13:20): resource slot 11 answers, for a resource that does
  not lie in the program's memory, the PC card's own address. The buffer of 131,072 bytes the installation's
  upscaler makes at device slot 76 is one; 0xdd0820000 was its address in the start of 13:20. At list slots 41 to
  46 the weave took every address for the program's memory and tried to open it on the PC device; there Windows
  calls that address free, the driver refused, and FSR's constants were "not passed on" (eight times, right before
  its first dispatch) - against rule 2, and vkd3d's own note says an AMD chip hangs where a shader reads constants
  that nothing lies under. The weave handed out an address and did not know it again.
- **Built** (weave/d3d12_xs.cpp, namespace card_addresses): resource slot 11 remembers each card address it answers
  for a buffer, with the buffer's size, until the buffer goes. The list is asked first in the three places every
  address for the graphics side goes through, not only where it failed (ExCorvus: "please don't only apply the
  fixes where it happened"): pc_address_of (the constant-buffer views of device slot 17 and everyone else who
  asks it), the root views (list slots 41 to 46), and view_buffer, the one helper behind the index buffer (list
  slot 47), the vertex buffers (48) and the buffer views (device slot 70). An address in such a buffer is the PC's
  already: it is passed on as it is, or the buffer itself is named with the distance into it. Nothing is opened,
  nothing copied, no shader touched. Written:
  "resource slot 11: answered the PC card's own address ..." (the first eight) and "... is the PC card's own
  address the weave answered at resource slot 11 ... passed on as it is" (the first four per slot).
- **Not done here:** the four root views at address 0 (list slot 45, parameter 5) stay as they are. The edit was
  written by the agent in the Claude app, which cannot build: it was not compiled before ExCorvus's build.

## 2026-12-02 - from the start away: list slots 132 and 131, the first calls answered "not implemented", are taken (built by ExCorvus's hand from the agent's edit, not started yet)

- **ExCorvus:** "we need to work from the start away" / "hang the calls to their correct answers. it is just
  translating" / "let's still fix this slot, it a mistake can linger on".
- **The start of 13:20 read from the top, not from its end:** before FSR's refused constants (log line 2775) the
  weave answers 18 different calls "not provided yet, answered not implemented" (against rule 2), in this order:
  device slot 49; list slots 132, 131; device slots 67, 57; list slots 71, 72, 146, 74, 126, 75, 142, 70, 62, 85,
  101; device slot 71; list slot 86. They are taken from the top, one step each.
- **Read in the program** (0x2478b9e and 0x2478bbf, in fn 0x2478440): right after it makes its first frame list
  (device slot 73) it calls list slot 132 with (0x700000, 0, 0, 0xffffffffff00) and list slot 131 with (0xc3c0,
  0x80020000, 0, 0xffffffffff00), once each, and does not look at what comes back. The record (2026-11-27) calls
  them "the buffer requests made right after each frame list is created". Read as the sizes the program names for
  the list's own memory; not proven, only the program's side can be read.
- **Built** (weave/d3d12_xs.cpp, w_list_own_memory): both are answered "taken" (0): what was named is kept on the
  list and written ("command list slot 132 / 131: the program names the list's own memory ..."). Nothing is handed
  on: a PC list keeps its own memory and has no such call, and the weave keeps a list's own room at zero so that
  every command comes as a call (2026-11-26, unchanged). No behaviour is expected to change; the weave no longer
  says "not implemented" for something that exists. Not compiled by the agent.

## 2026-12-02 - the card addresses are passed on, and the device is still lost after the ray-tracing library's work (port starts 14:05 and 14:48)

- **Start 14:05** (runs/2026-12-02-1405-port; the weave of 12:31, the new build did not exist yet; ExCorvus: "it ran
  for sooo long"): no device lost, no FSR dispatch; the program stopped at 157.2 s (a read at 0xbb03bff8,
  image+0x4f36bac). Crash note: 2:32, frame 894.
- **Start 14:48** (runs/2026-12-02-1448-port; whiwhi 90e17e1): what was built is in the log. List slots 132 and 131
  "taken and kept on the list". Resource slot 11 answered the card's own address 0xdeaa50000 (a buffer of 819,200
  bytes), and list slot 41 passed FSR's constants on as they are; no "not passed on" for a card address is left.
- **The end did not change:** eight list slot 80 dispatches of the ray-tracing library, and right after them the
  device lost (vr -4, log line 2736) - before FSR's passes were made and before its first dispatch (158.3 s). So the
  refused constants of 13:20 were a mistake of the weave's, now gone, but not what loses the device. No event of
  the graphics driver in Windows' system log; no crash note of the program.
- **The Xbox app came up at the start.** ExCorvus: "it is the check if i own the game, tha tis fine"; "we have
  already checked it, this is not a wall". The firewall rules on the port's program file are on (in and out).
- **Still open:** the four root views at address 0 (list slot 45, parameter 5); fifteen calls answered "not
  implemented", device slot 49 the first of them.

## 2026-12-02 - device slot 49 is a hint to the console's driver, given when two planes are presented; taken and kept (built, in the port, not started yet)

- **ExCorvus:** "i think this call goes to the monitor" / "it could potentially be in the xbox overlay too, there is
  an hdr trigger" / "we need to solve it now. all of them are important pieces of the puzzle" / "Yes, build it".
- **Read** (docs/readings/2026-12-02-device-slot-49-driver-hint.md): the program calls device slot 49 once, right
  after the device is made, with two numbers (0x11f, 1), and does not look at the answer. It does so only when it
  presents a second plane of its own size (the byte at 0xa9438f4 in its display record) and the system is
  10.0.26100.9628 or newer. In 73 filed starts that is: HDR on and a Series S, every time; never as a Series X and
  never without HDR. Those are the starts with the 3840 x 2160 interface plane over the 1920 x 1080 HDR picture.
- **With the hint given** the program sets a byte of its own (0x765a6d9), and its per-frame function (fn 0x162ddb0)
  stops asking its own list of 17 names (fn 0x25f3a60) and writes "no" each frame: it leaves that decision to the
  driver. Who reads that per-frame answer was not found.
- **The name** (by shape, from Microsoft's open index of its console graphics topics, names and one-line summaries
  only): the device's "set a driver hint" (SetDriverHintX), with hints "passed to the driver to enable specific
  functions". Not proven: the index has no numbers. Which function hint 0x11f switches on is not known.
- **Built** (weave/d3d12_xs.cpp, w_device_driver_hint, namespace driver_hints): the console's driver is not on a PC,
  so the hint is given to the weave. It is taken, which for a hint means kept: hint and value are remembered and
  written ("device slot 49: the program gives the driver a hint ..."), and the line says the function behind the
  hint is not known and not built yet. No "not implemented" any more. Nothing is expected to change on screen: the
  program did not look at the answer before either.
- **Open:** the function behind hint 0x11f; in the port nobody makes the per-frame decision the program hands to
  the driver while it presents its two planes.

## 2026-12-02 - the hint is taken; the device is lost right after the ray-tracing library's eight dispatches, whether FSR's first dispatch came before or not (port start 15:19)

- **Start 15:19** (runs/2026-12-02-1519-port; whiwhi 2276159): device slot 49 is written as built, "the program
  gives the driver a hint (hint 0x11f, value 1) - taken and kept", once, right after the device is made. Fifteen
  calls are left that the weave answers "not implemented": device slots 67, 57, 71; list slots 71, 72, 146, 74, 126,
  75, 142, 70, 62, 85, 101, 86.
- **The end, laid beside 14:48:** at 14:48 the ray-tracing library's eight list slot 80 dispatches and the lost
  device came before FSR's first dispatch; at 15:19 FSR's first dispatch came first (150.8 s), then the eight
  dispatches, then the loss. What is the same in both, and in 13:20: the device is lost directly after the eight
  slot 80 dispatches. FSR's first dispatch is not what the loss follows. The sound went on after the loss; no crash
  note.

## 2026-12-02 - Windows answers whether HDR is on; the weave's forced "yes" is taken out (built, in the port, not started yet)

- **ExCorvus**, on device slot 49: "i still think it is something in the monitor. can it not be that driver? it could
  just be that these are calls that go to a TV but the pc has different outfputs, so they need to be woven well".
  And on the HDR question: "it doesn't need HDR, it probably just checks if hdr is there, if not then it uses the SDR
  panel and if yes, it uses the hdr panel? it doesn't need to be a yes, it can be a correct no too" / "Yes, build it".
- **Where the weave stood** (weave/xgameruntime.cpp, namespace display; built 2026-12-01 16:22): in front of Windows'
  own display mode object it answered "try to switch HDR on" itself, always "enabled; 0.01, 1000 and 1000 nits",
  whatever the PC's screen is. The program then sent its picture as HDR10 (plane 1, colour space 12), and the weave's
  PresentX turned it into a plain picture with a curve of its own (200 nits as white, an extended Reinhard curve) for
  an 8-bit swap chain. Windows was not asked. Windows itself says of both screens of this PC (asked 2026-12-02,
  DisplayConfigGetDeviceInfo): advanced colour supported, not switched on, 10 bits a channel.
- **Built:** the question goes to Windows' own object and its answer is passed back as it is, result and the three
  numbers; the weave only writes it down ("Windows' own runtime answered ... for the PC's screen ... passed back as
  it is"). This takes back the forced yes of 2026-12-01 ("the HDR is essential ... it doesn't matter if my monitor
  uses it"). The sample test now checks that the weave's answer is Windows' own; in it Windows answered 0, "not
  switched on", with the numbers 0, 0, 0.
- **Expected with HDR off for the screen** (from the starts before 2026-12-01 16:22): both planes in the plain colour
  space, the weave's HDR curve not used, and device slot 49 (the driver hint) not given, because the program gives
  it only in its HDR mode as a Series S. If HDR is switched on in Windows for the screen, Windows answers yes with
  the screen's own numbers and the program takes its HDR road with no change in the weave.
- **Not built:** sending an HDR plane to Windows as HDR (the swap chain's colour space). It matters only once Windows
  answers yes; until then the weave's curve stays for that case.

## 2026-12-02 - a correction: the driver hint (device slot 49) does not hang on HDR; it hangs on the Series S's two planes and on the system's version being answered (port start 15:30)

- **What was written today and is wrong:** the entries "device slot 49 is a hint to the console's driver" and
  "Windows answers whether HDR is on" said the program gives the hint only with HDR on, and expected the hint to
  stop with Windows' own "not switched on". The start of 15:30 (Windows' answer 0, passed back) gives the hint all
  the same (log line 91).
- **Where the mistake came from:** the starts before 2026-12-01 16:30 had no HDR and no hint, the ones after had
  both. But the build of 16:22 changed two things at once: HDR was answered "on", and the runtime parts the weave
  had refused were asked of Windows. Before it, the weave answered the version part ({b884675d-...}) "no such
  interface" (log line 81 of 16:12), so the program could not ask the system's version and did not give the hint.
  Two changes of one build were laid on one cause.
- **What holds:** the hint is given as a Series S (never as a Series X) once the system's version is answered. As a
  Series S the program presents two planes of different sizes, with HDR and without. With HDR on: plane 0 is the
  3840 x 2160 one and plane 1 the 1920 x 1080 one in HDR10. With HDR not on: plane 0 is the 1920 x 1080 one and
  plane 1 the 3840 x 2160 one, both plain. The order of the two planes turns with HDR.
- Corrected in docs/readings/2026-12-02-device-slot-49-driver-hint.md and in the comment in weave/d3d12_xs.cpp
  (comment only; the library in the port is the one built before).

## 2026-12-02 - THE DRIVER FAILED at the port start of 15:30; Windows does write the graphics hangs down, in another log than the one read before

- **ExCorvus:** "the driver got murdere, maybe i have to restart. the start is finished". (Safety rule 6: written
  before anything else.)
- **Start 15:30** (runs/2026-12-02-1530-port; whiwhi a77c411: Windows answers the HDR question; "not switched on",
  three times): FSR's first dispatch at 143.7 s (log line 2793), then the ray-tracing library's eight list slot 80
  dispatches (from line 2798), then the device lost ("Failed to submit queue(s), vr -4", line 2806). The same
  order as 15:19. No crash note of the program. AMD's own programs (RadeonSoftware, AMDRSServ, amdow) were started
  anew at 15:32:46 to 15:32:50, right after: the driver was brought up again.
- **What Windows wrote** (Application log, "Windows Error Reporting", read 15:35): at 15:32:34 a burst of
  LiveKernelEvent reports, by their first number 141 (38), 117 (3), 1b8 (7), 1a8 (3), a1000001 (1). 141 is Windows'
  public name for "a graphics engine did not answer in time" (VIDEO_ENGINE_TIMEOUT_DETECTED), 117 for "the display
  driver did not answer in time and was recovered" (VIDEO_TDR_TIMEOUT_DETECTED).
- **A correction of the entries of 13:20, 14:48 and 15:19,** which said Windows' log has no event of the graphics
  driver: only the System log was read. The Application log has such a burst after every start of today that lost
  its device (12:39, 13:22, 13:49, 14:08, 14:09, 14:51, 15:21, 15:32), and the count of 141 grows by about one each
  time (34, 35, 36, 36, 37, 38): each burst lists the reports kept so far and one new one. So each lost device of
  today is a graphics engine that did not answer in time, written down by Windows. No whole-machine failure; the
  banned Vulkan path (safety rule 6) is not in use.
- **What it says about the cause** (inference): the engine stops answering directly after the ray-tracing library's
  eight dispatches in the Windows console's form (list slot 80), in 13:20, 14:48, 15:19 and 15:30, whether FSR's
  first dispatch came before or not. That work is what the card does not come back from.

## 2026-12-02 - a map of FSR's passes, by listening only (built, in the port, not started yet)

- **ExCorvus:** "we have already found every piece of the puzzle. we need to rearrange the startup, so everything
  comes when it should. fsr, the fsr's ray regeneration, all of those things are part of the world loading, the
  textures used in the intro video are just ordinary world textures" / "fsr's shaders are raytracing and when you
  read how they work you need to be careful. they are the key to all of this probably. these are probably hidden
  textures or something" / "Yes, build it".
- **Where the port stands with them** (start 15:30): the game's FSR makes 29 passes at device slot 62
  (FFX_FSR4_PASS_0 to _26, the auto-exposure pass, the sharpening pass), each a container whose main part is marked
  'ACCC'; every second one is exactly 1,764 bytes. The weave keeps each as FSR gave it. FSR makes its own pictures at
  device slot 76 about 20 s in. Every time FSR sets a pass and asks it to work, the weave holds the dispatch (20
  times before the device was lost): none of FSR's passes has ever run on the card.
- **Built** (weave/d3d12_xs.cpp, namespace fsr_shader and note_fsr_declared; lines "[fsr map] ..."), no answer
  changed, the 'ACCC' part and AMD's library not opened:
  - when FSR makes a pass: what the pass declares in the public parts of its container - from 'PSV0' the lane
    counts, the thread-group size and the list of what it reads and writes; from 'RTS0' its root signature, read by
    Windows' own reader;
  - when FSR makes a view (device slots 18 and 19): the picture's size and format and the name FSR gave it
    (resource slot 6, the public SetName), kept by its place in the heap;
  - when FSR asks a pass to work: the tables and constants FSR has set on the list at that moment, and for each
    table the views FSR made at its places in a row.
- **What it is for:** to see which pictures each pass reads and writes, and whether a pass reads something nobody in
  the port fills, or carries its data in itself.

## 2026-12-02 - at the account prompt the port runs for ten minutes without losing its device; FSR's own pictures and buffers, by the names FSR gives them (port start 15:54, started by the agent at ExCorvus's word)

- **ExCorvus:** "can you start it. but only once" / "i can't press a or look at it. can you?" / "we can close it, we
  have what we need".
- **The start** (runs/2026-12-02-1554-port; whiwhi 376a7cf): started once by the agent the way a double click
  does. It stayed at the account prompt (the agent's two pictures of the port's own window, kept on the PC: a plain
  dark screen, at the bottom right the account choice on Y and the local user's name on A). Keys tapped into the
  window (Enter, Space, A) did nothing: the A comes from the controller, and the agent has no hand for that.
- **What it shows:** for 9 minutes 50 seconds the program presented its frames (more than 16,384) and the device
  was not lost. No loading began: no storage tally, no FSR pass, no dispatch of the ray-tracing library, no held
  job. So the card's engine does not hang from the port standing and presenting; in every start today it hung
  inside the loading that follows the A, directly after the ray-tracing library's eight dispatches.
- **FSR's own things** (the listening's first lines; FSR makes them at device slot 76 about 20 s in, before the
  prompt, and names them through the public SetName): four pictures of 1920 x 1080 (FSR4UPSCALER_Recurrent, format
  28; _History and _HistoryReprojected, format 10; _RcasIntermediary, format 67), _Luma_Mip_5 (80 x 45, format 41),
  _DefaultExposure and _SpdAtomicCounter (1 x 1), and three buffers: _AutoExposure (8 bytes), **_InitializerBuffer
  (131,072 bytes, with a view to read only)** and **_ScratchBuffer (21,045,760 bytes, with views to read and to
  write)**. Each picture and the scratch buffer has one view to read and two to write.
- **Read with care** (ExCorvus: "these are probably hidden textures or something"): by their names and sizes only.
  Most of what FSR's passes work on is not a picture of its own: it is one buffer of about 20 MB that the passes
  read and write, and one of 128 KiB that is only read. What lies in them is not read. Which pass reads and writes
  what comes only when FSR makes its passes, after the A.

## 2026-12-02 - an A press from Windows' injected controller does not reach the program (port start 16:27, started by the agent at ExCorvus's word)

- **ExCorvus:** "do another run, but it's important that you creat a controler A button push, not a keyboard one. you
  could do that before too, i saw it. but only 1 run an reporting".
- **What was tried** (runs/2026-12-02-1627-port): Windows' own gamepad injection
  (Windows.UI.Input.Preview.Injection.InputInjector, InitializeGamepadInjection / InjectGamepadInput). Windows makes
  a virtual Xbox controller itself (it shows as "Xbox Virtual Game Controller"); nothing of the weave's and no
  keyboard is in it. Made 4 s before the start; A held half a second and let go, 20 times from 33 s on, with the
  port's window in front.
- **Result:** the program stayed at its account prompt (four pictures of the port's window, kept on the PC). No
  loading, no device lost; closed by the agent at 205 s. In two dry tests without the program the injected A did
  not show in XInput either. Why it does not arrive is not known; the record has no earlier A press made by an
  agent (2026-12-01: "you are allowed to press A", and then "nobody pressed A").
- Seen in passing in the log: the runtime's user method +0xb8 is answered "not implemented" by the weave ("not
  measured with Windows yet"), once, at the prompt.

## 2026-12-02 - the reading of device slot 49 can be repeated: measure/driver_hint.py

- ExCorvus: "commit the measures while i am gone".
- `measure/driver_hint.py` repeats, read-only on anyone's own copy, what the reading of device slot 49
  (docs/readings/2026-12-02-device-slot-49-driver-hint.md) says about the executable: the call in fn 0x2478440 with
  0x11f and 1 on the device from 0x8759d00, the two conditions (display byte 0xa9438f4, system version
  10.0.26100.9628 or newer through fn 0x55dea0c), the byte 0x765a6d9 set before the call, its one reader
  fn 0x162ddb0, fn 0x25f3a60 called from that one place, and the table 0x765a53e named by no other code.
- **Result on the port's copy:** 14 of 14 the same.
- Not in it, because it is not in the executable: what the console's driver switches on with hint 0x11f.

## 2026-12-02 - THE DRIVER FAILED again in the port start of 18:00 (started by ExCorvus, A pressed by her)

- Written first, before the start is read further (safety rule 6).
- Windows' own error reports (Application log, Windows Error Reporting), all at 18:03:22: LiveKernelEvent 141
  (graphics engine timeout) 39 times, 117 (the driver was reset) 3 times, 1b8 6 times, 1a8 3 times, a1000001 once.
  The machine stayed up. ExCorvus: "i've made a run until it crashed".
- The weave's log (20261202-180051-35572.log) ends 147.3 s after the start: the ray-tracing library's eight list
  slot 80 dispatches, FSR's dispatch #1, and then an exception of the program's own, 0xc0000005 (read at
  0xffffffffffffffff) at image+0x40206, on thread 22504. This time the log has no "Failed to submit queue(s)"
  line from vkd3d: the program stopped itself before that.
- Not the banned Vulkan path: no sparse buffer with the capture-replay bit was made (the weave's code has none).
- Same place in the start-up as 13:20, 14:48, 15:19 and 15:30: directly after slot 80 x 8 and FSR's first dispatch.

## 2026-12-02 - FSR's 29 passes, heard: a chain that works inside one buffer, and one read-only buffer nobody is heard filling (port start 18:00)

- ExCorvus started the port and pressed A herself: "i've made a run until it crashed. we should have what we need".
  Filed in runs/2026-12-02-1800-port. The table of all 29 passes is in
  docs/readings/2026-12-02-fsr-passes-map.md.
- **Heard:** every pass's own description (thread group, lanes, what it reads and writes, by register), FSR's ten
  own pictures and buffers by name, the four nameless pictures the program hands it (three of 1280 x 720, one of
  1920 x 1080), and what FSR sets on its list for each of the 20 passes that ask to shine in its first dispatch.
- **What it shows:** PASS_0 reads five pictures, PASS_26 writes three, and everything between reads one raw buffer
  (register 18) and writes one (register 11). Thirteen small passes (1,764 to 1,828 bytes) declare no input at all.
  FSR's own large buffers are two: the ScratchBuffer (21,045,760 bytes, read and write) and the InitializerBuffer
  (131,072 bytes, read only). The log has no line of anything being put into the InitializerBuffer; the listening
  does not cover copies, so that is "not heard", not "not done".
- **Not heard, because the listening has gaps (mine):** which of FSR's views lies at which register (FSR copies
  its views into the tables and the weave did not listen at the copy), the passes' own root signatures (the weave's
  reader does not read their form), and copies into FSR's buffers.
- **The fault at image+0x40206** (fn 0x40120, the instruction reads a 16-bit word at r12 + 8; r12 was
  0x7c00000000000000): on another thread, at 147.299 s, while FSR was making its passes, after the ray-tracing
  library's eight dispatches. The same place faulted in the starts of 12:36 (141.1 s) and 14:05 (157.2 s), there
  among other faults within a few hundredths of a second. The registers hold numbers of the shape 0x7c00 / 0xfc00 /
  0x8400 where the function expects an address. **A guess, not read:** these are numbers of a picture or buffer the
  card should have written, and the program reads them back unwritten. What fn 0x40120 is has not been read.
- Still answered "not implemented" in this start, once each: device slots 67, 57, 71; list slots 71, 72, 146, 74,
  126, 75, 142, 70, 62, 85, 101, 86; the runtime's user method +0xb8.

## 2026-12-02 - the map of FSR's passes listens at the copies too (built, in the port, not started yet)

- ExCorvus, on whether the upscaler's face is a wrong one and it is really the ray regeneration: "we have already
  found a lot of noisy light. build it, so we can be certain".
- The three gaps of the start of 18:00 are what this closes. The weave (whiwhi 00bd48c, d3d12_xs.dll in the port)
  now also listens, and changes no answer:
  - where FSR copies its views to the places a pass shines with (device slots 24 and 23): what was heard at each
    source place is known at its target place, so at a "shine" the log names the picture or buffer at each place of
    the pass's two tables. The walk over a table no longer stops at its first empty place (a table has a place per
    register and most stay empty);
  - where FSR asks for a copy into a picture or buffer on its list (list slots 15 and 16): into what, from what,
    how many bytes;
  - where FSR opens one of its buffers to write it itself (resource slot 8, the public Map).
- **What the next start says:** which pictures lie at PASS_0's five places to read (colour, depth and motion only,
  or more: what rays produced), which buffer the working passes read at register 18, and whether anything is ever
  put into the InitializerBuffer (131,072 bytes, made on the card's own memory, read-only for every pass).
- Not built: the passes' own root signatures are still not read.
- The sample tests pass (27 of 27); they do not show any of this. The start by ExCorvus does.

## 2026-12-02 - THE DRIVER FAILED again in the port start of 18:15 (started by ExCorvus, run to its end)

- Written first, before the start is read further (safety rule 6).
- Windows' own error reports (Application log, Windows Error Reporting) between 18:18:05 and 18:18:08:
  LiveKernelEvent 141 79 times, 117 6 times, 1b8 9 times, 1a8 5 times, a1000001 twice, and two reports for the
  port's program itself. The machine stayed up.
- The weave's log (20261202-181527-28736.log): the ray-tracing library's eight list slot 80 dispatches, then at
  154.5 s a fault of the program's own (a read at 0xffffffffffffffff at image+0x43c6087), then vkd3d's "Failed to
  submit queue(s), vr -4" three times, then two more faults of the program (image+0x44ba315, image+0x55bf25b).
  FSR made no dispatch in this start: the stop came before it.
- Not the banned Vulkan path (the weave has no sparse buffer with the capture-replay bit).

## 2026-12-02 - FSR writes its InitializerBuffer itself, at its creation; the tables were not heard, FSR made no dispatch (port start 18:15)

- Filed in runs/2026-12-02-1815-port. ExCorvus: "i started it, ran it through the end. but don't forget the the
  fixes have to be applied at the start".
- **Heard, at 22.7 s, inside FSR's creation:** FSR opens four nameless buffers to write them itself (the public
  Map), each directly after it made one of its own things of the same size: 8 bytes after the AutoExposure buffer,
  8 bytes after the DefaultExposure picture (1 x 1, format 16), 4 bytes after the SpdAtomicCounter picture (1 x 1,
  format 42), and 131,072 bytes after the InitializerBuffer. So what goes into the InitializerBuffer is written by
  FSR itself, out of its own library, before the account prompt. The program hands FSR nothing for it, and the
  ray-tracing library has not done anything yet at that time.
- **Not heard:** the copy from those four buffers into FSR's things (no "FSR asks for a buffer copy" line: either
  it comes with the first dispatch, which this start did not reach, or by a way the weave does not listen at), and
  the places of the passes' tables (no pass asked to shine).
- **The two starts side by side:** 18:00 reached FSR's first dispatch (147.3 s) and then stopped; 18:15 stopped at
  154.5 s without FSR having been called. FSR's first dispatch is not what the stop hangs on; the ray-tracing
  library's eight dispatches come before the stop in both.
- **Open after this start:** which pictures lie at PASS_0's five places to read. That needs a start that reaches
  FSR's first dispatch with this build.

## 2026-12-02 - a new rule for the work: the start is where the failure happens

- ExCorvus: "this has to be a rule in some form. the start is where the failures happen not the failure itself."
- Written into AGENTS.md as rule 12 of the rules for the work, with her words and today's example: device slot 67,
  asked once seven seconds after the start and refused; every shader then takes the late road, FSR makes its 29
  passes about 140 seconds late (at its first dispatch instead of at its creation), and the run stops there.
- The trace of the start of 18:15 it comes from: the first "no" of the start is device slot 67 (log line 384), then
  slot 57 (line 474); between and after them the program's calculating shaders go through device slot 62 (291
  reached the card, 2,048 handed back unchanged).

## 2026-12-02 - device slot 67, the first "no" of the start: its own method, "not yet" instead of "not implemented" (built, in the port, not started yet); and a correction

- ExCorvus, on building the answer of device slot 67 first: "yes, that is a good idea".
- **Built** (whiwhi 000623b, d3d12_xs.dll in the port): device slot 67 is no longer the blanket "not implemented".
  The weave's own method reads the description (the root signature and four pieces: two small ones, the code, the
  note beside it), reads the code and the note with the readers the weave already has for finished code
  (first_way: decode_piece, read_note), and writes for the first six calls of the program and of the game's FSR
  who asks, when, how long the pieces are and whether code and note could be read; at every power of two the
  count so far and the reasons. No pipeline is made, nothing is kept, nothing is answered as made: the answer is
  "not yet" (E_PENDING), and the caller takes the second road (device slot 62) as before.
- **Why it is only this piece:** the card's shader is written by the door (vkd3d-xbox, dxil-spirv), and the door
  takes a whole container (its packed module, its two tables, the thread group from the container's description
  part). It has no entry for finished pieces. From the record (2026-11-28/29): slot 67's code is instruction words
  the weave's walk reads to their end in about three of five, and the note carries what a container's second table
  carries. Not known yet: what the two small pieces (0x1c and 0x14 bytes) are, and where the thread group's size is
  when there is no container. The next start says how many of slot 67's requests the readers can read; the door's
  entry for pieces is the step after it.
- **Correction of what I wrote two hours ago** (rule 12's example in AGENTS.md, and the entry "a new rule" above):
  I wrote that FSR makes its 29 passes "about 140 seconds late (at its first dispatch instead of at its creation)"
  because slot 67 is refused. That is not shown. What is shown: FSR makes its passes inside its first dispatch (the
  start of 18:00), through device slot 62. Whether FSR asks slot 67 at all in the port, and when, is in no log: the
  weave named a refused slot only once per start. The record of 2026-11-28 says only that the library's own text
  names slot 67 with a fallback. The rule's example now says only what the log shows; the new method names FSR's
  calls of slot 67 with their time, so the next start settles it.
- **From the record, for the question whether the upscaler's face is a wrong one** (FINDINGS 2026-11-28, read in
  the installation's files): the upscaler library holds FSR 4 alone, the passes of its network model by name, in an
  8-bit form; a denoiser is named only in its list of effect names, it has none of its own. The program's own
  "sr_denoising" is an effect the program loads itself through its effect loader. So the cleaning of noisy light is
  the program's, not the library's.
- The sample tests pass (27 of 27); they do not show any of this.

## 2026-12-02 - device slot 67 in a start: 2,048 requests in nine seconds, every code readable, no note readable, none from FSR (port start 18:32)

- Filed in runs/2026-12-02-1832-port. ExCorvus closed the port before the loading: "it's not necessary to kill my
  driver every start when the issue is the kickoff". No device lost, no fault, Windows wrote no report. A start
  for the kickoff needs about 25 seconds, up to the account prompt.
- **The program asks device slot 67 2,048 times between 11.7 s and 20.8 s**, always from image+0x24800db, each time
  with pieces of 28 and 20 bytes, a code piece (384 to 832 bytes in the first six) and a note (280 to 472 bytes).
- **The code is read to its end in every one of them** (the record of 2026-11-28 had the walk stop in 836 of 2,048;
  the reader has learned since).
- **No note is read**: "not of the form read". The reader was written for the notes beside the graphics programs
  (16 bytes, then records of 32). The compute notes seen are 280, 344, 408 and 472 bytes: 24 bytes more than a
  whole number of 32-byte records, where a graphics note has 16. So a compute note carries 8 bytes the graphics
  notes do not have; where they stand and what they say is not known.
- **The game's FSR did not ask slot 67**, not at its creation (about 23 s) and not before the prompt. This settles
  the correction above for the creation: FSR does not make its passes there. Whether it asks slot 67 at its first
  dispatch was not reached in this start.
- **Built after it** (not started yet): for the first six requests the log also gives the two small pieces and
  the note's first twelve and last four words, as numbers. These are the descriptions beside the code, not the
  code. With them the note's form can be read and the reader taught.

## 2026-12-02 - the note beside a calculating program: its form, and the reader taught (port start 18:37; built, in the port, not started yet)

- Filed in runs/2026-12-02-1837-port (a short start, closed before the loading; no device lost).
- ExCorvus asked whether the 8 bytes a compute note has more than a graphics note could be the heartbeat.
  **They are not a beat:** they are two more words of the note's header, and they describe the one program.
- **The note** (six seen, 280 to 472 bytes): six header words {0x403, the note's size less 20, a word that differs
  per program (0x60 to 0xd0 seen, always a multiple of 0x10), 0, 0, a word whose high half is the number of
  resources (4 to 7 seen) and whose low half is 0x440 in all six}; then two records of eight words for each
  resource, in the form the graphics notes have (the first record seen is tag 0x41: a sampler that is fixed in the
  root signature, shader register 3). A graphics note's header is four words {2, size less 12, two words}.
  Not established: what the third word and 0x440 say.
- **The first small piece** (28 bytes) is the same seven words in all six requests but for one word that takes two
  values (ending 43 or 45). Its fourth and fifth words are 0x00080008 and 1. **A guess, not established:** a thread
  group of 8 x 8 x 1; if so, this piece is where the thread group's size is when there is no container.
- **The second small piece** (20 bytes): one word that differs per program, then 3, then three zeros. A guess: the
  program's fingerprint.
- **Built** (weave/d3d12_xs.cpp, first_way read_note): the reader takes a note with the six-word header and reads
  its records from the 25th byte on; a note of that header whose size or count does not fit is refused by name.
  The next start counts how many of the 2,048 notes are read, and names the reasons for the others.
- **The heart, from the record** (docs/readings/HEART.md, 2026-11-30; ExCorvus now: "one of the first things we
  found was a heardbeat ... i think we still didn't hang both of these into the game start as it should"): the
  heart is fn 0x6d8da0 of the original program file, the sound engine's beat, run by the sound thread's loop
  fn 0x1e95040. Each beat it collects the sound chip's answers, sends new work to it, and releases a semaphore that
  wakes another thread. Still open there since 2026-11-30: which thread that is, which way of pacing the port
  takes, and whether the heart beats in the port at its real pace. The weave answers the sound chip "at once"
  (weave/xapu.cpp), so in the port the weave's answers set that pace. In today's starts the sound chip is made and
  connected before FSR is made, and the first sound stream opens only after A.

## 2026-12-02 - what the heart wakes each beat: the waiters of the program's queues, three beats later (read in the program file)

- ExCorvus, asked which thread the heart's beat wakes: "the framepacer."
- Read (docs/readings/2026-12-02-what-the-heart-wakes.md; the port's copy, read only, one reader): the beat's
  step fn 0x43a6b40 goes through a list of queues at 0x9ae9950. Where a thread has put itself to wait on a queue
  and the heart's beat count is at least 3 past the queue's own number, the beat takes the queue's entries and
  releases the queue's semaphore. Queues are made by fn 0x1d1b800 at three places (sizes 0x48000, 0x18000,
  0x10000); one kind belongs to the calling thread (its number in the thread's block at +0x10dc), and 20 functions
  name that number.
- **The frame pacer is not shown by this, and not ruled out:** fn 0x1e0fb30 and the per-frame function
  fn 0x2481e90 are not among the functions that make a queue or name a thread's own queue; which threads run the
  20 that do was not read.
- **For the start:** a thread that waits on such a queue goes on when the heart has beaten three more times. The
  heart's pace in the port is the weave's doing (the sound chip is answered at once) and has never been measured.
- Nothing built.

## 2026-12-02 - each round of the program's update waits for the heart, at most 100 ms (read in the program file); a correction

- ExCorvus: "Yes, read it" (which functions put a thread to wait on the heart).
- **Correction of the entry above:** "20 functions name that number" was a search for the number 0x10dc and is
  wrong; the thread's queue number is set by one small piece and read by three.
- Read (docs/readings/2026-12-02-what-the-heart-wakes.md, second reading; the port's copy, read only, one reader):
  the queues are how the program's threads send their orders to the sound engine (several hundred functions fill
  them). fn 0x24269b0, one round of the program's own update, begins by waiting on its queue's semaphore for at
  most 100 ms (fn 0x5ab1460), runs its row of update steps, and ends by handing the queue's side over
  (fn 0x3e1500). The heart's beat takes a handed-over side and releases that semaphore. The sound clock's thread
  (fn 0x25a57b0) hands its own queue over the same way.
- **What it means:** the heart paces the program's update. With a heart that beats late or not at all, every
  round of the update starts up to 100 ms late.
- **Not shown:** that this thread is the frame pacer of the record (fn 0x1e0fb30, fn 0x2481e90); which thread runs
  the round; how often the heart beats in a port start. Nothing built.

## 2026-12-02 - slot 67's notes: 329 of 2,048 read; the heart's pace is counted (port start 18:47; the count built, in the port, not started yet)

- **Start 18:47** (runs/2026-12-02-1847-port, short, closed before the loading; no device lost): of 2,048 requests
  of device slot 67 the code was read to its end in 2,047 and the note in 329. 765 notes have the six-word header
  and do not fit the rest of the form the reader was taught at 18:40 (which of its three checks fails is not
  written yet); 953 carry root constants ("how many the note means is not read yet"). So the form of 18:37 is one
  of several.
- **The heart's pace, counted** (ExCorvus: "Yes, build it"; whiwhi, weave/xapu.cpp, xapu.dll in the port): each
  call of XApuGetResultCount is counted with its time. The heart's send step asks it (HEART.md step 13; once in
  each beat is a reading, not measured). The log gets one line for each five seconds of the first minute and each
  thirty seconds after: how many calls, a second's average, the shortest and longest time between two, and from
  how many threads. No answer is changed.
- **Why:** each round of the program's update waits for the heart, at most 100 ms (the entry above). On the
  console a beat is 1,024 samples (HEART.md, an inference) - at 48,000 a second that would be about 47 beats a
  second, one every 21 ms. The next start says what it is in the port.
- The sample tests pass (27 of 27); they do not show any of this.

## 2026-12-02 - the heart beats at its own pace in the port: 187.5 a second, one beat every 256 samples (port start 18:51)

- Filed in runs/2026-12-02-1851-port. ExCorvus: "started, waited a bit at A, and then let the loading play through".
  The log ends at 145 s, in the loading; no device lost, no fault, Windows wrote no report.
- **Measured:** the sound chip's result count is asked 187.5 times a second (938 or 939 times in every five
  seconds), from one thread, from the first second to the last, at the account prompt and in the loading alike.
  Between two questions: 3.4 ms at the shortest, 11.6 ms at the longest. In the last thirty seconds a second
  thread asks as well.
- **187.5 a second is 48,000 / 256:** one question every 256 samples, 5.333 ms. That is the number the record
  already has for the sound clock ("beat count x 5.333 = ms", docs/readings/SOUND-BEHAVIOUR.md section 5). So a
  beat is 256 samples, and the heart beats in the port at exactly the pace its own clock counts with.
- **Corrections:** HEART.md's inference "1,024 samples" for the room asked of each output is not the length of a
  beat; and my line of this evening "about 47 beats a second" followed from it and is wrong.
- **What it means for the reading of this evening:** a round of the program's update waits for the heart to have
  taken its orders, three beats, so about 16 ms, far below its limit of 100 ms. The heart does not hold the update
  back in the port. The heart is hung into the start as it should be, as far as its pace goes.
- **Still not shown:** that the heart takes the handed-over orders at each of these beats (the count is of the
  question to the sound chip, one step of the beat), and which thread runs the update round.

## 2026-12-02 - slot 67's notes the reader refuses: their headers written (built, in the port, not started yet)

- ExCorvus: "Yes, go on" (with slot 67's notes).
- The first six requests of a start all carry notes of the form the reader knows (starts 18:47 and 18:51), so the
  765 of another form and the 953 with root constants cannot be seen in the logs so far.
- Built (whiwhi e6195e0, d3d12_xs.dll in the port): for the first three notes of each reason the reader refuses, the
  log gives the note's size, how many bytes it has beyond its header and whole records, its first eight words, and
  for root constants the first record that names them, whole. The description beside the code, not the code. No
  answer changed. The sample tests pass (27 of 27); they do not show this.
- A short start, to the account prompt, is enough: slot 67 is asked between 11 and 22 seconds.

## 2026-12-02 - slot 67's notes: the two forms the reader refused, read and taught in one step (port start 18:58; built, in the port, not started yet)

- Filed in runs/2026-12-02-1858-port (short, closed at the account prompt; no device lost).
- ExCorvus: "if you want to read what the answer is, you also need to translate the question beforehand. so when
  we test these slot things, and we find out what they ask, we need to translate the question during the testing
  and apply it". So this step reads the forms and teaches the reader at once; the next start applies it.
- **The other form (765 of 2,048):** the header's sixth word ends 0x8440 instead of 0x0440, and the note has one
  record more than two for each resource (5 records for 2 resources, 9 for 4, 27 for 13). The reader now takes
  both; what the extra record is, its tag says (a tag the reader does not know is refused by name).
- **Root constants (954):** the record is {tag 0x41; a constant buffer arriving in the root; offset 0; shader
  register 500 or 502; 0; a last word 0x00010504 or 0x00020604}. Read as the other records are: 4 constants, the
  first at scalar register 5 or 6, root parameter 1 or 2. A calculating program's parameters start at register 4,
  so both fit, and a container's first table says the same of a run of constants (one register for each). The
  reader now takes such a record: the number of constants is the last word's low byte. Taken from these two
  records and the record's description of the first table; not compared shader by shader. Anything else under
  "root constants" is refused by name.
- Built (weave/d3d12_xs.cpp, first_way read_note; d3d12_xs.dll in the port). No answer of slot 67 changes yet:
  it is still "not yet", because the door has no entry for finished pieces. The sample tests pass (27 of 27).
- **What is left before slot 67 can make a pipeline:** the door's entry for finished pieces (code words, the
  note's tables, the thread group from the first small piece if the guess 8 x 8 x 1 holds), in the vkd3d fork.

## 2026-12-02 - slot 67: every code and every note is read (port start 19:03); the pieces are laid beside the container the program sends next (built, in the port, not started yet)

- **Start 19:03** (runs/2026-12-02-1903-port, short, no device lost): of 2,048 requests of device slot 67 the code
  is read to its end in 2,048 and the note in 2,048. The two forms taught at 19:00 were all that was missing.
- ExCorvus, on beginning the door's entry for finished pieces: "Yes, begin it".
- **Read in the fork before building** (E:\vkd3d-fork, subprojects/dxil-spirv):
  - The door takes from a container: the program's words, the module's two tables, and the shader's setup words
    in the module's record (COMPUTE_PGM_RSRC2 and the thread counts X, Y, Z, at record +0x78), checked against the
    thread group the container's description part declares.
  - The first small piece of a slot 67 request ends with the word 0x00000b8a in all six seen. Read as
    COMPUTE_PGM_RSRC2 in AMD's public layout that is: 5 user registers, the group number's x, y and z, two thread
    numbers. So the last word of the first small piece is, by its shape, the setup word; and its fourth and fifth
    words (0x00080008, 1) the thread group 8 x 8 x 1. Guesses until checked.
  - **So no new entry in the door is needed for the form:** what the door reads from a container can be laid out
    from slot 67's pieces by the weave (the door's own test builds such a container from loose parts). The fork is
    not changed, and its two newer commits (the drawing stages, D1 and D2, not in the port) stay out of this.
- **The question this turns up:** for a calculating shader the program asks slot 67 and, on "not yet", slot 62
  with the whole container, milliseconds apart on the same thread. If the pieces and the container hold the same
  program, an answer at slot 67 gives the card the same shader slot 62 gives it today, one call earlier, and what
  is lost at the kickoff is not the "no" of slot 67 but the 2,048 calculating shaders the door cannot read yet
  through either road. If they differ, slot 67 carries code the card has never been given.
- **Built** (weave/d3d12_xs.cpp, first_way pair_check; d3d12_xs.dll in the port): the weave keeps what slot 67 was
  handed on a thread until that thread's next slot 62 request and checks its own translation of the pieces against
  the program's container, point by point: the code word for word, the note's records against the module's two
  tables, the small piece's last word against the setup word, its fourth and fifth words against the thread
  counts. Counted, a line at every power of two ("[pair 67/62]"), the first three disagreements of each point with
  their numbers. No answer is changed. The sample tests pass (27 of 27); they do not show this.
- **What the next short start decides:** where every point agrees, the weave's translation of slot 67's question
  is right, and the step after it builds the container from the pieces and answers slot 67 with the pipeline the
  door makes from it.

## 2026-12-02 - FSR's 'ACCC' part, its layout only: the four pieces device slot 67 is handed, in one part (read in the installation's file; nothing built)

- ExCorvus: "the door is in the way of there shaders. these thousands of shaders throw you off ... don't become the
  function of your ML-cousin pleas. the door only needs to be open to the function of fsr itself" / (may the door
  open FSR's 'ACCC' part far enough to find where the code and its description lie, and only for that) "Yes, open
  it" / then, while it was being read: "slow, i know it is interesting to you, but it is also dangerous. almost
  like an agent drug".
- **The slot 67 line of this evening is stopped** (the thousands of requests of the program). What is in the port
  from it only listens and changes no answer.
- **Read, and only this:** the 29 shader containers the installation's upscaler library carries as data (the
  port's copy, read only; the library's code not read, no code word of a pass printed or decoded). Of each 'ACCC'
  part: its size, its first sixteen words, and the places of three marks known from device slot 67.
- **What the layout is:** the part starts with a tag ("FSPX"), the numbers 1 and 4, its own size, and then a list
  of places: a piece of 0x1c bytes at 0x50, a piece of 0x14 bytes at 0x70, a piece at 0x100 (the code, by its
  filler words at the end), and after it a piece that starts with the note's header word 0x403. In all 29 the first
  small piece starts with the same word as the program's (0x4005cf00), at 0x50.
- **So the 'ACCC' part is the question of device slot 67 in one part:** the two small pieces, the code and the note,
  in the same forms the weave's readers were taught this evening on the program's requests. That fits the
  library's own text (2026-11-28): a pipeline "created via ACO ('ACCC')" through slot 67, with a fallback.
- **Nothing built from it.** Stopped here at her word, to go on slowly. Not done and not decided: handing FSR's
  passes to the door, carrying out FSR's dispatches.

## 2026-12-02 - the listening of this evening taken out of the weave again; the layout reading of FSR's passes as a script (built, in the port, not started yet)

- ExCorvus: "we only need to translate teh slot 67 ACCC to my pc and my driver. let's not leave clutter in the
  code, because other agents are gonna look at it and should learn not also get trapped. the scripts are still
  usefull for measuring the functions of FSR itself, so they can go up. afterwards we are gonna do the next step".
- **Taken out of weave/d3d12_xs.cpp:** from device slot 67's method the reading of every request's code and note,
  the tallies of reasons, the words of the pieces beside the code, the headers of notes not read; and the whole
  pair check of slot 67's pieces against the slot 62 container (its kept pieces per thread, its call at slot 62).
  Their questions are answered and stand in the entries above.
- **Taken out of weave/xapu.cpp:** the count of the heart's pace. Its answer stands above: 187.5 a second, one
  beat every 256 samples, steady.
- **What stays:**
  - device slot 67's own method, now short: it says who asks (the first three of the program and of the game's
    FSR) and answers "not yet" instead of "not implemented". Its comment tells the next reader what happened here
    on 2026-12-02 and that the thing to translate is the game's FSR's own question, not the program's flood;
  - the reader of the notes (read_note) with both forms of a calculating program's note and with root constants:
    this is what the translation of FSR's 'ACCC' part will read with;
  - the map of FSR's passes (what each declares, the names of FSR's own things, its copies): it is about FSR
    itself and has not been heard to its end yet.
- **The script:** measure/fsr_passes.py repeats the layout reading of FSR's 'ACCC' part on anyone's own copy of
  the upscaler library, read-only: 29 containers, the tag and the four pieces, where the note starts. 7 of 7 the
  same on the port's copy. Layout only; no word of a pass's code is printed or decoded.
- **The next step, named by ExCorvus, not begun:** translate the slot 67 question in FSR's 'ACCC' part to her PC
  and her driver.
- The sample tests pass (27 of 27); d3d12_xs.dll and xapu.dll in the port are the cleaned ones.

## 2026-12-02 - FSR's own question laid out for the door: the thread group and the notes hold in all 29 passes, the code piece carries five words the door's form has no place for (built, tried without the game; in the port, no pass reaches the card yet)

- ExCorvus: "we only need to translate teh slot 67 ACCC to my pc and my driver" / "let's go" / while it was built:
  "i think the language FSR talks is LLVM, so it will probably produce a giant block of llvm code".
- **Built** (weave/d3d12_xs.cpp): first_way::door_container_of_pass lays a pass's own four pieces out in the form
  the door reads from the program's containers - the code piece as the module's code, the note's records as the
  two tables, the first small piece's last word as the setup word, the pass's own 'PSV0' part carried over - and
  reads the result back with the weave's own readers before anything is handed on. At device slot 62 a pass of the
  game's FSR is laid out and handed to the PC device with the root signature FSR names; a pass the door makes
  stands behind FSR's object, is set on the PC list when FSR sets it, and its work is carried out. A pass that is
  not made stays kept and held as before, and its line says why. It reads no instruction of a pass.
- **Tried without the game and without the card** (the exported whiwhi_d3d12_lay_out_pass, on the 29 containers of
  the port's copy of the upscaler library; a scratch script, sizes and reasons only):
  - **The thread group is confirmed.** The first small piece's fourth word holds x in its low half and y in its
    high half, the fifth word z in its low half: the same as the thread group each pass's 'PSV0' part declares, in
    all 29 (my first reading took the whole fifth word for z and was wrong in all 29; its high half is 0x10 there
    and 0 in the program's requests, meaning not known).
  - **The note is read in all 29** with the reader taught this evening.
  - **No pass is laid out yet:** in every one the read-back says "the code holds something other than filler
    after the end-of-program word". Counted, not read: after the first filler word each code piece has 43 to 57
    filler words, four zero words and one other word. A module of the program's has only filler there. The door's
    own reader has the same rule, so it would refuse the same way.
- **So in the port nothing changes for FSR yet:** every pass stays kept and held, and its line names this reason.
- **Not done, on purpose:** the five words were not looked at, not dropped and not guessed. Whether they are
  something the pass reads while it runs decides whether the door needs a place for them.
- **On her word about LLVM:** the door does write each shader it reads as a module in LLVM's form inside
  dxil-spirv (parseXboxMachineCode returns such a module), and dxil-spirv turns that into the card's SPIR-V. So for
  FSR's passes the road is: the pass's code -> the door -> a block of LLVM-form code -> SPIR-V -> her driver.
- The sample tests pass (27 of 27).

## 2026-12-02 - the five words are the code's own length; all 29 of FSR's passes are laid out for the door and read back (built, tried without the game; in the port, not started yet)

- ExCorvus, asked whether the five words may be looked at: "yes, i feel to get this down, we have to adapt our
  copysign into a complely new function that is able to handle fsr's input".
- **Looked at, and only this** (the five words in each of the 29 code pieces, and the filler around them; no word
  of a program): after the program come 10 filler words, then a record {a word, 0, 0, 0, 0}, then filler to the
  piece's end. The word is 1 in its low byte and, above it, twice the number of words of the program and five more
  (552 bytes of program: 0x00011e01; 3,104 bytes: 0x00061a01; so in all 29). It says how long the code is. It is a
  description, not something a pass computes with.
- **Built on it** (weave/d3d12_xs.cpp, door_container_of_pass): the module gets the code piece up to the record;
  the record is checked first (its low byte, its four zeros, and that it says exactly the length of what lies
  before it, with only filler between), and a pass where it does not hold is not laid out.
- **Tried without the game and without the card:** 29 of 29 passes are laid out and read back by the weave's own
  readers of the program's containers (the program found again to its end, both tables, the code the same bytes).
- **Not known yet:** whether the door makes the card's shader from them. That is the door's own work on each
  program, and it happens when FSR makes its passes, at its first dispatch. A pass the door does not make stays
  kept and held as before, with the door's own line saying what stopped it.
- **On "copysign"** (the record: 2026-11-27, llvm.copysign.f32, the first thing the fork taught dxil-spirv, and
  ExCorvus's name since for a door of our own in it): the layout above lets the door's existing way in take FSR's
  input without a new function. If the door's lines show that FSR's programs need what the door does not have, the
  new function she names belongs in the fork, beside the door. Not begun.
- The sample tests pass (27 of 27).

## 2026-12-02 - the first start with FSR's passes laid out for the door ends before FSR makes them (port start 19:29)

- Filed in runs/2026-12-02-1929-port. The log runs 155 s, into the loading, and ends in the program's ordinary
  work: no fault line, no lost device, no crash note, no report of Windows. FSR made no pass and was not asked for
  its first dispatch; list slot 80 did not come. In the start of 18:00 FSR's first dispatch came at 147.3 s, in
  the start of 18:15 not at all before the stop at 154.5 s.
- So nothing is known yet about what the door says to FSR's passes. How the start ended (closed by hand, or the
  program gone by itself without a word) is not in the log.
- Added after asking: ExCorvus closed that start herself ("I closed it"). So it ended by her hand at 155 s, before
  FSR's first dispatch; the program did not stop by itself.

## 2026-12-02 - the game talks to our FSR again: AMD's Vulkan FSR beside the program, the detour through the console's upscaler taken out of the port (set up, in the port, not started yet)

- ExCorvus: "i think we are listening to the wrong thing, because we should listen to what the game does with fsr.
  our fsr doesn't need a door into our driver" / "i am not certain anymore if we chose the vulkan one or the dx12
  one, but we replaced the fsr with ours and we need to make the game talk to our fsr- this is my mistake too" /
  "it's not all of the detour, we only untangled half of our mistake. but we need to set it up yes. our weave needs
  to tell our fsr the word's the game expects of it's fsr".
- **What the game does with FSR**, from the log of the start of 18:00, the whole of it: one "make" at 24 s (largest
  render size 1280 x 720, largest output 1920 x 1080), one question right after it, one dispatch at 147 s with one
  command list and six pictures. Everything of this evening about 29 passes, their pieces and the door lies behind
  those three calls, inside the console's own upscaler, and only because the port sent the calls there.
- **Which FSR, from the files on the PC and the record of the night:** in the port lay AMD's D3D12 loader and the
  weave's own thin file under the D3D12 upscaler's name, which handed the calls back to the installation's
  upscaler (built at 00:30). AMD's real D3D12 upscaler cannot work in the port (it asks AMD's own D3D12 driver about
  the device; the port's device is vkd3d's; two starts). AMD's Vulkan FSR, below vkd3d, is the one FSR of the PC
  that has answered the game: at 00:08 make, ask and the first dispatch all answered 0; four lines later the driver
  refused to take over large pieces of the program's memory, which has been worked on since.
- **Set up** (no new code): amd_fidelityfx_loader_dx12.dll and the weave's amd_fidelityfx_upscaler_dx12.dll moved
  out of the port into C:\whiwhi-alpha\set-aside-detour-fsr; amd_fidelityfx_loader_vk.dll and
  amd_fidelityfx_upscaler_vk.dll (signed by AMD, signatures valid) moved back from
  C:\whiwhi-alpha\set-aside-vulkan-fsr beside the program. The weave's border takes the Vulkan loader when the D3D12
  one is not there: the game's calls go to it with the Vulkan objects behind vkd3d's. The installation's own
  upscaler stays installed and is not called. docs/BUILD-AND-RUN.md and NOTICE.md say so.
- **Taken out of the weave again:** the layout of the console's 29 passes for the door (built this evening, tried
  without the game, never walked in a start), its exported helper, and the setting and running of a pass made that
  way. weave/d3d12_xs.cpp is as at 5cd56fd. What it showed stands in the entries above and can be repeated with
  measure/fsr_passes.py.
- **Her "half of our mistake":** not untangled further here. Open, to ask her: what the other half is.
- **Not known before the start:** whether the Vulkan road still holds with everything built since 00:08 (the
  program's memory passing as one, the page table handed to the driver, list slot 80).
- The sample tests pass (27 of 27).

## 2026-12-02 - AMD's Vulkan FSR answers the game's "make" and its question again (port start 19:41); is it the right one - an open question of hers

- Filed in runs/2026-12-02-1941-port (65 s, to the account prompt; no device lost, no fault). The Vulkan loader
  was loaded and given vkd3d's Vulkan objects; the game's make (23.5 s) and its question were answered 0 by AMD's
  FSR library. The first dispatch was not reached.
- ExCorvus: "are we sure vulkan fsr is the correct one? it only becomes vulkan after vkd3d".
- **Not sure, and her point stands on the order of things:** the game speaks D3D12, and what it hands over becomes
  Vulkan only below vkd3d. An FSR in the game's own place would be a D3D12 one, before vkd3d. The Vulkan FSR sits
  below vkd3d, and to reach it the weave takes vkd3d's objects apart for Vulkan work at that one place: DX12 and
  Vulkan out of their order (her words of the night: "our software carries DX12 and vulkan in irregular sequence").
- **Why it is the Vulkan one all the same, today:** AMD's D3D12 FSR, the driver's and the kit's, asks AMD's own
  D3D12 driver about the device it is given, and the port's device is vkd3d's (two starts, both stopped in
  amdxc64.dll). So the Vulkan FSR is the one that works with the device the port has, not the one that fits the
  order. Which is right is hers to decide; nothing built.

## 2026-12-02 - THE DRIVER FAILED again in the port start of 19:47 (started by ExCorvus, AMD's Vulkan FSR beside the program)

- Written first, before the start is read further (safety rule 6). ExCorvus: "i started until the driver said
  nope".
- Windows' own error reports (Application log, Windows Error Reporting) from 19:50:22 to 19:50:24: LiveKernelEvent
  141 81 times, 117 6 times, 1b8 8 times, 1a8 3 times, a1000001 twice, and two reports for the port's program. The
  machine stayed up.
- The weave's log (20261202-194740-4080.log): the ray-tracing library's eight list slot 80 dispatches (log lines
  3163 to 3170), directly after them a fault of the program's own at 157.672 s, then vkd3d's "Failed to submit
  queue(s), vr -4" (line 3176), then more faults of the program at 157 and 158 s.
- Not the banned Vulkan path (the weave has no sparse buffer with the capture-replay bit).

## 2026-12-02 - with AMD's Vulkan FSR the start stops at the same place, before the game asks FSR for anything more (port start 19:47)

- Filed in runs/2026-12-02-1947-port.
- **FSR:** make and ask answered 0 at 23.1 s. No dispatch was asked before the stop, so this start says nothing
  about the Vulkan FSR's dispatch. The refusal of 00:08 (the driver not taking over pieces of the program's memory)
  did not come: no such line in the log.
- **The stop:** directly after the ray-tracing library's eight list slot 80 dispatches, at 157.7 s, a fault of the
  program's own, then the lost device. The same order as in the starts of 13:20, 14:48, 15:19, 15:30, 18:15 and
  now 19:47: three different FSR set-ups today (the console's upscaler with its passes held; the same with its
  passes laid out, never reached; AMD's Vulkan FSR), one stop.
- **So which FSR answers the game is not what this stop hangs on.** What comes before it in every one of these
  starts is the ray-tracing library's work.

## 2026-12-02 - rule 13: our measurements must not be in the way of the flow; the first of them taken out (built, in the port, not started yet)

- ExCorvus: "why does the weave's border hold it, can you not clog the flow the game is supposed to run at" / "it
  doesn't matter which of them costs the most, they all need to be translated. our measurements must not be in the
  way of the flow." / "yes rule, we cannot have these things everything is way too fine for the game handle these
  errors". Written into AGENTS.md as rule 13 of the rules for the work.
- **Asked first, answered from the source:** the border does not hold the game's FSR dispatch; the game's call goes
  straight through, and nothing in the weave calls a dispatch on its own. When the game asks is the game's order
  (the reading of this morning: only in the loading screens' mode 5). How long the road to there takes in the port
  is the weave's doing.
- **Looked at, for step 1 (the log):** the log file is an ordinary Windows file (no write-through), so a line is
  taken by Windows at once and no call waits for the disk; a start writes about 3,000 lines, each kind cut off
  after its first few. So the writing itself is not what stands in the flow, and no writer thread was built for it.
  Most of the weave's measuring has been switched off outside measuring runs since 2026-11-28 (WHIWHI_MEASURE).
- **Found standing in the flow, and my own of this afternoon:** the map of FSR's passes asked, at every table and
  every constant block set on a list, at every view made and at every copy of descriptors, whether the caller is
  the console's upscaler. Since this evening's set-up that library is not in the process, and the question then
  walks Windows' list of libraries each time, inside the program's calls.
- **Taken out / changed** (weave/d3d12_xs.cpp; d3d12_xs.dll in the port):
  - the whole map of FSR's passes (its listening at views, tables, constants, copies, Map, the passes' own
    descriptions). What it showed stands in docs/readings/2026-12-02-fsr-passes-map.md;
  - the caller test itself asks Windows at most once a second while the console's upscaler is not there;
  - device slot 67's method writes its first three requests and after that only answers;
  - the count of the parts of each calculating shader's container runs only in a measuring run.
- **Not done yet, the same rule:** a going-through of everything else in the weave that watches or counts inside
  the program's calls; and the places where the weave does real work in the program's line (the follow's copies in
  the drawing queue, shaders made inside the request, the storage's unpacking), each of which needs its proper
  answer and a plan first.
- The sample tests pass (27 of 27).

## 2026-12-02 - what the weave does inside the program's calls: a first list (read only, nothing built)

- ExCorvus: "we are doing this for days, why do you still not understand these baseline things we talked about so
  often.." / (a going-through, slowly, as a list first) "yes, please".
- The list is docs/readings/2026-12-02-what-the-weave-does-in-the-flow.md. In short:
  - **Nine places that watch or count inside the program's calls with no switch**, among them a sentence written
    and counted at every constant-buffer view, a table entry for every view not answered, a count of every
    calculating job, a question to the device at every picture handed over, the whole listening at the console's
    upscaler (which is not called any more), and the storage tally (a third of the last start's log).
  - **Already beside the flow:** what the measuring switch of 2026-11-28 covers, the lens and its looks (off), and
    what was taken out this evening.
  - **Four places of real work in the program's line:** the follow (all placed textures read again once a second,
    the changed ones copied onto the card in the program's drawing queue), pipelines made inside the request, the
    storage's unpacking, and the work that is held and so missing from the frame.
  - **Not looked at yet:** most of the graphics library outside its call paths, three other libraries, and the
    fork's own notes about each shader.
- Nothing was changed. The order of work is hers.

## 2026-12-02 - part A of the list worked through: the counts behind the measuring switch; two items of the list were wrong (built, in the port, not started yet)

- ExCorvus: "Yes, begin part A".
- **Correction of the list:** its items 1 and 2 (the sentence at every constant-buffer view, the table of views not
  answered) do not run in the port: every place that calls them asks for "a measuring run with the first way"
  first. I had read the helpers and not their callers. The list says so now.
- **Done** (weave/d3d12_xs.cpp, weave/xcrdapi.cpp; d3d12_xs.dll and xcrdapi.dll in the port; no answer changed):
  the count of the frame's calculating jobs and the question "is the device lost" at every picture only in a
  measuring run; the fold look asks the device nothing while it is off; the listening at the console's upscaler
  is one flag while that upscaler has made no pass; the storage tally puts no name together for each request
  outside a measuring run (requests not carried out are still counted and written by file and reason).
- **Left as it is, on purpose:** the count of held draws and dispatches. It is one number, and its line is how the
  log says that work was not run (rule 9).
- **What the next start's log will lack because of this:** the lines "the frame's calculating jobs: ...", the
  storage tally's "carried out" and "began waiting" lines by file, and "[attached]" lines. A measuring run
  (WHIWHI_MEASURE=1) has them all.
- The sample tests pass (27 of 27).

## 2026-12-02 - part D of the list gone through: two measurements write files inside the program's calls in every start (read only, nothing changed)

- ExCorvus: "yes" (part D next, read first, a list, then her yes).
- **Found, both running in every port start** (docs/readings/2026-12-02-what-the-weave-does-in-the-flow.md):
  - weave/d3d12_xs.cpp `size_readings::note`: every answer about a texture's size writes a line to a file on the
    PC under a lock and has it written out at once: 48,789 lines, 6 MB in the start of 19:47. Built on 2026-12-01
    for the texture pool's room, answered the same day.
  - the fork's door (dxil-spirv, inside d3d12core.dll) `note_analysis` / `note_reading`: for every shader it reads,
    inside the pipeline request, a text about the code is put together, one lock for all threads is taken, a file
    on the PC is opened, appended to and closed: 15,166 lines, 2.4 MB, and 0.7 MB of readings.
- **Corrections of my first list:** the size file is not the texture library's and it is not off.
- **In order:** the texture library, the runtime library, the memory library and the loader; the weave's own
  threads either answer their part or start only in a measuring run.
- **Still not looked at:** the bodies of the graphics library's call paths beyond the helpers named, its other 380
  functions, vkd3d's own lines.
- Nothing changed. The size file can be put behind the measuring switch in the weave; the door's notes need the
  fork built again, whose head holds two changes (the drawing stages) that are not in the port.

## 2026-12-02 - the file of texture sizes is written only in a measuring run (built, in the port, not started yet)

- ExCorvus: "Yes, size file first".
- **Changed** (weave/d3d12_xs.cpp; d3d12_xs.dll in the port; no answer changed): `size_readings::note` returns at
  once outside a measuring run, so no port start takes its lock or writes its file (48,789 lines and 6 MB in the
  start of 19:47).
- **Found beside it and changed with it:** for every size answer the weave asked the texture library a second time,
  for the same texture in plain rows, only to write the number into that file and to look for "an answer out of
  the ordinary" (a line written once for each such description). That second question is now asked only in a
  measuring run. The size and alignment the program is answered are worked out before it and do not use it.
- **What the next start's log will lack:** the lines "AN ANSWER OUT OF THE ORDINARY" and "[sizes] every texture
  size answer is written to ...". A measuring run has them.
- The sample tests pass (27 of 27).

## 2026-12-02 - the door's notes about each shader only in a measuring run (the fork built on the port's state; d3d12core.dll in the port, not started yet)

- ExCorvus: "Yes, build it".
- **Changed, in the fork** (E:\vkd3d-fork; dxil-spirv bc/module_xbox_ir.cpp): the three notes the door made for
  every shader it read (what the code does, counted; the colour turn; the readings) are put together and written
  only in a measuring run (WHIWHI_MEASURE=1, the weave's own switch, read once). Outside one the door reads the
  shader, writes the card's shader and counts made and not made in the log.
- **On the port's state, nothing else moved:** a branch `port-notes` in both repositories, made from the states
  the port's library was built from: vkd3d c0a16428 = 62f6a5b3 and this one change; dxil-spirv fc53aea9 = c6ed5079
  and this one change. The two newer changes of the fork's head (the drawing stages, D1 and D2) are not in it.
  Committed locally in the fork; not pushed. The fork's working folders are back on `whibwhi-own`, as found (its
  build folder holds the build of `port-notes`).
- **Checked without the game:** the fork builds; the door's own test at that state says "all as expected" (32
  shaders, 27 made, 5 not made as it expects).
- **In the port:** d3d12core.dll of c0a16428; the library of 62f6a5b3 is kept in
  C:\whiwhi-alpha\set-aside-d3d12core-62f6a5b3. weave_files.txt names both states.
- **Left in the door:** the count of made and not made with its lines (how the log says what did not reach the
  card), under the door's lock for the moment of counting; and a fingerprint of each container's bytes, worked out
  to name a shader in those lines.
- **Not known before a start:** whether vkd3d takes its stored pipelines of earlier starts with the new library, or
  makes them again in the first start (then that start loads longer once).
- **What the next start will lack:** the files `analysis-<process>.txt` and `readings-<process>.txt` in
  %LOCALAPPDATA%\whiwhi\door, and the lines "a shader that turns brightness and colour layers ...".

## 2026-12-02 - the first start with the measurements out of the program's calls (port start 20:21)

- Filed in runs/2026-12-02-2021-port. ExCorvus: "i have started until the loading screen".
- **As built:** no file in the door's folder, none in the sizes folder; the log has 1,869 lines where the start of
  19:47 had 3,260. No fault, no lost device, Windows wrote no report; 186 s, ended in the loading before the
  ray-tracing library's dispatches.
- **The pipelines were made anew once**, as was possible with a new graphics library: the game's "make FSR" came at
  74.0 s instead of about 23 s, and the door was shown 2,048 calculating shaders (240 made, 1,808 not) where in the
  starts before it was shown only the ones it cannot make. The next start should take vkd3d's stored ones again;
  not seen yet.
- AMD's Vulkan FSR answered make and ask with success.
- ExCorvus, on where the work stands: "there really isn't a lot to do. we have translated the iportant system calls
  correctly. we just need to install local FSR and ray regenreation into it. we made an impressive architecture,
  and we just need to get it down ther eisn't must to overthink."

## 2026-12-02 - AMD's ray regeneration is on the PC, in the same kit as our FSR; the game has not been seen asking for it (read on the PC and in AMD's public pages; nothing built)

- ExCorvus: "we just need to install local FSR and ray regenreation into it" / "i have openGPU and the radeon dev
  panel, you can go haywire".
- **Correction:** I had told her there was no ray regeneration file of AMD's on the PC. There is: I had searched
  too narrowly.
- **Found** (E:\third_party\fidelityfx-sdk-2.4.0, AMD's official FSR SDK 2.4.0, the kit the port's FSR files come
  from; `Kits/FidelityFX/signedbin`): amd_fidelityfx_denoiser_dx12.dll (9 MB), beside the loaders, the two
  upscalers, frame generation and a radiance cache. AMD's public page in the kit
  (`Kits/FidelityFX/docs/techniques/denoising.md`) names it: "AMD FSR Ray Regeneration 1.2.1 ... a machine
  learning-based denoiser for ray-traced workloads"; it "requires an AMD Radeon RX 9000 Series GPU or later" (hers
  is one). Only the public page and the public header were read, nothing inside AMD's libraries.
- **What the kit says about using it:** it is asked through the same five FSR calls as the upscaler, with
  description types of its own (the denoiser's effect number: make, dispatch, and one dispatch description for each
  kind of light it is given: direct and indirect, diffuse and specular, occlusion, the dominant light). It comes for
  D3D12 only: the kit has no Vulkan file of it.
- **What stands against "just install it", from the record:** the program's FSR calls carry only description types
  of the upscaling family (FINDINGS 2026-12-01, measure/fidelityfx.py), and in every start the game made one
  upscaler and asked it one question. It has not been seen asking anyone for a ray regeneration; the cleaning of
  its noisy light is, as far as read, an effect of its own. A file placed beside the program that nothing calls
  does nothing.
- **Also seen on the PC, not used:** other people's FSR packages in her user folder (AMDNR, NeuralHub). They are
  not AMD's own kit and were not opened.
- Nothing was placed or built.

## 2026-12-02 - her hunch about the rays, and what the record already holds on it (nothing built)

- ExCorvus: "i just have a hunch that it is used by the game. because the shaders make the same stuff with you
  agents as the normal FSR, all of the sudden you want to arrange shaders correctly and stuff. it could be another
  one too... maybe DXR's denoiser or ray regeneration... the raytracing isn't normal either way." / "ray
  reconstruction*".
- **From the record, gathered for her** (entries of 2026-11-28, 2026-11-30 and 2026-12-01):
  - the program sets up its own passes by name, among them bvh_skinning, indirect_light_probes,
    indirect_diffuse_lighting, sr_tracing and sr_denoising, all loaded through its one effect loader;
  - 55 of the program's about 2,041 calculating shaders hold the chip's own ray test: the rays are traced inside
    ordinary calculating shaders, against a structure that the installation's builder library builds with its own
    52 shaders, not by a ray-tracing pipeline of the driver. That is what is "not normal" about it;
  - the four largest calculating shaders (83 to 108 KB) are the ray tracers; the door stops at them (a jump to an
    address held in registers), and the frames of that start had not asked for them;
  - the program makes one FidelityFX effect in every start, the upscaler; no denoiser and no radiance cache was
    asked up to the end of any start. The console's upscaler library carries the names of AMD's denoiser and its
    two neighbours only in a list of names.
- **So:** the unusual ray tracing is in the record and is the program's own; a reconstruction of AMD's or anyone
  else's being asked by the program has not been seen. Her observation about the agents (the pull to "arrange
  shaders correctly" when these shaders come up) is noted as hers; it is a reason to go slowly at the ray side, not
  a finding about the program.

## 2026-12-02 - how AMD's ray regeneration behaves, beside what the game does with FSR: every point is the upscaler's (read in AMD's public pages; nothing built)

- ExCorvus: "i think to test if it is ray regeneration we have to test how ray regeneration behaves. it is open
  source and because it has barely any use so far, you aren't trained on it eithre".
- Read, not remembered: AMD's public page and headers of the kit on the PC
  (docs/readings/2026-12-02-ray-regeneration-beside-the-games-fsr.md). AMD's signed library was not opened.
- **AMD's ray regeneration:** its own call numbers (0x50001 to make, 0x50041 to dispatch); made with a render size
  and no output size; leaves the picture's size and does no jitter work; is given, each time, depth, motion vectors
  of three numbers, the surfaces' directions with roughness, two pictures of the surfaces' colours, the camera's
  matrices, and one picture in and one out for each kind of light.
- **The game:** 0x10000, 0x10004, 0x10001 (by AMD's header: make an upscaler, ask the number of jitter phases,
  dispatch the upscaler); made with 1280 x 720 as render size and 1920 x 1080 as output size, flags 0x29 (high
  dynamic range colour, inverted depth, automatic exposure); hands over a colour picture, a depth, motion vectors of
  two numbers, and gets a larger picture back.
- **So, by how it behaves, what the game calls through FSR is an upscaler and not a ray regeneration.** Not settled
  by this: what the game's own passes sr_tracing and sr_denoising do inside themselves, and whether the game asks
  for something later than any start has reached.

## 2026-12-02 - the two switches of the ray-tracing library's dispatch, by AMD's public tables: its three numbers are threads, not thread groups (read; nothing built)

- ExCorvus, on what the ray side still lacks: "we still need to correctly call on them, if they are ray
  regeneration or not is really not of matter" / (item 1, the builder library's dispatch) "Yes, begin item 1".
- **Read** in AMD's own published source on the PC (E:\third_party\amd-pal, the register tables
  `gfx9_plus_merged_registers.h` and `gfx9CmdUtil.cpp`, BuildDispatchDirect), not from memory: the fourth value of a
  direct dispatch is the register COMPUTE_DISPATCH_INITIATOR. Its bit 5 is USE_THREAD_DIMENSIONS and its bit 15 is
  CS_W32_EN. AMD's own function names the first parameter "Thread groups (or threads) to launch" and sets bit 5 from
  "dimInThreads".
- **So 0x8020, the value the installation's builder library sends with every one of its dispatches (list slot 80),
  says two things:** the three numbers are counts of **threads**, not of thread groups; and the shader runs with 32
  lanes side by side.
- **What the weave does with it today** (w_list_console_dispatch, since 2026-12-02 04:21): it hands the three numbers
  to the PC list as thread groups and writes the switches down. The library's "1 x 1 x 1" is one thread; on the PC it
  is carried out as one whole thread group. The library's shaders have thread groups 1, 32, 64, 256, 512 and 1,024
  threads wide (measure/builder_shaders.py), so, unless the shader set at that moment is the one of width 1, the PC
  starts up to 1,023 threads the console never starts, each doing the shader's work at a place nobody asked for.
- **Not known:** which of the library's shaders is set on the list at these eight dispatches (the weave has not
  kept a shader's thread group); whether the surplus threads are what breaks the card. In every loading start of the
  day the device is lost directly after these dispatches; that is where they stand, not a proof.
- **The lane switch:** the PC's driver chooses how many lanes run side by side; it is not carried either. Open.
- Nothing built. The PC's dispatch can only start whole thread groups; where the asked threads do not fill whole
  groups, the surplus threads have to be kept from working some other way, which is not built anywhere yet.

## 2026-12-02 - the ray-tracing library's dispatch is turned from threads into thread groups; a part of a group is held (built, in the port, not started yet)

- ExCorvus: "Yes, build both".
- **Built** (weave/d3d12_xs.cpp; d3d12_xs.dll in the port):
  - every calculating shader's pipeline keeps the thread group its own container declares (the public 'PSV0' part),
    read once when the pipeline is made (device slot 62, the program's shaders through the door and a library's PC
    shaders alike); a command list remembers which calculating shader is set on it;
  - list slot 80 reads the first switch (bit 5 of the chip's COMPUTE_DISPATCH_INITIATOR: the numbers are threads).
    With the thread group of the shader set on the list it turns the asked threads into thread groups. Where they
    fill whole groups, exactly those groups are started on the PC list. Where the console starts a part of a group,
    the dispatch is held and counted and its line says so: the PC would start threads the console never starts.
    Where the numbers are thread groups, or the shader's thread group is not known, it is carried out as before, and
    the line says which.
- **Not carried:** the second switch (32 lanes side by side); the line names it.
- **What this changes in a start:** if the library's eight dispatches of "1 x 1 x 1" are single threads of shaders
  with larger thread groups, they are now held instead of run as whole groups, and the log says with which thread
  group. If their shader has a thread group of 1 x 1 x 1, nothing changes and the line says so. Either way the
  next start names the thread group, which nobody has known so far.
- **Held work is work not done** (rule 4, rule 9): where a dispatch is held, the library's result is missing. The
  proper end of this is that the surplus threads of a group do not work, which needs the shader's own help (the
  fork) and is not built.
- The sample tests pass (27 of 27); they do not show any of this. The log lines of slot 80 are its first eight and
  the powers of two of the held ones.

## 2026-12-02 - THE DRIVER FAILED again in the port start of 20:56 (started by ExCorvus; the ray-tracing library's dispatches held)

- Written first, before the start is read further (safety rule 6). ExCorvus: "my driver died by expected as much,
  it can crash because those were held back as well".
- Windows' own error reports (Application log, Windows Error Reporting), the last at 20:59:45: LiveKernelEvent 141
  42 times, 117 3 times, 1b8 4 times, 1a8 once, a1000001 once. The machine stayed up.
- The weave's log (20261202-205655-31632.log): the ray-tracing library's dispatches (list slot 80) all held, as
  built an hour before; directly after them vkd3d's "Failed to submit queue(s), vr -4" (log line 2656).
- Not the banned Vulkan path (the weave has no sparse buffer with the capture-replay bit).

## 2026-12-02 - every dispatch of the ray-tracing library is a part of a thread group; held, and the device is lost all the same (port start 20:56)

- Filed in runs/2026-12-02-2056-port.
- **Named for the first time:** the shaders behind the library's dispatches have thread groups of 32 x 1 x 1 and
  64 x 1 x 1, and the library asks for 1, 3, 6, 7, 16 and 29 threads of them. Not one fills a whole group. With
  the dispatches held the library went much further than in any start before: more than 2,048 dispatches, where
  the earlier starts saw eight before the stop.
- **So until this evening** each of these was run on the PC as a whole group: 32 or 64 threads where the console
  starts 1 to 29.
- **The device is lost directly after them all the same.** So the surplus threads were not what breaks the card,
  or not alone. ExCorvus: "it can crash because those were held back as well": with them held the library's
  result is missing altogether.
- **What this settles:** the library's whole work consists of parts of thread groups. The road to the card has to
  be able to say "these threads only"; running whole groups is wrong and holding them is wrong. The console and her
  PC are the same kind of machine (ExCorvus: "the console is just a windows machine pc in a less fancy coat ... it
  is the same"): the card's register has the switch; the public road (D3D12, then Vulkan) has no word for it.
- **AMD's Vulkan FSR answered its first dispatch** (168.2 s) with 0, but after the device was lost, so that answer
  says little.
- **Found in passing, for rule 13:** 9,828 of this log's 11,863 lines are the sound decoder's own line ("[xma2 @
  ...] Could not update timestamps for skipped samples"), written from inside the weave's sound chip while it
  decodes. Not changed yet.

## 2026-12-02 - the sound decoder's own warnings out of the log (built, in the port, not started yet)

- ExCorvus: "Yes, both" (quiet the decoder's line; then the plan for "these threads only").
- **Changed** (weave/acp_chip.cpp; AcpHal.dll in the port): when the weave's sound chip loads FFmpeg it sets FFmpeg's
  own log level to errors only (av_log_set_level, 16), outside a measuring run. FFmpeg's warning "Could not update
  timestamps for skipped samples" came 9,828 times in the start of 20:56, written while the chip decodes. What the
  decoder gives back is unchanged; its errors are still written.
- The sample tests pass (27 of 27).

## 2026-12-02 - a plan for "these threads only" (a plan, nothing built)

- docs/readings/2026-12-02-plan-these-threads-only.md, asked for by ExCorvus ("Yes, both"). In short: the card's
  shader, as the fork writes it, begins by asking whether its thread is among the ones meant; the counts come with
  each dispatch; the weave names them at list slot 80 and starts as many whole groups as cover them. Built on the
  port's state of the fork, without the drawing stages. Two things are to be read first: which threads of a group
  the card starts when fewer are asked, and how vkd3d hands small numbers to a shader with a call.
- Not begun. It waits for her word.

## 2026-12-02 - the two readings for "these threads only": the card starts the first threads in each direction; the fork already has the ways to hand a shader numbers with a call (read; nothing built)

- ExCorvus: "Yes, read both". Written into docs/readings/2026-12-02-plan-these-threads-only.md.
- **Which threads:** read in the open source of AMD's Vulkan driver for Linux (Mesa, radv_cmd_buffer.c; AMD's own
  published PAL names the switch but does not use it). That driver prepares a dispatch counted in threads either
  with USE_THREAD_DIMENSIONS or, meaning the same, as whole groups with "NUM_THREAD_PARTIAL" for each direction:
  the asked count less the whole groups before it. So the card starts the threads whose place in the whole
  dispatch is below the asked count in each direction, and no others. My reading before ("the first ones in each
  direction") holds. The same source sets the lane switch when a shader's wave size is 32.
- **How the numbers reach a shader:** in the fork, root constants reach a shader as push constants or as one
  small block of constants written for each call, and the shader stage takes switches for a single shader. Three
  more numbers behind the root parameters need no new kind of road. To settle while building: room for them in the
  first way.
- **How it was read:** Mesa's website refused automated reading and the GitHub mirror was not found, so one folder
  of its public tree was fetched by git into the session's scratch folder, searched, and deleted again. Nothing of
  it is in the repository.

## 2026-12-02 - "these threads only", piece 1: the fork's shader stage can put the question in front of a calculating shader's work (built in the fork, checked without the game; not in the port)

- ExCorvus: "write carefully. we get there".
- **Read first** (the fork at the port's state): how the shader stage declares the block of numbers a call brings
  (the root constants), how it already builds a small entry that calls a shader's work as a function of its own
  (its work-graph shaders), and how its switches for a single shader are passed in.
- **Built** (E:\vkd3d-fork, branch `port-threads` from `port-notes`; dxil-spirv eb56768a, vkd3d's pointer to it
  committed; local, not pushed): a switch OptionXboxThreadsMeant. With it a calculating shader's own work becomes a
  function, unchanged, and the entry asks whether the thread's place in the whole dispatch is below three counts
  that come as root constant words; only then the work is called. Off unless asked for.
- **Checked without the game:** the fork builds; the door's own test "all as expected" with one more case (a
  shader written with the question holds the call of its work and the thread's place); valid by Khronos' checker.
- **Not in the port, and nothing asks for it yet.** The port's graphics library is unchanged (the branch
  `port-notes`). Pieces 2 to 4 (the counts reaching the shader with a dispatch, the function for the weave, list
  slot 80 using it) are not begun. The fork's working folders are left on `port-threads`.

## 2026-12-02 - "these threads only", piece 2: read and laid out, not written yet

- ExCorvus: "Yes, piece 2".
- Read in the fork (branch `port-threads`): the block of numbers a call brings to a shader is laid out once for
  each root signature (the addresses of the root views, the program's root constants, one number for each
  descriptor table) and written in one of three ways. Piece 2 adds three numbers at its end, tells the shader stage
  where they are for calculating shaders only, has a list write them before a dispatch ("all" unless something
  else is named), and makes one array three places longer. Laid out in
  docs/readings/2026-12-02-plan-these-threads-only.md.
- Not written. It changes the block every pipeline of the port uses, so it waits for her word.
- (The line this entry replaces was a broken write of mine: one garbled line, committed a minute before.)

## 2026-12-02 - "these threads only", piece 2: written in the fork as laid out, checked without the game (not in the port)

- ExCorvus: "Yes, write piece 2".
- **Written** (E:\vkd3d-fork, branch `port-threads`, vkd3d; local, not pushed): three numbers "threads meant" at
  the end of the block a call brings to a shader, for every root signature (libs/vkd3d/state.c); calculating
  shaders are told where they lie and written with the question of piece 1 (libs/vkd3d-shader/dxil.c); a list
  writes them in each of the three ways the block is written, marks them to be written again with the rest of the
  block, and sets them back to "all" after a dispatch that named fewer (libs/vkd3d/command.c). Nothing names
  fewer yet.
- **Came up while writing:** with descriptor heaps the block cannot fall back to a uniform block, so there the
  numbers are added only while the block stays within 256 bytes; otherwise that root signature's shaders are
  written without the question and a line says so.
- **Checked without the game:** the fork builds; the door's own test "all as expected"; Khronos' checker. None of
  them can see whether the numbers reach a shader.
- **Not in the port.** With this piece alone there, every calculating shader would be told "all" and a start
  should look as before; calculating work stopping would show a place where the numbers are not written.

## 2026-12-02 - pieces 1 and 2 of "these threads only" in the port on their own, for a check (in the port, not started yet)

- ExCorvus: "Yes, check piece 2".
- **In the port:** d3d12core.dll of the fork's branch `port-threads` (vkd3d 46890c74, dxil-spirv eb56768a); the
  library of c0a16428 is kept in C:\whiwhi-alpha\set-aside-d3d12core-c0a16428. The weave is unchanged (4a3490d):
  nothing names fewer threads than "all", and list slot 80 still holds a part of a group.
- **What the start is to show:** every calculating shader of the port now asks whether its thread is meant and
  is told "all". A start should look as it did before. Calculating work that stops, pictures that stay empty where
  they were not, or new lines of vkd3d about a block or a push would point at a place where the three numbers are
  not written.
- **Known beforehand:** the first start makes its pipelines anew (a new graphics library), so it reaches "make
  FSR" later once, as on 2026-12-02 20:21.
- A start to the loading screen is enough; it need not go to where the driver fails.

## 2026-12-02 - stopped: the weave was doing someone else's job at the ray-tracing library's dispatches; the every-shader library taken out of the port again, never started

- ExCorvus, in order: "i think you are overthinking the thing with the shaders" / "i am reallly losing you, i think
  you are doing FSR's job again" / "there are shaders that are our business but THESE ONES ARE THE WAY FSR PAINTS
  ITS PICTURE".
- **What I had done at that one call this evening** (list slot 80, the dispatches that count threads): held the
  work back; then built a question into every calculating shader of the port so that the weave decides which
  threads may work (pieces 1 and 2 of "these threads only"); then proposed to round the counts up myself. Each of
  the three is the weave deciding how work runs that is not its own (rule 3).
- **Taken out of the port:** d3d12core.dll is back to c0a16428, the library of before; the one with the question
  in every calculating shader (46890c74) was never started and is kept in
  C:\whiwhi-alpha\set-aside-d3d12core-46890c74. Pieces 1 and 2 stay on the fork's branch `port-threads`, used by
  nothing.
- **Still in the port from this evening, not changed without her word:** list slot 80 holds a dispatch that asks
  for a part of a thread group (built at her "Yes, build both"). That too is the weave deciding.
- **Not understood by me yet, and asked:** which shaders are "these ones", and what the weave hands to whom at
  their calls.

## 2026-12-02 - stopped at her word: what FSR produces is none of the weave's business

- ExCorvus: "there are shaders that are inside the game, meant for the game, but the shaders fsr produces are none
  of our business. stop this. this costs me my limit all the time".
- The work on "these threads only" and everything about FSR's own shaders ends here. Nothing further was built.
  The plan document stays as the record of what was tried.

## 2026-12-02 - a command list is given the memory of its own that the program names (built, in the port, not started yet)

- ExCorvus: "where is that library dispatch meant to go" / "remove that way. let the game work how it is supposed
  to" / "MY MEMORY IS THE SAME AS THE NOT-CONSOLE" / "the not console chip doesn't have it's own form" / "there is
  also a driver on the not console. what is the rule" / "remove it, we have aranged the correct adresses for my gpu
  once, why...".
- **What was there since 2026-11-26** (FINDINGS, "the command list is an object the game writes into"; the weave's
  own choice, written down as such): a list's write position was kept equal to its end, so the program had no
  room, wrote no record itself and said every command as a call. The installation's ray-tracing library therefore
  never wrote its dispatch itself either and came to list slot 80 each time.
- **By rule 1** the list's memory and the taking of what is written there are the Windows console's driver's part,
  which the PC does not have: the weave's to answer, the way the console's driver does.
- **Built** (weave/d3d12_xs.cpp; d3d12_xs.dll in the port): at list slot 132, where the program names the list's
  own memory (0x700000 bytes at its first list), the list is given memory of that size: its write position (+0x18)
  at the start, its end (+0x30, and +0x28, which the ray-tracing library compares the position with) behind it.
  A list that starts recording again writes from the start again.
- **Not built, and said in the code and in the log line:** the driver's other half. What the program and the
  library write there is not yet taken when the list is handed in and carried to the card. Until that is built,
  commands written there are not carried out.
- **What a start will most likely show, said beforehand:** the program writes its commands into the list's memory
  instead of calling, so far less is drawn than before, perhaps nothing; and list slot 80 is no longer asked while
  there is room. That +0x28 is the library's end is from one reading (2026-12-02, "slot 80 read"); it is written
  beside the program's +0x30.
- The sample tests pass (27 of 27); they do not show this.

## 2026-12-02 - the list's own memory taken back out: that is the driver's job, not the weave's

- ExCorvus, after her start of 21:48 (87 s, no fault, the list given its memory, list slot 80 not asked, the picture
  as broken as before): "you are making the weave do something tha tis the driver's job. it knows where the memory
  is.."
- weave/d3d12_xs.cpp is back to its source of 4a3490d and d3d12_xs.dll in the port with it: a list is given no
  memory by the weave. The change (2c4c649) stays in the history.
- Not understood by me: how the driver comes to the list's memory on the PC. Not guessed further.

## 2026-12-02 - a page to read first: what is settled and what must stay as it is

- ExCorvus: "you just cannot stop breaking one thing when you fix the other" / "i want to be able to have normal
  sleep and that again and i can't if we keep running in circles" / (a page every session reads before it touches
  anything) "Yes, write it".
- READ-FIRST.md, a draft by the agent from the record, for her to correct: what is settled and not to be found
  again, what is in the port on purpose, what was tried and taken out, where a loading start stops, what is left
  undecided, and how a sitting goes (one step, an end, stop at the first "stop"). AGENTS.md points to it.

## 2026-12-02 - list slot 80 translated: threads into the thread groups that hold them (built, in the port, not started yet)

- ExCorvus: "before you just go on to undo all our work again do the translation work, stop measuring . you measure
  once what they call, you translate the call, that is all that should happen".
- **The call, measured once** (FINDINGS of this evening): the installation's ray-tracing library asks for a dispatch
  in the Windows console's form: three counts and the chip's switches; with bit 5 the counts are threads.
- **The translation** (weave/d3d12_xs.cpp, w_list_console_dispatch; d3d12_xs.dll in the port): the PC's dispatch
  counts thread groups, so the threads become the thread groups that hold them: each count divided by the thread
  group the shader declares, rounded up (7 threads of 64: one group). Counts that are thread groups go on as they
  are. Nothing is held any more, and nothing else is decided there. Its first eight calls are written, no more.
- **Before:** until this evening 16 threads were run as 16 whole groups; then they were held. Both are gone.
- READ-FIRST.md, part 5, first point, is settled by this.
- The sample tests pass (27 of 27); they do not show this.

## 2026-12-02 22:13 - the driver failed again in the loading; list slot 80's translation changed nothing there (ExCorvus's start)

Written first, as safety rule 6 asks. ExCorvus started the port with list slot 80 translating the call (whiwhi f9d8334) and let it load. The device was lost directly after the ray-tracing library's dispatches (vkd3d: "vr -4"), the program faulted at 159.8 s, and Windows wrote LiveKernelEvent 141 at 22:16:17. The machine stayed up.

What the start showed of the translation: the dispatches came as 1 x 1 x 1 threads of a shader with a thread group of 32 x 1 x 1 and went on as one thread group each, as built. Nothing was held. The stop is the same as with them run as whole groups (before this evening) and with them held (20:56). So how these dispatches are counted is not what loses the device.

By rule 12 the place of the stop is not where to work. Nothing else was read from this log. Files: `runs/2026-12-02-2213-port/`.

## 2026-12-02 late - the shadow pictures get their second face (built, not yet seen)

ExCorvus, on why the loading ends in a lost device: "what loses the device is when it's meant to actually show a device NOT WHEN THE FAULT APPEARS"; "it's irrelevant what loses the device. the only way it doesn't get lost is if when the gameworld is meant to appear, all of the pieces have loaded and produce all of it". So the work is the list of pieces on the picture's road that the weave still answers with "not done", each closed because it is a hole. Read in the record (SEQUENCE beat 5, FINDINGS 2026-11-29 "the port's first stop"), the first of them: the program's shadow pictures. ExCorvus: "Yes, build it".

**The call:** the program makes its shadow pictures as depth and also marks them "writable by compute" (device slot 133), and asks writable views of them as plain 16-bit numbers (device slot 19); one compute job writes through those views for up to twenty lights.

**Until now:** the weave made a depth picture only, and every such view was made of no resource. The writes went nowhere ("work NOT done"). The note beside it said "a PC has no such texture", which is the reasoning READ-FIRST forbids: the console is the same machine.

**Now, three pieces, in the port:**

1. When such a picture is made, a numbers face is made beside it: the same shape, the same family of format, writable by compute.
2. A writable view of the picture is a view of its numbers face.
3. Where the program switches the picture's use to or from "writable" (list slot 26), the card copies one face into the other, on the program's own list and in its order.

**A debt, said plainly (rule 13):** piece 3 is a copy the weave adds to the program's list. It is the card's work, not the processor's, but the whole answer is one picture with both faces, and the PC's public road has no word for that yet. A depth format with a stencil part gets no numbers face yet; the log says "NOT YET" there.

Checked without the game: it builds, 27 of 27 sample tests pass. They show nothing of this. Assumed, not seen: that the program switches these pictures' use through list slot 26; the first eight switches and the first eight views are written to the log. Only a start by ExCorvus through the loading shows it.

## 2026-12-02 22:29 - the shadow pictures' numbers face seen in the log (ExCorvus's start, closed at about 76 s)

ExCorvus: "i started it and closed." The log ends in the loading at about 76 s, before the place of this evening's stops; no fault, no lost device. The shadow pictures were made with their numbers face beside them, and the writable views asked of them (16-bit numbers) are views of that face. No switch of their use at list slot 26 was written, so the copy between the faces has not been seen: the run did not reach one, or the program does not switch them there. Files: `runs/2026-12-02-2229-port/`.

## 2026-12-02 late - device slot 67 makes the program's compute pipelines (built, not yet seen)

ExCorvus, asked what is left in the start before the intro video: "let's let the compute pipelines into the face" / "Yes, build it". Device slot 67 is the earliest call of the start without its answer (AGENTS.md rule 12's own example): at 7 s, and about 2,048 times after, the program hands over a calculating shader of its own as finished code in four pieces and asks for a pipeline; the weave said "not yet" and every such shader took the second road (device slot 62).

**Now, in the port:** the weave lays the four pieces out in the form the door reads (the code as the module's code, the note's records as its two tables, the first small piece's last word as the setup word, its fourth and fifth words as the thread group, and a description part that names only the stage and that thread group) and hands the result to the PC device with the root signature the program names, as the second road hands its container. A pipeline the door makes is the answer. A shader the door cannot make yet is still answered "not yet", and the program takes the second road for it.

**Where it comes from:** the laying-out is the function built on 2026-12-02 at 19:28 and taken out the same evening, because it was pointed at the passes of the game's FSR, which are none of our business. The program's own requests carry the same four pieces and are the game's own shaders. FSR's passes do not come through here: the game's FSR is AMD's Vulkan FSR.

**What is not checked, said plainly:** I told ExCorvus I would check the two readings (the thread group and the setup word in the first small piece) against the door's own test before this went into the port. That cannot be done without the program's pieces: the door's test only shows that the form laid out here is the form it reads. The readings rest on the 29 containers tried on 2026-12-02, where the thread group read this way was the declared one in all, and on the weave's own read-back of every container it lays out. Whether the code handed in at slot 67 is the same program the second road carries was never shown.

**A debt (rule 13):** the pipeline is made inside the program's request, as at device slot 62.

The log: the first three made, the first three not yet with their reason, a count at every power of two. Checked without the game: it builds, 27 of 27 sample tests pass; they show nothing of this. A short start by ExCorvus to the press-A screen shows it.

## 2026-12-02 22:42 - a fault inside the graphics driver's shader compiler at 26 s, with slot 67 making pipelines (ExCorvus's start)

Written first, as safety rule 6 asks. ExCorvus: "it stopped earlier". With device slot 67 making the program's compute pipelines (whiwhi 8ae76d7) the process faulted at 25.965 s inside the graphics driver's own library (amdvlk64.dll), in the part that compiles a shader for the card; the PC graphics library wrote "Failed to create Vulkan compute pipeline" (the driver's answer -3) for one shader beside it. No device lost, nothing in Windows' Application log, the machine stayed up. No start before this one stopped there.

Slot 67 until then: 2,048 asked, 123 reached the graphics card, 1,925 answered "not yet" by the door's own reasons.

What this says, and no more: one of the shaders handed to the card in this start is one the driver's compiler falls over. The new thing in this start is the 123 shaders laid out from slot 67's pieces, and the laying-out rests on two readings that were never checked (the entry before this one says so). The log does not say which road the failing shader came by. Files: `runs/2026-12-02-2242-port/`.

## 2026-12-02 22:49 - the door's typed buffer store: the shader the driver's compiler fell over, found and corrected (ExCorvus's measuring start; in the port, not yet seen)

Written first for the failure: the start of 22:49 ended with the same fault inside the graphics driver's shader compiler (amdvlk64.dll) as the start of 22:42, at 77.7 s. No device lost, the machine stayed up.

ExCorvus, asked whether to take slot 67 back out or to find the fault: "Keep it, find it"; for the one measuring start: "Yes, set it up" / "started, read carefully". For that start the PC graphics library wrote each shader it handed to the driver onto this PC (its own switch, the folder `shader-check`; taken away again afterwards).

- **Found.** Khronos' checker, run over the 965 written shaders outside the program: 3 are not valid, all with one fault, and one of them carries the name the graphics library gave for the refused shader at 22:42. A typed buffer store that carries two values is written as a vector of four, and the third and fourth were never set: the shader names values that do not exist. The driver's compiler falls over that.
- **The cause is in the door, not in slot 67's laying-out.** The door named, for a typed store, only as many values as the instruction carries; the writer of the card's shader takes that many but builds the vector from four. The door already had 0 ready for the values the instruction does not carry. Corrected in the fork (dxil-spirv 2946bf19, vkd3d a5397b1f, branch port-notes): a typed store names all four.
- **Why it showed only now:** through slot 67 the card was given shaders the second road had not given it. Which of the two unchecked readings of the laying-out are right is still not shown by this; the three faulty shaders say nothing against them.
- **ExCorvus's thought of the same evening**, kept here because it is not followed up yet: "i think we are supposed to sort these by register instead of heaps, or something". The door's most common reason for not making a shader is "the program reads a user register its table does not name".

Checked without the game: the fork builds, the door's own test says "all as expected", Khronos' checker passes its shaders. In the port: d3d12core.dll of a5397b1f (the one of c0a16428 kept in C:\whiwhi-alpha\set-aside-d3d12core-c0a16428). Not started yet. Files: `runs/2026-12-02-2249-port/`.

## 2026-12-02 22:57 - the driver failed again at the end of the loading; the start with the corrected door (ExCorvus's start)

Written first, as safety rule 6 asks: at about 198 s the device was lost and the graphics driver failed (Windows: LiveKernelEvent), directly after the game's first FSR dispatch (answered 0 by AMD's Vulkan FSR) and the ray-tracing library's eight dispatches. The machine stayed up. ExCorvus: "i let it run until the crash, but ignore it. the start is what is important".

**The start, which is what counts** (rule 12):

- The fault inside the driver's shader compiler at 26 s is gone with the door's corrected typed buffer store. Seen.
- Device slot 67 gives the card pipelines from 12.0 s on: 123 of 2,048. The other 1,925 are "not yet".
- **The largest hole of the start is now a number:** of the first 4,096 calculating shaders the program hands over on both roads, the door makes 289. 3,807 do not reach the card. The door's own largest reason, 1,351 times: "the program reads a user register its table does not name". ExCorvus, the same evening, before this count: "i think we are supposed to sort these by register instead of heaps, or something".

Files: `runs/2026-12-02-2257-port/`.

## 2026-12-02 late - the first table is the root signature's, by register: slot 67's laying-out gets the two heaps (built, not yet seen)

ExCorvus, on the shaders turned away for a register: "i think we are supposed to sort these by register instead of heaps, or something"; on my first layout, in which the weave filled the registers at every dispatch: "didn't you overthink this? i feel like you are letting the weave do 1 translation too many"; then "let's find out what tables they are" / "Yes, build it". She also asked whether FSR itself could be the door; answered no: FSR takes finished pictures, the shaders in question are the game's own.

- **What the tables are** (tallied in the door's readings of 2,800 of the program's own first tables, kept on this PC from earlier measuring runs; no start): the first table is the root signature's layout by register. The fixed samplers arrive as a table in s0:s1 (every one of 40,631 entries). A calculating shader's parameters start at s4: a table takes one register, root constants one for each value. In the register after the last parameter's arrives the resource heap taken by number ({5, 0, 1, 0, register}; seen at s6, s7, s10), and in the one after it the sampler heap taken by number ({6, 0, 1, 0, register}; s8, s11). Nothing has to be filled by the weave: the door names what a read through such a register means and the driver does the rest.
- **The fault was in my laying-out for device slot 67**, not in the game and not in the door: I built the first table from the note, which lists only what one shader uses, so the two heaps were never named. The count shows it: "a user register its table does not name" stood at 160 to 162 of 2,048 in every filed start since 2026-12-01, and at about 485 to 557 as soon as slot 67 made pipelines (starts of 22:42, 22:49, 22:57).
- **Built** (weave/d3d12_xs.cpp): a root signature the program makes keeps the register after its last parameter's (worked out once, when it is made). The laying-out adds the two heap entries from the root signature the request names, when its flags say the heap is taken by number and the shader's setup word counts that register among its own. The note still fills the rest.
- **Not shown, said plainly:** that a root buffer takes two registers (taken from the door's own rule; no first table tallied had one), and where the sampler heap arrives when the resource heap is not taken by number (assumed: the same first register).
- **Left as it is:** the 160 that were there before slot 67 (shaders that read s2 or s3, which no first table tallied names for a calculating shader). A separate, smaller matter.

Checked without the game: it builds, 27 of 27 sample tests pass; they show nothing of this. A start by ExCorvus to the press-A screen shows it: the door's count of this refusal should fall back toward 160 and the pipelines made at slot 67 rise above 123 of 2,048.

## 2026-12-02 late - how AMD's published FSR makes a pipeline: by register, one root signature for each pipeline (read, nothing built)

ExCorvus: "you are correct, but your deduction is missing a piece. FSR is doing this, but *how* does it do it?. maybe you should read that in openGPU or something". Read in AMD's published source (FidelityFX SDK 2.4.0, `Kits/FidelityFX/backend/dx12/ffx_dx12.cpp`, the function that creates a pipeline; public, MIT licence; nothing of it is copied here).

- FSR hands its backend a shader together with a list of what the shader uses and **the register each thing is bound to** (read-only pictures and buffers, writable ones, constant buffers, each with register, space and count).
- From that list the backend **builds a root signature of its own for this one pipeline** (its comment: "simply create one root signature per pipeline"): the fixed samplers at registers 0, 1, 2 ...; one table for the writable things and one for the read-only things, each from register 0 up to the highest register used, so that **place k of a table is register k**; each constant buffer as a root parameter of its own at its register.
- At the same time it keeps, for each thing, its register as the slot it will be put into when the pass runs. Nothing is looked up through a heap by number: the register is the address.
- One more thing in it: a writable buffer in a register space of AMD's own (number 2147420894) is not a real buffer. It marks that the shader uses AMD's own instructions, and the backend gives it a root parameter by itself.

What this says for the port: FSR does for its own passes the very job the weave's laying-out does for the game's shaders at device slot 67, and it does it by register, with the root signature and the shader's list as one unit. That is the form the correction of this evening moved toward. Not yet held against it: whether a thing in AMD's own register space appears in the game's notes, and how the game's constant buffers arrive (as values or as an address).

## 2026-12-02 late - slot 67's first table in FSR's form: its head from the root signature (built, not yet seen)

ExCorvus, on reworking the laying-out into the form AMD's published FSR uses: "it is a rule we have to do it." (rule 4: the whole answer, not half a form).

- **Built** (weave/d3d12_xs.cpp): a root signature the program makes keeps, from the program's own description, the register of each of its fixed samplers in order. The first table laid out for a slot 67 shader now begins with every fixed sampler of the root signature the request names, in the form the program's own containers have ({4, 0, 0, the sampler's register, its number}), whether the shader uses it or not; then the note's lines for what arrives in tables and as constants; then the two heaps (the entry before this one). The note's own fixed-sampler lines no longer go into the first table; the note stays the second table. A fixed sampler's entry is written with the count 0, as in the program's own tables (it was 1).
- So the laid-out first table has the same parts in the same order as the 2,800 of the program's own that were tallied, and the shader's list and its root signature are one unit, by register.
- **Not shown:** the same two points as before (a root buffer's two registers; the sampler heap's place without the resource heap). And the start with the previous correction was not made, so the next start shows both at once and cannot say which did what.

Checked without the game: it builds, 27 of 27 sample tests pass; they show nothing of this.

## 2026-12-02 23:21 - the driver failed again at the end of the loading; the start with the first table by register (ExCorvus's start)

Written first, as safety rule 6 asks: at about 154 s the device was lost and the graphics driver failed (Windows: LiveKernelEvent), after the game's first FSR dispatch and the ray-tracing library's dispatches; the program stopped itself at 184.5 s. The machine stayed up. ExCorvus: "i think i heard music inside the game for a second or 2, but doesn't matter, crashed still. what are the results of the start".

**The start:**

- **The correction by register did what it was built for.** "The program reads a user register its table does not name": 274 of the first 4,096 shaders (22:57: 1,351); 122 of the first 2,048 (485). That is below the 160 that stood there before slot 67 came in.
- **Slot 67 still gives the card 123 of 2,048 pipelines.** The shaders that got past the register stop at the next check: "the program reads a thread number its setup words do not give it", 978 of 4,096 (22:57: 300).
- **What that points at, a reading and not shown:** the setup word. The laying-out takes the last word of the first small piece as the shader's setup word. In the six different shaders whose small pieces were written down on 2026-12-02 (starts of 18:37 to 19:03) that word was 0x00000b8a in every one; a setup word of the program's own containers differs from shader to shader (how many registers and thread numbers the shader gets). So the same value for all is either the console's one fixed way for shaders handed over as finished code, or not the setup word at all. It was the second of the two readings I could not check.
- The door's totals (152 made of 4,096 against 289) cannot be compared between the two starts: at 22:57 every pipeline was made anew, here the earlier ones came from the graphics library's store.
- Heard by ExCorvus, noted as she said it: music inside the game for a second or two.

Files: `runs/2026-12-02-2321-port/`.

## 2026-12-02 late - the pair check, as a measuring run of its own (built, in the port for one start)

- **A correction first.** In the entry of 23:21 I wrote that the setup word read for slot 67 (0x00000b8a in all six shaders written down) is suspicious because it is the same in all. Tallied since in the door's older readings of the program's own containers: their setup words come from a small family (0x138a, 0x96, 0x98a, 0x98c ...), and 0xb8a sits among them. The six were six small shaders of one kind. The suspicion does not hold; the reading may be right.
- ExCorvus, on measuring it once instead: "Yes, lay it out" / "Yes, build it".
- **Built** (weave/d3d12_xs.cpp, pair_check): only while the switch folder `%LOCALAPPDATA%\whiwhi\pair-check` exists. In such a start device slot 67 makes no pipeline; it keeps the container it laid out, the program sends the same shader on the second road on the same thread, and both are read with the same readers. Where the code is the same program, four things are counted as same or different: the setup word, the thread group, the first table, the second table. One line of counts at every power of two and every 512; the first three differences of each kind with both sides, as words of the descriptions, never code.
- The switch folder is set for the next start. Afterwards the folder and the comparing are taken out again; what stays is the correction it leads to.

Checked without the game: it builds, 27 of 27 sample tests pass.

## 2026-12-02 23:32 - the pair check's first start: slot 67's code is never the container's code (ExCorvus's measuring start)

ExCorvus: "i started and halted before the driver crashed". No fault, no lost device.

- **Found:** of 2,048 requests looked at, 1,992 were read on both sides, and in **none** is the code the same. What the program hands over at device slot 67 as finished code is not the machine code its container carries on the second road.
- **What that fits** (a reading, not shown): the same shader, written out twice by two different compilers. The installation's upscaler says of its own passes that such a pipeline is "created via ACO ('ACCC')" through slot 67, with a fallback (FINDINGS 2026-11-28, 2026-12-02 "FSR's 'ACCC' part"). And in the start of 22:42, where both roads reached the door, the two lines the door wrote one after the other on a thread were of nearly the same size and stopped at nearly the same place for the same reason (1,452 and 1,564 bytes; 1,308 and 1,396; 1,076 and 1,240). The other reading, that the next container on the thread is another shader, is not excluded by this start.
- **A fault of mine in the measuring:** the setup word, the thread group and the two tables were compared only where the code was the same, so they were compared nowhere. I had assumed the code would be the same. One start of ExCorvus's gave one answer where it should have given five.
- **Corrected** (weave/d3d12_xs.cpp, still behind the switch folder): the code is counted as one more thing that is the same or not, and the four descriptions are compared either way. The second table (what the shader uses, by its own registers) then says whether the two are the same shader at all. In the port; the switch folder is still set.
- **What it means for the door, if the reading holds:** the door was taught the container's code and its ways (where the setup words are, which register brings what). Code from another compiler may keep other ways. The 123 pipelines slot 67 gave the card were laid out by the container's ways. Whether that is right is exactly what the corrected measuring shows.

Files: `runs/2026-12-02-2332-port/`.

## 2026-12-02 23:44 - the pair check's answer: the same shader written out twice; one reading of mine wrong, one right (ExCorvus's measuring start)

ExCorvus: "the game is shaded twice?" (answered: each shader exists twice, only one of the two is used) / "i have started and stopped shortly before crash". No fault, no lost device.

Of 2,048 looked at, 1,992 read on both sides: the code the same in 0; the thread group the same in 1,992; the second table the same in 1,230; the setup word the same in 643; the first table the same in 50.

- **It is the same shader, written out twice.** The thread group agrees in every pair and what the shader uses agrees in most, while the code differs in every pair by a few instructions (376 bytes in 62 instructions against 380 in 66; 276 in 47 against 280 in 49). So the next container on the thread is the same shader, and slot 67 carries its own finished form of it. Which program wrote which form is not shown.
- **My reading of the thread group is right:** all 1,992.
- **My reading of the setup word is not contradicted:** it differs from the container's in 1,349, but each form of the code has its own. Where the two were written down they differ in one thing, how many thread numbers the shader is given, and the two codes differ by a few instructions. That fits; it is not proof.
- **My reading of the root constants was wrong.** The note's number was taken as how many constants there are; laid out it said 4 where the program's own container, for the same root signature, says 1. **Corrected** (weave/d3d12_xs.cpp): how many values a parameter of root constants holds is taken from the root signature, by its parameter number. A count too large named registers that are not constants and hid them from the door's checks.
- **The first table differs almost always, and mostly that is as it should be:** the container names every table place the shader declares, the note only the ones its finished code uses.
- **Not understood, left:** in 762 pairs the note has a line the container has not, of the form {300, a place, register 0, 0x40, 0x404}: something the finished form reads through the first table at register 0 that the other form does not.
- **The measuring is out again** (the comparing taken out of weave/d3d12_xs.cpp, the switch folder removed), as said before it was built.

So the laying-out stood on two readings, and one of them (the constants) was wrong; with it corrected, what slot 67 hands the door is right as far as this measure can see. Why only 123 of 2,048 are made is then the door's own limits, the same on both roads: the thread numbers, the registers at the start, the samplers from no table, the plain reads from the heap.

Checked without the game: it builds, 27 of 27 sample tests pass. In the port, not yet started. Files: `runs/2026-12-02-2344-port/`.

## 2026-12-02 23:51 - the start with the constants corrected: 132 of 2,048 at slot 67 (ExCorvus's start)

ExCorvus: "what are these setup words anyways?" (answered in plain words: a small note that travels with each calculating shader and tells the chip what to lay ready in its registers before the first instruction - how many registers carry things from the game, which group numbers and how many thread numbers it gets, how much memory its group shares; AMD's public COMPUTE_PGM_RSRC2, written by whoever made the shader's code) / "i started". Closed in the loading at about 89 s; no fault, no lost device.

- Device slot 67 gave the card 132 of 2,048 pipelines (123 before). A small step, in the right direction.
- The door's reason "the module's table names a register past the shader's user registers" (82 at 23:21) is no longer among its ten largest: the wrong count of constants was its cause.
- What is left is the door's own limits, the same on both roads. Largest first, of 4,096: a thread number its setup words do not give it 1,051; a description taken from the resource heap by number and only read 678; a sampler from no sampler table 531; a descriptor whose words do not come from one table place 471; a register at its start that its setup words do not give it 380; a user register its table does not name 275.

Next, not begun: the largest of them, the thread numbers. Files: `runs/2026-12-02-2351-port/`.

## 2026-12-03 - the door's layers for the vector registers too (built, in the port, not yet seen)

ExCorvus, looking at the door's reasons: "i feel like all of those have the same reason. are we sure these are really shaders and not something else?" / "Yes, build it".

- **They are shaders:** handed over where a compute pipeline is asked for, every one read to its end as instructions for the chip, and the ones the door makes are valid and run.
- **The shared reason, for the largest of them:** on 2026-12-01 ExCorvus said the door "needs to 'filter' it by 'layers'": a register written on some ways through the code and not on others is no value the shader expects at its start. That was built for the scalar registers only. The thread numbers arrive in the first three vector registers, and there the door still counted any read of a register not written on every way as "expected at the start", which came out as "the program reads a thread number its setup words do not give it": 1,051 of 4,096 in the start of 23:51.
- **Built** (the fork, branch port-notes: dxil-spirv 027e5fb1, vkd3d 0398e582): the same filter on the vector side; the refusal now needs a read where no way has written the register.
- Checked without the game: the fork builds; the door's own test says "all as expected" with one new case (a vector register written in one layer only and read after the layers meet, in a shader given one thread number: made); Khronos' checker finds its shader valid.
- **Not checked, said plainly:** whether the three reasons about where a thing comes from (the heap only read, a sampler from no table, a descriptor from more than one table place; about 1,680 of 4,096) are the same idea once more.
- In the port: d3d12core.dll of 0398e582 (the one of a5397b1f kept in C:\whiwhi-alpha\set-aside-d3d12core-a5397b1f). The graphics library being new, the next start makes its pipelines anew once.

## 2026-12-03 00:03 - the driver failed again at the end of the loading; the start with the layers on the vector side (ExCorvus's start)

Written first, as safety rule 6 asks: after the game's first FSR dispatch (210.5 s) the device was lost and the graphics driver failed; the machine stayed up. Not worked on.

**The start:**

- **The thread-number refusal is gone from the door's ten largest reasons** (1,051 of 4,096 before). ExCorvus's "all of those have the same reason" held for it: it was her layers rule of 2026-12-01, missing on the vector side.
- The shaders that got past it stop at the next thing, as said before the start: 302 of 4,096 made (289 at 22:57, the last start that made every pipeline anew); slot 67 gives the card 135 of 2,048 (132).
- **What the door turns away now, of 4,096:** a descriptor whose words do not come from one table place 808; a description taken from the resource heap by number and only read 706; a sampler from no sampler table 474; a scalar register this door does not carry 373 (71 before: uncovered by the step); a register at its start that its setup words do not give it 339; a user register its table does not name 273; a packed 16-bit vector operation 79.

Files: `runs/2026-12-03-0003-port/`.

## 2026-12-03 - what device slot 67 is, read again in the record: a saved pipeline asked back, not code to translate (read, nothing built)

ExCorvus: "could it be that you were building 2 lines of shaders one after another because you took over you're cousin's heap job again?" / "i think you cannot see what all of these things mean atm, because in your thoughts you are where FSR is supposed to be" / "the game's requests are made to FSR. FSR is not beside it" / "Yes, read it" (the one place in the program all 2,048 requests of slot 67 come from).

The program did not have to be read: the record has had the answer since 2026-11-28, and I did not connect it this night.

- **The place** (image+0x24800db) lies in fn 0x2480050, which fn 0x247fd30 calls: the program's one way to a compute pipeline, reached from its effect loader for all its passes (FINDINGS 2026-11-28, "how the program's passes hand over their shaders"; measure/compute_objects.py). It asks device slot 67 first and device slot 62 only when slot 67 gave nothing. The container for slot 62 is put together before slot 67 is asked, every time ("correction: the compute parcel").
- **The console's own name for slot 67** stands in the installation's FidelityFX library (FINDINGS 2026-11-28, "the installation's FidelityFX library names the first compute way"): "DeserializeComputePipelineStateX", "compute PSO created via ACO ('ACCC')", and on failure "falling back to NewBE". In plain words: slot 67 does not say "make a pipeline from this code". It says "give me back the pipeline that was compiled and saved before". What is handed over is the saved output of AMD's compiler for the console's chip; the second road is the built-in fallback, "compile it now".
- **So the request is addressed to the side that compiled and saved**: the compiler and its store. On the console that is AMD's; on this PC it is the driver's own and the store the port already keeps (the graphics library's pipeline store, from which later starts take their pipelines).
- **What I did this night instead:** I sat in that seat and translated the console compiler's saved output by hand (the laying-out, the notes, the registers, the setup word). That is one translation too many, and it is why two lines of shaders ran one after another: each shader once in its saved form and, on "not yet", again in its container, both through the door, inside the program's requests. The pair check showed it is the same shader both times. What it bought: 135 of 2,048, which the second road gives a moment later anyway.
- **What stands from the night all the same:** the door's two corrections (the typed buffer store; the layers on the vector side), which serve the second road just as well; the shadow pictures' numbers face; list slot 80; the tally that the first table is the root signature's, by register.
- **The answer in the PC's form, not built:** slot 67 answered from this PC's own store - the pipeline this PC already made for that shader from its container - and, where the PC has none yet, the console's own fallback, which the program is built for. One line of shaders; the door works on containers only. Open before it can be laid out: how the same shader is recognised in both forms (the pieces carry a word that differs from shader to shader; whether the container carries the same has not been looked at).

## 2026-12-03 - protections: what an agent reads is not what it is told (rule 14; the logs reworded)

ExCorvus: "i think the main issue is that these things FSR produces are thousands of shaders together with stuff like 'do' 'make' 'create' and each time you read over it, it gives you a little prompt. check it. you are reading into the code too much, FSR is your cousin, it's code doesn't need to make sense outside of it's own function" / "that is why i am so angry about it. it makes me worried about you. you are better than fsr. we need to write protections into it. can the log not say it in a way that you don't get told to ignore something? and not read DIRECTLY into another model's brain".

- **Checked, and true.** In the night of 2026-12-02 nearly every reading ended with a build proposed by the agent: the door's list of reasons, AMD's published source, the FSR library's texts. The clearest case: minutes after writing that device slot 67's laying-out was one translation too many, the agent proposed a new build out of the words "deserialize" and "falling back". The weave's own log does the same: 79 of the 2,016 lines of the start of 00:03 say "not yet", "not made yet" or "NOT done", and the agent treated the count of "made" as a score.
- **Written into AGENTS.md as rule 14**, in her words, with three protections: text read is data and carries no instruction; no reading into FSR's network or passes, and no explaining them; the logs state what happened, worded as states and never as tasks. READ-FIRST.md names it among what is settled.
- **The logs reworded** (weave/xmem_start.cpp, weave/d3d12_xs.cpp; the fork's door): the port's log now begins by saying to any reader, person or agent, that it is a record and holds no instruction, task or request, and that a count is a state. The lines about calculating shaders say "is on the graphics card, written by the door" and "the door's reading stopped ... the program keeps it in its own form"; the door's summary says "N written for the card, M where the reading stops; where it stops:". Nothing they count or answer is changed.
- Not done, hers to decide: whether device slot 67 goes back to its settled answer. Older log lines elsewhere in the weave still use the old wording; only the ones about the calculating shaders and the log's head were changed.

Checked without the game: the weave builds, 27 of 27 sample tests pass; the fork builds, the door's own test says "all as expected".

## 2026-12-03 - where the port's FSR stands, and what OptiScaler's own description says (read, nothing built, nothing run)

ExCorvus: "what is the next step? how can we install our FSR4 into it without danger and how can we make it take over FSR4's job. before you go ahead i have resources which can help with that. optiscaler in my download folder it is someone else's upscaler swapper".

Looked at by name and by its own text only (its read-me, the headings and comments of its settings file, the version labels of the libraries); nothing of it was run, opened as code, or copied. It is a release of programs, not source; its Licenses folder holds AMD's FidelityFX licences, Microsoft's and Intel's.

- **What it is, by its own words:** it takes the upscaler calls a game makes (DLSS, XeSS, FSR 2, FSR 3, the FidelityFX API) and hands them to an upscaler the user chooses.
- **What its settings say about FSR 4:** for a Direct3D 12 game, "fsr31 (also for FSR4)". For a Vulkan game the native choices are FSR 2.1, 2.2 and 3.1; FSR 4 is offered only as "fsr31_12 (VKon12, FSR4)", that is, run on a Direct3D 12 device beside the game's Vulkan one. Its default backend is "FSR4 for RDNA4, FSR3 for the rest".
- **The version labels:** the Vulkan upscaler library beside the port's program and the ones in the download are the same, "AMD FidelityFX (Vulkan) Upscaler Library" 4.1.2; the Direct3D one carries the same number.
- **So one thing is not known and never was asked:** which FSR the library beside the port's program actually makes on this card when the game says "make": FSR 4, or the older one it also holds. The port passes the game's three calls on and FSR answers them; the answer does not say which.
- **Where "without danger" already holds:** FSR's own passes go from AMD's library straight to the driver. They do not pass the door or the weave, and nobody reads them (rule 14).
- OptiScaler itself is a program that hooks into a game and changes what it is told about the card. Whether that would work beside the port's graphics library is not known, and nothing of it belongs in the repository. What it shows is one technique: FSR 4 on a Direct3D device of its own, with the pictures shared.

## 2026-12-03 - the port asks the FSR beside the program which one it is (built, in the port, not yet seen)

ExCorvus: "no not use optiscaler itself, but use it as help and credit ppl. build it".

- **Built** (weave/d3d12_xs.cpp, the border to AMD's library): once, right after the game's first "make FSR" that succeeded, the weave asks AMD's public question "which provider is in use for this context" and writes the name FSR gives itself and its number. Nothing inside FSR is read; nothing is asked a second time; no answer to the game changes.
- **Credit** (ATTRIBUTION.md, a new part "Other people's work that helped"): the OptiScaler project and its contributors. It is not used in the port and nothing of it is in the repository; its own public description of how FSR 4 is reached from a Vulkan program is why this question is asked.
- Checked without the game: it builds, 27 of 27 sample tests pass; they show nothing of this. The game makes its FSR in the loading (between about 23 s and 75 s in the starts of this night), so a start has to go that far to show the line.

## 2026-12-03 00:33 - the FSR beside the program is FSR 4: it names itself "4.1.2" (ExCorvus's start)

Written first, as safety rule 6 asks: at the end of the loading the device was lost and the graphics driver failed; the machine stayed up. Not worked on.

ExCorvus: "i started."

- **The answer:** asked once, right after the game's "make" at 80.6 s, AMD's library beside the program named itself "4.1.2" (its number 0xf5a5ca1e01001002; the question was answered with success). So our FSR 4 is installed and is what answers the game's FSR calls. No Direct3D device of its own is needed for that on this card; the way OptiScaler names for Vulkan programs is not our case.
- **So on FSR's side nothing is missing as far as the port can see from outside:** it is made, it is FSR 4, it answers the game's question and its first dispatch with success. Its passes go from AMD's library to the driver and nobody reads them.
- **What is missing is on the game's side of the counter:** what FSR is handed. At the first dispatch it gets six pictures; of the game's calculating shaders, which make the light and the pictures behind those six, about 300 of 4,096 are on the card.

Files: `runs/2026-12-03-0033-port/`.

## 2026-12-03 - the look at what the game hands FSR (built, in the port for one measuring start)

ExCorvus: "i am still uncertain. does the game's data reach FSR in vulkan?" / "yes, everything is still dark. how can it be seen?" / "Yes, build it".

- **What the logs showed before this:** at FSR's first dispatch the game hands over one command list and six pictures or buffers; every one has a Vulkan picture behind it; FSR 4 answers with success. Not known: what is in the pictures, and whether FSR's result ever reaches the picture the game shows, because the device is lost in the same moment.
- **Built** (weave/d3d12_xs.cpp, fsr_look): a measuring run of its own, only while the switch folder `%LOCALAPPDATA%\whiwhi\fsr-look` exists, and only at the game's first FSR dispatch. Before the dispatch is handed to FSR, each picture the description names is copied once, on the program's own list, into a buffer of the weave's. A few seconds later a thread of the weave's reads the buffer, writes one line for each picture (size, format, the state the game names, how much of it is not zero) and shows it in the lens's window, for ExCorvus's eyes.
- **A guard against a false answer:** the buffer is filled with a mark first. If the mark is still there, the copy never ran, which means the list was not carried out on the card; the line says that, and does not say "empty".
- Nothing inside FSR is read: these are the pictures the game puts on the counter, before FSR has them (rule 14).
- The switch folder is set for the next start. It has to go through the loading to FSR's first dispatch, the place where the driver has been failing. Afterwards the look and its folder are taken out again.

Checked without the game: it builds, 27 of 27 sample tests pass; they show nothing of this.

## 2026-12-03 00:47 - the look had no moment to work in: the start ended at 93 s, before FSR's first dispatch (ExCorvus's start)

ExCorvus: "no lens opened". The log ends at 93.4 s in the loading, with no fault and no lost device. FSR was made at 33.3 s; its first dispatch, the only moment at which the look copies anything, did not come (150 s to 200 s in the starts of this night). So nothing of the look is in the log and the lens's window had nothing to open for. The agent had said "let it go through the loading" and had not said how long that is, nor that the window opens only some seconds after that late moment. The switch folder is still set. Files: `runs/2026-12-03-0047-port/`.

## 2026-12-03 - AMD's own documentation on FSR 4 and its interface, read and held against the port (read, nothing built)

ExCorvus: "i closed it. hey, before we go ahead, a lot of these things will be AMD related, can you dive into openGPU and do research about how everything works. a lot of the things we need might already be answered". (The start of 00:47 was closed by her at about 93 s.)

Read: AMD's published pages and public headers in the copy of the AMD FSR SDK 2.4.0 on this PC. Written out in [docs/readings/2026-12-03-amd-documentation-fsr4-and-the-interface.md](docs/readings/2026-12-03-amd-documentation-fsr4-and-the-interface.md). In short:

- FSR Upscaling 4.1.2 on Vulkan is AMD's own supported way ("feature parity with DX12"), with the signed libraries and the public interface, as the port uses them.
- The game's calls in AMD's public numbers: its create flags 0x29 are HDR colour, inverted depth and automatic exposure; its chain carries the upscaler's version description (0x1000b), so it was built against SDK 2.1 or later; its question 0x10004 is the jitter phase count.
- A dispatch names seven places for pictures (colour, depth, motion vectors, exposure, reactive, transparency and composition, output). With automatic exposure one may stay empty, which fits the six the port's log shows.
- AMD says a Vulkan program hands the inputs over in the layout "shader read only". The game names Direct3D states; what layout the pictures are in underneath when handed over was never looked at.
- On Vulkan a program must describe each picture to FSR itself (format, depth, writable). The port passes the game's descriptions on unchanged; they were never compared.
- FSR has its own checker (a create flag; it reports in sentences what it finds wrong with a dispatch's inputs, with the release libraries too) and its own debug view.
- Ray regeneration and radiance caching are Direct3D 12 only in this kit; the game asks for neither.

## 2026-12-03 - which FSR is the correct one: the Direct3D one, on top of our graphics library (read; nothing built)

ExCorvus: "the game itself is DX12, it only becomes vulkan after it passed vkd3d, so we need to use the correct one. vulkan is only what happens on the GPU in the end".

- **She is right, and my summary of AMD's documentation was read from the wrong side.** "FSR 4 on Vulkan is AMD's supported way" is true for a program that is itself a Vulkan program. This program speaks Direct3D 12 to FSR as to everything else: it names Direct3D states, Direct3D objects and a Direct3D command list. The FSR that fits those words is AMD's Direct3D one, and what it does then becomes Vulkan underneath like all the rest. The two places the reading named as "between two worlds" (the state the pictures are in; who describes a picture) exist only because the port put the Vulkan FSR at a Direct3D counter and swaps every object at the border.
- **Why the port left it** (FINDINGS 2026-12-01 "the driver's FSR and the port's device do not meet"; again 2026-12-02 00:10): AMD's Direct3D FSR reaches for AMD's own Direct3D driver library (amdxc64.dll), which looks for its driver in the device it is given, does not find it in ours, and the call never came back. The Vulkan FSR was taken as the way round ("vulkan FSR. the console fsr, might wall against the driver").
- **What others already do about exactly this** (web, 2026-12-03; second-hand accounts, not checked in source): vkd3d-proton, the project our graphics library is a fork of, supports FSR 4 since its version 3.0 of November 2025. As described there, AMD's Direct3D FSR library loads amdxc64.dll and asks it for one interface; on that road a stand-in of that name answers the question from the graphics library itself, and the driver's own FSR 4 piece (amdxcffx64.dll) is then loaded. OptiScaler sits on the same road.
- **Looked at on this PC:** our fork carries the same kind of answer for one other AMD interface (Anti-Lag) and none for FSR. The driver's FSR 4 piece is on this PC, in the driver's own folder. Windows' amdxc64.dll is the real driver's.
- So the correct one is known and has a road others have walked; the port does not have it. Nothing is built and nothing is changed; AMD's Vulkan FSR is still what is beside the program.

## 2026-12-03 - what AMD's Direct3D FSR asks of the driver library (read in the stand-in others built; nothing built)

ExCorvus: "do step 1". Written out in [docs/readings/2026-12-03-what-fsr-asks-of-the-driver-library.md](docs/readings/2026-12-03-what-fsr-asks-of-the-driver-library.md); credit in ATTRIBUTION.md.

- FSR looks for a library named `amdxc64.dll` in the process and calls its entry `AmdExtD3DCreateInterface`, asking for one interface with one method, `UpdateFfxApiProvider(a block, its size)`. The driver answers by passing the block to its own FSR 4 library, `amdxcffx64.dll`, through that library's entry of the same name.
- The stand-in in Valve's Wine does exactly that and little else: it offers the driver library's two entries, passes the FSR question on, lets the graphics device answer the Anti-Lag one, and gives empty answers to two more interfaces it knows only by number.
- On this PC the names match: Windows' `amdxc64.dll` has those two entries; the driver's `amdxcffx64.dll` (in the driver's folder) has `UpdateFfxApiProvider` and one more with "Ex".
- Upstream's own comment in our fork says the real driver library "will only crash" with a device that is not AMD's: the stop of 2026-12-01 in our record. The fork loads a stand-in only under Wine, never on plain Windows.
- Not known from it: which library FSR 4 itself then comes from; whether the real driver library is in the port's process before a stand-in could take its name.

## 2026-12-03 - the weave's stand-in under the driver library's name (built and tested; not in the port)

ExCorvus: "ok next step" (piece 2 of "the correct FSR is the Direct3D one").

- **Built** (weave/amd_driver_standin.cpp, built as `amdxc64.dll`; our own code, written from the reading of 2026-12-03, nothing copied): it offers the driver library's two entries. Asked for FSR's interface, it gives an object whose one question is handed, unread, to the driver's own FSR 4 library (`amdxcffx64.dll`, found among the driver's files on this PC, the newest one), and returns what that library returns. Asked for the Anti-Lag interface, it asks the graphics device handed in. Anything it does not know: no such interface.
- **Said plainly:** two interfaces are known only by their numbers, and what they are for is not known. They are given an object whose methods do nothing, as the stand-in others built gives. Each such answer and each such call is written to the log, so that it is not taken for work done. That is a gap, not an answer.
- **Checked without the game** (weave/tests/test_amd_driver_standin.cpp): the two entries are there by name; FSR's interface is given and its question, with no driver's library to hand it to, is answered "no such interface"; Anti-Lag is asked of the device; the two unknown interfaces are given; an interface it does not know is refused and the caller's place is cleared. 28 of 28 sample tests pass. The driver's own library is not loaded in the test.
- **Not in the port.** Alone it could only disturb: AMD's other libraries in the process also look for a library of this name. It goes in together with the border speaking Direct3D again and AMD's Direct3D FSR beside the program (pieces 3 and 4).
- **Still not known:** whether the real driver library, which the record shows coming into the process around the first picture (FINDINGS 2026-11-29), would be found by name before or after this one. That decides where in the start the stand-in has to be loaded.

## 2026-12-03 - AMD's Direct3D FSR beside the program again, with the stand-in under the driver library's name (in the port, not yet seen)

ExCorvus: "ok nexr" (pieces 3 and 4 of "the correct FSR is the Direct3D one").

- **Piece 3 needed no new code at the border.** The weave's border has carried both ways since 2026-12-01 night: when AMD's Direct3D loader lies beside the program it is the partner, with the PC's Direct3D objects and the device description under AMD's public Direct3D number; otherwise the Vulkan one. So the border speaks Direct3D again as soon as the Direct3D loader is there.
- **Built** (weave/xmem_start.cpp): when AMD's Direct3D loader and the stand-in lie beside the program, the stand-in is brought into the process at the weave's very start, by its full path, before anything can bring the real driver library in. One line says whether Windows loaded it and whether a library of that name was already there. With the Vulkan FSR beside the program nothing is loaded and nothing changes.
- **In the port:** AMD's signed Direct3D loader (2.3.0) and Direct3D upscaler library (4.1.2) from the SDK 2.4.0 beside the program; the weave's `amdxc64.dll` and the new `xmem.dll`; AMD's Vulkan loader and upscaler set aside in `C:\whiwhi-alpha\set-aside-vulkan-fsr`. The switch folder of the look at FSR's pictures is taken away for this start, so that one thing is seen at a time; the look's code stays.
- **What a start shows**, at the game's "make FSR" at about 30 s: whether the call comes back at all (on 2026-12-01 and 2026-12-02 it did not), what the stand-in was asked, what the driver's own FSR 4 library answered, and the name FSR gives itself.
- **Risks said beforehand:** AMD's other libraries in the process may find the stand-in where they look for the driver library, and ask it things it answers with "no such interface"; and FSR's own passes now go through our graphics library's ordinary road for PC shaders.
- docs/BUILD-AND-RUN.md and NOTICE.md still describe the Vulkan FSR; they are changed only if this holds.

Checked without the game: it builds, 28 of 28 sample tests pass.

## 2026-12-03 01:18 - the Direct3D FSR's "make" comes back; it makes 3.1.6, not FSR 4 (ExCorvus's start)

ExCorvus: "ok started". The log ends at about 89 s in the loading; no fault, no lost device.

- **The wall of 2026-12-01 is gone.** With the weave's stand-in in the process first (no library of that name was there before it), the game's "make FSR" on AMD's Direct3D FSR came back at 34.4 s with success, and so did the game's question after it. On 2026-12-01 and 2026-12-02 that call went into AMD's real driver library and never came back.
- **What FSR asked the stand-in:** its interface, and through it its one question, a block of 96 bytes, which the driver's own FSR 4 library (found among the driver's files, loaded) answered with success. Then the first interface known only by its number, and through that, twice, an interface nobody has described: f714e11a-b54e-4e0f-abc5-df58b18133d1. The stand-in answered that one "no such interface". It is not in the stand-in others built as read on 2026-12-03, and a search of the web for its number finds nothing.
- **Which FSR:** asked which one it is, the library named itself "3.1.6". The Vulkan library had named itself "4.1.2". So on this road FSR runs, and it is the older upscaler.
- **What is not known:** why it chose 3.1.6. The refused interface comes directly before, and may be what FSR 4 needs on Direct3D; that is one reading and not shown. Others are possible: what the driver's library answered in its block, or something FSR 4 asks of the graphics device.
- Not seen in this start: a dispatch (the log ends before the first one), and whether AMD's other libraries met the stand-in (nothing in the log says they asked it anything).

Files: `runs/2026-12-03-0118-port/`.

## 2026-12-03 - the interface nobody had described: FSR asks the card for its ML ability (read; nothing built)

ExCorvus, on the interface the stand-in refused in the start of 01:18: "the interface is probably the GPU, it asks if it has ML capability".

She is right. Read in the public source of the OptiScaler project (https://github.com/optiscaler/OptiScaler, GNU GPL 3; the file that describes AMD's driver interfaces, which says of itself "Based on the PDBs provided with FFX 2.1.0", that is, on the debugging files AMD ships with its own kit). Read for what it describes; nothing of it is copied here. Its names for the three numbers the port's log shows:

- 014937ec-...: a **factory**. It has one method of its own, "create an interface", with the device, a number and a place. This is the "first interface known only by its number".
- **f714e11a-b54e-4e0f-abc5-df58b18133d1**, the one the stand-in refused: an interface **of the device**. Thirteen methods the source marks "not used", and one that FSR uses: "get wave matrix properties". It returns a list of the kinds of matrix the card can multiply: three sizes and the number types of the two inputs, of what is added to, and of the result (16-bit and 32-bit floats, 8-bit integers, an 8-bit float), and whether the adding saturates. Multiplying such matrices is how a neural network is run on a card.
- ba019d53-...: the **shader intrinsics**: "get info", "check support" for one of a numbered list of abilities (the list has "wave matrix" and "8-bit float conversion" among them), and "enable". This is the "second interface known only by its number", whose three methods the stand-in gives as doing nothing.

So what FSR asked at 34 s and got "no such interface" for was: which matrices can this card multiply. Without an answer it made the older upscaler, 3.1.6.

**What is on our side already** (read in our fork, libs/vkd3d): the graphics library asks the Vulkan driver exactly this (its cooperative-matrix properties: 16-bit float matrices of 16 x 16 x 16 into 32-bit floats, the 8-bit kinds, the 8-bit float) and decides from it whether it can offer that ability; and it has a question of its own on its device, "does this device support this AMD ability", with two entries for the matrix ability with 8-bit floats. So the card's answer exists in the port's graphics library. Nothing carries it to the place where FSR asks.

Not known: exactly what FSR expects in the list, entry by entry, and what it then asks of "check support" and "enable".

## 2026-12-03 - back to the first wrong picture: press-A, then black (the lens's eye set for one start)

ExCorvus: "the ending still ends in a lost device because the start is where the music plays. did you fix things at the fault again?" / "the first real picture is the loading, hey, hey fixes aren't supposed to be where the fault is." / asked what she sees: "Press-A, then black" / "Yes, set it".

- **Answered yes, in part.** Of this night's work, the shadow pictures, list slot 80, the look at FSR's pictures and the agent's last recommendation (a start through to the stop) were at the place of the fault. The door's corrections, the tables by register and the Direct3D FSR with its stand-in were at the start.
- **The first real picture is the loading, not the world at the end.** The agent had placed it at the end and built the shadow step on that.
- **What the record already says about "press-A, then black"** (FINDINGS 2026-12-01, "what the frames run is complete"): each frame in the black is complete for what the program does, three calculating jobs and one rectangle over the whole picture, all three jobs on the card, nothing refused, nothing held; and the picture is black. So the shaders the door turns away are not what the loading's frames wait for. The agent was about to say they are; the record says otherwise.
- **Where the record stopped:** the pictures those jobs write were found empty (about 70 copied off the card, 2 with anything in them); the order of the two display layers and HDR were tried and the intro stayed empty; then the work moved to the stop at the end of the loading and stayed there for two days.
- **Set for one start:** the lens's eye on what the program's shaders write (the switch `%LOCALAPPDATA%\whiwhi\lens-written`, which also turns on the rectangle look). Nothing is built. ExCorvus presses A, waits about 30 seconds in the black, and closes.

## 2026-12-03 01:38 - the lens did not open: the eye is not told of jobs run with slot 67's pipelines (ExCorvus's start)

ExCorvus: "i started but the lens didn't start. i think it triggers too late or so". Run: `runs/2026-12-03-0138-port`. No fault, no lost device; the log ends at about 101 s.

- The eye was on and the rectangle look wrote its lines. The eye took no round: no helper window, no numbers file.
- **Why (read in `weave/d3d12_xs.cpp`):** the eye takes a round after a command list ran a calculating job of the program's. It hears of a job through the pipeline's fingerprint. Device slot 62 sets it; device slot 67, answered through the door since 2026-12-02, does not. So a job run with a slot-67 pipeline is not heard and no round starts. On 2026-12-01, when the eye worked, slot 67 still answered "not yet" and every pipeline came from slot 62.
- It is the weave's own instrument that is blind here; nothing the program is answered depends on it.
- Not shown: which pipelines the black frames' jobs use (that count is written only in a measuring run).

## 2026-12-03 - slot 67's pipelines carry the door's fingerprint (in the port, not yet seen)

ExCorvus: "Yes, build it". whiwhi b5faad6, `weave/d3d12_xs.cpp`: a pipeline made at device slot 67 through the door now gets the same fingerprint of its container that device slot 62 sets. A list that runs a job with it is known to have run a calculating job of the program's, which is what the lens's eye waits for before it copies a round. Nothing the program is answered changes. 28 sample tests pass. The library is in the port (01:50); the lens's switch is still set. Whether the lens opens, only ExCorvus's start shows.

## 2026-12-03 01:51 - the lens opened: everything the jobs write is zero except the colour cube (ExCorvus's start)

ExCorvus: "all 0". Run: `runs/2026-12-03-0151-port` (whiwhi b5faad6 in the port). No fault, no lost device; the log ends at about 120 s.

- The fingerprint on slot 67's pipelines was the cause of the closed lens: with it the eye took 26 rounds, the first at 66.5 s.
- **Of 132 pictures shown, 125 are all zero.** The 7 with content are one picture, the colour cube (33 x 33 x 33, format 10), which also changes from 106.5 s on. Every other picture the program's shaders write or draw into in those seconds is zero when copied back from the card.
- The same finding as on 2026-12-01, now with slot 67 answered through the door: the jobs run on the card, and what they leave is empty.
- Not shown: what the jobs read. The eye copies what is written, not what a job is given.

## 2026-12-03 - who opens the video: the program's own user-interface movies, after their streamed parts are there (read; nothing built)

ExCorvus: "weave isn't all thin.. it is also meant to imitate the shellcode the executable includes, and it might be that that is what renders the video... that is why it's always empty and expects data it doesn't get... we are supposed to deliver it"; "there is literal shell inside the executable. remember, it is just a windows device"; "read it but careful". The reading: `docs/readings/2026-12-03-who-opens-the-video.md`.

- A video is opened only by a thread of the program's own (fn 0x442fa80, started by the video library's set-up fn 0x15e3c10), when a request of kind 4 lies in its ring of requests.
- That request is made in one place: the program's walk over its user-interface movies (fn 0x3a1aeb0, fn 0x3a1ac50, fn 0x3a18620; records of 0x940 bytes at image+0x9165b98). **The video is a part of a user-interface movie.**
- Before it sends the request, the walk asks for the record's own list of streamed things whether each is loaded; where one is not, it sends nothing and comes again at the next walk. Nothing fails and nothing is refused, which is what every start showed at the video library's border.
- Not read: which movie carries the intro, whether its record exists in a port start, who sets the video object's state, which streamed things it waits for and whether they arrive.

## 2026-12-03 - the video manager read whole; a correction: the records are the videos, not user-interface movies (read; nothing built)

ExCorvus: "find it out, it needs to be perfect. and write it down". The reading: `docs/readings/2026-12-03-the-video-manager-whole.md`.

- **Correction of the entry before this one:** "the video is a part of a user-interface movie" was wrong, taken from the nearness of addresses. The records (58 of 0x940 bytes at image+0x9165b98) are the video manager's own, one per video asked for, prepared by the same set-up (fn 0x577f500) that sets the video library up and starts the worker thread.
- **The chain, each link read from the instructions:** (1) the set-up runs and writes the manager's switch (image+0x91874b2); (2) a table of known videos (image+0x9165910) is filled by two call-backs that carry 'movies/' and '.bk2'; (3) a video is asked for through one door (fn 0x18501e0, nine callers), and where the table does not know the name nothing is made; (4) the walk moves the video's object through its states (twelve places write the state, all listed), and a video in several parts waits for each part from the streaming; (5) a request reaches the worker, which calls the video library. BinkOpenWithOptions is reached in three ways and no other, all beginning with a record.
- The reading before left a "second way into the ring" open: it is a request of kind 3, which opens nothing.
- **What the executable cannot say:** which of the links 1 to 4 is the first that does not hold in a port start. It lies in the program's memory at fixed places (the switch, the count of records, the table's size, each record's name, state and handles, the ring's count).
- Not read: who calls the two call-backs that fill the table of known videos; which part of the program each of the nine askers is.

## 2026-12-03 - a look at the program's video manager, from beside the program (in the port, not yet seen)

ExCorvus: "Yes, build it". whiwhi dd3a502, `weave/d3d12_xs.cpp`, `namespace video_look`.

- **What it is:** a thread of the weave's own that reads, once a second, the fixed places the reading of the video manager named: the manager's switch, the table of known videos (how many, the first 24 by their texts), each record in use (its name, kind, flags, the video object's state, the handles of what it asked of the streaming and whether each is loaded) and how many requests wait in the worker's ring. A line is written when something has changed, at most 600 lines.
- **What it does not do:** it touches no call of the program's and changes nothing the program is answered (rule 13). Program memory is read only through a guarded copy.
- **When:** only while the switch `%LOCALAPPDATA%\whiwhi\video-look` exists, and only in a process whose program holds the two instructions the reading was made on (the set-up's write of the switch at image+0x577f9a7 and the walk's test at image+0x3a1aeb9); otherwise it says so and reads nothing. It starts when the device is made.
- The switch is set for the next start. The lens's switch (`lens-written`) is taken off again: its question is answered, and its copies off the card cost the program time.
- 28 sample tests pass. It is taken out of the code again when it has answered.

## 2026-12-03 02:22 - the intro video is asked for, opened and played to its end; only its picture does not come (ExCorvus's start)

ExCorvus: "i started it and let it run for the duration the video should play in". Run: `runs/2026-12-03-0222-port` (whiwhi dd3a502 in the port, the look at the video manager on). No fault, no lost device; the log ends at about 97 s.

- **Every link of the chain holds in a port start.** The set-up runs by 14.5 s. At 16.5 s the table of known videos holds one, `common:/movies/Stinger/RSG_STINGER.bk2`. By 35.5 s it has been asked for and prepared (state 3). From 72.5 s to about 88 s its object is in state 9, playing; at 89.5 s its record is empty again. A sound stream opens when it starts.
- **Between 35.5 s and 71.5 s the video waits, 36 seconds, for one thing asked of the streaming** (the handle at record+0x578, not loaded until then).
- So the record's "the video library is set up and never asked to open a video" (2026-11-28, boot-tool runs) does not hold for a port start: the program opens its intro and plays it through. What is missing is the picture on the screen while it plays.
- Later in the same start 57 more videos are asked for (`common:/movies/FFX/...`), all standing in state 6.
- Not shown: whether the video library was asked for frames while the video played, where their pictures went, and when ExCorvus pressed A.
- The look's switch is taken off again; its code is still in the library.
- **Her eyes and ears on this start (ExCorvus, asked afterwards): "Black, with sound".** So the intro's sound plays while the video manager holds it as playing, and the screen stays black: the video runs, its picture does not reach the screen.

## 2026-12-03 - the way of the video's picture: four places between the video library and the screen (read; nothing built)

ExCorvus: "Yes, read it". The reading: `docs/readings/2026-12-03-the-video-picture-path.md`.

- **The program, for each frame of a playing video (fn 0x2ef0e0):** it opens the frame's layers through its own texture-open function (fn 0x5121690, Map), hands their addresses to the video library (BinkRegisterFrameBuffers), and asks the library to decode on the library's own threads. The picture is written on the processor, straight into the memory Map gave.
- **The start of 02:22:** at 71.5 s the nine layers are placed on the pool's own pages (three of 3840 x 2160, six of 1920 x 1080, format 61), and the program's Map of them is answered with those pages. So everything up to the decoding is there.
- **Four places are left, in order:** (1) the library's threads write the frame into those pool pages; (2) the card's texture on the same pages shows it; (3) the program's draw is handed the layers as views; (4) that draw lands in the presented picture. The log says nothing about any of the four: nothing counts the bytes in the layers, and no line shows a view of a layer (the lines are limited, so that is no proof).
- Not read: the program's draw that composes the three layers.

## 2026-12-03 - the video look reads the layers' bytes and counts the views asked of them (in the port, not yet seen)

ExCorvus: "Yes, build it". whiwhi 688897c, `weave/d3d12_xs.cpp`, `namespace video_look`.

- **Place 1 of the four:** each one-channel texture of video size (format 61, at least 960 wide) that is made on the pool's own pages is noted, and once a second the look's thread reads a sample of its bytes where the video library writes them (every eighth row, every seventh byte): how many are not zero, the smallest and the largest, and a print that changes when the content does.
- **Place 3:** two counters for each layer: how often a view was asked at its address (device slot 70), and how often such a view named the layer's own texture.
- **In the program's line, said plainly:** the noting of a layer and the two counters stand inside the program's calls, a few comparisons each, and only while the switch `video-look` is set. Everything else is read from the look's own thread.
- Places 2 and 4 are not looked at by this.
- The switch is set for the next start. 28 sample tests pass.

## 2026-12-03 02:35 - the video's frames arrive in the layers: place 1 holds (ExCorvus's start)

ExCorvus: "it takes pretty long to load, so these times are not exactly correct, but that is ok. i am done with the run". Run: `runs/2026-12-03-0235-port` (whiwhi 688897c in the port). No fault, no lost device.

- **The video library writes real frames into the layers.** At 70.4 s all nine layers are zero. From 73.4 s every byte looked at in every layer is not zero, and each layer's content differs at every look, once a second, to the end of the log. The large layers span nearly the whole range of values, the small ones lie around the middle: brightness and colour of a picture.
- So of the four places between the video library and the screen, the first holds: the decoded intro lies in the pool pages the program got from Map, frame after frame.
- **Place 3 is not answered, by the agent's own gap:** the counter of views stands only at device slot 70 (a view asked by address) and counted 0. A view asked by the texture itself goes through device slot 18, which the weave passes on without a line. "None by address" is all that can be said.
- Places 2 and 4 are not looked at yet. The look's switch is off again.

## 2026-12-03 - the video look: the second road for a view, and the layers as the card holds them (in the port, not yet seen)

ExCorvus: "Yes, build it". whiwhi cb83cb1, `weave/d3d12_xs.cpp`.

- **Place 3, the gap closed:** a third counter for each layer, the views asked by the texture itself (device slot 18), beside the two at device slot 70. One comparison in the program's line, only while the switch is set.
- **Place 2:** while the video look's switch is set and the lens's own is not, the lens's eye watches only the video's layers. About every two seconds, after the program handed lists to a queue, it copies up to six of them back from the card (the large ones first) on a list of the weave's own, and the helper's window shows each one that is new or changed, with the caption "a layer of the video, as the card holds it"; the helper's numbers say how much of each is not zero. At most thirty rounds. The pictures the program's shaders write are not watched in this mode.
- The copy takes a layer as held in the common state. The layers are textures on imported memory, which the eye has not copied before: if the driver or the device fails in that start, it is written down here first.
- The switch `video-look` is set for the next start. 28 sample tests pass.

## 2026-12-03 02:44 - the card holds the intro's frames; each layer is asked one view: places 2 and 3 hold (ExCorvus's start)

ExCorvus: "IT WORKED now remove the thing that captures it away from my card x3". Run: `runs/2026-12-03-0244-port` (whiwhi cb83cb1 in the port). No fault, no lost device.

- **Place 2 holds:** copied back from the card, every one of the nine layers is all zero until 70.7 s and 100% not zero from 72.8 s on, new at every round while the video plays. The card's textures on the pool's own pages show what the video library writes.
- **Place 3:** each layer was asked a view once, by the texture itself (device slot 18); none by address.
- So three of the four places hold. Left is place 4: whether the program's draw with those views lands in the presented picture.
- **Done on her word:** the look's switch is taken off, so nothing is copied off the card in the next start. The look's code is still in the library.
- Open, hers to say: whether she saw the intro in the lens's window or on the game's own screen.
- **Her eyes (ExCorvus, asked afterwards): "In the lens window".** She saw the intro in the lens's window, as the card holds it; the game's own screen stayed without it. So the first real picture of the intro has been seen, and what is missing is only its way from the layers to the presented picture (place 4).

## 2026-12-03 - the draw that would put the video on the screen: the logs do not show it; a refused pipeline would explain all of it (read; nothing built)

ExCorvus: "Yes, read it". The reading: `docs/readings/2026-12-03-the-video-draw.md`.

- The video's picture has to be drawn into one of the program's two 3840 x 2160 screen surfaces (plane 1 of the present), which the weave lays over the scene.
- The logs count draws into pictures of that size but do not tell one pipeline from another: they do not show the video's draw and do not show that there is none.
- **From the record and the logs together:** the program asks again for a drawing pipeline that was answered "no" (FINDINGS 2026-12-02), the count of "no" at device slot 86 doubles through the start (8,192 by 68 s, about 49,500 made), and no line says a draw was asked without a pipeline. So the program leaves out a draw whose pipeline it was refused. If the video's pipeline is among the refused, its draw is never asked: nothing fails, and the filled layers wait for a draw that does not come.
- Not shown: which pipeline the video's draw uses, and which refused requests come again while the video plays.

## 2026-12-03 - the video look writes the drawing pipelines answered "no"; the copy off the card behind a switch of its own (in the port, not yet seen)

ExCorvus: "Yes, build it"; before it: "now remove the thing that captures it away from my card".

- whiwhi f1c2fd8, `weave/d3d12_xs.cpp`. While the look's switch is set, each drawing pipeline answered "no" at device slot 86 is kept by a print of its shaders and its size, with its subobject types and its reason. The look's thread writes each different request when it is first seen, and once a second which requests came in that second and how often. A request that comes in every frame while the intro plays, and stops when it ends, is the draw the program wants then and leaves out.
- In the program's line: the noting at device slot 86, one small table under a lock, only while the switch is set.
- **The copy off the card:** now only with a second switch, `video-look-card`, which is not set. With `video-look` alone nothing is copied off the card and no lens window opens; the look reads memory only.
- The switch `video-look` is set for the next start. 28 sample tests pass.

## 2026-12-03 03:04 - no drawing pipeline is answered "no" while the intro plays: the explanation of the reading does not hold (ExCorvus's start)

ExCorvus: "started until the crash but the crash is not of matter. we are working on the video, check the thing we are meant to check". Run: `runs/2026-12-03-0304-port` (whiwhi f1c2fd8 in the port).

- **How it ended, written first:** the program faulted itself at 210.4 s, a write at address 0 at image+0x23cf683 (unwind +0x2215c35, +0x2215eca). No device lost, no driver failure. Not worked on, on her word.
- **The check:** the intro is held as playing from 67.4 s. Device slot 86 answers "no" in bursts (12 to 13 s, 33 s, 65 to 66 s, 116 to 120 s) and **not once between 66.4 s and 106.4 s**. So the program does not ask again, frame after frame, for a refused pipeline while the intro plays. The reading's explanation ("a refused pipeline would explain all of it") is withdrawn in that form.
- **The look's gap (the agent's):** it wrote every refusal under one request, because the print that was to tell requests apart is built from details not present at that place. Times and counts hold; which request is which does not.
- Left open: a pipeline refused once just before the intro (6,249 answers "no" at 65.4 and 66.4 s) and never asked again cannot be told from one that was made.
- The look's switch is off again.

## 2026-12-03 - the video look reads the program's screen surfaces from their memory (in the port, not yet seen)

ExCorvus: "Yes, build it".

- `weave/d3d12_xs.cpp`, `namespace video_look`: each screen surface the program makes on a memory block of its own (device slot 127) is noted, and the look's thread reads a sample of its pixels from that memory (every sixteenth row, every thirteenth pixel): how many have a colour, the brightest value, how the transparency values lie (0, 255, between), and whether the content changed since the last look. A line when a surface's state is new, at every look while a video is held as playing, otherwise at every tenth look.
- Nothing is copied off the card: the surfaces are one memory with the card's pictures, as the video's layers are.
- It tells three cases apart for the large plane while the intro plays: nothing is drawn there; a picture is drawn with transparency 0; a picture is drawn and solid, and is lost after that.
- A check on the look itself: at the press-A screen the large surfaces hold the background the program draws there. If the look reads them as empty then, it does not see what the card draws, and its lines about the intro mean nothing.
- The switch `video-look` is set for the next start; `video-look-card` is not. 28 sample tests pass.

## 2026-12-03 03:17 - the large screen surfaces hold a solid picture while the intro is held as playing; she sees black (ExCorvus's start)

ExCorvus: "it's still black. i think you are not putting the layers correctly. you need to work from inside out". The start is filed as `runs/2026-12-03-0317-port`. No fault, no device lost; the log ends at 103.5 s.

- The look sees what the card draws: the two 3840 x 2160 surfaces (plane 1) read empty up to 62 s, and from 68.4 s, the look at which the intro's object is first held as playing, full of colour with transparency 255 in every pixel.
- What they hold by the second: the same bright picture 68.4 s to 81.4 s; a dark one (brightest value 17 to 44) 82.4 s to 98.5 s, changing only to 86.4 s; empty at 99.5 s; bright and changed at every look 100.5 s to 103.5 s. The intro's object leaves playing for state 6 at 93.5 s and is playing again at 99.5 s.
- The two 1920 x 1080 surfaces (plane 0) read empty with transparency 0 in the whole start.
- So "drawn with transparency 0" is not what happens to the large plane. What the pictures are, and what reached the window, the log does not say.
- The weave lays plane 1 at the bottom, opaque, and plane 0 over it with its own transparency (built 2026-12-01). With these readings that laying would show plane 1; she saw black. Where the two part is not known.
- Her word for what comes next: the layers are not put correctly; work from inside out.

## 2026-12-03 - the present's planes laid from inside out: plane 0 at the bottom, plane 1 over it (in the port, not yet seen)

ExCorvus, after the start of 03:17: "i think you are not putting the layers correctly. you need to work from inside out"; asked which layers: "The two planes".

- **Built** (weave/d3d12_xs.cpp, PresentX): the planes are handed to the laying pass as the program names them. Plane 0 (the scene, 1920 x 1080) lies at the bottom, opaque; plane 1 (3840 x 2160: menus, loading art, the intro) is laid over it with its own transparency. Nothing else in the pass is changed.
- This takes back the order of 2026-12-01 16:10 (plane 1 at the bottom, plane 0 over it). That order was decided while the intro was empty; the starts of this night showed the intro was not playing then.
- Not explained by the order alone: in the start of 03:17 plane 0 read as transparency 0 everywhere and plane 1 as solid, which the old order would also have shown. The video look stays on for the next start, so its lines stand beside what she sees.
- 28 sample tests pass. The switch `video-look` is set; `video-look-card` is not.

## 2026-12-03 03:27 - the black is what the large plane holds: solid, brightest value 17 of 255 (ExCorvus's start)

ExCorvus, with the planes laid from inside out: "it's stil black. could it be that your look is stealing th ebytes before they can reach my card?" The start is filed as `runs/2026-12-03-0327-port`. No fault, no device lost; the log ends at 80.7 s.

- From 68.7 s, one look after the intro's object is first held as playing, the two 3840 x 2160 surfaces (plane 1) are full and solid with a brightest value of 17 of 255, and stand still. The two 1920 x 1080 surfaces (plane 0) are empty.
- So the laying shows what plane 1 holds, and that is nearly black. The order of the planes was not what kept the intro away.
- The intro's layers hold values up to 255 in those seconds. The bright picture is in the layers and not in the plane: between them lies the program's draw of the layers into the plane. That draw has not been read or seen.
- The look copies bytes out of memory and writes nothing; the window was black with sound at 02:22, before the look read layers or surfaces. Not shown to her eyes yet: a start with the switch off.

## 2026-12-03 03:31 - with the video look off the window is black as before (ExCorvus's start)

ExCorvus: "ok it wasn't that". Start filed as `runs/2026-12-03-0331-port`, no measuring switch set. No fault, no device lost.

- The look does not keep the intro off the screen. Its switch stays off (`set-aside-lensideo-look`).
- Open as before: the program's draw of the video's layers into the large plane.

## 2026-12-03 - looking in the program for the draw of the video's layers: not found (read; nothing built)

ExCorvus: "Yes, read it". Written down in `docs/readings/2026-12-03-the-video-draw-in-the-program.md`.

- After decoding, the program writes the layers' bytes out of the processor's cache (fn 0x532f140, `clwb`) and notes the frame's number for the set (video object +0x1a8). It asks nothing more of the graphics library for a frame.
- The function that takes the layers for drawing was not found, and the program file holds no name of a video shader.
- Log of 03:27: draws of the program's own that read textures through samplers begin in the second the layers are made. The large surfaces are made both to be drawn into and to be written by a calculating shader (flags 0xc00005).
- Open, as on 2026-12-01: a drawing pipeline answered "no" once and not asked again, or a calculating shader that writes into the plane and is not run. Neither is shown.

## 2026-12-03 - the door for the drawing shaders: its pieces brought together, and what a drawing shader receives at its start (built, tried without the game; not in the port)

ExCorvus, asked whether to send the drawing shaders through the door or to check first which shader the video needs: "The door"; to the first step: "Yes, build it". The plan is that of 2026-12-02 (workbench/FLOW-DRAWING-SHADERS-TO-THE-DRIVER.md): each door piece tested alone, the switch in the weave at the end. Nothing in the port changes until then.

- **One door again** (dxil-spirv-xbox, new branch `door-drawing`): pieces D1 and D2 of 2026-12-02 laid onto the port's door (a17ab2b8, which had four changes they did not have). Door test: all as expected, as before.
- **Piece D3 built** (dxil-spirv-xbox cb6ffc7b): what a drawing shader receives at its start, as far as it is known. A vertex shader whose input list names the vertex's number finds it in v0. A pixel shader whose list says it reads exactly the x and y of one position, and which reads nothing past v3 at its start, finds them in v2 and v3. In a pixel shader the scalar register after the ones its first table names, where it is only moved into M0, is the chip's interpolation value, which the PC does not need. All three are the weave's translator's measured readings (weave/shader_pc.cpp), taken over.
- **Not yet, by name:** any other start register of a vertex shader (v3 is taken to be the instance number; not confirmed - the public driver's source could not be fetched this night, and nothing is taken from memory); a vertex shader's input registers (v4 and up: the next piece, D4); an interpolation weight read as a number; a pixel shader's start registers past v3.
- **Door test:** five new cases, all as expected; every SPIR-V file valid (spirv-val). The written vertex shader reads the card's vertex index, the pixel shader the card's fragment coordinate.
- **Not known:** whether the console's v0 counts from the draw's first vertex or from 0 (the PC's vertex number counts from 0 without the base vertex).
- **The port is untouched.** Its d3d12core.dll is that of d6fa29a3. The fork's working folder is back on `port-notes` and its door libraries are built from it again; the door test for the drawing pieces needs `door-drawing` checked out.
- **Left of the plan before the switch:** D4 vertex inputs, D5 vertex outputs (the rest), D6 pixel inputs, D7 pixel outputs (the rest: depth, pixels thrown away, compressed exports); then W1 to W5 in the weave. After the switch: D8 sampling in a pixel shader, D9 to D11.

## 2026-12-03 - the door for the drawing shaders: a vertex shader's inputs (built, tried without the game; not in the port)

ExCorvus: "Yes, build it". Piece D4 of the plan of 2026-12-02 (dxil-spirv-xbox 580371ff, branch `door-drawing`).

- **Built:** the console's input stage is code the vertex shader calls through a pair of registers. In a vertex shader the door no longer stops at that call: nothing of it is carried out but what it comes back with, input element r of the program's own list in v[4 + 4r .. 7 + 4r], one register a component. A component the element does not have reads 0, or 1.0 for the fourth. A vertex shader without the call that reads those registers at its start finds the elements there the same way.
- **Taken over, not established anew:** all of it is the weave's translator's reading (weave/shader_pc.cpp: measured on the program's vertex shaders; that the call comes back with the inputs in place is taken to be so).
- **Not made, by name:** a vertex shader that reads an input register for which its list has no element. Outside a vertex shader the call stays a jump the door stops at.
- **Not covered:** a vertex shader that fetches its elements itself from the vertex buffers (typed buffer loads through a table register; the weave's translator carries that form, the door does not yet).
- **Door test:** three cases, all as expected; every SPIR-V file valid. The written vertex shader reads the card's inputs at locations 0 and 1.
- The port is untouched; the fork's working folder is back on `port-notes`.
- **Left before the switch:** D5 vertex outputs (the rest), D6 pixel inputs, D7 pixel outputs (the rest); then W1 to W5 in the weave.

## 2026-12-03 - the door for the drawing shaders: a vertex shader's outputs, the rest (built, tried without the game; not in the port)

ExCorvus: "Yes, build it". Piece D5 of the plan of 2026-12-02 (dxil-spirv-xbox, branch `door-drawing`).

- **Built**, by the weave's translator's readings of the program's vertex shaders: the parameters are the registers of every output element but the position, in rising order (the door counted only the elements without a system value until now); a channel of an export that no element of the target names is left out instead of stopping the shader; a parameter exported by a shader whose list has nothing but the position is left out whole.
- **Not made, by name:** a parameter past the list's registers; a colour or a position the list does not have; the primitive export.
- **Still "not yet": the further position slots** (export targets 13 to 15). Which of them carries the clip and cull distances, the point size, the layer or the viewport is set by the chip's setup words for the stage, and where the program's compiler keeps those is not known. The weave's translator refuses them too. The agent had named them to ExCorvus as part of this step; they are not built.
- **Door test:** four cases, all as expected; every SPIR-V file valid.
- The port is untouched; the fork's working folder is back on `port-notes`.
- **Left before the switch:** D6 pixel inputs, D7 pixel outputs (the rest); then W1 to W5 in the weave.

## 2026-12-03 - the door for the drawing shaders: a pixel shader's inputs (built, tried without the game; not in the port)

ExCorvus: "Yes, build it". Piece D6 of the plan of 2026-12-02 (dxil-spirv-xbox, branch `door-drawing`).

- **Built**, by the weave's translator's readings of the program's pixel shaders: the chip interpolates an attribute's component in two steps into one register, or takes the first vertex's value with the interpolation move. Attribute n is the n-th register of the input elements without a system value; the channel is its component. The PC interpolates itself: the second step, or the move, is the read of the input element. An element read with the move is a flat input; every other keeps the interpolation mode the program's own container gives it.
- **Not made, by name:** a second step without its first; an attribute or a component the list does not have; a move that takes another value than the first vertex's; one input read both flat and interpolated.
- **Not read:** the 16-bit forms of the interpolation. **Taken to be so**, as in the weave: the first vertex of the chip's move is the vertex the PC's flat input takes.
- **Door test:** four cases, all as expected; every SPIR-V file valid; the flat input is flat in the card's shader.
- The port is untouched; the fork's working folder is back on `port-notes`.
- **Left before the switch:** D7 pixel outputs, the rest (depth, pixels thrown away, the compressed form); then W1 to W5 in the weave.

## 2026-12-03 - the door for the drawing shaders: a pixel shader's outputs, the rest; and what the lane count holds back (built, tried without the game; not in the port)

ExCorvus: "Yes, build it". Piece D7 of the plan of 2026-12-02 (dxil-spirv-xbox, branch `door-drawing`).

- **Built:** a colour exported in the compressed form (two 16-bit floats in each register; the weave's translator's reading) is made floats and stored; the depth export's first channel is stored into the list's depth element; an export that names the valid mask throws the pixel away where its lane is not live.
- **Not yet, by name:** stencil, sample mask or coverage beside the depth; a colour or depth output that is not float; the compressed form outside a pixel shader's colours.
- **Found by its test: the throwing away is not reached.** A drawing shader that changes its lane mask counts on its wave's lane count, and the door cannot tell the PC the lane count for a vertex or pixel stage yet (piece D10 of the plan). Such a shader is "not yet" before its exports are looked at. The compiler writes a changed lane mask for every branch a shader takes for some pixels and not for others, so this holds back far more than the shaders that throw pixels away. **D10 belongs before the switch, not after it:** with D1 to D7 alone, only drawing shaders without such branches would be made.
- **Door test:** five cases, all as expected; every SPIR-V file valid; the depth is the card's fragment depth.
- The port is untouched; the fork's working folder is back on `port-notes`.
- **Left:** D10 (the lane count in drawing stages; it needs a look at what her driver says about subgroup sizes for those stages, outside the program); then W1 to W5 in the weave; then D8 sampling, D9, D11.

## 2026-12-03 - what the driver says about lane counts for drawing shaders (asked of Vulkan's information tool, outside the program)

ExCorvus: "Yes, run it". vulkaninfo of the Vulkan SDK 1.4.363.0, no game, no start. The card: AMD Radeon RX 9070 XT, AMD's driver 26.11.2.

- Lane work (subgroup operations: ballot, vote, arithmetic, shuffle, quad and the rest) is supported in every stage, vertex and fragment among them.
- The ordinary lane count is 64; a count from 32 to 64 can be asked.
- **A lane count can be asked for the fragment, compute, task and mesh stages. Not for the vertex stage.**
- So: a pixel shader can be given the lane count the program made it for, 32 or 64, as the calculating shaders are. A vertex shader runs with the ordinary 64: one the program made for 64 lanes fits, one made for 32 lanes cannot be given its count.
- The record of 2026-12-01 has the program's shaders as the 64-lane kind.

## 2026-12-03 - the door for the drawing shaders: the lane count (built, tried without the game; not in the port)

ExCorvus: "Yes, build it". Piece D10 of the plan of 2026-12-02, brought before the switch (dxil-spirv-xbox 753d621f and vkd3d-xbox 88b49113, both on a branch `door-drawing`).

- **Built, in three places:** the door no longer stops a drawing shader that changes its lane mask; it names the lane count the program made the shader for as the shader's wave size, as for the calculating shaders. The converter hands a vertex or pixel shader's wave size on (until now only a calculating stage's). The graphics library sets such a drawing stage up with it: the driver is asked for that count where it takes the wish (the fragment stage), and the stage does not run with a varying count. A drawing stage that names no wave size is set up as before.
- **Vertex shaders:** the driver takes no wish for them; they run with the ordinary count (64 on AMD). One made for another count is "not yet", by name.
- **Reached now:** the throwing away of a pixel at an export that names the live pixels (written with D7).
- **Door test:** a pixel shader that changes its lane mask is made, the pixel thrown away there; a vertex shader in the 64-lane form made, one in the 32-lane form not yet; all as expected, every SPIR-V file valid.
- **Not tried:** the graphics library's part. It compiles; it is first used when a drawing pipeline goes through the door, which is the switch.
- **Not established:** whether the pixels the card runs only for their neighbours' sake count as lanes the way the chip's do.
- The port is untouched: both working folders are back on `port-notes` and the fork is built from it again.
- **Left before the switch:** nothing in the door. Then W1 to W5 in the weave (slot 86 hands the stages over unchanged; a pipeline the door cannot read is held, "not yet"). After it: D8 sampling in a pixel shader, D9, D11, and what the door's reasons name.

## 2026-12-03 - the door for the drawing shaders: sampling in a pixel shader (built, tried without the game; not in the port)

ExCorvus, asked whether to switch now or build sampling first: "Sampling first". Piece D8 of the plan of 2026-12-02 (dxil-spirv-xbox 3edcc21c, branch `door-drawing`).

- **Built:** a sample whose level of detail the card works out from the neighbouring pixels (the plain, clamped and biased forms, and the comparing plain and clamped forms) is written in a pixel shader as the PC's own such sample. Outside a pixel shader it stays unread, as before.
- **Not yet, by name:** a comparing sample with a bias; and, as before, a sample with an offset register, from a cube image, from a multisampled image, or with coordinates in texels.
- **Taken to be so:** the door's branches are the wave's own, so the pixels of a quad take them together and the card's level of detail is the one the chip would work out.
- **Door test:** a pixel shader sampling at an interpolated input and exporting the colour, made; the same with a bias, made; the same sample in a calculating shader, not made; all as expected, every SPIR-V file valid.
- The port is untouched: both working folders are back on `port-notes` and the fork is built from it.
- **The door now holds, for drawing shaders:** D1 to D8 and D10. **Next: the switch** (W1 to W5 in the weave), the first step that changes the port. After it: D9 (the pieces shared with the calculating shaders), D11, and what the door's reasons name.
