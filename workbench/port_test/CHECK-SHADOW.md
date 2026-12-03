# Second reader: FLOW-SHADOW.md checked against the record and vkd3d's source (2026-11-29, read only)

## The plain page

**What holds.** Taking the "writable by compute" mark off is enough: vkd3d refuses the pair in one place only, its
own flag check. The plan's facts (the stop, the shadow cube, formats 53 and 55, the refusal code) match the record.

**What must change in the plan.**
1. **The first state and the state changes go together: change both or neither.** vkd3d accepts the program's own
   first state ("unordered access") on a depth-only texture and does not check it against the flags. It turns that
   state, at creation and in every later state change, into the same general layout. Smallest weave: change only
   the flag and pass the states on unchanged. If the first state is changed anyway, the neutral one is "common",
   never a depth layout, and then every "unordered access" state change on that texture must say "common" too.
   Changing only one of the two makes vkd3d tell the driver a wrong layout.
2. **A refused writable view must not leave an old view at work.** vkd3d writes such a view without checking, which
   the driver has no rule for. If the weave holds the call back, the old record stays at that place and shaders
   write through it. ExCorvus decides: an empty view there (writes dropped), or the old one.
3. **The writable view may come through the console's own view door (by address)**, not the public call. That door
   is "not built" for textures the program placed itself. W3 must cover it or say it does not.
4. **The same pair of marks is on a second depth texture** (2560 x 1440, console format 118). The rule reaches it too.
5. **The web:** the same commit must change docs/SEQUENCE.md beat 5, strand G (NO to OWN). The plan does not say so.
6. **"The target maker adds two flag bits to every target"** is not in the record: give its source or mark it.

**The log file: SetStdHandle in the memory library's start-up is not enough on its own.** That library's own C
runtime gave up on standard error before the start-up code runs, so its lines are lost, the fault report among them.
A few places in that one library need the one-write way console.cpp already uses. The other libraries start later
(import order), and vkd3d later still. Windows does not promise that order; the first port start will show it.

**Not known:** whether a writable view of this texture is ever asked; whether AMD's driver can write a 16-bit depth
picture from compute (needs a driver query); whether the program uses the newer kind of state change.

---

## A. The texture

### A1. The first state for a depth-only texture

- MEASURED, weave: `placed_texture` hands the program's fourth argument to `CreateCommittedResource3` unchanged as
  a barrier layout (weave/d3d12_xs.cpp:9899-9902). It keeps the public flag bits 0x1FF, so depth (0x2) and
  unordered access (0x4) both reach vkd3d (`public_resource_flags`, d3d12_xs.cpp:11190-11207). The texture is not
  one that can lie in the program's memory: anything drawn into is left out (d3d12_xs.cpp:9806-9811).
  `w_device_slot133` sends every non-buffer to `placed_texture` (d3d12_xs.cpp:9947-9948). Slot 127 does the same
  with its layout (d3d12_xs.cpp:11427-11430).
- MEASURED, vkd3d: `CreateCommittedResource3` folds the layout into an old-style state:
  `vkd3d_barrier_layout_to_resource_state` (libs/vkd3d/device.c:8500-8561). Layout 3 gives UNORDERED_ACCESS
  (device.c:8521-8524), COMMON gives COMMON (8509-8512), DEPTH_STENCIL_WRITE gives DEPTH_WRITE (8526-8527). The call
  is at device.c:8588-8593.
- MEASURED, vkd3d's checks of the first state (`d3d12_resource_validate_create_info`, libs/vkd3d/resource.c:3552-3597):
  only RENDER_TARGET without the render-target flag (3563-3567) and DEPTH_WRITE or DEPTH_READ without the depth flag
  (3569-3574) are refused, plus a valid-bits check (3534-3550, utils.c:1122-1157). **UNORDERED_ACCESS without the
  unordered-access flag is not checked.** So layout 3 on a depth-only texture is accepted.
- MEASURED, what the first state becomes: `initial_state` is stored (resource.c:4290). At first use vkd3d moves the
  picture to `vk_image_layout_from_d3d12_resource_state(NULL, resource, initial_state)` (command.c:27804-27810).
  UNORDERED_ACCESS gives GENERAL (command.c:13286-13287). COMMON and DEPTH_WRITE both give the resource's common
  layout (command.c:13297-13303, 13319-13322). For a depth texture that is DEPTH_STENCIL_READ_ONLY_OPTIMAL, or
  GENERAL on devices that prefer it (resource.c:468-499).
- INFERRED, what is right: vkd3d accepts all three. What matters is that the first state and every later state
  change agree (see A2). My recommendation, for ExCorvus to decide:
  (a) keep the program's own layout 3 and leave its state changes unchanged. vkd3d stays consistent with itself
  (GENERAL at creation, GENERAL for every "unordered access" state). It is the thinnest weave, with nothing
  rewritten afterwards.
  (b) If a neutral value is wanted: COMMON (0), together with the change of A2. A depth layout is wrong as a
  stand-in, because in a state change vkd3d treats DEPTH_WRITE as a depth-target moment: it tracks the depth plane
  (`d3d12_command_list_notify_dsv_state`, command.c:14207-14215) and picks the attachment layout (13297-13301).
  The program's compute moment would then count as a depth-drawing moment.
- RECORD: FINDINGS 2026-11-26 (FINDINGS.md:655) says the fourth argument "is the public initial-layout number (6 and
  3 were seen)". That is the weave's reading, consistent with the numbers; it is not shown in the program.

### A2. Old-style state changes naming UNORDERED_ACCESS on a texture without that flag

- MEASURED, weave: `w_list_barrier` (d3d12_xs.cpp:1442-1470) only swaps the weave's objects for the PC objects. States
  pass unchanged.
- MEASURED, vkd3d (`d3d12_command_list_ResourceBarrier`, command.c:14052-14251): it checks only that the states are
  valid bits (14114-14125) and that the resource is not null. **It does not compare the state with the resource's
  flags.** It maps the before and after states to Vulkan layouts (14204-14205, 14221-14224). UNORDERED_ACCESS
  becomes GENERAL (13286-13287), which Vulkan allows for any picture whatever its uses. No warning and no device loss
  come from vkd3d's side.
- INFERRED, the real danger: a mismatch. If the weave creates the texture in COMMON (vkd3d: depth read-only layout)
  but passes the program's next change "UNORDERED_ACCESS -> DEPTH_WRITE" unchanged, vkd3d tells the driver the old
  layout is GENERAL while the picture is in the other one. That is not valid in Vulkan. On AMD the effect is
  undefined: possibly wrong depth contents from skipped metadata work; a lost device is not excluded, and not shown.
- What the weave should name: under A1(a), nothing changes. Under A1(b), for exactly the textures marked "also
  writable by compute", it should say COMMON wherever the program says UNORDERED_ACCESS, in both StateBefore and
  StateAfter, and in the same build as W1. A change that becomes COMMON -> COMMON is accepted by vkd3d (no check).
- NOT KNOWN: whether the program also uses the newer kind of state change (barrier groups with layouts). The weave
  has no answer for it (no match for D3D12_BARRIER_GROUP or ID3D12GraphicsCommandList7 in d3d12_xs.cpp). The program
  creates its resources with layout numbers, so this should be looked for in the call record.

### A3. A writable view on a depth-only texture

- MEASURED, weave: device slot 19 is `cpu_handle_thunk<19, 4, 0>` (d3d12_xs.cpp:12505). It translates the handle and
  calls the PC's method unchanged (d3d12_xs.cpp:2297-2303). Nothing checks the resource.
- MEASURED, vkd3d: `vkd3d_setup_texture_uav_view` (resource.c:7091-7170) never looks at
  ALLOW_UNORDERED_ACCESS. It asks for a storage view (7098), and `vkd3d_setup_texture_view` adds a Vulkan view-usage
  record with that use (resource.c:5956-5958). The picture was made without the storage use, because that use is
  only added for the flag (resource.c:977-978). That request is invalid in Vulkan. Three paths, chosen at device
  creation (device.c:10452-10514):
  - descriptor-heap path (`vkd3d_create_texture_uav_heap`, resource.c:8215-8264): no view object. The descriptor is
    written from the invalid description. No crash in vkd3d; what AMD's driver writes is undefined.
  - embedded path (resource.c:8266-8299) and default path (8323-8362): if the driver refuses the view, `view` is
    NULL, and `vk_subresource_range_from_view(view)` / `view->info.texture.vk_view_type` read through it
    (8295-8298, 8360-8362; vkd3d_private.h:6805-6809). **That is an access violation inside d3d12core.dll.**
  - Which path the weave's device takes: the weave's own comment says the descriptor-heap path
    (d3d12_xs.cpp:12434-12436, measured 2026-11-28). INFERRED that it still holds on this build.
- MEASURED, by comparison: a depth view on a texture without the depth flag is only a FIXME in vkd3d
  (resource.c:9111-9112). A shader view of the depth-only texture is fine: the sampled use is there (resource.c:980-981).
- Where a refusal by name would sit:
  1. slot 19: in `cpu_handle_thunk`, before the forward at d3d12_xs.cpp:2303, only for Slot 19 and a resource Wrap
     that carries the new mark (a field next to `over_image_memory` in `struct Wrap`, d3d12_xs.cpp:881-909);
  2. the Windows console's view door, device slot 70 (`w_device_slot70`, d3d12_xs.cpp:11008-11143). Today it answers
     textures only through `file_textures::answer`, and "views of textures the program placed itself" are refused
     by name as "not built" (FINDINGS.md:4114-4116; SEQUENCE.md:167-169). Its block B is read as a shader-view
     description (d3d12_xs.cpp:11148-11150). Whether this door can make writable views at all is NOT KNOWN.
     A second form of the door (device slot 71) has no entry in the weave's device table
     (d3d12_xs.cpp:12494-12534). It is named only on a locked page (docs/exe-map/DESCRIPTORS.md:408, a question
     under rule 13).
- The open choice (rule 4), for ExCorvus: a refused view leaves the 32-byte record at the program's place unchanged.
  The heaps are one memory with the program (SEQUENCE.md:105-107). A shader writing through the old record writes to
  whatever it named before. An empty view (vkd3d writes a null storage descriptor for a null resource,
  resource.c:8340-8343 / 8281-8285) drops the writes, which is honest. Either way it is the weave's own answer (OWN).

### A4. Does vkd3d or Vulkan allow depth and unordered access together?

- MEASURED: vkd3d refuses in its own check only: `d3d12_validate_resource_flags`, resource.c:3048-3052 ("ALLOW_UNORDERED_ACCESS
  and ALLOW_DEPTH_STENCIL is not allowed.", E_INVALIDARG = 0x80070057, the code in FINDINGS.md:3641). It is the
  last step of `d3d12_resource_validate_desc` (resource.c:3455). It runs after the format checks
  (3415-3423), so the format was accepted. It mirrors the public Direct3D 12 rule.
- MEASURED: without that check, the picture would be made with both depth-attachment and storage uses
  (resource.c:975-978) in the depth format of the typeless family (D16 for R16_TYPELESS with the depth flag).
- INFERRED / NOT KNOWN: Vulkan allows the storage use only if the driver lists storage-image support for that
  format. Whether AMD's driver does for D16_UNORM was not read: it needs a format query against the driver, which
  this reader may not run. The only place vkd3d filters uses by format support is for sparse pictures
  (resource.c:1080-1097), so it would hand an unsupported use straight to the driver. So "the fork lifts its own
  check" works only if the driver says yes. That is the console-specific way ("make Windows give the correct
  answer"). It is worth one driver query before choosing the plan's way.

### A5. What the record already says that the plan misses

- **The same flag word on a second depth texture.** FINDINGS.md:2354-2358: "no size for a texture of dimension 3,
  2560 x 1440 x 1, 1 mips, format 118, ... flags 0x80300006". The weave answers its size since 2026-11-27 (FINDINGS.md:2376-2383).
  When it reaches slot 133 it carries the same pair. Its format, 118, is the Windows console's own number, which
  vkd3d does not know, so it would be refused for its format either way. The plan's rule says "clear value in a
  depth format", and that clear value has not been seen.
- **The program does write placed textures from compute.** FINDINGS.md:4038-4042: the 1280 x 720 canvas was "placed
  ... as a texture of one 32-bit number per pixel that a compute shader may write" and viewed through slot 70 in
  another format. Textures with only the unordered-access mark (FINDINGS.md:662-664: flags 0x300005 and 0x300004)
  are made on the PC. So the mark is not shown to be only a general one. The plan says so honestly ("may be").
- **Where the console-only bits come from.** docs/console-libs/xg-xs.md:107 lists 0x80300000 among the bits "the
  builder chooses from the format". xg-xs.md:111-112 says: "a PC answer must not interpret +0x30 as a PC resource
  flag word" (that is the texture-computer description; slot 133 passes the public description, whose low bits
  are public). The plan's "fn 0x14a6140 puts two of its own flag bits on every target" has no entry in FINDINGS,
  INDEX, SEQUENCE or console-libs. It needs its source.
- **Where the stop sits in the sequence.** SEQUENCE.md:183-186 (beat 5, strand G, "NO"); FINDINGS.md:3636-3643
  ("What the program does with unordered access on it is not read"). Under the boot tool it comes after the
  user-interface fault, and only in some runs (FINDINGS.md:15, 4102-4103). **The game test may never reach the
  new answer.** The plan should name the run in which W1 is seen (the measuring run reached it on 2026-11-29 16:12).
- No earlier decision by ExCorvus on this texture was found.

### A6. Rules

- Rule 4 (no success for work not done): W1 hands back a texture that lacks one ability. That is allowed only as an
  OWN answer that is stated: the log line, the mark on the object, the SEQUENCE entry. W3 must not leave an old
  record working in place of the refused view (A3). With those, I see no breach. Without the empty-view decision it
  is open.
- Rule 6 (watchdog): untouched. No breach.
- "No way back" (fix at the source): W2 rewrites the program's states afterwards to make up for W1. Plan A1(a) does
  not need W2, so nothing is corrected afterwards.
- "The web, not a tower" / AGENTS "How work is done": the SEQUENCE.md beat 5 entry must change in the same commit,
  and the plan does not say so. This reading counts as the second reader; ExCorvus decides.
- Memory rule "never interpret memory bits": the plan reads only the public flag bits 0x2 and 0x4 and the public
  depth formats. No breach.
- Rule 13: the plan cites no exe-map page. No breach. This reader cites one locked page, and only as a question.
- Rule 2: the plan contains addresses and prose only. No breach.

---

## B. The log file

### B1. How each library's lines leave (MEASURED, by file; libraries from weave/CMakeLists.txt)

| library (CMakeLists line) | file | how a line leaves |
|---|---|---|
| xmem.dll (22-23) | xmem.cpp:84-86, 109-110 | C runtime `fprintf(stderr)` |
| | xmem_start.cpp:62, 81-82 | C runtime `fprintf(stderr)` |
| | fault_report.cpp:24-25 (**the fault report**) | C runtime `fwrite(stderr)` |
| | own_process.cpp:27-30 (`say`) | C runtime `fwrite(stderr)` |
| | host_libraries.cpp:87, 92 | C runtime `fprintf(stderr)` |
| | console.cpp:55, 369, 426 | `WriteFile(GetStdHandle(STD_ERROR_HANDLE))`, asked at each write |
| | decoder_border.cpp:31, input_border.cpp:33 | the same `WriteFile(GetStdHandle(...))` |
| | offline.cpp:195-206 | the same, and it skips a missing handle |
| d3d12_xs.dll (29-31) | d3d12_xs.cpp:92-100 (`logf`), 190-193, 696-765, 12835 | C runtime `fprintf`/`vfprintf(stderr)` (the `WriteFile` at 5725 and 10304 goes to a pipe, not the log) |
| xg_xs.dll (53) | xg_xs.cpp:59 | C runtime `fprintf(stderr)` |
| AcpHal.dll (60) | acp_hal.cpp:46, acp_chip.cpp:54 | C runtime `fprintf(stderr)` |
| xapu.dll (76) | xapu.cpp:61, 92-231 | C runtime `fprintf(stderr)` |
| chad.dll (82) | chad.cpp:39 | C runtime `fprintf(stderr)` |
| XCRDAPI.dll (87) | xcrdapi.cpp:49-50 | C runtime `fwrite(stderr)` |
| xgameruntime.dll (92) | xgameruntime.cpp:27-1634 | C runtime `fprintf(stderr)` (the `WriteFile` at 828 writes a save) |

loader.cpp and tls_seat.cpp are part of the boot tool's static libraries only (CMakeLists 17, 98-105), not of the port.

### B2. What one SetStdHandle in xmem.dll's start-up would reach

- MEASURED (the C runtime's own source, Windows SDK 10.0.26100 ucrt): each C runtime binds its standard error once,
  at its own start (`__acrt_initialize_lowio`, internal/initialization.cpp:261 → `initialize_stdio_handles_nolock`,
  lowio/ioinit.cpp:123-186). If `GetStdHandle` gives nothing, it stores "no console" (-2) for the descriptor and for
  the `stderr` stream (ioinit.cpp:169-183). Every later write on it returns at once (`_CHECK_FH_RETURN`,
  inc/corecrt_internal.h:1754-1761). It never asks again. The weave's libraries each carry their own copy
  (CMakeLists.txt:12), and the C runtime of a library starts before that library's `DllMain`.
- So, MEASURED from that source:
  - **xmem.dll's own C runtime lines do not reach the file**, because its runtime started before `DllMain`
    (xmem_start.cpp:88-93) ran. Lost: the memory library's notes, "[fault] the fault report is attached", **the fault
    report itself**, own_process's "[weave] ..." lines and the library lines.
  - xmem.dll's `WriteFile(GetStdHandle)` lines (console, decoder border, input border, offline) do reach it.
  - xgameruntime.dll is loaded later by the program (CMakeLists.txt:91 comment), and vkd3d's two libraries are loaded
    later by the graphics library (`pc_d3d12`, d3d12_xs.cpp:12404-12414). Their runtimes start after the handle is
    set, so their lines reach it.
- MEASURED, the program file's import order (read from the import table of the user's copy, read only: 68 libraries):
  xmem.dll is the 11th entry. d3d12_xs.dll is the 23rd, chad.dll the 43rd, xg_xs.dll the 44th, XCRDAPI.dll the 46th,
  xapu.dll the 50th and AcpHal.dll the 51st. Only system libraries and the installation's own MSVCP140.dll come before it.
- INFERRED: Windows' loader starts libraries dependencies-first, in import order. Microsoft documents only "dependencies
  first", not the rest. None of the weave's other libraries imports xmem.dll; d3d12_xs looks its functions up by name
  (d3d12_xs.cpp:11210-11227 for xg_xs, the same for xmem). So in practice xmem.dll's `DllMain` runs before the other
  six, and their lines would reach the file. It is not guaranteed. The first port start shows it: each library's
  first line is in the file or it is not.
- vkd3d (MEASURED, libs/vkd3d-common/debug.c): it writes to its own C runtime's `stderr` (185), built with the static
  runtime (`-Db_vscrt=mt`, docs/BUILD-AND-RUN.md:210, scripts/install_port.ps1:74-75). If `VKD3D_LOG_FILE` is set
  when it logs for the first time (lazy, 110-119), it opens that file with `fopen(..., "w")` (113), which empties
  the file. So VKD3D_LOG_FILE must never name the weave's file. Unset is enough: vkd3d's lines then follow the
  handle. Its default level is FIXME and above (95-97).

### B3. The smallest way inside the existing files

1. In xmem_start.cpp `attach()`, before line 81, and only when `GetStdHandle(STD_ERROR_HANDLE)` is null or invalid:
   create the file and `SetStdHandle(STD_ERROR_HANDLE, file)`. Open it with `FILE_APPEND_DATA` only and share
   read and write, so that every `WriteFile`, from whichever library or runtime, is added at the end and nothing
   overwrites another line. This reaches the libraries in B2 that start later (INFERRED order) and the `WriteFile`
   lines.
2. xmem.dll's own C runtime lines: change the five places of that one library to the one-write `WriteFile(GetStdHandle(
   STD_ERROR_HANDLE))` that console.cpp:52-55 already uses. Format into a buffer first, then one write per line; the
   text stays the same. The places are: xmem.cpp:84-86 and 109-110, xmem_start.cpp:62 and 81, fault_report.cpp:24-25,
   own_process.cpp:27-30 (`say`), host_libraries.cpp:87 and 92. fault_report.cpp already writes each line in one
   piece (FINDINGS.md:3650-3651), so only the call changes.
   (A `freopen` of xmem's `stderr` would also work, but it opens a second handle and seeks to the end before each
   write, which can race with the first handle. `_dup2` alone does not work: the stream keeps its "no console" mark,
   ioinit.cpp:182-183.)
3. No line in the other libraries, if the order holds. If the order is to be guaranteed rather than seen: each of the
   other six libraries would have to import one function of xmem.dll, so that Windows starts xmem.dll first. That is
   one import per library, a change of how the libraries depend on each other, and ExCorvus's decision.
4. Nothing for vkd3d, as long as `VKD3D_LOG_FILE` stays unset.
