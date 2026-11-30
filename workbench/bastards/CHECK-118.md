# Check of FLOW-118 (format 118, the depth format the Direct3D layer has no name for)

Second reader, read only, 2026-11-29 night. Nothing was built, run or changed. Sources: the fork's source in
E:\vkd3d-fork, the weave's d3d12_xs.cpp and xg_xs.cpp, the project record, BASTARDS.md, and one search of the
weave's port log of 21:25.

## In plain words

- **The plan's idea holds.** The Direct3D layer turns the number away at one gate. Behind the gate, the layer
  already handles textures with a depth part and a stencil part in a general way. Teaching it the three numbers
  is enough to make the texture, its depth view, its two read views and the pipelines that draw into it.
- **Nothing in the weave has to change for this.** The weave hands the texture and the views on as the program
  describes them.
- **The plan has to say a few things more precisely before it is built:**
  1. The layer has no written names for these three numbers yet. The plan must say where they are written.
  2. All three new lines must say "two parts". Otherwise the two read views fail when the texture is not marked
     as a depth target.
  3. The "parent" line (F3) does not decide anything about views. It only changes one answer about the format.
     It can be left out. Nothing breaks if it stays.
  4. Which part the stencil view shows comes from a field in the program's own view description (its "plane").
     The program sets it, by the earlier reader's page. The test program must set it the same way.
  5. Whether the card can really draw into this format and read it is still not known. The test program shows
     it. If the card cannot, the layer refuses honestly.
  6. F5 (the copy list) should be decided by reading the card's answer first, not by guessing. If the card gives
     this format the same copy abilities as the others, add it. Then nothing changes on this card. If it does not,
     bring it to ExCorvus.
  7. One sentence about the size answer is worded wrongly. Its conclusion holds for now, for a reason the plan
     should state.
  8. The startup sequence page has no line for this texture yet. The same commit must add one.
- **Not known:** whether the program's read views of this texture come through the normal view call or through
  the Windows-console view call. If it is the second one, these steps do not reach them.

**Verdict: GO WITH CHANGES** (the list is at the end of section F).

---

## A. Where 118 / 119 / 120 pass through the fork

### A.0 The gate and the lookup

- MEASURED: `is_valid_format` (utils.c 1162-1169) accepts 0..`DXGI_FORMAT_B4G4R4A4_UNORM` and
  `DXGI_FORMAT_P208`..`DXGI_FORMAT_A4B4G4R4_UNORM`. The idl gives 0x73 = 115 and 0x82 = 130
  (include/vkd3d_dxgiformat.idl 136, 138). The plan's "0..115 and 130..191" is right.
- MEASURED: it is used in exactly two places: `vkd3d_get_format` (utils.c 920-924, the ERR "Invalid format") and
  `d3d12_device_get_format_support` (device.c 4317-4321). Every other path reaches formats through
  `vkd3d_get_format`.
- MEASURED: the tables are calloc'd with `VKD3D_MAX_DXGI_FORMAT + 1` = 192 entries (utils.c 25, 725, 798). Rows
  are written by their own number (utils.c 738-740, 816-819), so 118..120 have room.
- MEASURED: `vkd3d_get_format` (utils.c 932-938) returns the depth-stencil row when `depth_stencil` is true **or
  the row's plane_count > 1**. Otherwise it returns `device->formats[n]`, which for 118..120 stays empty (NULL).
  So **all three F2 rows need plane_count 2**, as the 24+8 rows have (utils.c 164-167). If 119 / 120 had
  plane_count 1, a view on a resource without ALLOW_DEPTH_STENCIL would get NULL. The plan says "two planes"
  only for 118. Say it for all three.
- MEASURED: the fork has no names for 116..129 (vkd3d_dxgiformat.idl 136-138; a search of libs/ and include/
  finds none of D16_UNORM_S8 / R16_UNORM_X8 / X16_TYPELESS_G8). F1, F2 and F4 and the debug names need written
  constants. The plan does not say where they go: in the fork's public idl, or as private constants in
  vkd3d_private.h. The private constants leave the fork's public header unchanged. INFERRED: that is the smaller
  change.

### A.1 Creating a placed / committed texture with ALLOW_DEPTH_STENCIL and a clear value

- MEASURED: the weave makes it with CreateCommittedResource3 (d3d12_xs.cpp 9953-9956). In the fork:
  - validation: `d3d12_resource_validate_desc` -> `vkd3d_format_from_d3d12_resource_desc` (resource.c 3415,
    vkd3d_private.h 6756-6761) -> `d3d12_resource_validate_usage` (resource.c 3189-3287);
  - create info: `vkd3d_get_image_create_info` (resource.c 749, 914).
- MEASURED: validate_usage requires these features of the Vulkan format:
  - TRANSFER_SRC and TRANSFER_DST;
  - DEPTH_STENCIL_ATTACHMENT for the depth-target flag;
  - SAMPLED_IMAGE unless DENY_SHADER_RESOURCE.

  The source is resource.c 3193-3208 and 3278-3284. If the driver lacks one, the answer is E_INVALIDARG ("no
  format in cast list supports it"). That is an honest refusal. It is a different message from today's, with the
  same code. The features come from the driver for each row (utils.c 748-753). There is no substitution unless the
  Vulkan format is D24 (utils.c 741-746).
- MEASURED: the clear value is only checked for buffers, then ignored (resource.c 3582-3591). Its format is never
  looked up.
- MEASURED: DS images get no format list. The compatibility-list branch is only for
  `!(Flags & ALLOW_DEPTH_STENCIL)` (resource.c 806-862).
- MEASURED: castable formats: the weave passes none (d3d12_xs.cpp 9954-9955, `nullptr, 0`), so the bit-width
  check at resource.c 3271 is not reached.
- MEASURED: a depth texture in CPU-visible memory is refused (resource.c 760-765). The fork's own "texture in rows
  on memory" accepts colour only (resource.c 4436-4441). Neither is on this path: the weave's
  texture_in_program_memory declines first (d3d12_xs.cpp 9841-9847, row_texture_pixel_bytes(118) = 0, and the
  depth-target flag).

### A.2 The depth view in 118

- MEASURED: `d3d12_rtv_desc_create_dsv` (resource.c 9098-9192): `init_default_texture_view_desc` looks up the
  view format with the resource's depth flag (5856). It needs DEPTH or STENCIL in the aspect (9123). The
  read-only-depth / read-only-stencil flags become plane write masks (9189-9191). Nothing names a family. F2 is
  enough.
- MEASURED: clears: `ClearDepthStencilView` masks the asked aspects with the view format's aspects
  (command.c 15748-15754). This is generic.

### A.3 Read views 119 and 120 on a resource whose own format is 118

- MEASURED: no check "the resource format must be typeless or equal to the view format" exists in the view paths:
  - `init_default_texture_view_desc` resource.c 5851-5861;
  - SRV `vkd3d_setup_texture_srv_view` 7183-7280;
  - UAV 7091-7169;
  - DSV 9098-9127.

  A search of resource.c for compatibility checks finds only the image-creation format lists. So a 118 resource
  can be viewed as 119 / 120 with F2 alone. **F3 is not what decides it.**
- MEASURED, important: for TEXTURE2D and TEXTURE2DARRAY SRVs, the aspect is taken from **the resource's format and
  the description's PlaneSlice**, not from the view format (resource.c 7227, 7236; `vk_image_aspect_flags_from_d3d12`
  2955-2974). PlaneSlice 0 gives DEPTH and PlaneSlice 1 gives STENCIL on a DEPTH|STENCIL resource.
- MEASURED: the stencil swizzle (stencil into .g) is chosen from the view format's aspect: a row with STENCIL only
  gives R -> G (resource.c 5720-5728). So 120 must be STENCIL-only, as the plan says.
- MEASURED: what follows if PlaneSlice is wrong. A 120 view with PlaneSlice 0 would read the depth aspect through
  the stencil swizzle. That is a silent wrong. It is vkd3d's general rule and the same for the 24+8 family.
  BASTARDS A3 / B1 reads that the program asks 120 "with plane slice 1". The weave passes the program's
  description pointer unchanged (d3d12_xs.cpp 2283 `to_pc` changes only wrapped objects, 1006-1015; the call
  2327). So it holds if the program's 16-byte view header is the public one. INFERRED: it is, because the same
  thunk carries all other SRVs today.
- MEASURED: 2D-MS views keep the view format's aspect (resource.c 7238-7246).

### A.4 Pipeline state with DSVFormat 118

- MEASURED: state.c 5599 `vkd3d_get_format(device, desc->dsv_format, true)`. Aspect filtering is at 5603-5615.
  Then 5619-5654:
  - with a depth / stencil test or a bias and a NULL format, the PSO fails ("Invalid DSV format", E_INVALIDARG);
  - with DS-attachment features the format is used;
  - without those features it is the NULL path.

  The Vulkan depth and stencil attachment formats come from the aspect mask (state.c 4610, 4612). F2 is enough.
- MEASURED: the depth-bias line, vkd3d_private.h 7002-7004. Only `DXGI_FORMAT_D16_UNORM` and
  `DXGI_FORMAT_D24_UNORM_S8_UINT` get FORCE_UNORM. 118 is a real 16-bit unorm depth, so F4 is right. It is called
  with the PSO's DSV format (state.c 6063).
- MEASURED, weave side: only pipelines of the second way (containers) carry the program's own
  DEPTH_STENCIL_FORMAT subobject (d3d12_xs.cpp 6118). The first way refuses every depth or stencil test itself
  (d3d12_xs.cpp 7910-7915). So step 3 of the flow concerns second-way pipelines only.
- MEASURED: the port log of 21:25 has **one** "Invalid format 118" line (port-logs\20261129-212500-34176.log line
  1117, the only match of `Invalid format`). vkd3d_get_format prints that ERR on every invalid lookup, and every
  graphics PSO passes through state.c 5599. So up to that stop no pipeline with DSV 118 and no 119 / 120 view had
  reached the fork. INFERRED: the game test's "nothing changes before the user-interface fault" is likely. It is
  not proven for the boot-tool runs: no game-test log in %LOCALAPPDATA%\whiwhi had the line.

### A.5 Copies, footprints, resolve

- MEASURED: GetCopyableFootprints (device.c 8402-8465) uses `plane_footprints` per plane (8433, via utils.c
  941-946). The row pitch is aligned to 256 x planes (8444). The F2 footprints {R16_TYPELESS, 2 bytes} and
  {R8_TYPELESS, 1 byte} work there.
- MEASURED: buffer <-> image copies look up the footprint format with `depth_stencil = true` (command.c 10301,
  10330). R16_TYPELESS then gives the depth row D16_UNORM, 2 bytes (utils.c 168). The buffer row length comes from
  the footprint format's bytes (command.c 9556, 9615-9616), not from the 118 row.
- MEASURED: CopyResource / CopyTextureRegion between two images. The bytes are compared only when both aspect
  masks are equal (command.c 10358-10366, 11338-11339): 118 to 118 is fine with any value.
- MEASURED: DS <-> colour: meta.c 1081-1100 already handles `VK_FORMAT_D16_UNORM_S8_UINT` (1086-1089). The
  maintenance8 note (command.c 9802-9810) names it too.
- MEASURED, a 16+8 gap that does not bite here: `vkd3d_format_allows_shader_copies` (resource.c 575-608) lists
  D32_FLOAT_S8X24_UINT and D16_UNORM, not D24S8 and not 118. It only adds SAMPLED + DS-attachment usage to depth
  images (resource.c 983-991), and those usages are already set for a depth target that is not
  DENY_SHADER_RESOURCE (975-981). Leaving 118 out of it changes nothing for these textures. INFERRED: no need to
  add it.

### A.6 GetResourceAllocationInfo and CheckFeatureSupport

- MEASURED: the weave answers texture sizes from its own layout library, not from the fork (d3d12_xs.cpp
  11619-11648). That library answers 16 bits for 118..120 (xg_xs.cpp 90). The fork's row bytes do not take part.
- MEASURED: FORMAT_SUPPORT (device.c 4305-4452) goes through the gate and `vkd3d_get_format`. With F1 + F2 it
  answers from the driver's features. F3 adds `CAST_WITHIN_BIT_LAYOUT` (device.c 4383-4385). That is the only
  effect of F3's `typeless_format`. Its `uint_format` UNKNOWN only matters for UAV clears (command.c 16560-16567),
  which a DS image cannot have.
- MEASURED: FORMAT_INFO (device.c 4753-4781) answers `plane_count`, which is 2.
- MEASURED: for 119 (one aspect) the sparse query (device.c 4455-4469) asks the driver about sparse support with
  `vkGetPhysicalDeviceImageFormatProperties2`, as for the 24+8 rows. It is a query only. It is not the banned
  sparse CAPTURE_REPLAY buffer.

### A.7 Switches and comparisons that name the families

These are all the places found by searching for the 24+8 / 32+8 / D16 names and Vulkan formats in libs/vkd3d:

- utils.c 158-169: the depth table (F2).
- utils.c 386-401: the compatibility list (F3).
- utils.c 728-746: the D24 to D32S8 swap. It keys on the Vulkan format D24 and does not touch D16S8.
- utils.c 1246-1249: the debug names (F4).
- vkd3d_private.h 7003: depth bias (F4).
- device.c 1163-1167: the copy-feature list (F5).
- resource.c 579-598: the shader-copy list (A.5, not needed).
- meta.c 1083-1096: already has D16S8.
- command.c 9802-9810: a comment.

None other names a family by number. Everything else keys on `vk_aspect_mask`, `plane_count`, `is_emulated` or
the footprints.

### A.8 The compatibility list and a parent of "118 itself"

- MEASURED: `vkd3d_init_format_compatibility_lists` (utils.c 600-634):
  - the size of the list array is the largest image_format + 1, already 191 because of the sampler-feedback rows
    (577-580);
  - each list gets `vkd3d_get_vk_format(image_format)`, which searches **only the colour table** (utils.c
    994-1005). For depth rows that gives VK_FORMAT_UNDEFINED, as it already does for D24 / D32S8 today.
- MEASURED: the lists are read by:
  - the colour format-feature merge, only for colour-table formats (utils.c 844-854);
  - image format lists, not for DS images (resource.c 399-400 under 806);
  - displayable formats (device.c 4268);
  - the CAST bit (4383-4385);
  - UAV clears (command.c 16565).
- So a parent of 118 for 118 / 119 / 120 breaks nothing that was found. Leaving F3 out breaks nothing either. The
  calloc'd zero entry gives a list of 0 formats and no CAST bit.
- INFERRED: the console's numbering has no typeless member, so "castable within bit layout" for 118 is a claim
  nobody measured. Leaving F3 out claims less.
- No `vkd3d_get_typeless_format`-like function exists. A search for `typeless_format` finds only the places
  above.

### A.9 `byte_count` for the new rows

- MEASURED: these are the readers of `->byte_count` / `.byte_count` (search of libs/vkd3d). None of them reads the
  118 row on a path these textures take:
  - footprint fallback (utils.c 955): not used, because plane_footprints is set;
  - CPU copies (utils.c 981, vkd3d_private.h 6736): need CPU-visible memory, which is refused for depth;
  - small-alignment estimate (resource.c 3097): not for ALLOW_DEPTH_STENCIL, 3089-3090;
  - castable bit width (resource.c 3271): no castables;
  - sparse tile shapes (resource.c 2118): multi-aspect sparse is refused, 906-910;
  - same-aspect CopyResource check (command.c 10359, 11338): 118 to 118 is equal whatever the value;
  - the colour side of a DS / colour copy (command.c 9828-9830): it reads the colour format;
  - buffer views and UAV clears: not for DS images.
- INFERRED: the existing rows use Direct3D's bits per texel of the whole format: 8 for 32+8x24, 4 for 24+8. The
  matching number for 118 by the public DirectXTex (24 bits) is 3. Any of 2, 3 or 4 behaves the same on every path
  found. It must not be 0. It is a stated choice (OWN). Write it down as one.

### A.10 Are F1-F4 enough?

Yes, for creation, DSV, SRV 119 / 120, PSO, clears, footprints and same-format copies, given:

- plane_count 2 on all three rows;
- type 0 (not TYPELESS) on all three;
- aspects DEPTH|STENCIL / DEPTH / STENCIL;
- block 1 / 1 / 1;
- is_emulated false;
- the footprints {R16_TYPELESS,1,1,2,0,0}, {R8_TYPELESS,1,1,1,0,0};
- written constants for the numbers.

## B. F5, the copy-feature list (device.c 1151-1220)

- MEASURED: for each listed Vulkan format that has DS-attachment support (1184-1185), a missing
  DEPTH/STENCIL_COPY_ON_COMPUTE/TRANSFER bit sets one of four device-wide flags to false (1187-1209).
- MEASURED: what those flags change:
  - `d3d12_device_supports_universal_color_ds_copy` (resource.c 712-726). If it is false, every image of a
    shader-copy format gets extra usage (983-991). That includes colour R16 / R32 / R8 / A8 textures, not only
    depth.
  - DS <-> colour `vkCmdCopyImage` on a queue without graphics is refused (command.c 9826-9831).
  - On a pure transfer queue, buffer <-> image copies with a depth or stencil aspect go to the compute queue
    (command.c 10403-10424), and so do tiled-resource copies (11826-11833).
- Leaving D16S8 out: if this driver lacks a copy-on-transfer bit for D16S8 that it has for the others, a copy of a
  118 texture on a COPY queue would be sent to a queue the driver says cannot do it. INFERRED: that is invalid
  Vulkan use, a hidden wrong.
- Adding it: if D16S8 lacks a bit the others have, the flags drop device-wide. That changes image usage and queue
  choice for many unrelated textures. INFERRED: a regression risk in the game test that would point away from the
  cause.
- **Safer: measure before deciding.** Read D16S8's optimal-tiling bits from the vulkaninfo of 2026-11-28 (the plan
  says those features were not read yet). Or read them from the fork's own INFO lines (device.c 1212-1219) in the
  probe.
  - If D16S8 has the same four bits as D16_UNORM / D32_SFLOAT_S8_UINT, add it. It is a no-op on this card and
    correct on others.
  - If it has fewer, do not decide silently. Bring both costs to ExCorvus.
- INFERRED: whether the program copies a 118 texture on a copy queue at all is not known. BASTARDS reads its
  copies of these textures as compute work through views (A2), not as copy calls.

## C. Does anything treat a 16+8 image wrongly?

- MEASURED: `is_emulated` is set only for D24 -> D32S8 (utils.c 741-746) and A8 (821-825). The conversion paths
  key on it: resource.c 649-653, command.c 10312-10313, 10340-10341, 10664, meta.c 839, 859. A D16S8 row is not
  emulated, so there is no conversion.
- MEASURED: stencil handling is by aspect everywhere it was found:
  - state.c 5603-5615 and 4250-4251;
  - command.c 15748-15754;
  - resource.c 2955-2974 and 5720-5728;
  - meta.c 1081-1100, which names D16S8 explicitly.

  No place assumes that "stencil" means D24S8 or D32S8.
- MEASURED: depth-bias scaling is F4 (vkd3d_private.h 7002-7004). Without F4, 118 would use the default
  LEAST_REPRESENTABLE representation and not FORCE_UNORM like D16_UNORM.
- MEASURED: planar footprints, see A.5. Sample-count init uses TRANSFER usage only and skips sparse for
  plane_count > 1 (utils.c 659-716). Sparse resources with more than one aspect are refused (resource.c 906-910).
- MEASURED: the A8 "is_emulated" swizzle and the B8G8R8X8 swizzle (resource.c 5736-5765) are colour only.
- Nothing found would treat a 16+8 image wrongly once the rows exist. The one silent wrong is the PlaneSlice rule
  of A.3, which is general.

## D. The weave side (d3d12_xs.cpp, read only)

- MEASURED: device slot 133 -> `placed_texture` (9916-9990):
  - the description is copied as it is (9926);
  - only Alignment, Layout and Flags are changed (9927-9930);
  - the format is not touched;
  - DS + UAV drops UAV and remembers `wanted_writable` (9939-9944, 9968);
  - `texture_in_program_memory` declines (9841-9847);
  - CreateCommittedResource3 gets the clear value and the first layout as given (9953-9956);
  - a refusal returns vkd3d's code (9957-9965).

  The 2560 x 1440 flags 0x80300006 contain 0x2 and 0x4, so `wanted_writable` is true for it.
- MEASURED: views. Device slots 18 (SRV), 19 (UAV), 20 (RTV) and 21 (DSV) are all `cpu_handle_thunk`
  (12860-12863; the names at 2306-2308). The DSV is slot 21, not 20.
  - The description is passed unchanged (2283, 2327).
  - Slot 19 on a `wanted_writable` resource makes the view of no resource whatever its format, 56 or 62
    (2284-2303), and says and counts it.
  - The 1024 x 1024 one has flags 0x2 only (BASTARDS B2), so its views go to the fork as asked.
- MEASURED: no format refusal of 118..120 in the weave on these paths:
  - `family_of(118)` = 118 (10768-10782), used only in slot 70's `own_rows` (11003, 11031) and 11210 / 11245;
  - `element_bytes(118)` = 0 (10096-10106), used for buffer views and slot-70 measuring only;
  - `row_texture_pixel_bytes(118)` = 0 (9800-9812): rows path declined, the lens gets 0 bytes per element
    (10694);
  - `view_shows` (2087-2097) runs in the measuring run only and only packs the number;
  - a search for the numbers 116-120 / 191 in d3d12_xs.cpp finds no format test.
- MEASURED: the size answer is `weave_allocation_info` -> xg library (11627-11631) -> 16 bits (xg_xs.cpp 90).
- **"Nothing changes in the weave here": true** for slot 133 and slots 18-21. One caveat, not established:
  - docs/exe-map/DESCRIPTORS.md line 302 is a page of questions (rule 13). It names the program's read-view step
    fn 0x501f530 (which BASTARDS A3 says makes the 118 read views) with two ways out: device slot 70 (0x501f6fe)
    and a public slot-18 path (0x501f753), chosen by a test on the record.
  - If the 118 read views take slot 70, they go to `file_textures::answer` (11374) and not to the fork with the
    card's texture. F2 would not reach them. The weave would build or refuse a texture from the program's memory
    at that address, which is zero (FINDINGS 2026-11-29 night, lines 4341-4345).
  - Which way they take is not measured.

## E. Against the record

- docs/SEQUENCE.md: there is **no line for format 118** (a search for "118" finds nothing).
  - Strand G. Beat 5 ("from loading to the running front end", lines 172-200) is where the port's stop falls:
    about 12 s, the pool's one-time job, FINDINGS 4291-4300.
  - The beat-5 G entry at lines 183-192 is the six-face shadow target, not this texture.
  - The same commit must **add a G line in beat 5**: the pool's depth texture of format 118 (1024 square, and the
    screen-sized one). It was NO until now (the fork has no name, and the program stops at image+0x131a2ad).
    After the change, mark what a run shows:
    - the texture made in the same format;
    - its place at the program's address OWN, as for every texture the card holds;
    - writable views 56 / 62 of the screen-sized one NO (made of no resource);
    - the size answer of 16 bits OWN / open.
  - Line 241 ("the refused depth texture") is about the shadow target. Leave it, or name both.
- docs/INDEX.md lines 57-59 ("Not answered yet") must change in the same commit.
- FINDINGS:
  - the plan's measured facts match lines 4299-4307 (the stop, the names, vulkaninfo "among the formats it makes
    images of");
  - 2374-2383: 16 bits from the program's table, xg_xs.cpp;
  - 2352-2358: the 2560 x 1440 one with flags 0x80300006 at the **size question** (slot 25), not at slot 133. In
    the record the screen-sized 118 texture has never reached slot 133, so "the writable-view way built this
    evening" for a 118 texture is read from code, not seen;
  - the Current state block (line 7) is dated 2026-11-28 and is to be updated in the entry's commit.
- AGENTS.md rules:
  - Rule 4: a real image is made and the views that cannot be made stay counted, so there is no false success.
  - Rule 8: the fork is its own repository; weave/build and *.dll are ignored (.gitignore 29, 37, 50).
  - Rule 11: the plan already says the probe is no proof.
  - Rule 12: DirectXTex is public.
  - Rule 13: the plan writes nothing to docs/exe-map.
  - Rule 7: the banned sparse CAPTURE_REPLAY path is not touched (A.6).
- BASTARDS.md against the plan:
  - Covered: depth draw (A4), read 119 and read 120 with plane slice 1 (A3, B1), the stand-in when it is missing
    (B2), the screen-sized one with the writable mark (B3), writes 56 / 62 (A2).
  - The plan says the writes stay undone. Correct (d3d12_xs.cpp 2284-2303).
  - Missing from the plan: BASTARDS B2 says compute passes read the 1024 one (fn 0x359e580). That reaches the
    fork as ordinary read views, so nothing more is needed. It is worth one line under "Not planned".
  - Missing from the plan: the slot-70 question of section D.
  - "A size answer that covers both parts" (BASTARDS C) is still open; see the next point.
- **The size sentence.**
  - Its conclusion holds: a card-held texture has memory of its own (CreateCommittedResource3, d3d12_xs.cpp 9953).
    The weave keeps only its start address as a label: `title_address` (9967), no byte range (`title_bytes` is set
    only for textures in the program's memory, 9895 against 9967). That label is used for the GPU-address answer
    (11898-11901), for Map refusals (11844-11860) and for the lens.
  - A search of weave/ for range tests on `title_address` finds none. So a pool neighbour placed too close on the
    program's side cannot be written by the card's 118 image, and no lookup by range can mistake one for the other.
  - Its premise is worded wrongly. "On the PC nothing is stored at the pool address" contradicts FINDINGS
    4341-4345: that address is committed memory of the program's pool, zero at the look, and whether the program
    itself reads or writes it is not known.
  - Say instead: "the weave keeps nothing of the card's texture at that address. The card's texture has its own
    memory, labelled only by its start address. So a too-small answer cannot make the card's texture write into a
    neighbour. If a later step ties a card-held texture to its pool bytes, this question comes back."

## F. Overstatements, misleading wording, gaps

1. "W hands the description on as it is (it does so today ...)". True for slot 133. "Today" for the screen-sized
   118 is code, not a seen run (E).
2. "F3 ... decides" (the plan's open point): it does not (A.3, A.8).
3. "If a card does not have the format, F refuses as today". It refuses with a different message at another
   check: resource.c 3278-3284 instead of utils.c 922. The code 0x80070057 is the same.
4. "P makes pipelines whose depth format is 118. F: resolves." Only second-way pipelines reach the fork with it.
   The first way refuses depth tests itself (A.4).
5. "A 'no' there would switch a device-wide flag off for every format". Close. Four per-aspect flags, which change
   usage for colour R16 / R32 / R8 textures too and change queue choice (B).
6. The size sentence (E).
7. Gaps: the written constants (A.0), plane_count 2 on all rows (A.0), byte_count as a stated choice (A.9),
   PlaneSlice in the probe (A.3), the slot-70 route (D), the SEQUENCE line (E).

**Verdict: GO WITH CHANGES.** Smallest first:

1. Reword the size sentence as in section E, and the "refuses as today" sentence (F.3).
2. Step 3: say that only second-way pipelines carry DSV 118. The first way refuses depth tests in the weave.
3. Say where the three numbers get written names: private constants in vkd3d_private.h, or the fork's idl.
4. F2: all three rows plane_count 2 and type 0. Aspects DEPTH|STENCIL / DEPTH / STENCIL, block 1/1/1, footprints
   {R16_TYPELESS 2}, {R8_TYPELESS 1}. byte_count a stated choice (3 by the existing rows' rule; not read on these
   paths; not 0).
5. F3: mark it as not deciding views. Leave it out (it only adds the "cast within bit layout" answer, which nobody
   measured), or keep it knowingly. Both are safe.
6. The probe: make the 120 view with PlaneSlice 1 and the 119 view with PlaneSlice 0, on a 118 resource that is
   not typeless. Make one resource without the depth-target flag too, to prove plane_count 2. Make a DSV-118
   pipeline with a depth test. Log the driver's feature bits for VK_FORMAT_D16_UNORM_S8_UINT (DS attachment,
   sampled, transfer, and the four copy-on-queue bits).
7. F5: decide from those bits. Same bits as the listed formats: add. Fewer: stop and bring it to ExCorvus.
8. Add to "taken, not measured": whether the 118 read views come through slot 18 or slot 70 (fn 0x501f530 has
   both). Watch which in the port log.
9. In the same commit: a new G line in SEQUENCE.md beat 5 for the 118 textures, INDEX.md 57-59, a FINDINGS entry
   and the Current state block.

## What I could not establish

- Which features the AMD driver gives VK_FORMAT_D16_UNORM_S8_UINT (DS attachment, sampled, transfer, copy on
  compute / transfer queue). The vulkaninfo file was not located or read.
- Whether the program's read views of the 118 textures reach the weave at slot 18 (with the resource) or at slot
  70 (memory + description).
- That the program's view header for SRVs is byte for byte the public D3D12_SHADER_RESOURCE_VIEW_DESC, PlaneSlice
  included. INFERRED from the same thunk serving all SRVs.
- Whether the boot-tool game test reaches any vkd3d lookup of 118..120 before the user-interface fault. No
  game-test log under %LOCALAPPDATA%\whiwhi held "Invalid format 11x". Their logs may not carry vkd3d's lines.
- Whether the program ever copies a 118 texture with copy calls on a copy queue (it matters for F5).
- How large a 118 texture is on the Windows console (16 or 24 bits per pixel). That is unchanged from BASTARDS B5.
