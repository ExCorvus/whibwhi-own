# Draft for the record of step 13 (fill in after the game test of 13:12)

## FINDINGS entry (title)
2026-11-30 - a texture in rows at an address the page record maps onto the pool is made on the pool's own pages (game test 13:12 / 13:1x, PASS?)

## Body (facts already measured)
- Port start 10:14 (ExCorvus's hand): nine one-channel textures in rows (three times one 3840 x 2160 and two 1920 x 1080)
  at addresses in the 24 GiB range the program reserved with no memory behind it; the driver refused each for memory
  types 1, 3, 5, 7 ("invalid external handle"); the memory library's region: kind 2, 0x600000000 bytes, type 0x20402000,
  protect 0x801, attributes 0x3, 0 pages mapped; the weave made PC textures of their own, which nothing fills.
- Built: the fork (vkd3d-xbox) can make a texture in rows on a heap it took over from the program's memory, at an offset
  (vkd3d_xbox_texture_on_heap; only for a heap whose memory the driver took over as it is). The weave, at device slot 133,
  asks the page record for a texture in rows whose address lies in that range; when the record maps its pages onto the
  pool in a row, the texture is made on the pool heap at that place: one memory, nothing copied. Pages named only in part
  or not in a row: refused by name, a PC texture of its own as before. Map on such a texture: refused, as before.
- Probe before (raw Vulkan, local only): the driver takes 64 MiB of ordinary memory over, binds a 3840 x 2160 and a
  1920 x 1080 one-channel linear texture inside it at page offsets (alignment 256, no own memory needed), and a copy by
  the card lands in the same memory (0 bytes differ).
- The game test's runs do not reach those textures (boot runs fall at the user-interface stop first): NOT yet seen with
  the program; only a port start can show it.

## Commits planned
- fork (one file each): libs/vkd3d/vkd3d_private.h, libs/vkd3d/memory.c, libs/vkd3d/resource.c, libs/vkd3d/command.c,
  libs/d3d12core/main.c, libs/d3d12core/d3d12core.def
- weave: weave/d3d12_xs.cpp; docs/SEQUENCE.md (line 192-194, beat-5 entry); FINDINGS.md
- port copy only with her word (the old refusal line now also says whether the page record names the pages: a port
  measurement grows).
