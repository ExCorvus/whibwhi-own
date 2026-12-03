# CHECK-13 - second reader on FLOW-13 (a texture placed in the view for the graphics side only, on the pool's own pages)

**VERDICT: GO WITH CHANGES.** The place (slot 133), the locks and the offset arithmetic are right. Changes needed: the fork
must know that the pool heap's memory really is the imported memory (8), destroy must give the heap back and free the
object (10), what happens after kOnPool when the fork refuses must be written down (5), the refusal wording must not be
shared with buffers (4). Also: "not in a row" is a likely outcome and belongs in D (14).

Marks: MEASURED = log/file, CODE = source, INFERENCE = my reading. Weave = E:\whiwhi\weave\d3d12_xs.cpp, fork = E:\vkd3d-fork\libs.

## Weave
1. Locks are fine (CODE). texture_in_program_memory is called only from placed_texture (10305), which is called only from
   w_device_slot133 (10379), and that one holds no lock. place() takes g_view_pages_lock shared, then g_under_lock (12577, 12617);
   apply_page_mappings takes them in the same order (12744, 12658). Call the fork only after place() has returned.
2. The arithmetic is right (CODE + MEASURED). place() gives offset = (first pool page << 16) + (address & 0xFFFF) (12606),
   pool_address = g_pool_address + offset (12625), so heap_offset = pool_address - g_pool_address keeps the address's place in
   its page. The pool starts at 0x1f02b480000, on a 64 KiB boundary (run.err 293). All nine addresses end in 0x40000, so they start
   0 bytes into a page. Bytes = rows x height is the image's own need, as measured: "the image needs 2073600 / 8294400" (1225,
   1233). So the named pages cover the whole image.
3. g_under (CODE). place() adds the pages to g_under BEFORE the fork is asked (12616-12620). If the fork then refuses, those pages
   stay marked and later changes are counted "under a buffer placed through the record" with nothing there. g_under also never
   shrinks when a texture is released. Either mark the pages only after the fork has said yes (split look-up from marking), or
   write this down in C. The same gap already exists for a buffer whose CreatePlacedResource fails after span_heap.
4. record_road::say (12630-12654) for kRefused: "said once" is keyed only by the reason text, shared with buffers. So a texture's
   refusal is silent if a buffer already gave that reason (and the other way round). Its words "no memory is opened for them"
   are also wrong for a texture, which does get a PC texture of its own. Give the texture its own line. Also say in B/C that the
   answers differ: a buffer refused there makes the program's call fail (span_heap 9750-9752), while a texture gets an empty
   PC texture of its own. That difference is ExCorvus's to decide.
5. kOnPool, then the fork refuses (wrong memory type, alignment, bind): the plan does not say what follows. Write it: the fork's
   ERR, a weave line, then a PC texture of its own. Do NOT fall through to on_memory: the driver would only refuse the reserved
   range again, and that reads as the old case.
6. A view by address (file_textures::answer 11762-11781): once the record names the page at the address, the view goes to the
   archive road (layout 0x105 check), not to named_placed. So a view by address of such a texture would not name it. In the
   10:14 log no view by address of the nine was asked (MEASURED: 25 "names the texture the program placed" kind lines, under
   the cap of 32 at 11711, none at 0x1aca...; no "behind a page record too" line). Say this in D.
7. If the "as for a texture on memory" wrapper also copies g_in_memory/lens::in_memory (10258-10265): they read title_address.
   The processor cannot read there, so the picture count skips it without a word (13138). tell_shown_resource (2271-2278)
   would say "its bytes lie in the program's memory". Either give them the pool's own address for the same bytes, or leave
   them out. Say which. Map answers the view address (12439-12443). The 10:14 log has no Map of these textures ("Map asked":
   0 lines), so the program did not ask for one there.

## Fork
8. (the most important) The heap carries no mark of where its memory came from. If the host import fails,
   vkd3d_import_host_memory falls back to vkd3d's own memory (memory.c 1317-1336), and cpu_address is still set to host_ptr
   (1716). Binding an image with the HOST_ALLOCATION handle type to memory that was NOT imported is allowed by Vulkan: that
   rule only covers imported memory. So the texture would silently sit on a second memory. Mark the allocation when the import
   succeeds (memory.c, one more fork file) and refuse without that mark. MEASURED: the 10:14 log has no "was not taken over"
   line; fork 2f0934f2 already prints that line.
9. Offset into the heap's VkDeviceMemory (CODE). A host-pointer heap is never sub-allocated (memory.c 2300) and never padded
   (padded_bda needs !host_ptr, 1545), so allocation.offset = 0 and realignment_offset = 0. The plan's sum equals heap_offset,
   so the formula is right. Public Vulkan rules for vkBindImageMemory2 that the plan already covers: the HOST_ALLOCATION handle
   type in VkExternalMemoryImageCreateInfo (as at resource.c 4443-4445); the heap's vk_memory_type inside the image's
   memoryTypeBits (measured 0xaa for these images, 1225; the pool's own type not measured); the offset a multiple of the
   alignment; offset + size within the memory. Missing from the plan: ask vkGetImageMemoryRequirements2 with
   VkMemoryDedicatedRequirements, and refuse when the image needs memory of its own. Binding an image at an offset inside
   one large host import has never run on this driver (step 10 did buffers only). If the driver fails, rule 7 applies:
   FINDINGS first.
10. Destroy (resource.c 4033-4099). create_borrowed sets PLACED|EXTERNAL (4372). If the new flag simply falls through,
   destroy returns at 4054 before the heap is given back (4095): the heap leaks. The new branch must destroy the image, then
   private_store_destroy, d3d12_heap_decref and vkd3d_free(resource). TRAP: never also set XBOX_ON_MEMORY on this object.
   Its branch frees mem.device_allocation (4050), and if mem is sliced from the heap that is the pool's own memory. Found on
   the way, not part of this step: the existing ON_MEMORY branch never frees the object or its private store (CODE).
11. Fill object->mem with vkd3d_memory_allocation_slice(&object->mem, &heap->allocation, heap_offset, size) (vkd3d_private.h
   896). Then the aliasing check (command.c 5541-5546) sees this texture over the same pool memory as the step-10 buffers.
   Searched: resource->heap is read only in destroy and create_placed (resource.c 4090-4096, 4816); residency only for
   COMMITTED (934, 4310); GetHeapProperties answers DEFAULT for EXTERNAL (2881). Nothing else conflicts.
12. The pool heap is "buffers only" (device.c 7580), and upstream says CPU-visible textures are never placed on a heap
    (memory.c 2454-2457). The new function goes past d3d12_resource_validate_heap. That is the fork's own offer, as
    texture_on_memory already is; write it plainly in C. The declaration goes in vkd3d_private.h (as at 1674) and main.c
    (1363-1371). The weave needs GetProcAddress with "as before" when the export is missing (an old d3d12core.dll in the port).

## Record, place, wording
13. Placement time (INFERENCE). On the Windows console the GPU's page tables resolve the address when it reads (the slot 31
    pushes); slot 133 only names the address. Without sparse, the PC binds an image only when it is made, so slot 133 is the
    only place. It works only if the record already names the pages then. The port log cannot tell the order: the record
    writes only its first call (832-833, "1 pages"); the texture road has no record note; the span_heap note (9712) exists only
    in measuring runs. The plan's kNone words are the right measurement. Note: the refusal lines print only for the first 4 +
    the first per format (10243), so 5 of the 9 in that log. A count would say it for all of them.
14. "In a row" is a likely failure (MEASURED, not decided). Neighbouring view pages got pool pages out of order: 0x1ac95010000
    -> 14353, 0x1ac95020000 -> 14351 (1195-1196); at 07:04 14350/14348. Within one buffer two pages were in a row. 32 or 127 pages
    in a row has never been seen. Put "not in a row / only some" into D as an expected outcome. The only road after it is sparse
    binding, ExCorvus's decision (CHECK-10 point 7).
15. A is otherwise right. Exact wording: the weave's "memory it was refused for" line exists for 5 of the 9 (1228-1260); the
    fork's Windows line exists for all nine (1226-1284). "0 pages mapped" is the memory library's own count (xmem.cpp 989),
    not the page record. Do not read it as "the record names nothing".
16. Mark B2 as INFERENCE (who writes the pixels, processor or GPU copy, is not measured). "The video's frames" is a second,
    unmeasured naming: SEQUENCE.md 190 says the decoder was never asked to open, and FINDINGS 4631 already calls the 2048 x 2048
    format-65 texture "the video layer". Keep "nine one-channel textures in rows" in code comments and lines (wording steers).
17. The kNone addition extends a refusal measurement that runs in the port, a kind FINDINGS 4892-4894 left for ExCorvus.
    Tell her before it goes into the port. SEQUENCE 192-194 ("reads it ... for a buffer") and the record_road comment
    (12531-12542) change in the same commits.
