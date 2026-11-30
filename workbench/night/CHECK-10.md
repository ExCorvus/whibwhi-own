# CHECK-10 - second reader on FLOW-10 (buffers in the view for the graphics side only)

**VERDICT: GO WITH CHANGES** - the place (span_heap) and the arithmetic are right, no lock trap. Changes: the cache in
view_buffer must not hand out a buffer on old pool pages to a NEW view (point 6), the trigger must match what B6 promises
(point 4), slot 133 is reached too and must be said (point 7), and slot 17 is not measured (point 8).

Marks: MEASURED = log/file, CODE = source, INFERENCE = my reading. File weave\d3d12_xs.cpp unless said otherwise.

## 1. The one place (CODE)
1. span_heap (9731) is the only place where the weave decides which PC memory a program address names for buffers.
   Callers: view_buffer (10444), pc_address_of (9814), device slot 133 (10351). view_buffer is called by slot 70
   type 1 (12040), list slot 48 (4757) and pc_address_of's pool branch (9820). Texture paths never reach it.
2. Pool page numbering: pool page N = pool offset N x 64 KiB. Same in through_page_record (10617:
   `(pool_page << 16) + in_page`, bounded by g_pool_bytes at 10618) and in the queue slot 31 comment (12449). The
   textures read that way were seen right on screen by ExCorvus (FINDINGS 3464), so MEASURED by picture.
   (g_pool_heap, first pool page x 64 KiB + (address & 0xFFFF)) names the bytes the record names - CODE.

## 2. view_buffer and pc_address_of with the pool heap (CODE)
3. view_buffer (10448-10460): delta = offset & 0xFFFF = address & 0xFFFF; placement offset = first pool page x 64 KiB,
   always 64 KiB aligned. Width bytes + delta ends at most at (last pool page + 1) x 64 KiB if all pages are named and
   follow each other. vkd3d refuses only past the heap (E:\vkd3d-fork\libs\vkd3d\resource.c 4908). Add in
   pool_place_of the same bound through_page_record has: offset + width <= g_pool_bytes, and g_pool_heap != nullptr
   (slot 31 checks the pool size only when slot 74 came first, 12551-12556). Both measured views start on a 64 KiB
   boundary (delta 0), so slot 70's element check (12049-12061) does not come in.
   pc_address_of: span_heap returns g_pool_heap -> view_buffer branch (9818-9821) - works; span_heap is asked twice
   (once there, once in view_buffer), harmless.

## 3. The trigger and B6 (CODE + MEASURED)
4. D enters the record road only when the FIRST page is named. B6 promises "if a page of the range is not named ... no
   take-over is asked of the driver". With D, a range whose first page is not named still goes to the driver
   (9759), the empty reserved range again. Either say in B6 "a range whose first page the record names", or decide the
   road by any named page. Raw numbers, no sorting by Windows' state (heaps trap).
5. MEASURED (run-20261130-070413 run.err 10402/10407): view page 0x2423fff0000 -> pool page 14350, the next one
   0x24240000000 -> 14348. The pool pages under these two neighbours do NOT follow each other upward. The second page
   of the 118,064-byte view (0x24240010000) is not measured. The refusal of E may well be what the next run shows;
   the plan says so - keep that honest.

## 4. Later changes of the record (section C) (CODE)
6. C says an EXISTING view keeps the old pages. But view_buffer's cache (10434-10441) is keyed by (program address,
   bytes) and is checked BEFORE span_heap: after the record changes, a NEW slot 70 / slot 17 at the same address gets
   the old PC buffer, on the old pool pages. That is not a console behaviour and C does not say it. Fix at the source:
   for the record road, keep the buffer per pool place (heap, placement offset, width) - look the record up first,
   take a kept buffer only if it lies on the same pool pages. Then only descriptors written earlier stay behind,
   which C counts.
7. Counting as the texture path does (page_shown 11173 / page_taken_away 11166) is honest and enough for this step.
   The only public road that follows page changes is a reserved resource + UpdateTileMappings onto the pool heap; in
   vkd3d that is a sparse buffer (resource.c 207-211: SPARSE_BINDING/RESIDENCY/ALIASED; no CAPTURE_REPLAY flag in the
   fork, grep). Rule 7 bans only sparse WITH capture-replay, but sparse buffers have never run on the owner's driver:
   that road is ExCorvus's decision, not recommended here. It would also be the only road for pages that do not follow
   each other (point 5); worth one sentence in E.

## 5. Locks (CODE)
8. No road takes them in the other order: apply_page_mappings holds g_view_pages_lock exclusive (12511) and calls
   page_shown / page_taken_away (g_pages_lock, leaf, 11063); file_textures takes g_pages_lock alone (11868) and reads
   the record without it (11822). span_heap is never called with g_view_pages_lock or g_spans_lock held (callers
   hold nothing at 9814, 10351, 10444; note_new_part reads the record outside locks, 9712).
9. TRAP: inside pool_place_of read g_view_pages directly; do NOT call whiwhi_d3d12_view_page (13452) while holding the
   lock shared - it takes it shared again, and an SRW lock taken shared twice on one thread can deadlock when
   apply_page_mappings waits for it exclusive (public SRWLOCK documentation: not recursive).
10. The new mutex: taken only under view-pages (shared in pool_place_of, exclusive in apply_page_mappings), never with
    g_pages_lock held - keep it a leaf like g_pages_lock. Write the word (logf, mutex 93) after all locks are released.

## 6. Slot 133, slot 17, texture path
11. Slot 133 (10351) goes through span_heap too, so the change reaches it; the plan does not say so. MEASURED: in
    07:04 every part whose first page is not committed is written (up to 32): only two, both slot 70; no slot 133 at
    a view address in any of the 23 runs of 11-30 ("page record names its first page: yes" only in 070413). The same
    bytes are the right answer there too, but such a buffer is marked over_image_memory (10386): Map answers the view
    address (12369-12371), where the processor has no memory (INFERENCE: the program does not map it; not measured).
    Say in D that slot 133 and list slot 48 take the same road, unmeasured.
12. Slot 17: the refusal at 9886 never fired in the 23 recorded runs of 11-30 (grep "is not built": 0) - unmeasured.
    If it goes: keep the `rounded <= 0xffffff00` guard; the rounded range (9893) is checked page by page by
    pool_place_of, so a tail on an unnamed page is refused honestly - CODE, right. Its failure line (9897) would then
    say "could not be opened on the PC device", wrong for a record refusal; and the comment 9863-9866 must change.
    Smaller: leave slot 17 for a step where it is seen. Either way, say it.
13. file_textures is not touched by D (only apply_page_mappings gains a count beside its calls). OK.

## 7. Wording / assumptions
14. B2 "the program (its processor threads) writes the buffer's bytes" is INFERENCE - who writes these two buffers is
    not measured. B4 (the console's page tables) is INFERENCE from the call's public name. Mark both.
15. A "Windows: reserved memory, no access": the piece says protect 0x0; "no access" (0x1) is the allocation's
    protection (FINDINGS 4775-4776). Write it that way.
16. Stale words: queue slot 31's first-call line (12563) says "Nothing reads this record yet" - now two readers.

## 8. Log lines
17. Few enough: four lines, one per reason, powers of two. The record road appears only after the UI stop in the
    measuring run (MEASURED, 07:04), the plain run likely prints nothing. game_test.ps1 judges lines matching
    'not provided|answered not implemented' (140), 'exception 0x', 'watchdog', 'still running after' (121-123):
    keep those words out of the new lines.
