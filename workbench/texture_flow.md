# Texture flow (FLOW FIRST, for ExCorvus to check before anything is built) - 2026-11-28 23:40

Already known (looked up): docs/console-libs/xg-xs.md, docs/exe-map/DESCRIPTORS.md section B, weave/xg_xs.cpp,
weave/d3d12_xs.cpp (slots 70 and 133).

## The flow, as the program walks it for a texture it keeps in its own memory
1. It fills in a description of the texture (kind, size, levels, format).
2. One field of the description is the LAYOUT NUMBER: how the pixels are arranged in memory. For most textures the
   program works the number out itself (0x100 is its own number for "no special arrangement"). When its texture
   record says "ask", it asks the texture layout library: "suggest the arrangement".   <- NO today (refused)
3. With the description it asks the layout library for a "computer" that says where each row of each level lies.
   <- answered today: plain rows, one after another.
4. It puts the pixels at those places in its memory (itself, or by having the storage library read them there).
5. It asks the graphics device for a VIEW of that memory as a texture, straight from the address, for its shaders
   (device slot 70).   <- NO today for textures (answered only for plain data blocks)
6. Shaders read the texture through that view.

## Where the weave sits
- Step 2 and 3 are the weave's own library (xg_xs): it IS the one who decides the arrangement on this machine.
- Step 5 is the weave's graphics library plus vkd3d-xbox.

## Answers at the source (proposal)
- Step 2: suggest 0x100 - the program's own number for "no special arrangement" - because that is the arrangement
  the weave's layout library really gives at step 3 on this PC. A true answer about this machine, not a guess
  about the Windows console's hardware.
- Step 5: the view is made on a texture that IS the program's memory at that address (the fork's "texture on
  memory", built tonight for the video's layers), with the program's own public view description.
  Open before building: which kinds of textures are asked for here (size, levels, slices, format) - the fork's
  call today takes only the simplest kind (two-dimensional, one level, one slice). Being measured now
  (measuring run, "[texture views]").

## Not decided / not measured
- Textures with several levels or slices, cube and volume textures, block-compressed formats: whether the driver
  can read them from the program's memory in the weave's arrangement.

## Measured 23:18 (measuring run; kinds in texture_views_2318.txt)
- 256 texture views asked before the fault, 96+ different kinds, none answered.
- Layout numbers: 0x0 in 12 kinds (the first ones, small default textures: the "suggest" call was refused, so the
  number stayed 0), 0x100 in 1 kind, 0x105 in 83 kinds - nearly every texture that comes from the archives: with
  several levels (44 kinds), block-compressed formats (71, 80, 83, 95, 98, 99), slices (cube, arrays up to 53), volumes
  (17^3, 33^3). All addresses on a 4 KiB boundary.
- The program asks the layout library for a "computer" only for the few textures it fills itself (0x100, 0x10a); for
  the 0x105 ones it asks nothing: their bytes come as they are from the archive and are viewed at their address.
- Read before (docs/console-libs/xg-xs.md 2.1): the program's own code treats 0x105 as "not linear".
- PUBLIC source (AMD's address library, MIT, part of AMD's open-source Vulkan driver; file kept as
  amd_addrtypes_public.h): AMD's swizzle modes are numbered 0 = linear, 2 = 256B_D, 5 = 4KB_S, 10 = 64KB_D. The
  program's numbers 0x100, 0x102, 0x105, 0x10a are 0x100 plus exactly these. INFERENCE (strong, not yet proven):
  the layout number is 0x100 + AMD's swizzle mode; the archive textures are stored in the Windows console GPU's
  "4 KiB standard" block arrangement. Proof would be: rearrange one texture by that rule, in memory, and see that it
  becomes a picture.
- Consequence: a PC driver chooses its own arrangement and cannot be told to read this one. So for these textures
  "the program's memory is the texture" is not possible as it is for rows: the same pixels have to be put into
  rows (the same content in another arrangement) for the PC's GPU.

## 2026-11-29 ~00:40 looked up (no run, no exe reading): where a texture's bytes are
- Already in the record: docs/exe-map/MAP.md 1.1-1.4, weave/d3d12_xs.cpp 7391-7519, FINDINGS lines 137/196/550.
- The program reserves TWO views of the same size (a CPU view, and a GPU-only view with no CPU access) and a pool
  of pages (one linear committed range, registered with device slot 74; the weave has it open as a heap on the PC
  device). Its page mapper (fn 0xf2c470) puts pool pages behind view pages: CPU view through
  XMemMapPhysicalPagesScatter, GPU-only view through queue slot 31 (each range names a POOL PAGE INDEX). One page
  number means the same page in both views. No address conversion table in the program: the page mapping is the
  whole mechanism (ATTRIBUTION line 102).
- Weave today: slot 31 is recorded exactly (g_view_pages: view address >> 16 -> pool page) and its own log line says
  'Nothing reads this record yet'. Slot 70 texture views are unanswered.
- Run 00:22: the proof's candidates are at addresses Windows calls reserved, no protection, private, inside a range
  of several GB. That fits the GPU-only view (reserved by the weave's memory library, never given CPU memory, by the
  program's own design). NOT measured: the candidate address against the view's base (the log writes neither).
- So the proof looked for bytes at a place where the CPU never has any. The bytes are in the pool, at the pool page
  the slot-31 record names for that view page (kinds 0: also in the CPU view at the same page number).
- Not built. Heaps trap: do not sort or interpret memory kinds; follow the program's own page record only.

## 2026-11-29 00:35 single measuring run (run-20261129-003523; numbers in %LOCALAPPDATA%\whiwhi\texture-proof\20261129-003523.txt)
- All four candidates were read BY THE PROGRAM'S PAGE RECORD (slot 31): the record names the pages from each address
  on, their pool pages follow each other, bytes mostly not zero. So the address named at device slot 70 lies in the
  view filled only through slot 31, and the bytes are in the pool where the record says. (Measured.)
- Rearranging by AMD's rule, statistic 'neighbouring elements differ' (rough: raw block bytes): texture 1 (256x256,
  1 level, format 98) and texture 4 (512x512, 8 levels, format 83): the texture's own number (mode 5) reads
  smoothest. Texture 2 (512x512, 8 levels, format 71) and 3 (256x256, 7 levels, format 71): mode 9 reads smoother
  than mode 5 (texture 3 clearly: 30.9 against 49.1; as they lie 60.8). In every case rearranged reads smoother
  than as the bytes lie. NOT a proof either way: the statistic is rough; where level 0 lies differs by mode
  (mode 5: after a small tail; mode 9: second half of a 64 KiB block) - the open point is the place of the levels
  for 8-byte-block textures, not the page record. The window (helper process, 15 min) is the real check: ExCorvus's eyes.
- Fault unchanged (image+0x161b994, then breakpoint image+0x14a6390).
- ExCorvus looked at the window (run 00:35): "they are very obviously textures but i think i have seen them before";
  "i am not certain but it kinda looks like 1 is an eye texture". Which row (as the bytes lie / rearranged) not yet
  said.
- PROVEN BY THE PICTURE (ExCorvus sent a screenshot of the proof window, run 00:35): top row (as the bytes lie) = stripes
  and scrambled bands in all four; bottom row (rearranged by AMD's rule with the texture's OWN number, mode 5 =
  layout 0x105 - 0x100) = four whole textures without seams: 1 shaped regions (format 98, blocks shown as colours),
  2 a cloud/noise pattern, 3 a round glow with a dark centre (her 'eye'), 4 blobs on a ground (mask/normal look).
  Textures 2 and 3 are the ones whose rough statistic preferred mode 9: the picture shows mode 5 is right for them
  too, and that level 0 lies where AMD's rule puts it (they have 8 and 7 levels). The raw-block statistic is not a
  judge for smooth textures. No further run needed for the proof.
- So measured: (a) the address at device slot 70 lies in the view filled through queue slot 31, bytes are in the
  pool by the page record; (b) layout number 0x105 = AMD address library swizzle mode 5 (4KB_S), levels included,
  with the library set up as family 0x8F / revision 0x28.

## 2026-11-29 ~01:00 THE REAL ANSWER - flow written before building (FLOW FIRST; not built; for ExCorvus's check)
The program's side (all measured, see above and docs/console-libs/xg-xs.md, docs/exe-map/DESCRIPTORS.md B, MAP 1.3):
 P1 archive read -> bytes of a texture land in pool pages (already in the Windows console arrangement, stored so
    in the archive; the program never rearranges them - it asks a 'computer' only for textures it fills itself).
 P2 page mapper: 'pool page Q shows at page P of the graphics view' (queue slot 31). Weave: recorded. OK today.
 P3 texture description built (type, size, levels, format, layout number 0x105 from the archive record; for a few
    small own textures the program ASKS XGSuggestSwizzleMode - weave refuses today, number stays 0).
 P4 device slot 70: (description, public view description + ADDRESS in the graphics view, destination descriptor)
    = 'make the view of the texture that is at this place'. Weave: unanswered for textures today. <-- THE WEAVE SITS HERE
 P5 draw: shader samples the descriptor.
The answer at P4, as the Windows console gives it: its GPU reads the bytes where they lie, in that arrangement.
A PC GPU has its own arrangement inside the driver and takes textures only in rows (D3D12/Vulkan have no way to
name another one). So the PC form of the same answer (ExCorvus's rule ANSWERS: same correct answer, other language):
 W1 by the page record: the pool pages behind the address (bytes are there when the view is asked - run 00:35).
 W2 AMD's rule for the layout number: each level put into rows (whiwhi_addr.dll; block-compressed: element = block).
 W3 a PC texture of the same description (same format - BC formats are PC formats too), rows handed to it.
 W4 the view the program asked for, written at the destination descriptor it named.
What is NOT the same as on the Windows console, said plainly: W3 is a second set of the texture's bytes (in rows).
 - if the program later changes the pool pages behind a texture (slot 31 remove/show, or writes), the PC texture
   must follow: on 'remove' of its pages the PC texture is let go; a view asked again is made again. Whether the
   program rewrites a texture's bytes in place after the view is made: NOT measured.
 - the work of W2/W3 falls on the program's clock (burst of views right before the first scene). Measure it.
Proven only for: two-dimensional textures, layout 0x105, with levels. NOT proven: arrays, cubes, volumes (AMD's rule
has them; one proof run can show them the same way), layout numbers 0x100/0x102/0x10a, and number 0 (unanswered
suggestion). So build in that order and refuse the rest by name until proven:
 step A: 2D, 0x105 (the bulk: 75 of the view kinds seen). step B: proof + answer for arrays/cubes/volumes.
 step C: XGSuggestSwizzleMode answered (candidate 0x100 = rows, what the weave's own computer lays out) - separate.
Whose code: W2 = AMD's public library on the PC (not in repo); W1/W3/W4 = weave/d3d12_xs.cpp at slot 70.

## 2026-11-29 ~15:40 THE REAL ANSWER, flow as given to ExCorvus ("write it, yes"); nothing built
Why now: at the fault the host movie (number 49) and the input icons (47) are placed and whole; each depends on ONE
thing, a texture set (FINDINGS 2026-11-29 'the loading minute is gone', second half). File-texture views (device
slot 70) are asked < 2 s before the fault in every run and are unanswered. Her idea: "it expects the textures we
decoded". NOT measured: that those views are these texture sets'; what the texture module's place method checks.

The program's walk (measured): P1 archive read -> a texture's bytes land in pool pages, in the arrangement they are
stored in (layout number 0x105 for nearly all). P2 page mapper says which pool page shows at which page of the
graphics-only view (queue slot 31; the weave records it). P3 the program builds the texture's description.
P4 device slot 70: 'make the view of the texture at this address, write it at this descriptor'. <- THE WEAVE SITS HERE
P5 a draw samples it.

The weave's answer at P4 (the same answer in the PC's language):
 W1 find the bytes by the program's own page record (proven 00:35).
 W2 put each level into rows by AMD's rule (whiwhi_addr.dll; proven by the picture for 2D, 0x105, with levels).
    Lesson of today's loading minute: write the rows in order into ordinary memory, never read back from
    write-combined / upload memory.
 W3 a PC texture of the same description and format; the rows handed to it (an upload: a PC buffer, one copy per
    level on a list of the weave's own, given to the PC queue the program's lists go to, BEFORE the program's next
    submission, so a later draw finds it filled).
 W4 the view the program described, written at the descriptor it named (the way buffers are answered today,
    incl. keeping the program's own copy of the descriptor the same).
 The same address + description asked again -> the PC texture already made is used again.

Honest points:
 a. A second set of the texture's bytes (rows) lives on the PC's graphics card. On the Windows console there is one.
 b. Whether the program takes pages away from a texture, or writes into it after the view is made (e.g. sharper
    levels streamed in later), is NOT measured. First build: nothing is let go, everything is counted (pages
    removed under a made texture; a view asked while part of its pages are not shown).
 c. The work falls on the program's clock, in a burst right before the first scene. Measured in step 1.
 d. Proven only for 2D + 0x105. Arrays, cubes, volumes, the other layout numbers and number 0 (the small default
    textures; XGSuggestSwizzleMode unanswered) are refused BY NAME and counted, as today, until proven.
 e. New graphics work of the weave's own (uploads). The driver has stopped the PC twice in earlier runs for
    reasons not found; a hang came once with a change at this border.
 f. Whether the fault goes away: not known. If it stays, that stands and is recorded.

Order:
 step 1 (one measuring run, no answer changed, no new graphics work): at every texture view asked: are all its
   pages shown; W1 + W2 done into scratch memory, timed, thrown away; which kinds would be refused by name;
   pages removed under an asked texture; the same address asked again.
 step 2 (one measuring run, behind a switch): W3 + W4 for 2D / 0x105. Read: device lost or not, the fault's
   place, the picture read-back.
 then: game test, commit; her word whether it becomes the ordinary way.

## 2026-11-29 ~15:50 ExCorvus on the flow (verbatim)
"that the game as well as the graphics card hold them might just be another discovery we made, to be honest. your
honest points are also a way to discourage i feel.  we have measured and mearused so much, we basically know ass
these things, because we have walked along the threads so much that we fixed things that were meant to throw us
off later.            let's go a ahead- let's weave it as it expects"
(= no separate measuring-only step; build the answer. The two holders of a texture may be a finding, not a flaw.)

## BUILT (weave/d3d12_xs.cpp, UNCOMMITTED, build 27/27): namespace file_textures before w_device_slot70
- on(): default ON; WHIWHI_FILE_TEXTURES=0 turns it off. answer(self, block A, block B, destination) called first in
  slot 70's texture branch; false -> unanswered as before (reason said once as '[file textures] a view not answered').
- Answers only: type 3 (2D), 1 slice, layout number 0x105, view dimension TEXTURE2D, format with element size
  1/2/4/8/16 (block-compressed: 8/16 per block), view format in the same family as the texture's.
- W1 texture_proof::through_page_record (else ordinary memory); W2 whiwhi_addr.dll (loaded from beside d3d12_xs.dll)
  layout + rows per level into ordinary memory, checked level by level against the PC device's own footprints
  (rows and row size must agree, else refused by name); W3 CreateCommittedResource (format = the family's
  typeless one, state COPY_DEST), an upload buffer, one memcpy, CopyTextureRegion per level + one transition to
  shader resource on the weave's OWN queue/list/fence, waited for before the call returns; W4
  CreateShaderResourceView at handle_to_pc(destination) + speak_slots(destination, 1, 70).
- Taken again when asked again: key = address, size, levels, format, sampled bytes + pool pages.
- Counted: asked / answered / made / taken again / bytes in rows / seconds (finding, rows, card) / reasons / pages
  the image took away or showed anew under a made texture (hooks in queue slot 31). Nothing let go.
- Lines: '[file textures] view N answered: ...' (first 12), '[file textures] so far: ...' at powers of two >= 16.

## RUN 15:41 (run-20261129-154135; single measuring run; page.txt made first) - the answer's first run
- No device lost. Fault image+0x161b994 at 29.5 s, breakpoint image+0x14a6390 ~32 s: UNCHANGED (let stand).
- By view 256: 75 answered = 75 PC textures made and filled (none asked twice), 15.3 MB in rows; finding the bytes
  0.002 s, rows 0.002 s, the PC's card 0.225 s (about 3 ms each, the wait for the card). Pages taken away / shown
  anew under a made texture: 0 / 0. (The count line comes at powers of two: the true total lies between 256 and
  511; kinds seen up to request 305.)
- Not answered by view 256 (181): type 4 (three-dimensional) 119, type 2 (one-dimensional) 27, layout number 0x0
  17 (the small default textures: XGSuggestSwizzleMode unanswered), layout 0x100 6, arrays/cubes of 2/4/5/6/12/32/
  53/156 slices 12 together, format 87 once (element size not in the weave's table: BGRA, 4 bytes).
- Views 1..170 come early (start-up: mostly the 1D / 3D / default ones); from view 171 on the file textures come in
  one burst about a second before the fault: mostly 2D 0x105 (answered now), plus arrays (view dimension 5, 10 =
  2D array, cube array) and volumes (dimension 8) with layout 0x105, refused by name.
- So: the flat file textures are answered and the fault did not move. Whether the refused kinds matter to it: open.

## 2026-11-29 ~16:00 ExCorvus: "even the descriptions of the kinds of textures are wrong. like some of the shaders, i think they are also not what they say they are"
Checked in run 15:41's log (kinds asked before the burst, requests 1..170): she is right about what I told her.
- The '119 three-dimensional' views are almost all ONE stand-in: type 4, 1 x 1 x 1, format 28, layout number 0x0,
  asked over and over (the only other early type-4 kind: 17 x 17 x 17 format 10 = a table of colours by shape).
- The '27 one-dimensional' ones: 256 x 1 format 29 and 128 x 1 format 65 (ramps / tables by shape).
- The same one-pixel stand-in exists in every shape: flat (formats 28, 30, 41), volume, cube (1 x 1 x 6, view
  dimensions 9 and 5), cube array (1 x 1 x 12), array (1 x 1 x 2). All with layout number 0x0 = the cases where the
  program asked XGSuggestSwizzleMode and the weave gave no answer.
- So the description says a SHAPE, not what the thing is: by use these are stand-ins (what a shader reads when
  nothing real is there) and tables, not pictures. My 'volume textures are by far the most' was a label read as a
  fact. For a one-pixel texture no arrangement exists to get wrong: what is missing for them is only the answer to
  the arrangement question (and for cubes/arrays where each face lies).

## 2026-11-29 ~16:10 ExCorvus: "no you are right. we need to analyze what these liars really are"
- Looked up docs/console-libs/xg-xs.md 2: XGSuggestSwizzleMode is asked only when the description's format byte is
  0xff (not in the program's own table); the number goes to description +0x2c; fn 0xabfae0 (footprint) treats a
  type-4 description with number 0 as 0x105. Section 2.2/2.3 there predate the finding 'number = 0x100 + AMD mode'.
- TWO SIDES: a read-only helper on Opus 5.5 (session ses_dd838add3ffe9Yl328QtPnyt8h; result file
  Temp\opencode\liars\LIARS.md) reads the program's side (who makes the one-pixel stand-ins and tables, what goes
  into them, what the suggestion's number is used for). Never send it a follow-up while it runs.
- MY SIDE (weave/d3d12_xs.cpp, measuring block of slot 70, UNCOMMITTED): per kind: how often asked, from where
  (return addresses), where its bytes lie, what they hold at first asking ('[texture views]   kind N ...' lines; a
  table by count at 64 / 256 / 1024 views). element_bytes(): formats 67 and 87..93 = 4 bytes.
- One game test (two starts) started: it is owed for the texture answer's commit, and its measuring run carries
  the look.

## GAME TEST 15:49 / 15:50 PASS -> COMMITTED e943fc8 (1226 commits, release build-1225); nothing uncommitted
- Plain run fault image+0x161b994 at 11.0 s; measuring run 39.3 s + breakpoint image+0x14a6390; no device lost.
- THE LOOK AT THE KINDS (Temp liars_kinds.txt + liars_kinds_look.txt; measuring run run-20261129-155000):
  all 96 kinds asked from ONE place (returns to image+0x4ecc821). 83 by the page record, 13 in ordinary memory:
  1 256x128 f61 full of differing bytes (program copied it in via xg computer); 2 1x1 f28 white (xg copy 4 bytes
  from the stack); 3 1x1 f30 00 00 00 ff; 4 1x1 f41 zero; 5 'type 4' 1x1x1 f28 white (xg copy); 6/7 1x1x6 f28 zero
  (cube view / array view); 8 1x1x12 f28 white; 9 1x1x2 f28 80 80 ff ff twice; 10 256x1 f29 white; 11 1280x720
  f67 flags 0, zero, AND device slot 133 placed that same address as format 42, flags 0x300004 with 'a real PC
  texture stands for it' (one address, two descriptions); 12 128x72 7 levels f41 layout 0x100 zero; 13 128x1 f65
  rising evenly (00 02 04 ...).
- Consequence for building (ExCorvus: "we're not giving the fixes tasks that the exe already does, right?"): the 13
  are laid by the program itself through the weave's layout library -> NO rearranging; where a PC texture exists
  from slot 133 the view must attach to it. Nothing built for them until the helper's page (liars\LIARS.md) is in.
- Owed: weave/README.md line for file_textures (with the next game test).

## 2026-11-29 ~16:25 ExCorvus: "could it be potentially that the textureproof textures are liars as well and ARE shaders?" -> "it's the rest few of the shaders that errored and we kinda sidelined"
Looked up in the last measuring run's wants ledger (run-20261129-155000\wants.txt; fault at 39.3 s):
- Pipelines from a stream (slot 86): 49,565 made (first at 7.2 s). NOT made, FIRST SEEN in the last ~4 s before the
  fault (35.1 - 38.5 s): vertex 'MUBUF 0' 1,451; 'a shader of stage 24 (the pass writes vertex and pixel only)' 628;
  vertex 'SOP2 53' 241; pixel 'VOP1 54' 182; pixel 'SOP2 6' 180; vertex 'reads v3 before any write' 144; pixel
  'SOP1 11' 134; pixel decode 'the program ends at word N but M words after it' ~85 in ~20 shapes; pixel VOP1 53 31,
  MUBUF 12 30, SOPK 21 29+13, MIMG 0 16-bit address 27+1, VOP2 33 14, vertex 'reads s0 before any write' 10, ...
  (about 3,300 together). Earlier ones (7 - 12 s): fixed sampler MIMG 32/36/39 351+4+686, 'a sampler the pass cannot
  tell' 204, 'a resource taken from the descriptor heap by number' 306, texel read typing 416, s9 address 20.
- This is the wave FINDINGS 2026-11-28 (run 15:55) called 'late shaders hit translator gaps' and set aside with
  'the UI fault is its own cause'. It comes together with the file-texture burst, right before the fault.
- Fits her reading (not proof): in the runs with the first way ON (the program took its stored pipelines, these
  slot 86 requests were never asked and nothing 'failed') the fault came ~20 s later (03:52) or not within the run
  (05:43, 12:49, 13:14: ended by the time limit, no fault line). Those runs were also slower, so 'later' alone
  proves nothing.
- The biggest group has a cause already solved this morning on the other road: a vertex program that FETCHES its
  inputs itself (table at s0/s1, first vertex s2; buffer loads MUBUF / typed MTBUF by element number) - the pass
  carries it when it is handed the input layout (PcShaderInput::fetch), and only first_way::try_make hands it.
  The stream of slot 86 holds the same public input layout. The two roads carry the SAME shaders (fingerprints).

## 2026-11-29 ~16:35 ExCorvus's picture (verbatim) - NOTHING BUILT, waiting for the helper's page
- "there erroring shaders are running through the code and get completed as they are being loaded. folded together
  with the textureproof textures"
- "you are correct, but let's wait for the subagent. good hypothesis but we need a but of a clearer picture to go
  ahead. but yes, basically. the shaders are mader of 2 parts and the weave completes them as they are getting
  loaded."
- My reading, which she confirmed: an erroring shader is not a finished thing; it is put together as it is loaded,
  and what completes it travels with it (tables like the proof textures among it); the weave's errors are the holes
  seen when it looks at one part alone. In our record: parcels packed fresh at each ask; errors of the kind
  'something is missing'; words after a program's end never read; the two holes closed this morning (sampler in the
  code, vertex fetch) were of this kind and are connected only on the first way.
- NOT confirmed by any measurement: a tie between a specific shader and a specific texture.
- HELD until the helper's page (Temp\opencode\liars\LIARS.md): connecting vertex fetch + code samplers on the slot 86
  road; the check 'does the same shader arrive with different contents at different moments'.

## 2026-11-29 ~16:45 THE HELPER'S PAGE (Temp\opencode\liars\LIARS.md, 272 lines, read in full) LAID BESIDE OUR RUN
Its marks MEASURED / INFERRED are in the file. What matters, with our side:
- THE STAND-INS: one start-up function fn 0x5bfe430 (called once from fn 0x374f390) makes ~23 one-pixel textures,
  each with a pixel the code writes itself: white, white with alpha 0, black, (0,0,0,255) in a whole-number format,
  all zero, middle grey, 0.0, 1.0, 'all bits set' float, the flat-surface colour; as flat, volume (white / black /
  zero), cube, stack of 6, cube stack of 12, stack of 2; + a 256 x 1 line of white (NOT a ramp: my label was wrong);
  + two one-pixel targets (colour, depth). Made through the texture maker fn 0x34beb0 (flag 8 = make the view at
  once via fn 0x501f530; a 0 from that = breakpoint 0x34c0bd). They are memory + description, no resource object;
  their only view is the one from an address at device slot 70. OUR RUN agrees kind for kind (13 kinds in ordinary
  memory, pixel written by the program through the weave's layout library).
- WHAT THEY ARE FOR: six of them are turned into VIEW POSITIONS ((view address - [0xa943aa8]) >> 5) kept in globals;
  fn 0x39c50: 'material has no texture in this slot -> the flat-surface position, else the texture's own'. White
  read by 93 functions, black by 116. = what a shader reads when nothing real is bound, found BY NUMBER in the table
  of views. (Our refusal reason 'a resource taken from the descriptor heap by number' is this way of finding.)
- THE LAYOUT QUESTION: asked whenever the record's LAYOUT byte is 0xff = 'let the library choose' (not 'format
  unknown': docs/console-libs/xg-xs.md 1, 2.1, 2.2 wrong on three points). 338 of 540 places that fill a texture
  record pass 0xff: nearly every texture the program makes itself. Unanswered, the program writes NOTHING: +0x2c
  keeps what lay in that stack memory (0 at start-up; could be a stale 0x105). Only for volumes still at 0 it
  writes 0x105 before the size question (fn 0x343e80 / fn 0xabfae0). With layout byte 0 it writes 0x100 itself.
  -> RISK in today's file-texture answer: a self-made texture carrying a stale 0x105 would be rearranged though
  its bytes lie in rows. Not seen (all 13 self-made kinds showed 0 or 0x100), but possible.
- SHAPES: no special path for one pixel. A cube is not a kind of description (type 3 with 6 / 12 slices); the cube
  exists only in the view; the same memory is viewed as cube and as stack. The shape is there because a shader that
  declares a volume or cube must be given one.
- TABLES: the 128 x 1 lines are 26 CURVES the program computes itself (fn 0x1dda8b0: 128 points each) and bakes into
  one-line textures so a shader can read a curve by position. The 33^3 volumes: thirteen EMPTY volumes (fn 0x1ca1d60
  x13 from fn 0x59abda0), created without data, filled later on the graphics side. Makers of 17^3, 256 x 128,
  1280 x 720 not found.
- For ExCorvus's picture ('the shaders are made of 2 parts and the weave completes them as they are getting
  loaded'): fits - a shader's rule + its table; tables are computed by the program (curves), filled by other shaders
  (the empty volumes), or stand-ins when nothing is there; found by number at run time.

PROPOSAL (not built): (1) the layout library answers the question: rows (the program's own number 0x100) - what the
weave's own 'computer' really lays and the PC's card reads; log the left-over value first. (2) views of self-made
textures with data: the bytes as they lie (no rearranging), a PC texture of the described shape, the view as
described (flat / volume / stack / cube). (3) self-made textures without data (canvases, the empty volumes): the
view attaches to the PC texture made when the program placed it - separate step, after reading how they are placed.
(4) file_textures: 0x105 only when the bytes come by the page record (never for ordinary memory).

## 2026-11-29 ~16:55 ExCorvus (verbatim) - GO for the order 1-3, and two instructions
- "people were building terrabytes of shaderlibraries because of these errors"
- "the beginning paragraph needs to be written into the next commit somehow... and your order is a good idea. but you
  need to take notes more thoughtfully"
THE PARAGRAPH she means (mine, to go into the next commit = FINDINGS + commit message, without any verdict on other
people): our own counts - about a thousand different shaders, over fifty thousand different pipeline requests made
from them. If every completed combination is taken for a finished shader of its own, every combination has to be
stored, and the pile grows without end. If it is understood as a few rules, each completed as it is loaded (its
table, its stand-ins found by number, its state), the pile stays small.
THE INSIGHT OF THIS AFTERNOON, in one place (what I should have noted when it was said, not only the measurements):
 1. A description names a shape a shader declares, not what a thing is (ExCorvus: "they are also not what they say
    they are").
 2. A shader is two parts: the rule (code) and what completes it when it is loaded - tables (curves the program
    bakes, volumes other shaders fill, file textures used as numbers), stand-ins for everything not bound, found by
    number at run time (ExCorvus: "the shaders are made of 2 parts and the weave completes them as they are getting
    loaded").
 3. The weave's 'errors' on such shaders are the holes of one part seen alone; the sidelined late wave is this.
 4. Do not give a fix a task the exe already does (her question): the program lays its own textures' pixels itself.
ON NOTES (her criticism): I had written down counts and addresses and not the meaning; the paragraph she wants in the
commit existed only in chat. From now: when an insight is said (hers or mine), it goes into the notes at once, in
plain words, before the next measurement.

## BUILT ~17:10 (UNCOMMITTED: weave/xg_xs.cpp, xg_xs.h, tests/test_xg.cpp, d3d12_xs.cpp, README.md; build 27/27)
WHY each piece is what it is (the meaning, not only the code):
 1. THE QUESTION ANSWERED (xg_xs.cpp XGSuggestSwizzleMode -> writes 0x100, returns ok, logs what the field held
    before). Why 0x100 and why this is not a made-up success: the question is 'you choose'; the one who lays the
    pixels is this same library, and it lays rows; the PC's card reads rows; 0x100 is the program's own number for
    rows. So the three places that must agree (the choice, the laying, the reading) now say the same thing.
    Before, the program kept a left-over from memory as the number.
 2. VIEWS OF TEXTURES THE PROGRAM MADE ITSELF (d3d12_xs.cpp file_textures::own_rows). The dividing line is WHO LAID
    THE BYTES, not the number in the description: an address the page record shows = an archive texture in the
    Windows console's arrangement (AMD's rule); an address in ordinary memory = laid by the program through the
    weave's layout library = rows. For the second family nothing is rearranged (the exe already did that work):
    the rows are handed as they lie to a PC texture of the described shape (line, flat, volume, stack; a cube is
    only a view), layout taken from the layout library itself (whiwhi_xg_layout / whiwhi_xg_total_bytes), checked
    row for row against the PC device's own count. The same memory viewed in two kinds = one PC texture.
    Refused by name: a layout number other than 0 / 0x100 in ordinary memory (it would say 'not rows').
    NOT KNOWN: whether the program writes into such memory after the view exists (an empty canvas) - counted as
    'all zero when asked'. A canvas the program PLACED (device slot 133) has a PC texture already: attaching the
    view to it is the later step, not built.
 3. SAFETY LINE: the archive path no longer falls back to ordinary memory; 0x105 is only read by AMD's rule when
    the bytes come by the page record.
 Shared: filled() = make a PC texture, fill it over the weave's own queue, wait.
NEXT: one game test (two starts): owed for a commit, and its measuring run shows what the stand-ins' views do.
