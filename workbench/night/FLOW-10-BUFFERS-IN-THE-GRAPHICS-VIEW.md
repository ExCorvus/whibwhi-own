# Night step 10 - a buffer the program names in its view for the graphics side only lies on the pool pages its page record names

Written 2026-11-30 ~07:15 during the night. For the second reader, then for her.

## A. What is measured
- Measuring run 07:04 (run-20261130-070413, run.err 10402-10411; FINDINGS 2026-11-30 "who asks for the two small pieces"):
  the program asks two buffer views at device slot 70 (block A type 1; the call returns to image+0x4ecc821), 118,064 bytes
  at 0x24240000000 and 44,048 bytes at 0x2423fff0000. Their first pages are named by the program's page record (pool pages
  14348 and 14350). Windows: reserved memory, no access, inside the 24 GiB allocation. The weave's span_heap asked the driver
  to take that empty range over; the driver refused (-1000072003 for memory types 3 and 7); vkd3d used memory of its own:
  the view reads memory nobody writes.
- Constants (device slot 17) at such an address are refused today with "resolving that through the page record is not
  built" (weave/d3d12_xs.cpp ~9886), the place left as it is.

## B. The flow as pushes (who writes, copies, reads, when), and where the weave sits
1. The program's page mapper pushes "this page of the view shows that pool page" through queue slot 31
   (CopyPageMappingsBatchX); the weave keeps exactly that (apply_page_mappings, g_view_pages: view page -> pool page). On the
   Windows console the same push goes into the graphics processor's page tables.
2. The program (its processor threads) writes the buffer's bytes into the pool, through its own processor view of the pool.
   The pool is open on the PC device as one heap since device slot 74 (g_pool_heap): one memory, nothing copied.
3. The program pushes a view of the buffer into a descriptor place: slot 70 names the buffer by its address in the view for
   the graphics side only (block B +0x28), slot 17 by BufferLocation.
4. On the Windows console the graphics processor, when a shader reads through that place, finds the pool page through its
   page tables and reads the bytes the processor wrote in step 2.
5. THE WEAVE (this step): where it decides which PC memory an address names (span_heap), an address whose page the record
   names is answered from the record: every 64 KiB page of the range must be named, and the pool pages must follow each
   other; then the memory is the pool heap at (first pool page x 64 KiB + the address's place in its page). The PC buffer
   is placed there (view_buffer, as for an address in the pool itself), and the view is written into the place. The
   graphics side then reads the bytes the program wrote in step 2. Nothing copied.
6. If a page of the range is not named, or the pool pages do not follow each other: no part is opened, no take-over is
   asked of the driver; a word says why (once per reason, with the address), and the place is left as it is - as slot 17
   does today. Not invented: no copy, no memory of the weave's own.
7. Slot 17's own refusal goes: constants in the view take the same way (pc_address_of -> span_heap), with the size rounded
   to 256 as for constants anywhere else.

## C. What this cannot follow, said before (no correction afterwards)
- On the Windows console a later push in step 1 (a page taken away, or shown anew with another pool page) changes what an
  existing view reads. A PC buffer placed in step 5 keeps the pool pages it was placed on. The weave does not move it; it
  counts and says it: a page under such a buffer taken away or shown anew is written (first time each, then the counts at
  powers of two), as the texture path already counts it ("pages the image took away under a texture made here", "pages shown
  anew under one" - 0 and 0 in run 07:04, MEASURED).
- view_buffer keeps one PC buffer per address and size until the process ends; that stays.

## D. Code (weave/d3d12_xs.cpp only)
- A function `pool_place_of(address, bytes, pool_offset, why)` defined after g_view_pages (queue slot 31 section), declared
  before span_heap: under g_view_pages_lock (shared) looks up every page of the range, checks they follow each other, and
  on success notes the view pages in a set of "pages under a buffer named through the record" (its own mutex; lock order
  view pages -> that mutex, the same order apply_page_mappings already uses for the texture path's g_pages_lock).
- span_heap: after the kept spans and the pool range, before opening a new part: if the address's first page is named by the
  record -> pool_place_of; success -> return g_pool_heap with the offset; failure -> hr = E_INVALIDARG, nullptr, the word.
  The measuring note of step 9 stays for parts that are still opened.
- apply_page_mappings: for each page shown or taken away, also counted when it lies under such a buffer.
- w_device_slot17: the page-record branch resolves through pc_address_of instead of refusing.
- Normal runs: the first 4 buffers placed through the record get one line each ("... lies on pool pages N.. through the
  page record (one memory)"); refusals one line per reason; changes under such buffers as in C.

## E. What may follow, said before
- The two buffer views of 07:04 come after the user-interface stop in a measuring run; plain test runs may never reach them.
  The port reaches more. If the pages of a buffer do not follow each other in the pool, the honest refusal shows it.
- Nothing about the picture is promised: these are two small buffers.

## F. Test
- weave\build.cmd (27 tests), game test with -Show (I start it, one run at a time, on screen). PASS -> commits (d3d12_xs.cpp,
  SEQUENCE.md, FINDINGS.md, one file each), push; port: d3d12_xs.dll, weave_files.txt.
