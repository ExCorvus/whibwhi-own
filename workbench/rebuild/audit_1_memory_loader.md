# Audit 1 — Memory, loading and start-up (read-only comparison, 2026-11-28)

MATCH 27 | OWN DESIGN 2 | MISSING 0 | MAP OUTDATED 2 | UNCLEAR 5
1. The map's flat-out step 2 ("ONE flat backing ... exposed to the GPU zero-copy") is not the runtime today: `weave/hosting.cpp` is used only by `weave/tests/test_hosting.cpp`; live memory reaches the GPU through per-heap/per-resource imports in `weave/d3d12_xs.cpp` (FINDINGS 2026-11-28 "one memory for the heaps shaders see").
2. `weave/loader.cpp` `nop_loader_stubs` is an in-memory change the map pages do not describe; FINDINGS 2026-11-26 "loader stub patch" records it as the one stated exception to rule 4.
3. `D3D12ConfigureVirtualMemoryX` matches its map point (success; block logged), but the computed field at +4 is only logged, never interpreted — consistent with GRAPHICS-CALLS.md 1.1 marking its meaning unknown.

Scope: MAP.md sections 0, 1.1-1.7, 2, 3, 5, 6; CHANNELS.md A + "How the weave covers them"; GRAPHICS-CALLS.md 1.1; FINDINGS.md entries named below. All paths absolute. "Shell/" in older map/entry text means "weave/" since the 2026-11-27 rename (FINDINGS "the shell is called the weave").

## MAP.md section 0 — the image

**MAP says:** 120,181,760 bytes on disk; headers/sections at their own RVAs; 299,257 exception-table entries; 587 imported functions; entry point RVA 0x56a1ec8 (MAP.md 10-16).
**Weave does:** `E:\whiwhi\weave\image.cpp` parse 27-102 and map_into 112-136 read sizes/RVAs from the PE header and copy each section at its own RVA; `E:\whiwhi\weave\tools\boot_image.cpp` 583-589 reads the file and 695 takes the entry from `image.entry_point_rva()`; `E:\whiwhi\weave\loader.cpp` 571-584 registers the exception table.
**Verdict: MATCH** — nothing is hard-coded from the map; FINDINGS 2026-11-26 "what the original executable asks of a loader" confirms 299,257 entries and the entry point.

**MAP says:** xmem.dll has 12 imports, 57 call sites in 21 functions (MAP.md 16); 68 libraries / 587 functions imported (FINDINGS 2026-11-26 "what the original executable imports").
**Weave does:** `E:\whiwhi\weave\imports.cpp` read_imports 37-97 walks descriptors, thunks and ordinals; `E:\whiwhi\weave\loader.cpp` 474-494 resolves and connects every slot; boot_image 665-670 prints the library/function totals.
**Verdict: MATCH** — the reader derives the list from the image, as the measurement script `measure/imports.py` (FINDINGS 2026-11-27) confirms.

## MAP.md 1.1 — memory start-up (fn 0x1e1cf60)

**MAP says:** the program checks a device value (accepts 1/6/7/8) and computes view size `((fn 0x75140()^1)|2)<<33`; both are the program's own code (MAP.md 20-24).
**Weave does:** nothing in `E:\whiwhi\weave\xmem.cpp` or the loader interprets either value; the image's own code runs unchanged after the entry call at boot_image 540/738.
**Verdict: MATCH** — the weave hosts the program's check and answers the memory calls it makes; FINDINGS 2026-11-27 "the device-type check ... accepts PC and the three Series device types".

**MAP says:** `D3D12ConfigureVirtualMemoryX` gets a zeroed 32-byte block, dword at +4 = `fn 0x4da2350(ceil(size/16 GiB))+2`; failure is an `int3` (MAP.md 25-26; GRAPHICS-CALLS.md 19-21).
**Weave does:** `E:\whiwhi\weave\d3d12_xs.cpp` 7681-7689 returns 0 (success) and logs the block's first two dwords (d[1] is the +4 field); nothing is configured.
**Verdict: MATCH** — GRAPHICS-CALLS.md 1.1 explicitly calls success here the PC's equivalent arrangement, not a refusal patched into success; FINDINGS 2026-11-26 "answers that say yes" lists "nothing is configured" as the stated exception.

**MAP says:** two views reserved with `XMemVirtualAlloc` (attributes 0x21 / protect 4, and attributes 3 / protect 0x801), sizes 24 GiB here, globals at 0x71bf970/978/980; either failure hits `int3` (MAP.md 27-30).
**Weave does:** `E:\whiwhi\weave\xmem.cpp` virtual_alloc 344-432 and XMemVirtualAlloc 760-779: `VirtualAlloc2` placeholders/pages or committed memory; `access_of` 317-333 passes the low byte plus PAGE_NOCACHE/WRITECOMBINE to Windows and keeps the graphics bits only in the region record (`whiwhi_xmem_regions`, 976-994).
**Verdict: MATCH** — FINDINGS 2026-11-26 "the processor part of the program's memory flags passed on to Windows" measured that Windows refuses every PAGE_GRAPHICS_* flag, so keeping them in the record is the working answer; both views were reserved in boots (FINDINGS "boots b16-b18").

**MAP says:** a loop over 9 pool sizes commits pools with `XMemVirtualAlloc(0,size,0x20003000,attr,protect)` (MAP.md 31-35, 140-163).
**Weave does:** `E:\whiwhi\weave\xmem.cpp` 406-428 answers MEM_LARGE_PAGES/MEM_64K_PAGES + MEM_COMMIT with aligned `VirtualAlloc2`, recording type/protect/attributes.
**Verdict: MATCH** — FINDINGS "boots b16-b18" measured all five fixed pools committed through this library.

**MAP says:** (not in the map pages; a newer finding) the console's loader fills vtable slots that are `int3` + release code at load time (FINDINGS 2026-11-26 "loader stub patch", boots b19/b22).
**Weave does:** `E:\whiwhi\weave\loader.cpp` nop_loader_stubs 344-428 and its call at 472. Stated choice in the comment: "The console's own loader fills stub slots in the image at load time ... The weave plays the loader, so it does the same on its in-memory copy only ... The file on disk is never touched; each patched address is logged. This changes no game logic — it removes the debug break, exactly as a release load does." Inline traps after an indirect call are also NOPed (407-422).
**Verdict: OWN DESIGN** — AGENTS.md rule 4's one stated exception; the map pages do not describe it.

## MAP.md 1.2 — the streaming page pool (fn 0x1e6c110)

**MAP says:** pages = pool bytes >> 16; `XMemAllocatePhysicalPages(0x380,&count,array)`; pool range via `XMemVirtualAlloc(0,pool,0x20402000,0x23,0x2004)`; map pages in order; free-list/bookkeeping with 21-bit page numbers (MAP.md 37-63).
**Weave does:** `E:\whiwhi\weave\xmem.cpp` allocate_pages 187-237 (slabs of 4,096 × 64 KiB at 29, kMaxPages 0x1FFFFE at 30; flags unused at 782), virtual_alloc 366-384/406-428, map_pages 546-584, map_pages_scatter 586-619, virtual_free 677-751.
**Verdict: MATCH** — the same placeholder/split/map scheme, with stated own choices (pages read as zero, all-or-nothing, each page its own view) listed in FINDINGS 2026-11-26 "the memory library".

**MAP says:** if no device object exists, both views are released and ONE range is reserved and used as both bases (MAP.md 55-57).
**Weave does:** `E:\whiwhi\weave\xmem.cpp` answers whatever combination the image asks; there is no separate no-device mode in the library.
**Verdict: MATCH** — this is a branch in the program's own code, hosted unchanged; no weave answer is needed for it.

**MAP says:** device slot 74 (+0x250) registers the pool and device slot 8 creates a queue of its own; each failure hits `int3` (MAP.md 48-54).
**Weave does:** those two calls are answered in `E:\whiwhi\weave\d3d12_xs.cpp` (w_device_slot74, create queue), outside my assigned files; FINDINGS 2026-11-26 "boots b54-b64" records the 6,236 MiB page pool opened as a heap at slot 74.
**Verdict: UNCLEAR** — to verify from code, read the device wrapper in `E:\whiwhi\weave\d3d12_xs.cpp` (slot 74 and slot 8), which is outside the files named in my task.

## MAP.md 1.3 — the page mapper (fn 0xf2c460/0xf2c470)

**MAP says:** operations of 6 kinds; map/unmap scatter entries; one `XMemMapPhysicalPagesScatter` after sorting; GPU batches to queue slot 31 naming POOL PAGE indices (MAP.md 64-97).
**Weave does:** `E:\whiwhi\weave\xmem.cpp` map_pages_scatter 586-619 and set_step 529-539 apply the scatter before any GPU batch; `E:\whiwhi\weave\d3d12_xs.cpp` apply_page_mappings 6985-7043 records which pool page each view page shows (`g_view_pages`, 6967-6968).
**Verdict: MATCH** for the memory side and for the recorded batch; FINDINGS 2026-11-26 "the queue's page-mapping call is recorded" adds that nothing reads the record yet, so the GPU-view promise of MAP 1.4 is not fulfilled in the running weave.

**MAP says:** the two page tables are indexed by VIEW PAGE NUMBER, one numbering shared by both views (MAP.md 98-102).
**Weave does:** `E:\whiwhi\weave\xmem.cpp` keeps one `page` vector per range for 64 KiB steps (48-51) and `E:\whiwhi\weave\d3d12_xs.cpp` keys `g_view_pages` by `address >> 16` (6968, 7032).
**Verdict: MATCH** — no separate CPU/GPU page numbering is introduced.

## MAP.md 1.4, 1.5, 1.6, 1.7

**MAP says (1.4):** no address-conversion table; page P means the same P in both views; GPU view filled only through slot 31 (MAP.md 104-114).
**Weave does:** `E:\whiwhi\weave\hosting.hpp` 15-19 gives `device_address = heap_base + (game_va - flat_base)`, a uniform shift; the runtime's actual GPU addresses come from per-resource imports in `E:\whiwhi\weave\d3d12_xs.cpp`, not from `FlatHost`.
**Verdict: MATCH** for the uniform shift and single page numbering (but see the MAP 6 entry below for how much of it runs).

**MAP says (1.5):** "The hosting model is the project's own (weave/), written from this map; the running log of what it does and measures is in FINDINGS.md" (MAP.md 116-119).
**Weave does:** `E:\whiwhi\weave\hosting.cpp` 6-60 implements covers/span_resolves/bind_page/bind_span/bound_host; FINDINGS 2026-11-26/28 is the running log.
**Verdict: MATCH** — the map itself makes no claim beyond pointing to the code and the log.

**MAP says (1.6):** other functions use the view page tables and bases; the allocating side and who chooses kind 0/1/2 are unknown (MAP.md 121-138).
**Weave does:** none of those program functions are rewritten; `E:\whiwhi\weave\loader.cpp` only hosts the image.
**Verdict: MATCH** — the program's own code stays authoritative where the map marks U.

**MAP says (1.7):** nine fixed pools with two answered allocators; "Our library answers these calls (weave/xmem.*); how it maps the flag combinations onto Windows is written there" (MAP.md 140-163).
**Weave does:** `E:\whiwhi\weave\xmem.cpp` 317-333, 344-432, 623-649; `E:\whiwhi\weave\xmem.h` 32-40 states which combinations are answered and what is kept in the record.
**Verdict: MATCH** — FINDINGS 2026-11-26 20:48/21:00 re-measured the pool protections held at run end.

## MAP.md section 2 — how the program stops itself

**MAP says (2.1):** fn 0x2474500 sets a byte, takes a lock and stops at `int3` when fn 0x4e9b660 sees one of four negative graphics codes; 51 call sites (MAP.md 165-178).
**Weave does:** the result codes come from the wrapped PC device in `E:\whiwhi\weave\d3d12_xs.cpp`, outside my assigned files; `E:\whiwhi\weave\tools\boot_image.cpp` 271-489 only logs breakpoints/faults and never suppresses them.
**Verdict: UNCLEAR** — the forward/answer of those four codes must be read in `E:\whiwhi\weave\d3d12_xs.cpp`; FINDINGS 2026-11-26 "the graphics error path" and section 5 say the program's own handling decides.

**MAP says (2.2):** the watchdog sits in the same source module as memory functions; whether they share state is unknown (MAP.md 180-184).
**Weave does:** `E:\whiwhi\weave\tools\boot_image.cpp` 741-889 reads the progress stamp and watchdog bytes without writing them (excluded from comparison as watchdog logging, per my task). No weave code joins the two.
**Verdict: MATCH** — the weave leaves the watchdog armed, as MAP.md 4.8 states.

## MAP.md section 3 — open list

**MAP says:** "next to read" includes the page mapper, the page-number allocator, pool sizes, and "device slot 74 (+0x250) and slot 50 (+0x190): what the weave answers there" (MAP.md 186-193).
**Weave does:** slot 74 is answered in `E:\whiwhi\weave\d3d12_xs.cpp` (outside my files); slot 50 appears in the fatal-stop path of section 2.1; FINDINGS 2026-11-26 "boots b54-b64" records slot 74.
**Verdict: UNCLEAR** — this is a reading to-do list, not an answer the memory/loader files must supply; slot 50 would need the device wrapper.

## MAP.md section 5 — the graphics error path

**MAP says:** device loss reaches the program only through fn 0x4e9b660; on a PC the graphics library answers those calls with PC results and the program's own error handling decides (MAP.md 293-297).
**Weave does:** `E:\whiwhi\weave\d3d12_xs.cpp` device wrappers (outside my files); `E:\whiwhi\weave\tools\boot_image.cpp` 477-487 lets an unhandled breakpoint end the run rather than patching it.
**Verdict: UNCLEAR** — consistent with the map in FINDINGS, but the answering code is outside the files I was told to compare.

## MAP.md section 6 — the shell is the entire game, flat out

**MAP says:** "ONE flat backing covering the game's whole address space, uniform heap_base shift, zero-copy host imports of the game's real committed/mapped pages; only real pages bound on demand ... NOT piecemeal per-descriptor patches, and NOT a disk mirror" (MAP.md 299-313).
**Weave does:** `E:\whiwhi\weave\hosting.cpp` 6-60 has the uniform shift and page bindings, but a search of `E:\whiwhi\weave\` finds `hosting.hpp` included only by `hosting.cpp`, `weave/README.md` and `weave/tests/test_hosting.cpp` — the runtime does not use it. Live GPU memory is per heap/resource in `E:\whiwhi\weave\d3d12_xs.cpp` (FINDINGS 2026-11-28 "one memory for the heaps shaders see": `heap_memory`, slot 14, vkd3d-xbox host import; "every heap the shaders see is held twice" for the others).
**Verdict: MAP OUTDATED** — the newer FINDINGS entries (2026-11-28, "one memory per heap", "the shell listens to the heaps", "the shell speaks") describe what runs today; the map's step-2 design is not it.

## CHANNELS.md section A — system memory

**MAP says (A1):** XMemVirtualAlloc (reserve+commit) produces fixed pools, CPU view and GPU-only view (CHANNELS.md 12).
**Weave does:** `E:\whiwhi\weave\xmem.cpp` virtual_alloc 344-432, exported 760-779.
**Verdict: MATCH.**

**MAP says (A2):** XMemAlloc / XMemAllocDefault sub-allocate inside a fixed pool (CHANNELS.md 13).
**Weave does:** `E:\whiwhi\weave\xmem.cpp` heap_alloc 623-649, XMemAlloc/Default 832-874, hooks 829-884; the image's `__XMemAllocationHooks__` are found and connected by `E:\whiwhi\weave\console.cpp` find_image_export 270-318 and connect_allocation_hooks 332-365.
**Verdict: MATCH** — FINDINGS 2026-11-26 "boots b54-b64" measured the hooks being used; the stated choice "zero-filled, aligned to 64 KiB" is in `E:\whiwhi\weave\xmem.h` 61-69.

**MAP says (A3):** physical pages + map/scatter produce the linear pool and re-mappable windows (CHANNELS.md 14).
**Weave does:** `E:\whiwhi\weave\xmem.cpp` 125-268, 436-619; each 64 KiB step is its own mapped view (map_step 485-527).
**Verdict: MATCH.**

**MAP says (A4):** XMemTransferMemory "moves working set ... indirect" (CHANNELS.md 15).
**Weave does:** `E:\whiwhi\weave\xmem.cpp` XMemTransferMemory 920-925: "nothing to move on a PC, answered success" (comment quoted).
**Verdict: OWN DESIGN** — a stated choice answering success with no work; FINDINGS 2026-11-26 "answers that say yes with less than the full work behind them" lists it.

## CHANNELS.md — "How the weave covers them"

**MAP says:** the memory library keeps every region record with type, protect (graphics bits included) and attributes and can enumerate them via `whiwhi_xmem_regions`: "that registry is where the GPU side plugs in" (CHANNELS.md 29-32).
**Weave does:** `E:\whiwhi\weave\xmem.h` 101-112 and `E:\whiwhi\weave\xmem.cpp` 976-994 copy the records; `E:\whiwhi\weave\d3d12_xs.cpp` 246/5652/7719 calls the export.
**Verdict: MATCH.**

**MAP says:** the graphics library wraps a real PC D3D12 device; console-only vtable slots are answered and logged so a boot shows which channels are used (CHANNELS.md 33-34).
**Weave does:** the wrappers are in `E:\whiwhi\weave\d3d12_xs.cpp`, outside my files; the one export I did read, D3D12ConfigureVirtualMemoryX 7681-7689, logs its block and returns success.
**Verdict: UNCLEAR** — the slot table itself needs a read of `E:\whiwhi\weave\d3d12_xs.cpp`; FINDINGS 2026-11-26 "the graphics boundary" records the behaviour.

**MAP says:** "No sparse capture/replay anywhere, no async pipeline builds: the two paths that crash this driver" (CHANNELS.md 35, also 5-6).
**Weave does:** a search of `E:\whiwhi\weave\` finds no `CAPTURE_REPLAY` use (consistent with AGENTS.md rule 7); the off-thread-pipeline-build ban is not a code path here.
**Verdict: MAP OUTDATED** — FINDINGS 2026-11-26 (boot b161) and AGENTS.md rule 7 withdrew the async-build ban: it was never a measured crash; 4,800 pipelines built side by side on the asking threads without a fault.

## GRAPHICS-CALLS.md 1.1 — D3D12ConfigureVirtualMemoryX

**MAP says:** called once in memory start-up, before the views; zeroed 32-byte block with the computed dword at +4; result checked, failure hits `int3`; it asks the library to set up its own virtual-address table; on a PC "our answer is success"; field meaning unknown but "It is recorded" (GRAPHICS-CALLS.md 17-26; MAP.md 25-26).
**Weave does:** `E:\whiwhi\weave\d3d12_xs.cpp` 7681-7689 logs `d[0]` and `d[1]` (the +4 field) and returns 0; `E:\whiwhi\weave\d3d12_xs.hpp` declares the export; no table is built.
**Verdict: MATCH** — the answer and the recorded field agree with the map; FINDINGS 2026-11-26 "answers that say yes" names the absent configuration as a stated exception.

## Newer FINDINGS points in this area (not on the map pages)

**FINDINGS says:** the block lives in the executing exe's own .tls so the program's index-variable reads and hardcoded slot-0 reads hit the same block; template rewritten at claim; callbacks run at start and for new/ending threads (FINDINGS 2026-11-26 "the last console libraries ... thread storage at index 0").
**Weave does:** `E:\whiwhi\weave\tls_seat.cpp` 1-10, 21-25, 38-41, 53-75, 81-124; `E:\whiwhi\weave\loader.cpp` connect_thread_storage 226-320 writes the index; `E:\whiwhi\weave\tools\boot_image.cpp` 678-692 runs prepare/callbacks.
**Verdict: MATCH** — note `E:\whiwhi\weave\loader.hpp` 71-73 and `E:\whiwhi\weave\thread_block.h` 1-6/57-61 still describe the removed `whiwhi_tls.dll` and redirect; FINDINGS superseded them, and `tls_seat.cpp` 122-124 makes the redirect a no-op.

**FINDINGS says:** unprovided imports are answered with failure (0) and logged; the image places at its preferred base so no relocations are applied; all unwind entries register (FINDINGS 2026-11-26 "what the original executable asks of a loader", "first boot").
**Weave does:** `E:\whiwhi\weave\loader.cpp` load_image 430-587 (preferred base 435-440, relocations 460-470, unwind 571-584), write_stub/unprovided_called 93-122; `E:\whiwhi\weave\tools\boot_image.cpp` on_unprovided 150-161.
**Verdict: MATCH.**

**FINDINGS says:** the install path comes from GetModuleFileNameW(NULL); the PEB patch is opt-in since the work folder makes the natural path correct (FINDINGS 2026-11-26 "install path and the Game Runtime", "The install folder").
**Weave does:** `E:\whiwhi\weave\tools\boot_image.cpp` set_main_module_path 495-524 and the WHIWHI_PEB_GAME gate 651-659.
**Verdict: MATCH.**

**FINDINGS says:** the package drive G:\ is answered read-only from the game folder and the process manifest declares Windows 10/11 and per-monitor scaling (FINDINGS 2026-11-26 "boots b46-b51", 2026-11-28 "the shell's process tells Windows what it is").
**Weave does:** `E:\whiwhi\weave\console.cpp` on_package_drive 62-80, shim_CreateFileW 103-117, change-refusing shims 168-231, set_package_root 373-380; boot_image 596-611 sets the folder; the manifest is outside my files.
**Verdict: MATCH** for the drive shims.

**FINDINGS says:** GameInput goes to Windows' GameInputRedist.dll and the FidelityFX import to the driver's amd_fidelityfx_dx12.dll (FINDINGS 2026-11-27/28).
**Weave does:** `E:\whiwhi\weave\host_libraries.cpp` resolve 43-118, substitutions at 66-79 and the FidelityFX border at 96-114.
**Verdict: MATCH** — both are stated substitutions where Windows has the same thing, not console answers.

## Code in my area the map pages do not mention at all

- `E:\whiwhi\weave\image.cpp` rd16/rd32/rd64 9-19 and `Image::map` 104-110 — little-endian PE readers and the vector-mapping overload.
- `E:\whiwhi\weave\loader.cpp` apply_relocations 130-168, page_protection/protect_sections 170-207, inside 215-223, set_hosted_image_base call 447 — PE loading steps the map does not list.
- `E:\whiwhi\weave\loader.cpp` write_counting_stub/put_gs_move 35-91, set_call_history_slots 328-338 — counted import stubs (measurement, see below).
- `E:\whiwhi\weave\loader.cpp` unload_image 599-620 — releases image, stubs, function table and TLS block.
- `E:\whiwhi\weave\tls_seat.cpp` whole file — the exe-seat TLS block; `E:\whiwhi\weave\thread_block.h` whole interface.
- `E:\whiwhi\weave\hosting.cpp` whole file — FlatHost model, used only by tests (see MAP 6 entry).
- `E:\whiwhi\weave\xmem.cpp` add_slab/zero_page 143-175, drop_stale_records/carve 282-315, merge_placeholders 436-464, release_pages_region 677-702 — internal records; exports XMemGetWorkingSetStatistics/IsToolsMemAvailable/TransferMemory 886-925 and XMemVirtualQuery 927-963 — stated stand-ins.
- `E:\whiwhi\weave\console.cpp` shim_GetModuleHandleA/W 23-30, find_image_export 270-318, connect/disconnect_allocation_hooks 322-371, the 11 file shims 100-250, is_socket_library_start 382-388 and offline_replacement call 397-401 — connection choices, not map answers.
- `E:\whiwhi\weave\host_libraries.cpp` add_directory 25-41, GameInput/FidelityFX substitutions 66-79.
- `E:\whiwhi\weave\tools\boot_image.cpp` set_main_module_path 495-524, run_entry 526-547, package-folder setup 596-611, exception/vtable logging 165-489, shader-store preload 728-737, WHIWHI_WATCH watchpoint 710-727, memory statistics at end 905-917.

## Measurement-only code (logging, counting, rings) — not an answer to the program

- `E:\whiwhi\weave\tools\boot_image.cpp` g_watch_ring/remember_watch/report_last_watch 104-136, write_call_ledger 50-102, on_exception/print_place/record_cpp_exception 165-489, progress-stamp loop 741-889 — all read-only records.
- `E:\whiwhi\weave\loader.cpp` g_count_import_calls/g_history_slots 28-45, counting stubs 58-91, set_call_history_slots 328-338 — call counting for the game test (WHIWHI_CALL_LEDGER).
- `E:\whiwhi\weave\xmem.cpp` note/trace/tracef 74-111, WhiwhiXmemStatistics updates throughout, whiwhi_xmem_statistics 996-1003.
- `E:\whiwhi\weave\console.cpp` file trace note/trace 40-60 and kFileTraceLimit 21; `E:\whiwhi\weave\host_libraries.cpp` load-path log at 90-92.
- `E:\whiwhi\weave\d3d12_xs.cpp` logf inside D3D12ConfigureVirtualMemoryX 7684-7686 — one line, no behaviour change.
