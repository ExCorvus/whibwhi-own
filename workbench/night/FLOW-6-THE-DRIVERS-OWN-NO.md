# Night step 6 - when the driver will not take over memory, its own answer is written (a measurement, fork only)

Written 2026-11-30 ~05:50 during the night. For the second reader, then for her.

## A. What is not known (MEASURED that it is not known)
- Port start 03:59, lines 1231-1237: "vkd3d-xbox: the driver did not take over memory 00000199F5500000 (8294400 bytes), hr
  0x8007000e" for three 3840 x 2160 one-channel textures in rows. 0x8007000e reads as "out of memory", but:
- CODE, E:\vkd3d-fork\libs\vkd3d\memory.c vkd3d_try_allocate_device_memory (971-1174): it tries vkAllocateMemory on each
  candidate memory type; a failure is written only as WARN "Failed to allocate N bytes on memory type M, vr R" (1113-1114),
  which vkd3d does not print at its normal level; and ANY failure is returned as E_OUTOFMEMORY (1168-1169). So the driver's
  real answer (out of memory, or e.g. "this memory cannot be taken over") is not in the log.
- vkd3d_import_image_memory (2516-2583) prints the two type masks only when they have nothing in common (2548-2553).

## B. The flow as pushes, and where the weave sits
1. The program places a texture over its own memory (device slot 133); the weave hands it to the fork (step 5's path).
2. The fork makes a linear image, asks the driver which memory types the host pointer can be (vkGetMemoryHostPointerProperties)
   and which the image can use, and asks the driver to take the memory over (vkAllocateMemory with the host pointer).
3. The driver answers with a VkResult. **Today that answer is dropped**; only "out of memory" reaches the weave.
The weave is not involved in this step at all; the change is in the fork only (d3d12core.dll).

## C. The change (measurement only; no answer changes, no fallback, no retry)
1. memory.c vkd3d_try_allocate_device_memory: when the allocation that fails is a take-over of host memory (its pNext is a
   VkImportMemoryHostPointerInfoEXT), the line with the memory type and the driver's VkResult is written as ERR; every other
   failed allocation stays WARN, as upstream.
2. memory.c vkd3d_import_image_memory: its ERR line at a refused take-over also gives the image's memory types, the host
   pointer's memory types and their common part.
- Side effect, wanted: vkd3d's own take-over of the program's memory for buffers (vkd3d_import_host_memory, used for the page pool
  and the buffers over the program's memory) falls back silently to memory of its own when the driver refuses (FINDINGS
  2026-11-30 "three night runs": not seen in run 04:55). Such a refusal would now also be written, with the driver's answer.

## D. What may follow, said before
- In the boot runs nothing is expected to change (run 04:55 at warn level showed no refused take-over). If a new ERR line
  appears there, that is a refusal that was silent until now: it is written down, not patched.
- Only her port start reaches the three large textures; then the log will say the driver's own answer next to what the memory
  is (step 4's line).

## E. Test
- Fork built (WORK\build_vkd3d_xbox.cmd), d3d12core.dll copied into weave\build, weave\build.cmd (27 tests), game test with
  -Show (I start it, one run, on screen). PASS -> fork commit (memory.c, one file), push; FINDINGS entry; port: d3d12core.dll,
  weave_files.txt.

## G. Taken from the reader (CHECK-6.md, GO WITH CHANGES), all of it
1. The take-over is recognised with the fork's own vk_find_pnext(pNext, VK_STRUCTURE_TYPE_IMPORT_MEMORY_HOST_POINTER_INFO_EXT)
   (vkd3d_private.h 7302-7308): it copes with no chain at all (the sparse metadata passes none, resource.c 3719) and walks
   the whole chain. Every other failed allocation stays WARN.
2. The new line is one ATTEMPT: written once for each memory type the driver refused; a later type can still take the
   memory. Words: "the driver refused memory type M for host memory P (N bytes): vr R".
3. vkd3d_import_host_memory's fallback (memory.c 1243): now ERR, and it says what follows: the given memory is not taken
   over, vkd3d uses memory of its own for the GPU side, so the two are different memories.
4. Both "did not take over memory" lines (image 2564, descriptor heap memory 2493) give the size the image or buffer needs
   and the three memory-type masks as raw numbers (the object's, the memory's, both). Nothing is sorted into kinds.
5. Said before (D): the driver's answer is its word, not the cause. A result of -2 (VK_ERROR_OUT_OF_DEVICE_MEMORY in the
   public header) would not prove that memory is full.