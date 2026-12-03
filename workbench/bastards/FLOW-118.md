# FLOW: format 118, the depth format the Direct3D layer has no name for

Written 2026-11-29 ~22:00 after ExCorvus's "commit the lens and write it!". Nothing built. To be read by a second
reader, then shown to her, then built only with her word.

## In plain words

The program asks for a depth texture in a format that only the Windows console's numbering has: 16-bit depth
together with 8-bit stencil. The PC's card makes exactly that format. The layer between them, vkd3d (our fork),
has no name for the number and says "invalid". So the program gets a "no" for a thing the card has. The answer is
to teach our fork that one word. Nothing is converted and nothing is rearranged: the same format on both sides.

## What is measured (sources)

- Port start 21:25 (weave's port log): device slot 133, texture 1024 x 1024, one level, format 118, flags 0x2
  (depth target), clear value format 118, first layout 0xffffffff; vkd3d: `vkd3d_get_format: Invalid format 118`;
  answer 0x80070057; then the program's own breakpoint image+0x131a2ad on a job thread.
- 2026-11-27: a 2560 x 1440 texture of format 118 with flags 0x80300006 (depth target + writable + console bits).
- Names: Microsoft's public DirectXTex header (MIT): 118 D16_UNORM_S8_UINT, 119 R16_UNORM_X8_TYPELESS, 120
  X16_TYPELESS_G8_UINT. The helper's reading of the program file agrees: read as 119 / 120, written as 56 / 62
  (BASTARDS.md). Two sources that do not depend on each other.
- The card: vulkaninfo 2026-11-28 lists FORMAT_D16_UNORM_S8_UINT (optimal tiling) beside D16_UNORM, D32_SFLOAT,
  S8_UINT, D32_SFLOAT_S8_UINT. Which features it has for it (depth attachment, sampled) is NOT read from that
  file yet: vkd3d asks the driver itself when it fills its table.
- The fork (E:\vkd3d-fork, libs/vkd3d/utils.c), read now:
  - `is_valid_format` (l.1162): valid = 0..115 and 130..191. 116..129 is a gap of the public numbering; the
    console's 116..120 fall into it. This is where "Invalid format 118" comes from (l.922).
  - The tables are arrays indexed by format number up to 191, so 118..120 have room.
  - `vkd3d_depth_stencil_formats` (l.156): one row per depth format: {number, Vulkan format, bytes, block w/h/
    bytes, aspect, planes, typeless?, ..., copy footprints}. The 24+8 family is four rows (44 typeless, 45 depth
    target, 46 depth read as numbers, 47 stencil read as numbers), all on one Vulkan format, with
    `depth_stencil_copy_footprints` = {R32_TYPELESS 4 bytes, R8_TYPELESS 1 byte}.
  - On this card vkd3d already swaps the 24-bit family to D32_SFLOAT_S8_UINT (l.741, "AMD doesn't support
    VK_FORMAT_D24_UNORM_S8_UINT").
  - `dxgi_format_compatibility_list` (l.386 ff.): each depth format names its typeless parent.
  - Other places that name the 24+8 family by number: the debug names (l.1246), the depth-bias line
    (vkd3d_private.h l.7003: D16_UNORM and D24_UNORM_S8_UINT get the 'unorm' representation), device.c l.1164 (a
    list of Vulkan depth formats asked for copy features on the compute / transfer queue; a "no" there switches
    a device-wide flag off).

## The flow

P = the program, F = our fork vkd3d-xbox, W = the weave, C = the card's driver.

1. P asks a texture of format 118 at an address of its pool (device slot 133).
   W hands the description on as it is (it does so today; nothing changes in the weave here).
   **F1** `is_valid_format` lets 118, 119, 120 through (only these three: the two colour formats 116 / 117 are
   not asked for by anything we have seen).
   **F2** three rows in the depth-stencil table: 118 = D16_UNORM_S8_UINT, depth + stencil, two planes; 119 = the
   same Vulkan format, depth part; 120 = the same, stencil part; copy footprints {R16_TYPELESS 2 bytes,
   R8_TYPELESS 1 byte}.
   **F3** the compatibility list: 118, 119, 120 name 118 as their parent (the console's numbering has no typeless
   number for this family; 118 is the resource's format itself).
   C makes the image. If a card does not have the format, F refuses (at its own feature check, resource.c 3278-3284; the same error
   number as today); no stand-in format (a stand-in
   would be a different thing with the same name).
2. P asks views: a depth view in 118; "read as numbers" views in 119 and 120; on the screen-sized one also
   writable views in 56 / 62.
   F: with F2 the three numbers resolve to the right part of the image.
   W: a writable view of a depth texture goes the way built this evening (the texture is made as a depth target,
   the writable view is made of no resource, said and counted). The 1024 one is not marked writable.
3. P makes pipelines whose depth format is 118. F: resolves through the same table.
   **F4** the depth-bias line treats 118 like the other fixed-point depth formats; the debug names get the three
   names.
4. P asks how large such a texture is. W answers from the program's own table: 16 bits per pixel. Unchanged.

Not planned: F5, adding the Vulkan format to the copy-feature list in device.c. A "no" there would switch a
device-wide flag off for every format. To be judged by the second reader.

## What is taken, not measured

- That vkd3d lets a resource whose own format is 118 (not a typeless one) be viewed as 119 / 120. With the 24+8
  family programs normally make the resource typeless. Where vkd3d checks this, and whether F3 is what decides
  it: second reader.
- That the driver gives the format the features vkd3d wants (depth attachment, sampled, copies).
- The byte count for the row (4, like the 24+8 family, or 3 / 2): what reads it for a two-plane format.

## Honest points

- Windows' own Direct3D does not know 118 either. In a "Windows accepts" run these textures and pipelines will
  show as "vkd3d made, Windows refused". That is expected and says nothing against the answer.
- The size answer stays 16 bits per pixel, the program's own number. On the PC nothing is stored at the pool
  address of a texture the card holds, so a too small answer cannot make one texture overwrite another. Left as
  it is; noted.
- The program's compute copy and its own compute shaders are still not carried over. This step removes one
  "no"; it does not put a shadow on screen.

## How it is checked

1. The fork builds (Temp\opencode\build_vkd3d_xbox.cmd); d3d12core.dll copied to weave\build.
2. A small hand-made probe outside the program (like gpu_probe): through the fork, a texture of format 118, a
   depth view, views in 119 and 120, a clear. Shows only that the word is known (rule 11: no proof for the
   weave).
3. The game test (two starts). Expected: nothing changes before the user-interface fault; no device lost.
4. ExCorvus starts the port. Expected in the weave's port log: the 1024 x 1024 texture of format 118 is made;
   the stop image+0x131a2ad does not come. What comes next is not known; her eyes say what is on screen.
5. Commits: the fork (as ExCorvus; its README's list of what the fork knows gets one line); in whiwhi-own
   FINDINGS, docs/SEQUENCE.md (strand and beat of this texture), docs/INDEX.md.

## Changes taken from the second reader (CHECK-118.md, 2026-11-29 ~22:10): GO WITH CHANGES, all taken

1. Step 3 of the flow: only the second-way pipelines (the container ones, slot 86) reach vkd3d with depth format
   118; a first-way pipeline with a depth test is refused by the weave itself today (d3d12_xs.cpp ~7910).
2. The three numbers have no written names in the fork (vkd3d_dxgiformat.idl l.136-138). They go in as the fork's
   own private constants in vkd3d_private.h (not the idl: the idl is the public numbering).
3. F2, the three rows: ALL THREE with two planes (else the 119 / 120 views fail on a texture not marked depth
   target, utils.c 932-938); none typeless; parts depth+stencil / depth / stencil; block 1/1/1; copy footprints
   {R16_TYPELESS 2 bytes, R8_TYPELESS 1 byte}; byte count 3 (a stated choice by the rule the existing rows follow;
   nothing on these textures' road reads it; must not be 0).
4. F3 decides nothing about views; it only adds an answer when the program asks what the format supports. LEFT
   OUT (claims less).
5. vkd3d picks the part a read view shows from the texture's format and the PLANE SLICE, not from the view's
   format. The probe checks: 119 view with plane slice 0 and 120 view with plane slice 1 on a 118 texture; one
   texture without the depth-target flag; one pipeline with depth format 118 and a depth test; and it LOGS the
   driver's feature bits for the Vulkan format (depth target, sampled, transfer, the four copy-on-queue bits).
6. F5 decided from those bits: the same copy bits as the formats already listed -> add it (nothing changes on this
   card); fewer -> STOP and bring it to ExCorvus.
7. Taken, not measured (added): the program's read-view step (fn 0x501f530) has two ways out, device slot 18 and
   device slot 70. If the 118 read views come through slot 70 they go to the weave's memory-texture path and F2
   never reaches them. The port log will show which.
8. Same commit in whiwhi-own: docs/SEQUENCE.md gets a line for format 118 (strand G, beat 5) and l.138-140
   corrected (slot 62 containers of the program are NOT made); docs/INDEX.md l.57-59; FINDINGS entry and the
   Current state block.
