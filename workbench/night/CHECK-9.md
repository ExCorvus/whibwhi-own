# CHECK-9 - second reader on FLOW-9 (who asks for the two pieces)

**VERDICT: GO WITH CHANGES** (the measurement is still needed, the place is right, no lock trap. But the line's words
claim two things the code does not know, and the entry slot should be named as well as the return address.)

Marks: MEASURED = log/file, CODE = source, INFERENCE = my reading. Paths: weave\d3d12_xs.cpp unless said otherwise.

## 1. Entry points that can open a NEW part (CODE)
1. span_heap (9643) has three callers: slot 133 buffer (10258), view_buffer (10351), pc_address_of (9723).
   view_buffer is called from device slot 70 type 1 (11946), list slot 48 (4729) and pc_address_of's pool branch (9729,
   which never opens a new part). pc_address_of is called only from device slot 17 (9803). Nothing else (grep, whole weave).
   Texture views (slot 70 type != 1, file_textures::answer 11811) and placed textures (10247) never reach span_heap.
2. The program's call paths that can open a part: device slot 133 (buffer), device slot 70 (buffer view), device slot 17
   (constant view), command list slot 48 (vertex buffers; only with WHIWHI_FIRST_WAY=1, 5244-5245).
3. Narrowing for the two pieces: list slot 48 was not answered in run 06:18 (run.err 1685 "command list: method slot 48
   ... not provided yet", MEASURED). Slot 17 opens only when Windows says MEM_COMMIT at the start address (9797-9798) and
   refuses page-record pages first (9794) (CODE); Windows said "reserved" for both pieces (run.err 9882/9886, MEASURED).
   So: a slot 133 buffer or a slot 70 buffer view (INFERENCE, from code + log). Neither prints its address after the
   first 8 calls (10227, 11948 only on failure, and vkd3d answered success).

## 2. What the logs already say (MEASURED)
4. 06:18: run.err 9879-9886, vkd3d thread 0x9bb8; 05:55: 10153-10158, thread 0x1234. Same order both times: 131,072 at
   X+0x10000 first, then 65,536 at X. No weave line names 0x14521b6/7..., the thread (39864 or 4660 in decimal), or a
   slot 133 / slot 70 call there. Nearest weave lines (9868-9869 "[file textures] view 470/473", 9887 "a view not
   answered") are texture views, which never reach span_heap (point 1); order across threads is INFERENCE.
5. One thing the logs do show: in both runs the pieces start 0xE0000 above the page-record address of texture-view kind 22
   (06:18: 0x14521a80000, run.err 4820; 05:55: 0x1f78c340000, run.err 4817). Same place in the view twice; it does not
   name the call. **The measurement is still needed.**

## 3. The stack walk (CODE + MEASURED)
6. The boot way registers the image's exception table (weave\loader.cpp 571-584, RtlAddFunctionTable). Even so, the
   record says Windows' walk stops at the first frame of the image (d3d12_xs.cpp 523-524, run 19:57). MEASURED that it
   does include that frame: run-20261130-034047 run.err 9907, fault_report.cpp 526's RtlCaptureStackBackTrace gives
   d3d12_xs.dll frames ... then exactly one "image+0x2479a8d", the same call site slot 86 prints ("returns to
   0000000142479A8D", run 06:18 9851). So the plan's "first return address in the image" will be found. Use about 16
   frames, and print "no frame in the program's image" if none is found.
7. Simpler and better: a thread_local {entry name, _ReturnAddress()} set at the top of w_device_slot133, w_device_slot70,
   w_device_slot17 and w_list_vertex_buffers (only if measuring()), cleared on return (a small guard), read in the
   note. About 10 lines, no walk, and it names the ENTRY SLOT too, which the walk does not (d3d12_xs.dll offsets change
   with every build). thread_local is already used (143, 1568, 1702, 5568). Recommendation: thread_local; keep the
   walk only as the fallback when the tag is empty.

## 4. Order and locks (CODE)
8. The forward declaration is already there: 2202 declares address_kind ("defined below, after span_heap"). Do not add a
   second one.
9. program_image::holds is defined at 7131, before span_heap. g_base is set when the device is made (7111), before slot 133.
10. No deadlock: at the planned point (before 9668) span_heap has released g_spans_lock (9654); no caller holds it
    (pc_address_of takes it only after, 9733; view_buffer released g_view_buffers_lock at 10349). address_kind takes
    g_spans_lock shared, then g_view_pages_lock shared (13359); apply_page_mappings holds that one (12417) but never
    reaches span_heap. logf has one mutex (93), taken after both are released. measuring() is cached (111-117).
11. The counters (32 / 8) are touched from several threads: make them std::atomic, as the file does elsewhere.

## 5. Wording and traps
12. "opened ... for the first time" is not what the code knows: span_heap opens a new part whenever no kept part holds the
    WHOLE range (9647-9653), so pages may already be open in another part (CHECK-7 point 7). Write "a new part opened".
    Whether it overlaps an open part is the separate overlap step CHECK-7 left for ExCorvus; do not add it on your own.
13. "before: <kind>" puts the weave's own sorting into the line. address_kind checks the page record only for the FIRST
    64 KiB page (13360, address >> 16), and "(no page record for it)" (9709) means only that. At this point it can never
    say "already open" or "pool" (both ruled out just above). Better raw: "the page record names its first page: yes
    (pool page N) / no" (address_kind already gets pool_page at 9699-9700); Windows' own numbers come from the fork's
    line. That keeps it out of the heaps trap (no sorting memory into kinds; CHECK-7's "raw numbers only").
14. Print the thread as vkd3d does (hexadecimal, GetCurrentThreadId). The weave line is written on the same thread just
    before vkd3d's ERR lines, so the pairing becomes MEASURED, not INFERENCE. Use the words other lines use: "returns to
    image+0x..".
15. Missing in E: the docs/SEQUENCE.md entry for this strand (its own commit, one file each), and a measure/ script when
    the call site is later read in the exe (rule 13). Nothing else found that is own design or stacked; the plain run
    does not change (everything behind measuring()).
