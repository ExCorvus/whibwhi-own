# CHECK-5 - second reader on FLOW-5-ROWS-THE-DRIVER-ANSWERS.md

**Verdict: GO WITH CHANGES** (the change itself is small and right in direction; the plan has one wrong source, one
size statement to correct, two silent refusal places it misses, a stale weave comment, and inferences written as flow facts).

Marks: MEASURED = seen in a log or file, CODE = read in source, INFERENCE = my reading.

## 1. The 256 gate and what hangs on it
1. CODE. weave/d3d12_xs.cpp 10075-10078 is the only `% 256` check on this path. Order of checks: shape 10061, drawn-into
   flags 10066, format 10070-10074, the 256 rule 10075, fork present 10088, 4 KiB start 10092. After a pass:
   title_bytes = Width x pixel x Height (10079, 10125), over_image_memory = true (10126), placed_textures::note (10127).
2. CODE. Nothing downstream depends on rows being a multiple of 256: Map (12276-12282) gives the address for any
   over_image_memory resource; GetDesc (12329-12332) changes only buffers; tell_shown_resource (2271-2283) uses
   title_bytes; the lens gets row_bytes = Width x pixel (10133-10136); named_placed / placed_view_fits (11431-11564)
   check shape, levels, slices, format family - no pitch; own_rows (11215) is not reached for a placed address
   (11606-11613). row_texture_pixel_bytes (9895-9914) has no 256 logic.
3. CODE, a real change of path the plan does not name: a 1920-byte-row texture that the fork accepts gets Map answered
   with its address (12277-12281) instead of "refused" 0x80004001 (12283-12298). Expected and wanted, but say it.
4. MEASURED, refused by the rule ("its rows are not a multiple of 256 bytes"):
   - game test run-20261130-050257\run.err: none. run-20261130-050320\run.err: none.
   - port-20261130-035931\run.err line 1233: one texture, 0x199f4d00000, dimension 3 (2D), 1920 x 1080 x 1, 1 mip,
     format 61, 1 sample, flags 0x0.
   - port-20261130-013527\run.err: no such line; that build did not yet write the reasons (FINDINGS 4609-4615:
     the refusals were "without a word in the log"), so the plane is not visible there at all ("1920" appears only
     inside heap addresses, lines 279-280).
   Caveat (CODE 10046-10047, 9995-9999): the reason is written once per reason AND format. So the boot runs truly had
   none (any one would print once), but in the port more format-61 textures may have been refused silently after
   line 1233. Count there = at least one.
5. MEASURED + CODE: removing the gate does not change any texture's path in the two boot runs (none hit it). The
   game test can only show "nothing else changed"; the plan says this (E, last bullet) - correct.

## 2. The fork's flow, WARN / ERR, log level
6. CODE, flow confirmed: resource.c 4426-4434 shape/4 KiB (WARN), 4436-4441 format (WARN), linear image 4458,
   vkCreateImage 4465-4469 (WARN), vkGetImageSubresourceLayout 4474, offset 0 and rowPitch == Width x byte_count
   4475-4482 (WARN), vkGetImageMemoryRequirements 4484, import of align(size, 0x1000) 4485-4486. memory.c 2516-2583:
   2532, 2542, 2550, 2564 are ERR. Line numbers in the plan are right. Small: the exported name is
   vkd3d_xbox_texture_on_memory (d3d12core/main.c 1367); 4402 is vkd3d_xbox_create_texture_on_memory.
7. MISSING in the plan: two refusals are silent at every level - vkBindImageMemory2 failing (memory.c 2575-2580) and
   d3d12_resource_create_borrowed failing (resource.c 4492-4497). Either give them an ERR line in the same fork commit or
   write that they stay silent. Also say whether the first WARN (4431) stays WARN (the weave checks the same before).
8. CODE + MEASURED, ERR is enough: libs/vkd3d-common/debug.c 86-98: with VKD3D_DEBUG unset the level is FIXME; 181:
   a message prints when its level <= the set level; order none, err, info, fixme, warn, trace (38-47). So ERR and
   FIXME print, WARN does not. meson.build 53-54 only removes TRACE (no VKD3D_NO_DEBUG_MESSAGES). No weave script or
   WORK script sets VKD3D_DEBUG (only measure/builder_pipelines.cpp 126, its own process). Port log 03:59: 31
   ":fixme:", 3 ":err:", 0 ":warn:" - the default level seen in the log.
9. CODE: on success nothing of the driver's numbers is written (4505 is TRACE). But success implies the driver's
   rowPitch == Width x bytes and offset 0 (4476), so the weave's line "in rows of 1920 bytes" (10139-10142) would then
   be the driver's answer too. Write that reading into the FINDINGS entry so the log line is not read as the weave's number.

## 3. The import size
10. CODE: yes, the import can be larger than Width x bytes x Height, for two reasons: the driver's size, and the fork's
    own rounding to 4 KiB. For 1920 x 1080 x 1 = 2,073,600 bytes, which is not whole pages: even with no driver padding
    the fork imports 2,076,672 (507 pages), 3,072 bytes past the plane. The 3840 x 2160 planes are exactly 2,025 pages
    (the port log says 8294400 bytes, lines 1231-1236).
11. CODE (address library, not the driver): E's "up to 2048 x 1080 = 2,211,840" is the untrimmed case. For a
    one-slice 2D linear image the padding is trimmed (addrlib3.cpp 1007-1014 CanTrimLinearPadding; gfx12addrlib.cpp
    489-505): size = align(pitch x height x bytes, 256) = 2,073,600. Change E to "between 2,073,600 and 2,211,840,
    then rounded to 4 KiB by the fork".
12. WRONG SOURCE: "FINDINGS 2026-11-30, V14" does not exist in FINDINGS.md; V14 is WORK\refusals\INVENTORY.md 260
    "a descriptor heap's memory held by the memory library in no region" - nothing about memory taken over twice.
    A sourced precedent instead (INFERENCE from CODE 4486 + MEASURED): the 64 x 150 format 29 table (38,400 bytes)
    lies in the program's memory in both boot runs (050257 line 1419, 050320 line 6038), so its import was already
    whole pages past its bytes, without a fault.
13. INFERENCE: the tail after 0x199f4d00000 + 2,076,672 stays below the next plane (0x199f5500000): no overlap with
    the planes. Whether the plane's pages are already imported by another buffer over the program's memory is not
    measured. The fork only lets the GPU read there (usage 4459: sampled, transfer); flags 0x0, so no STORAGE.

## 4. The address library
14. CODE, text confirmed (gfx12addrlib.cpp 452-457): "The slice size of a linear image is calculated as if the
    "pitch" is 256 byte aligned. However, the rendering pitch is aligned to 128 bytes ..."; pitch =
    align(width, 128 / bytesPerPixel). For 1920 x 1 byte: 1920.
15. What it does NOT prove: it is AMD's public address library, built by the weave's own tooling; it is not the
    Windows driver on this PC. Whether this RX 9070 XT driver uses the same rule for a Vulkan linear image is
    INFERENCE. MEASURED so far only rows that are also multiples of 256 (2048, 1024, 256, 4096 and 3840 passed 4476:
    the 3840 planes reached the import ERR). The plan says "NOT measured" - correct; keep it so.

## 5. The record, same commit
16. weave/d3d12_xs.cpp 9916-9924: the comment still states the rule ("a row a multiple of 256 bytes") AND the old
    public way ("opened as a heap ... public row-major layout", refused since FINDINGS 3362-3369). Must change with
    the code (the plan's D does not list it).
17. FINDINGS.md 3360-3362 (2026-11-28) states the rule (and "a 64 KiB boundary"; the code checks 4 KiB, 10092). It is a
    dated diary entry: leave it, write a new dated entry. The plan's "whose rule is D3D12's 256-byte pitch" (C) is not
    in that entry - mark it INFERENCE.
18. docs/SEQUENCE.md beat 5, the **G** entry 235-242 (the three 3840 planes): add the 1920 plane there.
    docs/INDEX.md 186-189 (texture in rows): optional one clause. FINDINGS Current state 7-29 only if the state changes.
    No other place states the rule (grep of *.md and weave/).

## 6. Other traps
19. INFERENCE written as flow: B.1 "the program asks xg_xs.dll ... rows of 1920" is not measured for this plane - the
    port log has no layout-library line for 1920 x 1080. B.2 already says "or its decoder". If the decoder writes its
    own pitch, the driver's 1920 answer would not make the plane right. Mark B.1/B.2 INFERENCE, as A does for "video".
20. INFERENCE: the plane lies between the three planes the driver refused at import (0x8007000e). The likely outcome
    is the same import refusal (already ERR, memory.c 2564), now with rowPitch known to pass. Say it before (E).
21. Not stacked, not an own design: the change removes a weave-own answer and adds log level only. Proof needs a port
    start by ExCorvus's hand; the game test cannot reach it (point 5). ExCorvus decides.
