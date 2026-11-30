# What these bastards really are: the shadow slots and format 118

Read-only reading of the program file `game_scarlett_master.exe` (1.0.2.1), 2026-11-29 night. Nothing was run and
nothing was changed. The weave's port log of 21:25 (`%LOCALAPPDATA%\whiwhi\port-logs\20261129-212500-34176.log`) was
read only to check the arithmetic against what the run showed. Scratch files (`d_*.txt`, the helper scripts) stay in
this folder and are not meant for the repository.

**MEASURED** means read in the file (or computed from the file's own constants). **INFERRED** means my conclusion from
what was read. **KNOWN** means it was already in the record before tonight.

---

## Part 1: in plain words

**The shadow slots.** At start-up the program sets aside a fixed set of memory blocks for the shadows of its lights:
a few large ones, more medium ones and many small ones. It makes them once, when the lighting starts up, and keeps
them. It does not make new ones each frame. Each block is then described three times, as three textures, all on the
same memory:

- a box of six square faces, for a light that shines in every direction;
- one large square, for a light that shines one way;
- a stack of three squares, for a third kind of light.

A block holds one of these at a time. Which one depends on the kind of light the block is serving. The program tells
its own bookkeeping that the three are the same memory.

The program uses that memory in three ways, and it is honest about each:

1. **It draws depth into it.** When the textures are made, it makes a depth view for every face. That is how the
   shadow picture gets drawn.
2. **It reads it as plain numbers.** Its read views are not depth views. They are plain 16-bit number views of the
   same memory.
3. **It writes into it with its own compute program**, also as plain 16-bit numbers. Each frame, for up to twenty
   lights, it copies one block of a light into another block of the same light. The copy is a small compute job
   with one work group for every 32 by 32 pixels. The only name the program has for this work is its effect name
   "shadowZCM".

So the "depth texture that compute can write" is really one 16-bit block of memory that the program treats as depth
while it draws shadows, and as numbers while it reads or copies them. On the Windows console that is ordinary. A PC
card will not let one image be both a depth target and a compute-writable image. The program never asks to *write
depth* by compute: every writable view it asks for is the "numbers" view of the depth part.

**Format 118.** The program's own code treats 118 as a texture with two parts: a 16-bit depth part and an 8-bit
stencil part (stencil is a small per-pixel mark that drawing can test). It reads the depth part as number 119 and the
stencil part as number 120. That matches Microsoft's public DirectXTex library, which names them depth 16 with
stencil 8 (118), the depth part (119) and the stencil part (120). There are two textures of this kind:

- a 1024 by 1024 one made at lighting start-up. It is drawn into as a depth target, its stencil part is read
  separately, and compute passes read it too;
- a screen-sized one, made at the same time as the other screen-sized textures, which compute may also write.

The program does not make these at once. It puts them in a shared pool and builds them later, on a worker thread. That
is why tonight's stop happened on a job thread.

**What is still not known.** Which block of a light is the kept copy and which is the working copy. Exactly where
the 1024 one gets drawn into. And one size question for format 118: the program's own table counts 16 bits per pixel,
while Microsoft's public library counts 24 bits, because the stencil part is stored after the depth part. That
matters for how much memory the pool sets aside (see B5).

---

## Part 2: answers with addresses

### What was already in the record (KNOWN)

- FINDINGS 2026-11-29 03:09 and "the port's first stop": the shadow chain fn 0xcba630 -> fn 0x56fffa0 ("shadowZCM",
  "shadtexture_ld") -> fn 0xcc1a70 -> fn 0xf7c7b0 -> fn 0xf7d7c0 -> fn 0x14a6140 -> fn 0x14a61f0 -> fn 0x14a62e0, and
  a null from fn 0x5204e60 leads to the breakpoint at image+0x14a6390. Also: format 53, clear format 55, the
  depth-target and unordered-access flags together, the three shapes on one 8 MiB-spaced address, more than 256
  writable views in format 56 (kinds 4 and 5) returning to image+0x1647616. The weave makes these as depth targets
  and makes the writable views of no resource. SEQUENCE.md beat 5 and INDEX.md say the same.
- FINDINGS 2026-11-27: the 2560 x 1440 format-118 texture (flags 0x80300006) at the size question, and the stop at
  image+0x344196 in fn 0x343e80. Format 118 is not in the public DXGI list. The program's table (fn 0x4d9f3c0,
  0x61ed5b8) gives 16 bits for 118, 119 and 120. weave/xg_xs.cpp answers 16 bits (checked: line 90).
- docs/exe-map/DESCRIPTORS.md (a page that counts as questions only) names fn 0x16475f0 as the slot-19 wrapper.

Nothing below was in the record unless it is marked KNOWN.

### A1. One slot, three descriptions: who decides, when, how many, and are they kept

- **Who makes them.** MEASURED: fn 0xf7c7b0 calls fn 0xf7d7c0 four times, once per size tier, with list numbers
  (0,1,2), (3,4,5), (6,7,8) and (9,10,11). For each slot, fn 0xf7d7c0:
  - builds three descriptions with the description builder fn 0x501f4a0, all with format 55 and with 6, 1 and 3
    slices;
  - takes the sizes and alignments of all three (fn 0x327d160) and allocates ONE memory block that fits the largest
    (fn 0xcbb020);
  - makes the three textures at that same address through fn 0x14a6140;
  - stores the block's address in a table at 0x849ce60.

  The texture lists are at 0x849c0e0, 16 bytes per list. List a holds the six-face shape, list b the single face,
  list c the three layers.
- **The program declares them aliases.** MEASURED: in fn 0xf7d7c0, fn 0x146f230 attaches to each of the three
  textures a record listing the other two, a "same memory" record kept in the texture's extension chain at +0x30,
  tagged 2. The gate byte 0x849fb60 is set to 1 in the same function. The pool code fn 0x2473e20 uses fn 0x146f230
  the same way for pool resources that share pages.
- **Sizes.** MEASURED: fn 0x593fb70 computes them from one number n. The single face is 2n x 2n. The six-face and
  three-layer shapes are fitted to the same area: round the area down to whole 256 x 256 tiles, take a sixth or a
  third, take the whole square root, multiply by 256 (with a minimum of 128 or 256). Constants are at 0x615ca94,
  0x615bacc, 0x615a240, 0x616e090, 0x615ad70 and 0x615b98c. For n = 1024 that gives 2048 / 768 x 6 / 1024 x 3, the
  shapes seen in the run. The block size is 2n x 2n x 2 bytes = 8 MiB for n = 1024.
- **How n is chosen.** MEASURED: fn 0xcc1a70 calls fn 0x5ed7bd0 with the quality setting; its table at 0x63def88
  gives 384, 512, 512, 1024. fn 0xf7c7b0 derives the tiers from that number: the largest tier gets twice it (at most
  768 only on the lowest setting, byte 0x84a1024), the next gets it, the next gets it or half of it. If making fails,
  fn 0xcc1a70 retries one quality level lower. At the lowest level it stops at its own breakpoint (0xcc1f0e).
- **How many.** MEASURED: fn 0x5726900 adds two counts per tier. fn 0x200ce20 writes them as constants into
  0x84a59f8 and 0x84a5a00. The result is 4 slots in the largest tier, 24 in the middle, 76 in the small one and 0 in
  the last: **104 slots, 312 textures, 312 writable views** per set.
- **Checked against the run** (MEASURED, by arithmetic against the port log):
  - the first four views lie 8 MiB apart (largest tier, n = 1024);
  - the 16th, 32nd and 64th lie on a 2 MiB step from the end of that tier (n = 512);
  - the 128th and 256th lie on a 512 KiB step from the end of the middle tier (n = 256).

  Every logged address fits. So in that run the per-tier numbers were 1024, 512 and 256, which would mean the quality
  setting's number is 512 (INFERRED).
- **Who hands them out.** MEASURED: fn 0xf7df80 fills 104 "shadow records" at 0x84c57c0, 0x150 bytes each, in two
  groups of 84 and 20. Each record holds three list numbers, one per kind of light, plus one slot index. fn
  0x4e7d590(record, kind) returns the list and index:
  - kind 1: the six-face list;
  - kind 2: the three-layer list. When the three-layer switch 0x849fb60 is off it falls back to the six-face list,
    and fn 0x22c3a0 then counts 5 faces for kind 2;
  - kind 3: the single-face list.

  fn 0x22c3a0 gives the face counts: 6, 3 (or 5), 1.
- **One shape at a time.** INFERRED: each slot serves one light record, and the shape comes from that light's kind.
  That two shapes of one slot are never used in the same frame was not measured.
- **Kept across frames.** MEASURED: they are made only in the lighting start-up (fn 0x56fffa0 -> fn 0xcc1a70). They
  are rebuilt only through fn 0x327d9b0, which also calls fn 0xcc1a70 (INFERRED: a settings change), and torn down in
  fn 0x327bf90. A second set of 12 lists (0x849c560, views at 0x849fc50 and 0x849c620) is made only when byte
  0x8d59c29 is 1. That byte is used all over the program; its meaning was not read.

### A2. The writable views: who asks, for which shape, and what writes through them

- **Who asks.** MEASURED: fn 0xf7c7b0 loops over the 12 lists. For every texture it asks a writable view with fn
  0x1647220 (call sites 0xf7ca4a for set 1 and 0xf7d01f for set 2), stored in lists at 0x849fb90. It then asks
  read views with fn 0xf7d260, five per texture, stored in five lists per shadow list at 0x849c1a0 (stride 0x50).
  fn 0x1647220 -> fn 0x1647460 builds the view description -> fn 0x16475f0 calls device method +0x98 (slot 19,
  CreateUnorderedAccessView). The call returns to image+0x1647616: that is why every logged view "returns to" the
  same place. The request (constant at 0x615c130 plus the slice count) asks for mip 0, all slices, plane byte 1 and
  "own format". The gate byte 0x849fb80 is written once, to 1, in fn 0xcbfe40, so the views are always asked.
- **Which format.** MEASURED in fn 0x1647460. These are the program's own rules:
  - 55 (depth 16) asked with plane 1 gives view format **56**;
  - 40 or 20 (32-bit depth) with plane 1 gives 41;
  - 20 with plane 2 gives 62;
  - **118 with plane 1 gives 56, and 118 with plane 2 gives 62** (8-bit stencil as unsigned numbers).

  The kind comes from the texture: 4 (2D) for one slice, 5 (2D array) for six or three slices, 8 for volumes. The
  same rule appears in the general helper inside fn 0xccad00: depth formats 20, 40, 55 and 118 always get the plane
  byte set to 1 before a writable view is asked. **The program never asks a writable view in a depth format.**
- **What writes through them.** MEASURED: each frame, fn 0x50ec910 builds a copy queue (entries at 0x84be0a0, count
  at 0x84be230) from up to 20 lights:
  - the light index list is at 0x84ce040, the light table at 0x84be240, 0x2f0 bytes per light;
  - each light has two shadow-record numbers, at +0x244 and +0x246, and its kind at +0;
  - lights whose shadow record has byte +0x14a equal to 3 are skipped.

  fn 0x1063fe0 runs the queue through fn 0x1064960. For each entry it:
  - takes the read view of the slot named at +0x244 (lists 0x849c1a0, the one of five chosen by a per-thread byte
    +0x1294);
  - takes the writable view of the slot named at +0x246 (lists 0x849fb90);
  - moves both through the program's state function fn 0x4dbce00 (state codes 0x103, 0x105 and 0x112, not decoded);
  - calls fn 0x3281920.

  fn 0x3281920 binds the read view and the writable view to two shader variables (ids at 0x849fb78 and 0x849fb7c),
  binds 1/width and 1/height as constants (0x849fb7a), picks a compute program from the shader group at 0x849fb70,
  and calls fn 0x56a20 with ((w/2)+15)/16 by ((h/2)+15)/16 groups. **It copies one slot of a light into the other
  slot of the same light, at full size, by compute.** The effect is looked up by the name "shadowZCM" (fn 0x1adcbd0,
  kept at 0x849fb68); the shader group and variable ids are looked up by hashes, so no other names exist as text.
  A second, draw-based path (taken when byte 0x849fb7e is 0) exists in fn 0x1064960. MEASURED: 0x849fb7e is only
  ever set from 0x849fb80 (= 1), in fn 0x56fffa0 and fn 0x764800, so the compute path is the one taken.
- **Is the write essential?** MEASURED: the program skips the dispatch on its own when the compute pass was not found
  (byte 0x6add8e0 == 0xff, tested at 0x1064c41). Nothing on the CPU side reads the result. INFERRED: if nothing is
  written, the target slot keeps whatever it held before, so that light's shadow is missing or stale. The program
  does not stop. It matters for correct lighting, not for getting a first picture. INFERRED: the weave's line
  "a dispatch asked with no pipeline state set" in the run may be this copy.

### A3. How they are read afterwards

- MEASURED: the read views come from fn 0xf7d260 -> fn 0x501f530, which builds a shader-resource description (the
  default component mapping 0x1688 is in it). The format rule is the same as above: 55 with plane 1 is read as
  **56**, plain 16-bit numbers. The read is never in format 55: a read view cannot be a depth format. 118 with plane
  1 is read as **119**; 118 with plane 2 as **120**, with plane slice 1. 20 with plane 1 or 2 is read as 21 or 22.
- MEASURED: right after each texture is made, fn 0x14a63a0 makes one read view per slice and mip (fn 0xf7d260) and
  one depth view per slice and mip (fn 0x14a6630). They are kept in the target object at +0x28 / +0x38.
- Which passes read the shadows for lighting: not established. The names "shadtexture_ld" and the short name at
  0x6784580 are turned into ids by fn 0x19f3f90 (kept at 0x6add8dc and 0x6add8d8). Their users are fn 0x6eea00,
  fn 0x6ef510, fn 0x570a160 and fn 0x32ae3d0, which were not read.

### A4. Is "depth target" what it seems?

- MEASURED, yes. fn 0x14a63a0 -> fn 0x14a6630 -> fn 0x14a6940 calls device method +0xa8 (slot 21,
  CreateDepthStencilView) for every face and every mip. It uses the texture's own format: 55 for the shadows, 118 for
  the 118 textures. For 118 and 20 it may add a read-only flag for each plane. The program builds real depth views
  for each face at creation.
- Not traced: the command-list call (slot 50) that sets one of these depth views as the target during the shadow
  draw. INFERRED: that is what the views are for, and the draw-based copy path also points that way.
- So these textures act as depth targets **and** as 16-bit number images, on one memory. The flags do not lie. They
  name two uses that a PC splits into two kinds of image.

### B. Format 118 (and 119, 120)

- **B1. What the numbers mean.** MEASURED from how the program uses them:
  - 118 is a texture with a depth part and a stencil part. Its depth views are made in 118, with read-only flags per
    plane. Its read views are 119 (plane 0) and 120 (plane slice 1). Its writable views are 56 (16-bit depth part)
    and 62 (8-bit stencil part).
  - 119 is the depth part read as numbers, and 120 the stencil part.

  Public source: Microsoft DirectXTex (MIT), DirectXTex/DirectXTexP.h, local copy `DirectXTexP_public.h` lines
  189-193: `XBOX_DXGI_FORMAT_D16_UNORM_S8_UINT` = 118, `XBOX_DXGI_FORMAT_R16_UNORM_X8_TYPELESS` = 119,
  `XBOX_DXGI_FORMAT_X16_TYPELESS_G8_UINT` = 120. DirectXTex/DirectXTexUtil.cpp (local copy
  `DirectXTexUtil_public.cpp`, fetched from github.com/microsoft/DirectXTex) lists all three as planar and as
  depth-stencil, at 24 bits per pixel (lines 604-607), 16 bits per colour (lines 732-734), and with rows "height +
  half height" (line 1182), meaning the stencil part sits after the depth part in the same memory.
- **B2. The 1024 x 1024 one.** MEASURED: fn 0x56ff350 builds a 1024 x 1024, one-level, one-slice description of
  format 118 (fn 0x501f4a0, at 0x56ff363) and hands it to fn 0x1d962a0 with pool id 0x440024 and clear value depth
  1.0 / stencil 0. The result is kept at 0x8fdc520. It then asks a read view of the stencil part (plane byte 2, so
  format 120) through fn 0x1ce8b90 -> fn 0xf7d260, kept at 0x8759cd0. fn 0x56ff350 is called from the lighting
  start-up fn 0xcba630 (0xcba7fb), the same function that starts the shadows, and through a piece at 0x329a0b0. It
  does not ask the writable mark: program flag 0x80 is absent, which matches the logged flags 0x2.
  - **Why it stops on a job thread.** MEASURED: fn 0xcc2520 sends a resource with a pool id into a pool (fn
    0xcc2680 / fn 0x127e8c0 decide), not into an immediate make. The pool is built later by the one-time job fn
    0x3239250 -> fn 0x2473850. That job makes the pool's textures through fn 0x2473e20. fn 0x2473e20 hands out
    64 KiB pages over the frame's phases, makes each texture at its address through fn 0x131a270 -> fn 0x193de10
    (device method +0x428, slot 133), and then marks textures that share pages as aliases (fn 0x146f230). After that
    the job makes the pool's pending read, writable, depth and target views (lists at 0x75eaea0, 0x75eaea8 and
    0x75eaeb0). fn 0x131a270 stops at image+0x131a2ad when fn 0x193de10 returns false. That is tonight's stop, and
    the stack matches: +0x24740d5, +0x2473903, +0x3239287. These shadow slots are *not* pooled: fn 0xf7d7c0 passes a
    zero pool id. They are made at once, which is why their stop was in fn 0x14a62e0.
  - **What it is used for.** MEASURED: three render functions read it.
    - fn 0x11ab480 and fn 0x33a2280 move it to state 0x103 and bind its own read view (+0x28) to shader variable
      0x9e6f160 and its stencil view to 0x9e6f162. **If the texture is missing, they bind a default texture
      (0x9f361d0) instead.** fn 0x11aa610 reads it the same way.
    - fn 0x359e580 is a compute step. It reads it, or its partner at 0x876f828, and writes through writable views
      (0x876f810 / 0x876f830, made in fn 0xccad00) of other textures, alternating by a byte.

    The function that draws into it was not found. fn 0x206ea0, gated by byte 0x6ba7cd0, is the candidate
    (INFERRED).
- **B3. The 2560 x 1440 one.** MEASURED: fn 0xcd0da0 builds a screen-sized depth description. Width and height come
  from fn 0x7b4d80 / fn 0x7b4dc0. The format is 118 if byte 0x8d42aa8 is set, else 55. That byte is written only
  with 1, in fn 0xcc9790, so it is 118. Program flags 0xc8 include 0x80, the writable mark. The pool id is 0x550046,
  and the result is kept at 0x8d41f58 with a stencil read view at 0x8d41f78. INFERRED: this is the 2560 x 1440 x 118
  texture with flags 0x80300006 seen on 2026-11-27. Format, writable mark and screen size match; the size question
  then came from the same pool path (fn 0x193de10 -> fn 0x343e80). It is read or used by about fifteen functions
  (0x35d54c0 and its neighbours), which were not read.
- **B4. Drawn into, cleared, read?** MEASURED:
  - the program sets a clear value for depth and stencil;
  - it makes depth views of both textures;
  - it makes read views of the stencil part, and of the default part (+0x28);
  - writable views of 118 resolve to 56 or 62.

  The actual draw call into them was not traced (see A4).
- **B5. A size question I could not settle.** MEASURED: the program's own table (fn 0x4d9f3c0, used at about 158
  places) says 16 for 118, 119 and 120. Public DirectXTex says 24 bits per pixel, planar: depth part, then a stencil
  part half its size. INFERRED: the table counts the depth plane only. Answering the size question for a 118 texture
  with 16 bits per pixel could leave no room for the stencil part. That matters inside the pool, where the program
  packs textures page by page using the sizes it is told. Not measured.

### C. What the program needs back

- **A (shadow slots):** the program needs each slot to be one memory that it can, at different moments, draw 16-bit
  depth into face by face, read as 16-bit numbers face by face, and overwrite as 16-bit numbers from its own compute
  copy. It also needs the three shapes of a slot to share those same bytes, as it declares.
- **B (format 118):** the program needs a texture with a 16-bit depth part and an 8-bit stencil part, placed at the
  address its pool chose. It needs to draw into it as depth and stencil, read the depth part (119) and the stencil
  part (120, plane slice 1) separately, and, for the screen-sized one, write the depth part as 16-bit numbers (56)
  and the stencil part as 8-bit numbers (62). It also needs a size answer that covers both parts.

---

## Where the reading stopped

- The light side. Who fills a light's two shadow-record numbers (+0x244 / +0x246 in the 0x84be240 table), and which
  one is the kept copy and which the working one. The copy goes from the +0x244 slot to the +0x246 slot. I stopped at
  fn 0x50ec910 / fn 0x2299b0.
- The shadow draw itself, and the passes that read the shadows for lighting: fn 0x6eea00, fn 0x6ef510, fn 0x570a160
  and fn 0x32ae3d0 (users of the "shadtexture_ld" id). Not read.
- The state codes of fn 0x4dbce00 (0x103, 0x105, 0x10e, 0x112). Not decoded, so I do not name them as D3D states.
- The writer of the 1024 x 1024 118 texture (candidate fn 0x206ea0, 0x21b0 bytes, no texts) and the fifteen users of
  the screen-sized one. Long branching with no texts; stopped there.
- The meaning of the second set gate byte 0x8d59c29.

## What I could not establish

- That one slot never holds two shapes in the same frame (only that the program marks them as one memory).
- That the weave's "dispatch with no pipeline state" line is this shadow copy.
- That the screen-sized 118 texture from fn 0xcd0da0 is exactly the 2560 x 1440 one of 2026-11-27 (strong match, not
  proven by address).
- How much memory the Windows console really gives a 118 texture (16 or 24 bits per pixel). See B5.
- Why the largest tier ran at 1024 (quality number 512) and the small tier at 256 (fn 0x4fc5000 not read).
