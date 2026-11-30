# Night step 2 - a texture the program places in its memory, where the port stops (flow first)

## A. What was measured (port start 2026-11-30 01:35, by ExCorvus's hand; read only)
- Port log line 1117: the program asks Map for a texture it placed at an address of its own memory: 256 x 1 pixels,
  format 2 (four 32-bit floats a pixel, 16 bytes), one level, no drawing marks, 4,096 bytes; the weave refuses Map
  ("its pixels are not in memory the image can read"), and the program's thread falls right after (line 1118, the access
  fault at image+0x13360a3). The link between the refusal and the fault is NOT shown (different addresses).
- The boot tool's runs never reach this Map (0 refusals in both starts of game test 01:31).

## B. The flow, and where the weave sits
1. The program sets aside memory of its own and asks for the texture AT that address: device slot 133 (the weave's
   w_device_slot133 -> placed_texture).
2. The weave decides how the texture lies (texture_in_program_memory, weave/d3d12_xs.cpp ~9918):
   - in the program's memory, in rows, through the fork's vkd3d_xbox_texture_on_memory (the driver imports the program's
     memory; the PC texture is placed in it row by row). Then what the program writes there IS the texture.
   - otherwise: a PC texture of its own in the PC device's memory (the "stands for" texture). Two memories.
3. The program asks Map for the texture (resource slot 8, w_resource_map ~11917): a texture that lies in the program's
   memory answers the program's own address; a "stands for" texture is refused.
4. The program writes its pixels at that address and goes on; the GPU reads them where they lie.

## C. The cause, at step 2 (CODE)
- texture_in_program_memory takes a texture only when row_texture_pixel_bytes (~9880) knows its bytes per pixel. That table
  knows only formats of 1, 2 and 4 bytes a pixel. Format 2 has 16, so the table answers 0 and the texture goes the other way
  WITHOUT a word in the log. Every other condition holds for this texture (two-dimensional, one level, one slice, one sample,
  no drawing marks, rows of 4,096 bytes = a multiple of 256, an address on a 4 KiB boundary).
- So the refusal at Map (step 3) is the consequence; the source is the table at step 2.

## D. The change (at the source: step 2)
1. The table gives the bytes per pixel of every plain format, as the public format list defines them (the formats of 16,
   12, 8, 4, 2 and 1 bytes a pixel; block-compressed, packed-pair and depth formats stay 0, they have no plain rows).
2. When a texture the program placed does NOT go into its memory, the placement says why, once per reason (not a
   two-dimensional single level; drawn into; rows not a multiple of 256; a format without plain rows). Today only two of
   the reasons are said.
3. Nothing else: Map stays as it is (it already answers the program's address for a texture in its memory), the fallback
   stays as it is, the fork is not changed.
- What can happen at the driver: if it cannot take a format in rows from imported memory, the fork's call fails and the
  existing line "the PC device refused the texture in rows ... a PC texture of its own instead" says so. Not measured yet for
  16-byte formats: this step measures it (negative verification: a refusal stays standing and is written down).

## E. How it is checked
- weave\build.cmd: the 27 sample tests.
- Game test (boot tool, two starts): no change expected in where the runs end; new log lines show which placed textures now
  lie in the program's memory and why others do not.
- The port way (the Map at the stop) can only be seen in a port start.
