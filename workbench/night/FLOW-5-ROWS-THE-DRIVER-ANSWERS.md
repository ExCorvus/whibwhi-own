# Night step 5 - a texture in rows: the driver says how it lays the rows, not a rule of the weave's own

Written 2026-11-30 ~05:20 during the night. For the second reader, then for her.

## A. What was seen (MEASURED)
- Port start 03:59 (WORK\port_test\port-20261130-035931\run.err), worker thread 9cec, lines 1231-1237: the program placed
  three 3840 x 2160 textures of format 61 (one byte a pixel) at 0x199f5500000, 0x199f4500000, 0x199f3500000 (16 MiB apart) and
  one 1920 x 1080 of format 61 at 0x199f4d00000 (8 MiB after the second). By size and spacing they look like the planes of
  video frames (INFERENCE). The three large ones were refused by the driver when vkd3d-xbox asked it to take over that memory
  (0x8007000e; the port start in the morning will say what memory that is, step 4). The 1920 x 1080 one was refused by the WEAVE
  before anything was asked: "its rows are not a multiple of 256 bytes" (1920 bytes a row).
- The boot runs do not reach these textures (they stop at the user interface first).

## B. The flow as pushes, and where the weave sits
1. The program asks the weave's layout library (xg_xs.dll) how a texture is laid out; for a texture in rows it is told rows of
   width x bytes a pixel, nothing between (weave/xg_xs.cpp make_plan, line 144). For 1920 x 1080 x 1 byte: rows of 1920.
2. The program (or its decoder, on the CPU) writes the pixels into its own memory in those rows.
3. The program calls device slot 133 with the address. The weave's texture_in_program_memory (weave/d3d12_xs.cpp ~10056)
   checks shape, flags, format, then `(Width * pixel) % 256 != 0` -> refused, a PC texture of its own (empty) instead.
   **The weave sits here and answers for the driver without asking it.**
4. Otherwise the weave hands the description to vkd3d-xbox (vkd3d_xbox_texture_on_memory, E:\vkd3d-fork\libs\vkd3d\resource.c
   4402-4507): it makes a linear Vulkan image, asks the DRIVER how it lays out the rows (vkGetImageSubresourceLayout) and refuses
   unless the driver's row is exactly Width x bytes from offset 0 (4475-4482). Then it asks the driver to take the memory over
   (vkd3d_import_image_memory, memory.c 2516-2583).
5. The GPU reads the pixels where the CPU pushed them; nothing is copied.

## C. Why the weave's rule is not the driver's
- The 256-byte rule came with the first version of the path (FINDINGS 3361, 2026-11-29: the public row-major path, whose
  rule is D3D12's 256-byte pitch; that path was refused by vkd3d anyway). The fork's path asks the driver itself (step 4).
- AMD's public address library for this GPU generation (PAL's addrlib, %LOCALAPPDATA%\whiwhi\addrlib-build\source\src\gfx12\
  gfx12addrlib.cpp lines 452-457): "the rendering pitch is aligned to 128 bytes"; the slice size is counted as if the pitch were
  256-byte aligned. So for 1920-byte rows (15 x 128) the driver may well lay the rows as given. NOT measured on this PC: the
  driver's answer is exactly what the change lets through.

## D. The change
1. weave/d3d12_xs.cpp texture_in_program_memory: the `% 256` check is removed. The driver's answer (through the fork) decides.
2. E:\vkd3d-fork\libs\vkd3d\resource.c vkd3d_xbox_create_texture_on_memory: its refusals (the format, the driver refusing the
   image, the driver laying the rows differently) are written as ERR instead of WARN, so the driver's answer is in the log at
   vkd3d's normal level (vkd3d-xbox's own refusals already use ERR, memory.c 2542-2565).
3. Nothing else: no copy, no other layout told to the program, no fallback added.

## E. What may follow, said before (no surprise later)
- The driver may lay the 1920-byte rows as 2048: then the fork refuses (now visibly, with the driver's numbers) and it stays a
  PC texture of its own, as now. That would be the driver's answer, and the next question would be the layout the program is
  told in step 1.
- The memory the driver takes over is the size the driver asks for (vkGetImageMemoryRequirements, rounded to 4 KiB). If the
  driver counts the slice as if rows were 256-aligned (C), that is up to 2048 x 1080 = 2,211,840 bytes from the address,
  past the 2,073,600 bytes of the plane, into the program's memory after it. Taking memory over twice is already the case for
  the large heap and the big buffer (FINDINGS 2026-11-30, V14) without a fault. If the memory after the plane is not there, the
  driver refuses and it stays as now.
- The boot runs do not reach these textures, so the game test can only show that nothing else changed (the same textures in
  memory as at 05:02, the same stops). Only her port start shows the planes.

## F. Test
- weave\build.cmd (27 tests), the fork built with WORK\build_vkd3d_xbox.cmd and its d3d12core.dll copied into weave\build,
  game test with -Show (I start it, one run, on screen). PASS -> commits (weave file, fork file in its own repository),
  FINDINGS + SEQUENCE beat 5 entry, port updated (d3d12_xs.dll, d3d12core.dll), weave_files.txt.

## G. Taken from the second reader (CHECK-5.md, GO WITH CHANGES), before building
- The weave comment at d3d12_xs.cpp 9916-9924 (the 256 rule and the old way through a heap) is rewritten in the same change.
- Wrong source removed: "FINDINGS 2026-11-30, V14" does not exist. A sourced precedent of memory taken over past a texture's
  bytes: the 64 x 150 format-29 table lies in the program's memory in both boot runs, and the fork imports whole 4 KiB pages.
- Size: for one linear slice AMD's library trims the padding, so the driver's size is likely the exact 2,073,600 bytes; the fork
  rounds to 4 KiB: 2,076,672 bytes, 3,072 past the plane, still before the next plane.
- The two refusals that were silent at every level now get an ERR line too: the driver not binding the memory to the image
  (memory.c), the image not made a resource (resource.c). The first shape refusal also becomes ERR (the weave checks the same
  before, so it is not expected).
- INFERENCE marked: B.1/B.2 - nothing shows that the program asked the layout library about this plane; a decoder may write its
  own rows. C - "D3D12's 256-byte pitch" as the origin of the rule is not in the entry it cites.
- Said before: Map on such a plane would now give the address instead of a refusal; the plane lies between the three planes the
  driver already refused at the import, so the same import refusal is the likely result; if it is taken, the line "in rows of
  1920 bytes" is then the driver's answer too (the fork only goes on when the driver's rows are the program's rows).
