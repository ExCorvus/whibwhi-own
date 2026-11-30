# Night step 11 - two bugs of the night that the review found, fixed where they are (2026-11-30 ~07:45)

Source: WORK\night\REVIEW-NIGHT.md (read-only reviewer), findings 12 and 2, and the comment of finding 9.
Everything else in the review is written down and goes to ExCorvus as questions (findings 1, 3, 4, 10, 11, 13) or is
a record correction (findings 5-8).

## A. Bug 1 (review 12): the page walk of step 10 has no bound
- CODE: weave/d3d12_xs.cpp record_road::place (12527-12577) walks every 64 KiB page of [address, address + bytes)
  under g_view_pages_lock (shared). bytes comes from the program: slot 70's block A +0x10 (64 bits), slot 133's
  width (64 bits). A very large or wrapping size makes the walk run (almost) forever while the lock is held; the
  record's own writer (apply_page_mappings, queue slot 31, exclusive) would then wait for ever. Also
  `offset + bytes > g_pool_bytes` can wrap.
- Flow as pushes: the program's thread calls slot 70 / 133 / 17 -> view_buffer / span_heap -> place() reads the record
  (the record is written by the program's streaming thread through queue slot 31). The weave sits at place().
- Fix: place() keeps the lowest and highest view page the record has ever named (g_low, g_high; written in
  apply_page_mappings under the exclusive lock, read under the shared lock). A range that does not touch
  [g_low, g_high] names no page: no walk, the road as before. Otherwise only the overlap is walked, so the walk is
  never longer than the view the record covers. The last page is worked out without wrapping; the pool-end check is
  written so that it cannot wrap. What a range that names all its pages in a row gets is unchanged.

## B. Bug 2 (review 2): views of a texture in rows in another format
- CODE: step 3's placed_view_fits (11571-11661) lets a view use any plain format of the same size when the texture is
  not drawn into as a target. That is how the PC library makes its own textures (resource.c 787-838: plain mutable).
  A texture in rows is made by the fork (resource.c 4447-4463) with no flags: no other format is allowed on it. A view
  in another format would be an invalid image view for the driver.
- MEASURED (review): every view of a texture in rows so far had the texture's own format; the video textures are
  only in the port.
- Fix: placed_textures::at also tells, for each texture, whether it lies in the program's memory in rows (its
  wrapper's over_image_memory, set only on that path for textures); named_placed passes it to placed_view_fits,
  which then allows only the texture's own format and otherwise refuses by name: "a view of format N on a texture in
  rows on the program's memory (read only in its own format) of format M". No other kind changes.
- Said before: the refusal leaves the descriptor place unwritten, as every refused view does today (review finding 1
  is a question for ExCorvus, not changed here).

## C. A comment (review 9)
- The slot 70 comment (10431-10442) says "Measured in the image (FINDINGS 2026-11-26)" for the call's shape, which
  that entry took from the old map. It will say where each part comes from: the shape from the old map (FINDINGS
  2026-11-26); its one caller read on 2026-11-30 (fn 0x501f530 passes block A, block B and the destination through
  fn 0x4ecc800 to device method +0x230; FINDINGS 2026-11-30 "a texture the program places lies in its memory");
  block B's first 0x28 bytes the public view description (measured with the compiler, FINDINGS 2026-11-26); block A's
  fields not re-read.

## D. Test
- weave\build.cmd (27 tests), game test with -Show (I start it, one run, on screen). PASS -> commit d3d12_xs.cpp, the
  record corrections (FINDINGS Current state shaders line, SEQUENCE lines 163, 199, 255; the 07:20 entry made
  exact), FINDINGS entry, port copy, MORNING.md (what the review found, the questions).
