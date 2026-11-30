# Check 2 - second reader on FLOW-2-PLACED-TEXTURE.md (read only; nothing built, run or changed)

## 1. The facts of section A
- MEASURED (port log line 1117): Map asked for a texture at 0x293dabdf000, dimension 3 (two-dimensional), 256 x 1 x 1,
  one level, format 2, flags 0x0, range 0..0 (it writes, it does not read); refused. Line 1118: the fault on thread 8948
  (0x22f4), the same thread that wrote the three driver refusals just before (lines 1107-1112).
- MEASURED (code): only placed_texture (d3d12_xs.cpp ~10047) gives a texture a program address without "lies in the
  program's memory"; the other places that set an address are buffers (~10141) and descriptor heaps (~9105). So this
  texture came through device slot 133 and its fallback. Its creation is NOT in the log: slot 133 writes only its first
  8 creations, the layout library only its first 96 descriptions (full by line 873), slots 25/108 only 12 sizes.
- MEASURED: every other condition holds. Two-dimensional, one level, one slice, flags 0 after the console-only bits are
  dropped (no drawing flags), 256 x 16 = 4,096 bytes a row (a multiple of 256), address on a 4 KiB boundary, and the
  fork's call is there (other textures lay in rows in the same run, lines 594, 596, 1035, 1040, 1043). No "could not
  lie" line and no "refused the texture in rows" line for this address, although that line had room for one more
  (3 of 4 used). Sample count is not in the Map line (INFERENCE: 1).
- MEASURED: 0 Map refusals and 0 rows refusals in both boot runs of 01:31.

## 2. The cause in section C
- MEASURED (code ~9880): format 2 is in none of the table's ranges, so it gets 0, and texture_in_program_memory gives up
  without a word (~9924-9927). The cause is right.
- The fork (E:\vkd3d-fork\libs\vkd3d\resource.c ~4402, exported as vkd3d_xbox_texture_on_memory) - MEASURED: it wants
  2D, one level, one slice, row-major, no render-target or depth flag, a 4 KiB boundary; a colour format with 1 x 1
  blocks (format 2 -> R32G32B32A32 float, 16 bytes, utils.c line 51: passes). It makes a linear image and refuses it
  unless the driver's row pitch is exactly width x bytes per pixel from offset 0 (~4475-4482): yes, width x 16. Then
  it imports the program's memory (memory.c ~2516) in the driver's own size, rounded up to 4 KiB.
- INFERENCE, three risks the plan does not name:
  - The fork does not ask the driver whether a format is supported in linear tiling before it makes the image. In
    Vulkan that is outside the rules, not a clean refusal. Likely fine for the 16-byte float format on this card; least
    sure for the 12-byte formats (5-8).
  - The fork imports the driver's size, not the size the program set aside. If the driver wants more than 4,096 bytes
    for a 256 x 1 image, the import reaches past the program's block. Nothing logs the two sizes side by side.
  - The import can fail. It failed in this same run for three 3840 x 2160 one-channel textures (0x8007000e, lines
    1107-1112; FINDINGS 2026-11-29 night "seen, not followed"). The 256 x 1 lies in the 0x293... range where imports
    worked; the refused ones lie at 0x2911.... Why is not measured.
- The comment above texture_in_program_memory (~9900-9901) still says "a 64 KiB boundary". The code and the fork use
  4 KiB. Stale.

## 3. How the program writes it
- MEASURED: for textures, slots 25/108 answer the layout library's total (~11707-11711), and that library lays rows
  of width x bits / 8 with nothing between them (xg_xs.cpp ~144-145). Format 2 is 128 bits there (~66), so the program
  is told one row of 4,096 bytes = what the fork places.
- INFERENCE (strong): Map returns to image+0x5121894 (image start = fault address minus +0x13360a3). That lies between
  fn 0x5121690 and fn 0x5121980: the program's own texture-open function that lays rows as the layout library told it
  (FINDINGS 2026-11-28, the video layers). There it "quietly gives up when Map is refused".

## 4. The table
- Public DXGI numbers and bytes per pixel to use: 1-4: 16; 5-8: 12; 9-18: 8; 23-39 and 41-43: 4; 48-54 and 56-59: 2;
  60-65: 1; 67 (R9G9B9E5): 4; 85, 86 (B5G6R5, B5G5R5A1): 2; 87-93: 4 (89, XR bias: the fork has no format for it,
  so it gets a clean refusal); 115 (B4G4R4A4): 2.
- Stay 0: 19-22, 40, 44-47, 55 (depth families: the fork makes them as depth, not colour); 66 (R1, 1 bit); 68, 69
  (pairs); 70-84 and 94-99 (blocks); 100-114 (video); 116 and up (118-120 are the console's depth formats, FINDINGS
  2026-11-27 and 2026-11-29; 121-127 are not measured).
- The plan's words "packed formats stay 0" would wrongly drop 67, 85, 86 and 115. Each of these is one 2- or 4-byte
  word per pixel with plain rows; the layout library gives the same size for them.
- MEASURED: the weave already holds this table. xg_xs.cpp bits_per_pixel (exported as whiwhi_xg_bits_per_pixel) is
  the one that told the program its rows, and element_bytes (d3d12_xs.cpp ~10176) is a third copy. A fourth list
  written by hand can drift from what the program was told. Better: take the layout library's number and leave out
  the depth, block and video formats.
- The other caller: lens::placed (~10774), in measuring runs with the texture proof only. It looks once at the bytes
  at a placed texture's address. With more formats known, it sends more pictures (still capped). The game test's
  verdict is not touched.

## 5. What else changes in the boot runs
- MEASURED: every placed texture that is written in the boot runs' logs and that today gets "a PC texture of its own"
  carries a drawing flag (formats 28, 19, 65, 87, 10, 42 with flags 1/2/4/5). These stay as they are. The ones past the
  logging limit are not visible, so which textures move into memory is not known. The new log must show them.
- Readers of a texture that now lies in memory:
  - Views made from the resource (slot 18) and copies see the in-memory image. The image allows copying from and to it.
  - GetDesc (resource slot 10, ~11969) - MEASURED code: for every resource that lies over the program's memory it
    replaces Width with its byte count. That is meant for buffers. For a texture in rows it tells the program the
    wrong width: 4,096 instead of 256 here, 4,194,304 for the 2048 x 2048 video layer. The program does call GetDesc
    (port line 570). On which resource is not measured.
  - Views by address (slot 70, own_rows ~11057): the weave copies the bytes, at the time of the view, into another
    PC texture. So the one memory holds only for views made from the resource. This was there before the change and
    stays (it may be why 52 of 108 such textures were "all zero when asked").
  - The fork's image has no "other formats allowed" flag. A view in another format of the same family is outside
    Vulkan's rules. This already applies to the typeless formats in today's table.

## 6. Source or stacked
- The table change is at the source: the step that decides where the texture lies. Map is not touched. Right.
- Missing from the plan:
  - docs/SEQUENCE.md has no entry for this strand, neither the port's stop nor the row textures past the video layers.
    It needs one in the same commit.
  - The three driver refusals of the same step (FINDINGS 2026-11-29 night).
  - FINDINGS 2026-11-30 01:06: "Whether the port's Map refusal and its stop depend on the missing store is not
    measured". It is another open candidate for the fault. The plan already says the link to the fault is not shown.
- No contradiction with the record found.

**Verdict: GO WITH CHANGES.**
(1) Take bytes per pixel from the layout library's own table (or exactly the list in point 4): 67, 85, 86 and 115 go
in; the depth families, 66, 68 and 69, blocks, video and 116 and up stay out.
(2) Correct GetDesc so that the width becomes the byte count only for buffers, in the same step (ExCorvus decides).
Otherwise every texture that moves into memory reports a wrong width.
(3) Log each reason once per format, with the description. Also log the "lies in the program's memory" line once
per format, not only the first eight.
(4) Before the 12-byte formats go in, have the driver asked (a probe without the program) whether it takes them in
linear tiling, or leave 5-8 out for now.
(5) Fix the stale "64 KiB" comment. Add the SEQUENCE.md entry, and name the three driver refusals as the same step's
other negative.
