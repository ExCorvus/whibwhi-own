# Night step 7 - a refused take-over says what Windows knows about the memory, piece by piece (a measurement, fork only)

Written 2026-11-30 ~06:10 during the night. For the second reader, then for her.

## A. What is not known (MEASURED that it is not known)
- Game test 05:54 / 05:55, measuring run (run-20261130-055515, lines 10153-10158): at about 45 s, on worker thread 1234,
  two pieces of the program's memory (65,536 bytes at 0x1f78c420000, 131,072 bytes at 0x1f78c430000) were refused by the
  driver for memory types 3 and 7 with -1000072003 (VK_ERROR_INVALID_EXTERNAL_HANDLE in the public Vulkan header), and
  vkd3d gave the graphics side memory of its own (two memories).
- Which memory that is, is not in the log. The weave opened the spans through span_heap (weave/d3d12_xs.cpp 9643-9679),
  which rounds to 64 KiB (9665-9666) and prints nothing; vkd3d answered the weave with success (its fallback), so the
  weave cannot know. Only the fork sees the refusal.
- The port start's three 3840 x 2160 textures: the weave's own line (step 4, memory_at) gives Windows' answer for the
  FIRST piece only, and "the texture goes on past this piece" when it does.

## B. The flow as pushes, and where the weave sits
1. The program names memory of its own (a buffer at slot 133, a buffer view at slot 70, an address).
2. The weave asks vkd3d to open that span on the PC device (OpenExistingHeapFromAddress1).
3. vkd3d asks the driver to take the span over; the driver says no; vkd3d writes it (step 6) and uses its own memory.
The change sits in the fork only (d3d12core.dll), at step 3; the weave is not changed.

## C. The change (measurement only; no answer changes, no fallback, no retry)
- A small helper in E:\vkd3d-fork\libs\vkd3d\memory.c, for Windows builds only (_WIN32; device.c 7605-7636 already calls
  VirtualQuery the same way): it asks Windows (VirtualQuery) about the range [address, address + size) piece by piece,
  where a piece is what Windows reports as one region, and writes one ERR line: the number of pieces, and for at most
  four pieces their start, bytes, state, type, protect and allocation start, all as raw numbers, plus "..." when there
  are more.
- Called in two places only, right after the existing ERR lines: vkd3d_import_host_memory's fallback (the spans and the
  page pool) and vkd3d_import_image_memory's refusal (a texture in rows). Nothing else is called.
- Raw numbers only; nothing is sorted into kinds of memory (the heaps trap). What Windows says is its word about the
  pages, not the cause of the driver's no.

## D. What may follow, said before
- Plain runs: no line (no refusal there at 05:54). The measuring run: the two pieces again only if they happen again
  (seen once).
- Her port start: the three large textures, with every piece Windows reports for them.

## E. Test
- Fork built (WORK\build_vkd3d_xbox.cmd), d3d12core.dll into weave\build, weave\build.cmd (27 tests), game test with
  -Show (I start it, one run, on screen). PASS -> fork commit (memory.c), push; FINDINGS entry; port: d3d12core.dll,
  weave_files.txt.

## G. Taken from the reader (CHECK-7.md, GO WITH CHANGES), all of it
1. vkd3d_import_host_memory's `if (FAILED(hr))` now has braces; the walk runs only when the driver refused (not when
   vkd3d's fallback switch alone sends it there).
2. The walk steps from where Windows says the region starts plus its length; it stops at the end of the range, when
   VirtualQuery gives no answer, when a length is zero, or when the next start does not move forward.
3. It counts at most 4,096 pieces ("or more" after that), prints the first four and the last one.
4. Fields printed as they are; the comment says which mean nothing for free and reserved pages (public documentation of
   MEMORY_BASIC_INFORMATION); FINDINGS will say so too.
5. The descriptor heap's refusal line (vkd3d_import_internal_buffer_memory) gets the walk as well.
6. Thread wording: "thread 0x1234" (vkd3d's number, hexadecimal); not "a worker thread". The FINDINGS and SEQUENCE lines of
   step 6 that said "worker thread" are corrected with this step.
7. Said before (D): the line is Windows' word on the pages right after the refusal, not whether the driver had taken some of
   them over before. The weave's span_heap opens a new span when a range only partly overlaps a span already open (or the
   page pool); the public Vulkan text allows a driver to refuse memory taken over twice with this same result. A weave line
   about such overlaps is a separate step (for ExCorvus).