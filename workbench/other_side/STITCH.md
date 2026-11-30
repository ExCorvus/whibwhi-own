# The two sides laid together (2026-11-29 ~15:40) - helper's page OTHER-SIDE.md read in full (343 lines)

## What our side (runs) had already decided when the page came
- The helper's open question M1 (where the 55 s go) is DECIDED by our counter (run 14:56) and the second decode
  (run 15:05): inside the weave's storage library, in decoding, because the image's destination for the 3,676 pieces
  is write-combined memory (protection 0x404) and the weave's decoder reads back from it. The program's own time
  between requests is 0.01 s - which is what the helper read in the code (a few dozen instructions per piece).
  The fix is written (decode in own memory, one copy in order), not built.

## What the helper's side adds (its words MEASURED / INFERRED kept)
- A. Storage: five batches (42, 6, 1, 474, 3,676), each: status entry, then queue +0x30 = SUBMIT (inferred from public
  order; no argument; result not looked at; our log's 'arguments' were register leftovers), then a spin on IsComplete.
  The shader database 'fxdb' is read whole by fn 0x2499630 inside watch scope fn 0x374f2d0. The design expects work
  in the background; ours completes at enqueue: nothing changes for this path; for files streamed later the ORDER
  in which they become ready can differ.
- A. Ahead, not met in any run: a third request shape (fn 0x4ffd520): more option bits (kinds), and 0x200000 with the
  destination given as the program's page-table entry + 16-bit place at +0x10 (pieces straight into the graphics
  view). The weave refuses these today.
- A. Corrections to docs/console-libs/xcrdapi-dstorage.md: Submit exists (0xe894d in fn 0xe88f0, device +0x240);
  polling sites fn 0xe8960 / fn 0x4f65820; options bit 0 = decode for piece kind 3 (not 'never decompression').
  MAP.md 4.4: scope caller fn 0x374f2d0 = the shader database load.
- B. A user-interface movie = an object of the streaming module the program names "ScaleformStore"; its place
  function fn 0x4033bd0 makes the movie definition from bytes already in memory under a name
  "memory:$<address>,<size>,0:str:<index>(..)", loaded AND bound on the placing thread before 'loaded' is declared
  -> candidate 'content still arriving' is OUT.
- B. A movie's ONLY declared dependency is one object of the module the program names "TxdStore" = its TEXTURE SET;
  the streaming system places the movie only after that is 'loaded'. If the texture set is placed incompletely the
  movie still becomes 'loaded'. The TxdStore place function was NOT READ.
- B. Parts from OTHER movies are found by name among movies already placed (name translator fn 0x1a30040, suffix
  text "_xboxseriesx" and font library "font_lib_efigs.swf" fixed in the program: NOT asked from the system -> the
  'renamed tag asked from the system' thought: at this place, no).
- B. Both instances of the host movie answer the same -> the cause is in the DEFINITION as it was made at placing
  (store record 49), not in one moment.
- B. No timer, no frame count on the road; the root is asked once.

## Where they meet
1. ExCorvus's idea (15:15: "it expects the textures we decoded, somewhere in the video") = the helper's Place 2: the
   movie's one dependency is its texture set; texture sets go through the graphics side; the weave leaves the views
   of file textures (device slot 70) unanswered; in every run those views are asked less than a second before the
   fault. NOT MEASURED: that the views asked there are the user-interface texture set's; what the TxdStore place
   function does with what it gets back.
2. Order of placing (helper's Place 1): with our at-once storage the order = asking order. Not known to matter.

## Measurements the helper proposes
- M1: decided (above).
- M2 (read-only at the fault): walk the loader's entry list ([image+0x999aba8]+0x60, count 16 bits at +0x68, 24-byte
  records) -> per movie: requested? placed (store record +8)? dependency index (+0x10)? its memory name (+0x14).
  Shows whether the host movie asked for a movie that is not placed / has no entry.
- M3: one line per storage request after loading (arrival order of the movies).

## BUILT 2026-11-29 ~15:55 with ExCorvus's "yes let's go" (UNCOMMITTED: weave/xcrdapi.cpp, weave/fault_report.cpp; build 27/27)
- xcrdapi.cpp carry_out: a piece is decoded into the library's own memory (thread_local vector), then ONE memcpy into
  the image's destination; counter 'handing the decoded bytes over'. decode_twice removed (its answer is recorded).
- fault_report.cpp movies_look() at the fault image+0x161b994 (measuring runs): the movies' store image+0xab42f70
  (records [store+0x38], size dword [store+0x40], in-use map [store+0x60]; read in fn 0x1722fb0 -> fn 0x3b530): per
  movie in use: first word, definition (+8), name (+0x14), dependency number (+0x10); the texture sets' object
  image+0xab42e88 read the same way = TAKEN, said so in its lines. Lines '[boot]   movie N: ...'.
- One single measuring run started for both.

## RUN 15:23 (run-20261129-152321; single measuring run, ordinary way; page.txt made first)
- THE LOADING FIX HOLDS: the 4,199 shader pieces: 2.2 s in all (reading 0.40, decoding 1.67, handing over 0.08) - was
  55 s. Window 3.4 s, loading scope 3.9 -> 7.9 s (was 3 -> 61 s), first pipeline wave 10.2 s, first pictures 10.9 s.
  Whole run: 9,731 requests, library 4.6 s (decoding 2.5 s, handing over 0.12 s).
- Same end: fault image+0x161b994 at 38.8 s (was ~85-91 s), breakpoint image+0x14a6390 ~40.4 s. So the fault is not
  a consequence of the slow loading; it only comes sooner.
- New to see on the page: a watch scope 13.0 -> 37.1 s (24 s) in which the program presents its 90 pictures a second
  (from 21 s) and storage / pipelines / user / texture views are all silent; when it closes: storage, the player
  questions, texture views, then the fault within ~1.7 s. (Before: scope 68.7 -> 84.4 s, 16 s.) What the program
  does or waits for in that stretch: NOT measured.
- THE MOVIES LOOK IS NOT USABLE YET (let stand, not patched into sense): it listed numbers 0..7 only (0 and 4 with a
  definition, names '...183623,0:str:00000(1063795)' and '...926563,0:str:00004(1063799)'), while the deeper look of
  the SAME run shows the host movie as str:00049 (314641 bytes) and input_icons as str:00047 (777092 bytes, at the
  same memory address record 4's name carries -> record 4's name is an older movie's whose memory was given on).
  So either the in-use map is not what I took it for beyond the first byte, or the loop stopped silently at a
  record it could not read (the code breaks without a line). The texture sets' object is not laid out that way
  (records of 8 bytes): that guess is out. Movie 0 'depends on number 0x1000000', the others 0x3fffff (none?).
- Streaming numbers: movie store index + 1063795 (0 -> 1063795, 4 -> 1063799, 47 -> 1063842, 49 -> 1063844).
- WHY THE MOVIES LOOK STOPPED (found in my own code, 15:30): readable_bytes() answers 0 for an address that is not a
  multiple of 8, and the look asked it about the map's SECOND byte -> it ended silently at number 8. Repaired (the
  map byte is checked through its aligned word; the look now says where it ends). ExCorvus: "you are allowed to" ->
  game test (two starts) started ~15:32; its measuring run carries the repaired look.

## GAME TEST 15:27 / 15:28 PASS -> COMMITTED d15c5b3 (1223 commits, release build-1220), nothing uncommitted
- Plain run run-20261129-152744: fault image+0x161b994 at 10.5 s (19 s elapsed). Measuring run run-20261129-152805:
  4,199 pieces 2.3 s; first pictures 11 s; scope 13.1 -> 32.1 s; fault 33.1 s; breakpoint image+0x14a6390 ~35 s.
  (The quiet stretch exists only in the measuring run: plain run has scope 6.8 -> 8.2 s then the fault.)
- Movies at the fault (movies_1528.txt): numbers 0..86: 85 in use; with a definition: 0 (183,623 B, depends
  0x1000000), 4 (926,563 B, none), 46 (28,148 B, none), 47 = input_icons (777,092 B, depends 0x1000028),
  49 = generic_movie host (314,641 B, depends 0x1000029). 80 others: nothing (not placed). Lines from 132 on = past
  the store. 4 and 47 name the same memory address. Texture sets' store: not laid out like the movies' (not read).
- Committed: xcrdapi.cpp, fault_report.cpp, xcrdapi-dstorage.md section 9, MAP.md (fn 0x75140; fn 0x374f2d0),
  xgameruntime.md state of 11-29, INDEX.md, FINDINGS entry 'the loading minute is gone at its source; ...'.
- NEXT (not started): the real answer for file textures (device slot 70): flow in plain words to ExCorvus first
  (Temp\opencode\texture_flow.md last section). Open reads: how the texture module (image+0xab42e88) finds a
  record; its place method. Owed: scripts/install_port.ps1 start clears T:\*.crash.log / *.dmp.
