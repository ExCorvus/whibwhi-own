# Check of PLAN-LENS.md (second reader, read only) - 2026-11-29

Go with changes. No rule is broken by the plan as written, but three things need fixing before it is built: much of it
already exists and should be reused, the pipe and the queue need limits that the plan does not set, and its paragraph
"what it cannot show today" is wrong for the very run the lens will be used in. None of the changes adds work for the
graphics card or changes any answer the weave gives.

## a. Contradictions with the record or a rule
- No conflict with rules 2/5/11 if done as the existing proof does it: pictures only in the helper's memory, numbers
  to the result file (texture_proof.cpp 1-10, 31-39; BUILD-AND-RUN.md 140-146). MEASURED (read).
- "Nothing in any answer changes" holds only if the archive hook COPIES `rows` (never moves it) and does so after
  `filled()` succeeded (d3d12_xs.cpp 11007-11029); the same for own_rows (10781-10822). Say that in the plan. INFERRED.
- The copy runs while g_lock is held (answer() takes it at 10866; own_rows says "g_lock held", 10690). That is
  allowed in a measuring run (measuring() comment, 106-110), but it adds time on the program's clock. The hooks
  should run only when `measuring() && !texture_proof::path().empty()`. note() checks only path() (10377) and is
  safe only because its caller checks measuring() (11081). MEASURED.
- The game test does not set WHIWHI_TEXTURE_PROOF, so passing it only shows the weave works with the lens switched
  off. The lens itself is tried only in its own run, the documented texture_proof_test.ps1 (BUILD-AND-RUN.md 137).
  Not a contradiction, but write it in FINDINGS that way. MEASURED.

## b. Already there under another name
- Item 1: texture_proof's candidates already show up to four archive textures (layout 0x105, block-compressed). The
  helper rearranges the raw bytes itself (10374-10412; helper 173-256). The lens tile shows the rows the WEAVE made,
  which is a different check and worth having. But keep one watcher and one sender, not two. MEASURED.
- Item 2 numbers: own_rows already logs "(all zero now)" and counts g_own_zero (10826, 10839). The measuring run's
  "[texture views]" log already reads up to 4096 bytes per kind and counts the bytes that are not zero (11103-11160).
  MEASURED.
- Item 3: the list of textures in the program's memory already exists as g_in_memory (9823-9824, filled at
  9886-9889 in measuring runs). log_picture_numbers already counts their non-zero bytes at every present
  (12043-12060). Reuse that list rather than remembering the textures a second time. Only the tiles are new. MEASURED.
- Item 4: texture_proof's first look already logs what Windows says about an address (VirtualQuery state,
  protection, type, region size, 64 KiB boundary) and what the page record names (10322-10339). Turn that into a
  function and call it, instead of writing it again. MEASURED.
- "One place that starts the helper" already exists as start_helper() (10167-10211). Today the watcher is the only
  thing that writes to the pipe. MEASURED.

## c. Safety
- Pipe: the header and the body are two WriteFile calls (10353-10354). The pipe buffer is 1 MiB (10181), so WriteFile
  blocks while the helper is busy, and the helper tries 28 arrangements per texture (191). Any lock around the pipe
  must therefore never be one that a program thread waits on: not g_lock, and not texture_proof::lock, which note()
  takes on a program thread (10386). Safest: ONE sender thread, the lens's own, and texture_proof's watcher hands
  its textures to the same queue. INFERRED from the code.
- Queue: the limit must be checked on the asking thread BEFORE the copy, by count and by bytes. Archive textures go
  up to 16384 x 16384 (10898), and the helper refuses messages over 512 MiB (276). A limit that only counts tiles
  (about 60) still lets large copies pile up while the sender is blocked. INFERRED.
- Guarded reads are not silent. The weave puts a vectored exception handler in front of every try-block
  (xmem_start.cpp 45-67, 115; boot_image.cpp 179-232). An access violation that guarded_copy catches is first
  written as a fault report (once for each place, out of at most 64). A lens read that fails would look like a
  program fault in the log. So check with can_read / readable() every time before reading (2428-2444, 10223-10235;
  texture_proof does this, 10312), and treat the try-block as the last resort. MEASURED (read) / effect INFERRED.
- Memory taken away between the check and the read: the program can free memory or map it elsewhere. The try-block
  catches that, with the log line above. The page pool itself cannot fault: it is one committed range, checked
  against g_pool_bytes (10262). But a page can be moved to another place in the pool between the lookup and the
  copy, so the bytes can be torn. The "bytes changed" tiles of item 3 can therefore show changes that did not
  happen. The page-record lookup takes a shared lock, which is fine from the lens thread (12611-12620). INFERRED.
- Write-combined memory: the weave passes PAGE_WRITECOMBINE on to Windows as the program asks (xmem.cpp 317-329).
  The processor reads such memory slowly, without its cache. Log the protection of every item-3 address once, and
  keep the reads off program threads (the plan already does). INFERRED.
- Graphics card: none touched. The item-3 textures are only those the card does not draw into (9830-9835). Reading
  their memory with the CPU sends no work to the card. The placed textures of item 4 lie in the card's own memory
  (9937-9940, 9965): VirtualQuery and the page record only, never a read of the card. MEASURED.
- The helper window stays open for 15 minutes (helper 401). While it is open, the next game test refuses to start
  (FINDINGS 3478-3482). The device loss at 00:51 came about seven seconds after a helper had closed (FINDINGS 3496).
  That is a fact only, no cause is known; write it down again if anything like it happens. MEASURED.

## d. "What it cannot show today"
- "The program's own compute shaders are not carried": TRUE (FINDINGS Current state 33-40: slot 62 compute refused).
  The record says more: "no compute work is asked for at all" (Current state 42; entry 22:52/22:54, line 3363,
  3370). So nothing fills these textures today, whether or not compute is carried. MEASURED.
- "In a boot-tool run the frames stop at the UI fault before the shadow slots are made": TRUE ONLY FOR THE PLAIN RUN.
  FINDINGS 4275-4276: "The plain run falls at the user-interface fault ... before the shadow textures are asked; the
  measuring run has the fault at 38.4 s and the textures after it." The same in 4102-4103. The lens run IS a
  measuring run, so the shadow textures WILL be made in it. Since tonight they are depth targets in the card's own
  memory (9915-9928; FINDINGS 4258-4268). Item 4 will meet them. Correct the paragraph. MEASURED.
- Format 118 is a depth-stencil texture (flags include 0x2, FINDINGS 2355-2358). Depth drawing would fill it, not
  compute, so "compute not carried" is not its reason. The 1280 x 720 canvas is placed for compute writes (FINDINGS
  4038-4042), so the sentence is true for it. MEASURED / reason INFERRED.

## e. Forgotten
- Write down beforehand what each caption should show (archive: whole textures like run 00:35; program-made:
  swatches and curves; program memory: zero). Then a tile that does not match stays standing as a failure
  (negative verification) and is not explained afterwards. Only ExCorvus's eyes count for what is on screen.
- The window grid: the helper's window size is fixed for four columns of 380-pixel cells (288, 395-398). About 60
  tiles need smaller cells or scrolling. The plan names the grid but not the size.
