# Audit 3 — command lists, allocators, queues, PresentX, frame pacing

**Summary:** MATCH 19 — OWN DESIGN 2 — MISSING 4 — MAP OUTDATED 4 — UNCLEAR 3.
**Most important:** (1) Console list slots 131/132/146 and queue frame-step slots 23/24 are described in the map but remain unimplemented stubs. (2) List slot 26 ResourceBarrier is forwarded as the 32-byte PC struct although the map measured a 24-byte console record and said it must be translated. (3) Several map/old-FINDINGS statements are stale: the wrapper now has a 0x1000 image area, device slot 81 now answers with measured times, and the weave's own present pacer is gone.

Sources: E:\whiwhi\docs\INDEX.md; E:\whiwhi\FINDINGS.md (Current state; entries 2026-11-26 "frames are recorded...", "the queue's method order", 2026-11-27 "the frame rhythm...", "the topology numbers", 2026-11-28 "a steady 30-frame rhythm", "the console's rectangle list answered", "the watchdog's and the frame pacer's last 10 s"). W = E:\whiwhi\weave\d3d12_xs.cpp.

---

## Command-list creation and the two list families

**1. Device slot 73 call shape and type translation.**
- Map says: `slot 73(device, &desc16, allocator, 0, &riid, &out)`; the description's first dword is the list type; the console identifier `c3827890-…` is asked for the five frame lists and the public identifier for the per-thread lists (COMMAND-LIST.md §1.1-1.3 lines 24-81; GRAPHICS-CALLS.md device table line 187).
- Weave does: `w_device_slot73` (W 5796-5841) reads `desc[0]` as the type, calls the PC device's slot 12 with the public list identifier and wraps the result as `kList`.
- Verdict: MATCH for the call shape and type.

**2. The three other description dwords and the console/public identifier.**
- Map says: `{0,2,1,0}`, `{kind,6,1,0}`; the console identifier is a distinct interface that needs console-only methods (COMMAND-LIST.md §1.1-1.3, §5.1 lines 188-191).
- Weave does: `(void)riid;` (W 5805); `desc[1..3]` are "not understood and not applied" (W 5835-5838); a non-zero fourth argument is taken as an initial pipeline state (W 5814-5822), while the map measured it as 0.
- Verdict: OWN DESIGN — "the other three numbers are not understood and not applied" (W 5836).

**3. The five frame lists: buffer-size methods 131 and 132.**
- Map says: immediately after creation each of the five lists gets slot 132 `(size,0,0,mask)` and slot 131 `(size,attributes,0,mask)`; answering them is required (COMMAND-LIST.md §1.2 lines 51-55, §5.2 line 192; COMMAND-LIST-ORDER.md §2.2 lines 194-195).
- Weave does: the list override table has no 131 or 132 (W 3061-3086), so `stub_thunk` answers E_NOTIMPL (W 820-825). The program does not check these results.
- Verdict: MISSING.

**4. The five frame lists: slot 9 close and submission.**
- Map says: slot 9 is called once per list right after creation; the five lists are never recorded into and only submitted (COMMAND-LIST.md §1.2, §1.4 lines 98-100, §3 line 138).
- Weave does: slot 9 = `w_list_close` (W 3064, 2858-2870); the same wrapper is used for all lists; no recording is done on them.
- Verdict: MATCH.

**5. Per-thread list pools (512 and 64) and one allocator per pool.**
- Map says: `fn 0x17f6ba0` creates one allocator and one list per entry; pool sizes 512 and 64; slot 9 is called on each new list (COMMAND-LIST.md §1.3 lines 72-81).
- Weave does: each slot-73 creation makes one PC list and wraps it (W 5825-5833); the pools are the program's own structures and are not touched by the weave.
- Verdict: MATCH (weave side of the creation); the allocator's own role is covered below.

**6. Argument of list slot 139 (record-into-list on behalf of a thread).**
- Map says: COMMAND-LIST.md §1.4 line 91 and COMMAND-LIST-ORDER.md §2.2 line 192 read it as "thread id" / "thread record pointer". A newer FINDINGS entry reads `(list, allocator, 0, 0)` and names it the console's way to start recording (FINDINGS 2026-11-26 "the queue's method order" lines 684-686).
- Weave does: `w_list_begin` (W 2808-2856) accepts `(allocator, 0, 0)` and answers with the PC list's `Reset(allocator, nullptr)`.
- Verdict: MAP OUTDATED — COMMAND-LIST.md §1.4 / COMMAND-LIST-ORDER.md §2.2 versus FINDINGS 2026-11-26 "the queue's method order".

## Command-list methods

**7. Slot 26 ResourceBarrier and the record size.**
- Map says: 12 sites, `(count=1, &block)`; the block is a 24-byte console record, the PC barrier is 32 bytes, "Any wrapper must translate, not forward the array" (COMMAND-LIST-ORDER.md §2.1 line 134; COMMAND-LIST.md §3 line 131).
- Weave does: `w_list_barrier` (W 1220-1240) copies the incoming array as `D3D12_RESOURCE_BARRIER` (32 bytes) and only translates the resource pointers.
- Verdict: OWN DESIGN — "The structures these three methods take are the public D3D12 ones; that the console's have the same layout is an inference from the shared method order, not something measured yet" (W 1217-1218).

**8. Slot 15 CopyBufferRegion.**
- Map says: `(dst, dstOffset, src, srcOffset, numBytes)` (COMMAND-LIST.md §3 line 132; COMMAND-LIST-ORDER.md §2.1 line 133).
- Weave does: `w_list_copy_buffer` (W 2720-2730) calls PC `CopyBufferRegion`, adding the placed-resource delta to both offsets.
- Verdict: MATCH (the delta is a stated placement detail, not a different answer).

**9. The "buffer full, emit this record" methods.**
- Map says: roughly 40 emit slots `+0xa0`…`+0x470` carry record-shaped arguments; the two design options are a real inline buffer decoded in Close/submit, or implementing the emit slots (COMMAND-LIST-ORDER.md §1 lines 92-99, §2.2 lines 137-185, §3 lines 249-253).
- Weave does: keeps write position equal to end (W 1179-1180) and implements only the public-shaped slots in the table (W 3061-3086); every other offset answers E_NOTIMPL.
- Verdict: MISSING for the emit-method vocabulary; the map itself marks the PC names unknown (U) and the runs so far reach only 13 list methods.

**10. The fields the program writes inside the list object.**
- Map says: fields at `+0x18`, `+0x30`, `+0x140`, `+0x141`, `+0x144`, `+0x344`, `+0x544`, `+0x554`, `+0x548` are read/written by the program; `+0x544`/`+0x554` are unconditional 32-byte writes (COMMAND-LIST-ORDER.md §1 lines 71-84, 106-119).
- Weave does: every `Wrap` has a zeroed `image_area` from 8 to `0x1000` and its own fields after it (W 699-706, 756-764); position and end stay zero (W 1179-1180); the layout is exported for the tests (W 7809-7816).
- Verdict: MATCH for the field space.

**11. The old "0x50-byte wrapper will be corrupted" warning.**
- Map says: on a `Wrap` of 0x50 bytes the writes at `+0x544`/`+0x554` are 1.3 KiB out of bounds and "will corrupt whatever the allocator put there" (COMMAND-LIST-ORDER.md §1 lines 106-119).
- Weave does: `kImageAreaEnd = 0x1000` with `static_assert` that weave fields start after it (W 699, 764); `whiwhi_d3d12_object_layout` reports `0x1000`, `0x18`, `0x30` (W 7809-7816).
- Verdict: MAP OUTDATED — COMMAND-LIST-ORDER.md §1 versus W 699-706.

**12. Slot 61 ExecuteIndirect.**
- Map says: six public-shaped arguments, console slot 61 while the public list has 59 (COMMAND-LIST-ORDER.md §2.1 line 135; GRAPHICS-CALLS.md §2.2c lines 227-228).
- Weave does: `w_list_execute_indirect` (W 2732-2774) calls PC `ExecuteIndirect`; signatures of unknown argument type are counted and not drawn (W 2743-2750).
- Verdict: MATCH (with the stated refusal of unknown signature types).

**13. The console-only list slots 71, 72, 74 and 146.**
- Map says: all four are called; 146 is a batch flush with 26+ sites; a thin shim for them would cover every call site (COMMAND-LIST.md §3 lines 135-137, §5.3 line 195; COMMAND-LIST-ORDER.md §2.2 lines 180-181, 193).
- Weave does: none of 71, 72, 74 or 146 is in the list table (W 3061-3086); all answer E_NOTIMPL through `stub_thunk`.
- Verdict: MISSING.

**14. The order of the public-shaped slots above 26.**
- Map says: §0 corrections give console 32=SetDescriptorHeaps, 33/34=root signatures, 35/36=root tables, 39/40=root constants, 43-46 root views, 47/48 index/vertex buffers, 50=OMSetRenderTargets; the older §3 text in the same page is explicitly corrected (COMMAND-LIST-ORDER.md §0 lines 23-56).
- Weave does: overrides at 32, 33, 34, 35, 36, 37, 38, 39, 40, 50, 51, 52 with argument checks (W 3073-3084; functions W 2045-2318).
- Verdict: MATCH with the corrected §0; note that §3 of the same page still holds the superseded reading.

**15. GRAPHICS-CALLS.md's "forwards slots 3..26 by the public order".**
- Map says: the weave forwards 3..26; slot 26 ResourceBarrier agrees, slot 61 is the surprise (GRAPHICS-CALLS.md §2.2c lines 225-232).
- Weave does: slots 3..8 are forwarded; 9, 12-16, 20, 25, 26 have checked handlers at the public slot numbers (W 3061-3072).
- Verdict: MATCH in slot numbering (the barrier-size caveat is entry 7).

## Allocators

**16. Allocator creation and console slot 9.**
- Map says: device slot 9 creates allocators with the public argument order; they are released at teardown; no allocator Reset is found (COMMAND-LIST.md §4.1 lines 150-162). A newer finding reads allocator slot 9 as `(allocator, function, context)` — the program names a function that cuts command-buffer memory out of its own frame memory (FINDINGS 2026-11-26 "the queue's method order" lines 681-683).
- Weave does: device slot 9 wraps a real PC allocator (W 7638); `w_allocator_memory_function` (W 2791-2806) keeps the function and context on record and never calls them.
- Verdict: MATCH with FINDINGS (the map's §4.1 does not name allocator slot 9).

**17. No allocator Reset.**
- Map says: no allocator `Reset (slot 8, +0x40)` was found; allocators exist only to be handed to list creation (COMMAND-LIST.md §4.1 line 162).
- Weave does: the PC allocators are never reset; the comment records that the PC device's command memory therefore grows as the program runs (W 2814-2817).
- Verdict: MATCH (known limit stated in code).

## Queues, submission and presentation

**18. Queue slot 35 submission.**
- Map says: `(count, &list(s), object from 0x75e0e88, flags)` with flags 0 and 3, returns HRESULT; PC `ExecuteCommandLists` is never called directly (COMMAND-LIST.md §4.2 line 171; GRAPHICS-CALLS.md §2.3 lines 236-245).
- Weave does: `w_queue_submit` (W 2973-3025) checks count 1..256 and last 0 or 3, closes lists still recording, calls the PC queue's `ExecuteCommandLists`, and ignores the token and last number.
- Verdict: MATCH (with the stated limits).

**19. Queue slot 32 PresentX.**
- Map says: `(plane count, plane records, present parameters)` at `+0x24824c1`; a plane record is 0x48 bytes (COMMAND-LIST.md §4.2 line 172; GRAPHICS-CALLS.md §2.3 line 239; FINDINGS 2026-11-26 lines 729-737).
- Weave does: `w_presentx` (W 7391-7539) reads the first plane, copies the named PC texture into a swap chain on the program's own window and presents it; only the first plane, no rectangle/colour-space/parameters (W 7096-7099).
- Verdict: MATCH (with stated limits).

**20. Queue slot 18 timestamp/clock call.**
- Map says: `(queue, &out8)` at `0x24841a6`, the number becomes a floating-point factor (COMMAND-LIST.md §4.2 line 173; GRAPHICS-CALLS.md §2.3 line 241).
- Weave does: `w_queue_timestamp_frequency` (W 2776-2789) calls the PC queue's `GetTimestampFrequency`.
- Verdict: MATCH.

**21. Queue slot 31 CopyPageMappingsBatchX.**
- Map says: slot 31 on the pool queue, `(batch count, batches, pool address, pool size in pages, 0)`; the weave records it exactly and nothing reads the record (GRAPHICS-CALLS.md §2.3 lines 238, 247-259).
- Weave does: `w_queue_slot31` (W 7049-7080) validates the pool against slot 74's registration and calls `apply_page_mappings` (W before 7047).
- Verdict: MATCH (recording only, as the map states).

**22. Queue slots 23 and 24 (frame step).**
- Map says: `+0xb8` `(0)` and `+0xc0` `()` at `0x249009f`/`0x24900b4`, called by the frame step (COMMAND-LIST.md §4.2 line 174; GRAPHICS-CALLS.md §2.3 line 240).
- Weave does: the queue wrapper forwards only slots 3..7 and overrides 7, 16, 18, 31, 32, 35 (W 3040-3046); slots 23/24 answer E_NOTIMPL.
- Verdict: MISSING.

**23. The third argument of queue slot 35 (object at 0x75e0e88).**
- Map says: a field of the submit manager set from a type-3 command entry; its meaning is U — fence or frame-event handle (COMMAND-LIST.md §4.2 lines 180-182).
- Weave does: the parameter is named `token` (W 2986) and is logged but not used (W 3020-3022).
- Verdict: UNCLEAR — the map leaves it open and the code does not settle it; a log of its own vtable calls would be needed.

**24. Queue slot 30 as a present call.**
- Map says: MAP.md §4.7 line 276 names "queue slot 30/32 (PresentX)", but GRAPHICS-CALLS.md §2.3 line 239 and COMMAND-LIST.md §4.2 line 172 name only slot 32.
- Weave does: only slot 32 is overridden (W 3045); slot 30 answers E_NOTIMPL.
- Verdict: UNCLEAR — the map contradicts itself; which slot the program actually uses for present is not settled by these documents.

## Frame clock, frame-event path and pacing

**25. Device slots 78, 79, 80 (interval, schedule, wait).**
- Map says: frame pacing is on the device; slot 79 `(2,0,0,0,0)` and slot 80 `(0,0xffffffff,0,0,&out)`; the capability probe asks 78/79/80 as booleans (COMMAND-LIST.md §4.2 lines 176-178; MAP.md §4.7 lines 275-277).
- Weave does: `w_set_frame_interval`, `w_schedule_frame_event`, `w_wait_frame_event` (W 6005-6039, 6041-6059, 6108-6179) keep a clock on `QueryPerformanceCounter` and sleep until the frame event; all stated choices are listed at W 5849-5860.
- Verdict: MATCH with documented design choices (frame event times, token rule, timeout answer).

**26. Device slot 81 frame statistics.**
- Map says: MAP.md §4.7 line 275-276 lists slot 81 (GetFrameStatisticsX) as part of the frame-event path. An older FINDINGS entry called it "not answered" (FINDINGS 2026-11-26 line 746-747; 2026-11-27 line 1918).
- Weave does: `w_device_slot81` (W 6061-6106) writes the measured present and display times into the program's records and answers S_FALSE when none were measured.
- Verdict: MAP OUTDATED — FINDINGS 2026-11-28 "the watchdog's and the frame pacer's last 10 s" line 3059 (63 of 886 answered with a display time) versus the older "not answered" entries.

**27. Pacing at present: one picture per frame-clock interval.**
- Map says: an older entry describes a pacer of the weave's own that waits for the next unused interval (FINDINGS 2026-11-26 lines 739-744, 756-757).
- Weave does: `w_presentx` has no sleep or wait — "a picture is shown when the program presents it (no rhythm of the weave's own: the program keeps its own timing)" (W 7098); the waits are in `w_wait_frame_event`.
- Verdict: MAP OUTDATED — FINDINGS 2026-11-27 "the frame rhythm and the frame pacer" lines 1915-1917 removed that pacer; FINDINGS 2026-11-28 "a steady 30-frame rhythm" lines 2620-2626 measure the current cadence.

**28. The watchdog is not on the frame-event path.**
- Map says: nothing in the watchdog cluster names a device, queue, frame event, fence or pacer; the watchdog watches the loop, it does not drive it (MAP.md §4.7 lines 273-284).
- Weave does: the frame clock and the frame ledger never touch the watchdog; only `rhythm::note_submit` calls `listen_beat()` on the process clock (W 164-169).
- Verdict: MATCH (the frame calls are answered without reporting progress to the watchdog).

**29. The relay is liveness, not cadence / one-system coupling.**
- Map says: one block in weave code stalls frames and drains the watchdog's budget at the same time (MAP.md §4.7 lines 279-282).
- Weave does: `sleep_until_us` inside `w_wait_frame_event` (W 5881-5893, 6159-6170) is exactly such a block; no watchdog progress is reported from it.
- Verdict: MATCH.

**30. Rectangle list topology 0x11.**
- Map says: 0x11 is the AMD rectangle list, 3 corners written and the fourth left to the hardware; the PC has no rectangle mode (COMMAND-LIST-ORDER.md §7 lines 357-366; FINDINGS 2026-11-27 topology entries).
- Weave does: `w_list_topology` (W 2346-2395) sets a triangle list and flags `rectangles`; `w_list_draw` (W 2594-2625) sets a rectangle pipeline from namespace `rectangles` around the draw and restores the program's pipeline.
- Verdict: MATCH with the newer answer in FINDINGS 2026-11-28 "the console's rectangle list answered" (runs 13:47/13:50/13:52); the map describes the problem, not the implemented answer.

**31. Quad list topology 0x13.**
- Map says: 0x13 is AMD's quad list, what is drawn not read (COMMAND-LIST-ORDER.md §7 line 367).
- Weave does: `public_topology` (W 2350-2352) does not include 0x13; such a topology makes `topology_known=false` and draws are held (W 2385-2394).
- Verdict: UNCLEAR — the map does not describe an answer for 0x13 and the code holds its draws; what a run would need is a read of one 0x13 draw's vertices.

**32. Window made fullscreen from outside.**
- Map says: the program handles no window messages; a script makes the window fullscreen from outside and the manifest makes it scaling-aware (INDEX.md lines 112-114; FINDINGS 2026-11-28 "the window in front" lines 2637-2644, "the screens plugged anew" lines 2692-2700).
- Weave does: `scripts\fullscreen_window.ps1` (whole file, 1-191) finds `sgaWindowClass`, takes the program's screen from `EnumOutputs(0)` in the program's log, sets a frameless popup over the whole monitor, brings the window forward and logs changes until the process ends.
- Verdict: MATCH (an outside script; no change to the program or the weave).

---

## Code in this area not described by the map (whole functions / namespaces)

- `w_queue_execute` (W 1200-1215): translation of queue slot 10 `ExecuteCommandLists`; it is not registered in any vtable (the queue table W 3040-3046), while the file header (W line 13) still says slot 10 is forwarded. Dead code in the current weave.
- `w_list_copy_texture` (W 1242-1259): list slot 16 `CopyTextureRegion`; the map tables name only slot 15 (`CopyBufferRegion`).
- `w_list_draw` (W 2594-2625): list slots 12, 13 and 14 (draw, indexed draw, dispatch), with the pipeline and topology checks.
- `w_list_set_heaps`, `w_list_root_signature`, `w_list_root_table`, `w_list_root_constant(s)`, `w_list_set_render_targets`, `w_list_clear_depth`, `w_list_clear_target` (W 2043-2318): slots 32-40 and 50-52; FINDINGS 2026-11-26 names some of them, the map's command-list tables do not.
- `w_allocator_memory_function` (W 2791-2806): allocator slot 9; described in FINDINGS 2026-11-26, not in COMMAND-LIST.md §4.1.
- `namespace rectangles` (W 2425-2592): recipes kept from device slot 86 streams, `rectangle_geometry_shader`, and the made-pipeline/cache maps; the map describes 0x11 but not this answer.
- `VkSurfaceFactoryInterface`, `VkSwapChainInterface`, `VkSwapChain1Interface`, `WindowSurface` (W 7100-7203) and `presenter_start` (W 7256-7323): the swap-chain interfaces and creation used by PresentX, named only generally in the map.
- `wrap_object` / `fill_vtable` (W 809-825, 1150-1188): the generic vtable builder, overrides and `stub_thunk` E_NOTIMPL answer.
- `whiwhi_d3d12_object_layout` (W 7809-7816): export that reports the image area and list offsets to the tests.

## Measurement-only code (not an answer to the program)

- `namespace rhythm` (W 113-170): once a second, counts presents, frame waits and waited time, submissions and lists handed to queues; writes one log line and calls `listen_beat()`. Counts only.
- `frame_ledger` and the frame ring (W 5944-6003): first 1,500 frame calls to the log plus a 4,096-line in-memory ring written at the fault (`report_last_frames`, W 5963-5984). Answers do not change.
- `FrameTime` ring and `note_frame_presented` / `note_frame_shown` / `frame_time_of` (W 5895-5942): keeps the measured present and display times; these values do feed device slot 81, so this record is both measurement and the store behind that answer.
- `log_picture_numbers` (W 7325-7389): counts the exact pixel values of the presented picture at selected presents; numbers only, nothing of the picture is kept.
- The `want(...)` / `few(...)` logging calls spread through the list, queue and frame functions: recording of paths and first-use messages, not answers.


