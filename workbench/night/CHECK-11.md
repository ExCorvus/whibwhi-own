**VERDICT: GO WITH CHANGES.** Bug 1's bound is correct and gives the same result as walking every page. Bug 2 needs
one more guard (finding 6). The comment in section C says more than its cited entry holds (finding 10).

CHECK-11, second reader on FLOW-11, read only. MEASURED = log/file, CODE = source, INFERENCE = my reading.
"d3d" = E:\whiwhi\weave\d3d12_xs.cpp in the working tree now (the plan is already partly written there).

## 1. Bug 1: the page bound (record_road)
1. Sufficient (CODE). g_view_pages is written only in the show branch (d3d 12740), where widen() runs under the
   exclusive lock. Erase (12749) need not shrink the bound: it only has to contain every page named now. So no page
   outside [g_low, g_high] is named, and a range that misses it gets named = 0 (kNone), as with the full walk.
2. Same result as the full walk (CODE, 12574-12590). `pages` is still the full count; the in-a-row check uses the
   absolute index (page - first); first_pool_page is taken only at page == first. Pages past the bound are unnamed,
   so named != pages and "only some" comes first, as before: same reason, same words. kOnPool needs named == pages,
   so the g_under loop (12605) is bounded too. The last page (12565) and the pool-end check (12599) cannot wrap.
3. Not changed by the plan (CODE): a range in the view for the graphics side only where the record names nothing
   now still goes to the driver (kNone, two memories), as in step 10. A question for ExCorvus, not this bug.
   Ordinary memory cannot lie inside the reserved view, so it never overlaps the bound.
4. Bounded but long (INFERENCE): up to g_high - g_low + 1 pages, so up to 393,216 lookups under the shared lock
   for a 24 GiB view, on calls that include list slot 48 at every draw. Optional, same result: stop once named > 0
   and one unnamed page has been seen (from then on it is always "only some").
5. Other loops on a program-given size: none unbounded (CODE).
   - file_textures 11886 (whole ≤ 1 GiB, 11830) and through_page_record (10666, stops at the first unnamed page).
   - note_new_part (16 stack frames); view_buffer and span_heap (their own lists only).
   - Wrapping without a loop, from before the night: `address + bytes` in span_heap (9777, 9785, 9795) and in
     address_kind. A wrapped size can match a span or the pool, and vkd3d then refuses the too-long buffer.
   - apply_page_mappings (12728-12760) checks each limit (2^22 batches, ranges, pages) but not their product; since
     the night each page also takes a mutex.

## 2. Bug 2: views of a texture in rows
6. **Change: refuse typeless view formats** (CODE). d3d 11654 `view_format == texture_format` lets a typeless
   texture in rows be viewed in its typeless format, which is not a valid shader view. Typeless formats can reach
   rows (xg_xs.cpp 65-94 gives formats 1, 27 and others bits > 0). Use
   `!typeless_format(view_format) && view_format == texture_format`. With the fork's flags = 0 (resource.c
   4447-4463) such a texture can then never be viewed, which is right for Vulkan. Formats seen in rows: 65, 61, 29,
   28, 41, 2, none typeless (MEASURED).
7. over_image_memory = "in rows" among placed_textures (CODE). Set at 10255 (texture in rows, before note at 10256)
   and at 10425 (a slot 133 buffer, never noted); the committed path (10329) never sets it; default false (896).
   Written before note() publishes the wrapper, read under the list lock while the wrapper lives: safe. Optional:
   a field of its own, since over_image_memory also steers GetDesc (12473 ff.) and Map (12434 ff.).
8. The rest of placed_view_fits holds for the linear image (CODE; Vulkan rules, INFERENCE): format 0 becomes the
   texture's own (11645); a 2D-array view of a one-layer 2D image is valid; a cube needs six slices, so refused;
   levels and slices go through `beyond`; samples are 1. Not checked for any kind: PlaneSlice ≠ 0 on a colour
   format is invalid. Small; add `PlaneSlice == 0`.
9. Outside the plan (INFERENCE, low): the fork never asks whether the format can be sampled as LINEAR (resource.c
   4458-4465). A texture in rows has no STORAGE usage, so a slot 19 writable view would be invalid, but the
   program would not ask one of a resource made without the writable flag.

## 3. The comment in section C (d3d 10438-10445)
10. **Change: it says more than the cited entry** (MEASURED). FINDINGS.md 4623-4626 records only that the GetDesc
    answer becomes the view's block A, through fn 0x4ecc800. It does not say fn 0x501f530 hands over "block B and
    the destination", or name "+0x230" (that is slot 70 × 8, arithmetic). Better citations for the caller: FINDINGS.md
    4047 (2026-11-29, every view asked from one place, returning to image+0x4ecc821) and 4819/4831 (07:04). No
    measure/ script repeats the fn 0x501f530 / 0x4ecc800 reading (descriptors.py covers only fn 0x4ecc830); rule 13
    wants one, or the words "not repeated by a script".
11. The compiler measured the public view description, not that block B is it. That came from the old map and from
    its use in runs, as did "+0x28 is the GPU address". Say both.
