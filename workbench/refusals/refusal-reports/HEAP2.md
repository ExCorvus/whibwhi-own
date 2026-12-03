> **UNDER CORRECTION (2026-11-30, ExCorvus: "your reasoning is littered with traps and errors").** Known faults: the locked
> descriptor page (C.2, C.3) used as answers (the copy places, the slot-24 arguments); "first handle / second handle" read as
> destination / source by me; the "record contradiction" about the device byte +0x18 was stated before searching for any other
> write to it; section 8 reasons about vkd3d's insides; section 13 describes a design. Carry nothing forward unchecked.
# HEAP2 - the heaps shaders do not see are held twice, and the weave copies the PC library's bytes back (OWN)

## 1. Log lines
- No line of its own in plain runs. The heaps' creation lines show the two memories, e.g. port L136:
  `[d3d12_xs] device slot 14: descriptor heap type 1, 128 descriptors of 16 bytes, flags 0x0 - the image sees it at 0x2d48b8e0000 (from the memory library), the PC heap is at 0x2d47f6f9080`
  (the same for the resource heaps of 3,128 slots, flags 0x0: the image's address and the PC heap's address differ).
- Measuring runs only, once a second (boot2, 25 lines), e.g.:
  `[listen] 10.5 s: 2 beats, 11 slots spoken into the program's memory of heaps held twice; resource heaps shaders do not see: 0 slots changed ...`

## 2. How often, which runs (MEASURED)
- Every run makes the same heaps that are held twice: eleven resource heaps of 3,128 slots and one sampler heap of 128 slots,
  none of them seen by shaders (wants.txt of both boot runs: 11 x "type 0, 3128 descriptors, flags 0x0" from image+0x1c74542;
  1 x "type 1, 128 descriptors, flags 0x0" from image+0x1cf32fd).
- boot2 (42 s): 3,970 slots spoken in all; the listener saw 1,300 slot changes in the resource heaps shaders do not see and 47
  in the sampler heap shaders do not see (in the program's memory, the weave's own writes included).

## 3. What the program asks
- Device slot 14 (public CreateDescriptorHeap) without the shader-visible flag; the program chooses the address (its routine
  answers XMemAlloc). Then views and samplers written into those heaps (device slots 17-19, 22, 23, its own calls 61 and 70).

## 4. Where it asks from
- Heaps: image+0x1c74542 (the eleven) and fn 0x1cf3280 at image+0x1cf32fd (the sampler heap). RECORD: DESCRIPTORS.md C.3 (locked).
- The program's own copy places (RECORD, DESCRIPTORS.md C.2, locked, with measure/descriptors.py): fn 0x555eb70, fn 0x4fd2b50,
  fn 0x4fd2bf0, fn 0x4fd2c60, fn 0x4e31bb0. Each copies 32 bytes raw, OR calls device slot 24 when the device object's byte
  +0x18 is not zero.

## 5. What the program does with the answer
- The program never reads a descriptor's contents (C.2); it only moves them, raw or through slot 24.
- MEASURED (boot2 wants.txt): slot 24 is called 28 times for heaps of type 0 (both handles in the heap shaders see) and 49 times
  for type 1 (into the sampler heap shaders see, from a sampler heap that is not seen). So the program DOES ask the library to
  copy, through slot 24.

## 6. The Windows twin
- On Windows' D3D12 a heap shaders do not see is the driver's own memory and is read only through CopyDescriptors /
  CopyDescriptorsSimple (public slots 23 and 24). The program's raw copy has no Windows twin; slot 24 is the twin.

## 7. What the weave answers, and where (CODE)
- weave/d3d12_xs.cpp speak_slots (1893-1927): after each writing call into a heap of type 0 or 1 whose PC start differs from
  the program's address, it copies the bytes from the PC heap into the program's memory at the same place. Called at 9769
  (slot 17), 2332 and 2337 (the view and sampler calls), 2384 (slot 23), 2178 (slot 61), 11149, 11366, 11554 (slot 70).
- w_device_slot14 (8995-8998): one memory only for heaps shaders see; the others "held twice".
- The device object's byte +0x18 is set to 1 by the weave (1397-1402, comment: "Which value the console's own library has
  here is not known; this one is the weave's choice"), so the program sends its copies through slot 24.

## 8. Why
- The fork takes the memory library's memory only for heaps shaders see (E:\vkd3d-fork\libs\vkd3d\resource.c 9579). Heaps shaders
  do not see live in vkd3d's own memory (9622-9634, vkd3d_malloc_aligned).
- CODE: for a resource heap not seen by shaders, vkd3d adds bookkeeping beside the slots ("planar metadata") only when its packed
  metadata does not fit into a descriptor (resource.c 9521-9528; state.c 8081-8105, 8286-8289). Which of the two this driver
  gets is NOT measured. For a sampler heap not seen by shaders vkd3d keeps NOTHING beside the slots (resource.c 9561-9569): there
  the reason "no room for vkd3d's bookkeeping" (comment 8995-8996, FINDINGS 3025) does not hold.

## 9. Is there a fix already, why not used?
- The fork's own path (d3d12_descriptor_heap_create_on_library_memory, resource.c 9400-9485) already makes a heap on the
  program's memory. It is closed to heaps shaders do not see by one condition (9579), not by a measured failure.

## 10. The record
- FINDINGS 3039-3055 (the weave listens: in the program's memory of these heaps not one slot changed, run 18:29), 3056-3070
  (the weave speaks), 3028-3033; SEQUENCE beat 1 "held twice ... OWN".
- RECORD CONTRADICTION: FINDINGS 3030 says "the weave's device has 0 there" (+0x18). The code sets 1 (1401), since 2026-11-26 at
  the latest (FINDINGS 651-653 says 1). The speak's reason in the code comment (1656-1658) and in FINDINGS 3061-3062 ("the
  program's raw copies now read the descriptor itself") assumes raw copies; with the byte at 1 the five known copy places call
  slot 24 instead.

## 11. Port only?
- No. The same heaps and the same copying in every run.

## 12. Data points still missing
- Whether anything of the program reads its memory of these heaps at all while the byte is 1 (a raw copy outside the five known
  places). If nothing reads it, the copy-back is work nobody uses.
- Whether this driver needs vkd3d's planar bookkeeping for resource heaps shaders do not see.

## 13. At the source or stacked on top?
- **STACKED.** The source is the heap's creation (slot 14, in the fork): heaps shaders do not see are made in vkd3d's own memory,
  and the weave corrects that afterwards with a copy at every write. At the source the heap would be the program's memory, as the
  heaps shaders see already are, with any bookkeeping of vkd3d's kept elsewhere. The sampler heap needs no bookkeeping at all.
