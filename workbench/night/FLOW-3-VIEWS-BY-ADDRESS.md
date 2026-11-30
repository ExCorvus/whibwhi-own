# Night step 3 - a view by address of a texture the program placed names that texture (flow first)

ExCorvus, 2026-11-30 ~04:15, after the flow below was told to her in plain words: "yea, it's because that is the first
frame which is made by thousands of tiny shaders."
(Her correction before it, to keep: "a pc graphics card can't draw anything. the cpu pushes it into it." Describe the
flow as pushes: who writes, copies, reads, when.)

## A. What was measured (logs, read only)
- Port start 01:35 lines 567-571: the program places a texture at 0x2936b010000 (device slot 133: 1280 x 720, format 42,
  flags 0x300004 = writable + console bits, layout number 0x102); the weave makes a PC texture of its own for it ("a real
  PC texture stands for the one the image placed ... its pixels are in the PC device's memory, not at that address").
  Then GetDesc (resource slot 10) returns to image+0x501f80e, and a view by address (device slot 70) of the same address,
  format 67, is answered by own_rows: "3686400 bytes in rows in ordinary memory at 0x2936b010000 (all zero now) - a PC
  texture made and filled".
- Read in the program (night step 2): fn 0x501f530 takes GetDesc's answer as block A of the slot-70 view (through
  fn 0x4ecc800 = device +0x230), changing only the format (+0x20) and clearing flag bits 0 and 2 (+0x30). Block B holds the
  public view description (0x28 bytes) and, at +0x28, the address (from resource slot 11, which the weave answers with the
  program's own address for a placed resource).
- Port start 03:59 (both fixes): 40 views by address answered by copying, 14 of them all zero when asked. Most are tiny
  tables the program fills itself (1 x 1 and lines, layout 0x100 = the layout library's rows). Among the zero ones: the
  1280 x 720 view in format 67 of the placed format-42 texture (twice) and a 128 x 72 texture of 7 levels in format 41
  (six times). How many views by address name a placed texture in all is NOT counted: slot 133 logs only its first lines
  and one line per reason and format.
- Views made from the resource object (device slot 18) already name the resource (cpu_handle_thunk<18,3,0>): only views
  by address copy.
- Correction to what I told ExCorvus: "that alone can make every picture empty" is not shown. In the port start of 03:59
  the views by address are a few dozen; whether the first frame's picture depends on them is not measured.

## B. The flow, as pushes, and where the weave sits
1. The program places a texture at an address (slot 133). The weave makes the card's texture for that address. NEW: the
   weave notes "this address belongs to this texture" (both kinds: a PC texture of its own, and a texture in rows in the
   program's memory).
2. The program pushes its drawing into that texture (render-target and writable views made from the resource object,
   slots 20 / 19; draws). Unchanged.
3. The program asks for a view by that address (slot 70: block A, block B, destination). NEW: before anything else, the
   weave looks the address up. If a placed texture starts there, the view is made of that texture with the program's own
   view description (block B's first 0x28 bytes), written where the program named (the same destination handling as the
   other slot-70 answers). An address that is not in the list goes on as today (the page record for archive textures;
   own_rows for tables in ordinary memory).
4. The card reads what the pushes in step 2 filled.

## C. The format question (CODE, the fork)
- The program views a texture in another format than it placed it (format 42 placed, format 67 viewed; FINDINGS
  2026-11-29 "a canvas placed as one format and viewed as another"). The Windows console allows that; a PC texture allows
  a view in another format only if it was made with that format in its castable list (public CreateCommittedResource3,
  pCastableFormats; the weave passes none today, d3d12_xs.cpp placed_texture).
- The fork supports castable lists (RelaxedFormatCastingSupported = TRUE, device.c 9558; resource.c 320-362,
  3188-3287: same byte size required, no uncompressed-to-block cast). BUT its Vulkan list holds at most 10 formats
  (vkd3d_private.h 56, VKD3D_MAX_COMPATIBLE_FORMAT_COUNT; utils.c 596-611: beyond 10 only a warning, the format is left
  out). The 32-bit plain formats are more than 10.
- So "every format of the same size" cannot simply be listed. Options for the reader to weigh (not decided):
  (1) the weave lists only formats in the texture's own family plus the families the program is SEEN to view it in -
      a list of seen formats (the stacked pattern ExCorvus rejects);
  (2) the fork: when the castable list would overflow, make the image mutable WITHOUT a format list (then Vulkan allows
      every format of the same size class) - one small change in the fork;
  (3) leave the format question out of this step: name the texture when the view's format is the texture's own (or of
      its family), and refuse by name (no copy) when it is not.

## D. What else to check (for the reader)
- How the destination is written in the other slot-70 answers (own_rows / the archive path) and in slot 18, so the new
  answer writes the same way (heaps that are one memory vs held twice; speak_slots).
- Dimension: the view's dimension must fit the texture (2D texture viewed as 2D, array, cube...). Refuse by name when not.
- The list's life: a placed texture that is released must leave the list (where the weave destroys a resource wrap).
- In-memory textures (rows): naming the resource gives one memory (the program's later writes are seen); today a view by
  address copies them at that moment.
- Thread safety (slot 133 and slot 70 come from different threads).

## E. How it is checked
- weave\build.cmd: the 27 sample tests.
- Game test (boot tool, two starts, the program's window shown): PASS; a new line names each view made of a placed
  texture (once per kind); fewer "all zero now" views.
- The port way needs a port start by ExCorvus's hand.
