# Step 13 - a texture placed in the view for the graphics side only lies on the pool's own pages (as the buffers of step 10)

Written 2026-11-30 ~13:00, after ExCorvus's port start of 10:14. For the second reader, then for her.

## A. Measured (port start 10:14, WORK\port_test\port-20261130-101423\run.err)
- ExCorvus's eyes: "i saw part of a read frame btw. it showed the background of the spot where the A button sits at the start".
- Lines 1221-1283: nine textures in rows, format 61 (one channel), three times one 3840 x 2160 and two 1920 x 1080 (INFERENCE by
  their shapes: the video's frames, a full-size plane and two quarter-size planes each), placed by device slot 133 at
  0x1aca1240000 ... 0x1aca3e40000. Each: the driver refused every memory type with -1000072003; "the memory it was refused for:
  Windows: state 0x2000 (reserved), type 0x20000, protect 0x0 (when made 0x1) ...; the memory library's region kind 2,
  0x600000000 bytes from 0x1a894e40000, type 0x20402000, protect 0x801, attributes 0x3, 0 pages mapped". So they lie in the
  program's view for the graphics side only - the same 24 GiB range as the two buffers of step 10 (L1195-1196, 0x1ac95010000 and
  0x1ac95020000, placed on pool pages 14351 / 14353 through the page record). The weave then made PC textures of their own,
  which nothing fills.
- Since step 5 the 1920 x 1080 ones pass the driver's row check (rows of 1920 bytes) and reach the take-over, as the 3840 ones.
- No view by address of these textures appears in the log (no kind line, no new refusal reason) - INFERENCE: the program reads
  them through views made from the resource object (device slot 18), which name whatever PC texture the weave made.
- The CPU cannot write into that view (no access). INFERENCE: what the program (or the video library on processor threads)
  writes lands in the pool pages the page record shows there; on the PC the pool is open as one heap (device slot 74, g_pool_heap,
  taken over as it is: run 04:55; no "was not taken over" line for it in the 10:14 log).

## B. The flow as pushes, and where the weave sits
1. The program places a texture at an address in its view for the graphics side only (slot 133). <- the weave answers here
2. It (or the video library) writes the pixels on the processor into the pool pages that the page record (queue slot 31) shows
   at that address; the GPU reads the texture through the view.
3. Today the weave asks the driver to take over the empty view range itself (refused) and makes an empty texture instead.
4. With this step: the weave asks the page record which pool pages lie behind the texture (record_road::place, as for buffers).
   All pages named and in a row -> the fork makes the texture in rows ON THE POOL'S OWN HEAP at that offset (no second take-over
   of the memory: the linear image is bound to the pool heap's memory). One memory: what is written into those pool pages is
   the texture the GPU reads.
   Pages named only in part / not in a row / past the pool -> said once per reason, a PC texture of its own as before.
   No page named when it is placed -> as before (the driver is asked, refuses), and the refusal line now also says that the
   page record names none of its pages - so the next start tells which case it is.

## C. Code
- Fork (E:\vkd3d-fork): libs/vkd3d/resource.c new `vkd3d_xbox_create_texture_on_heap(device, desc, heap, heap_offset, state,
  riid, out)`: the same checks as vkd3d_xbox_create_texture_on_memory (2D, one level, one slice, one sample, row-major, not
  drawn into, offset on a 4 KiB boundary, plain colour format, the driver lays the rows as the description says), the image
  created with the host-allocation handle type (the pool heap's memory was imported from a host pointer); memory requirements:
  the heap's memory type must be one the image accepts, offset aligned, the image must fit inside the heap; vkBindImageMemory2 at
  heap->allocation.offset + realignment_offset + heap_offset; d3d12_resource_create_borrowed; object->heap = heap + incref; new
  flag VKD3D_RESOURCE_XBOX_ON_HEAP (vkd3d_private.h): destroy destroys the image and gives the heap back, frees no memory;
  command.c 27807: the first-use barrier keeps the contents (PREINITIALIZED) for both flags. libs/d3d12core/main.c +
  d3d12core.def: export `vkd3d_xbox_texture_on_heap`. Each refusal ERR with the numbers.
- Weave (weave/d3d12_xs.cpp texture_in_program_memory): after the existing checks, record_road::place(address, bytes): kOnPool
  -> vkd3d_xbox_texture_on_heap(g_pool_heap, pool_address - g_pool_address); its line "device slot 133: the texture at 0x..
  (W x H, format F), in the view for the graphics side only, lies on the pool's own pages at 0x.. (pool page N): made there in
  rows of R bytes - one memory, nothing copied"; kRefused -> record_road::say + a PC texture of its own; kNone -> as before,
  plus "; the page record names none of its 64 KiB pages" on the refusal's memory line. The wrapper as for a texture on
  memory (title_address = the program's address, over_image_memory, placed_textures::note). Wording of the record_road comment
  and say_changes: "a buffer or texture".

## D. What may follow, said before
- The test tool never reaches these textures (it stops at the user-interface wall); the game test only shows nothing else broke.
- Only her port start shows it: either "lies on the pool's own pages" (the frames are one memory with what is written into them),
  or "the page record names none of its pages" (then the program names the pages later than it places the texture; that case is
  a different, later step), or a fork refusal with the driver's numbers.
- Even when the frames are right, the picture can stay dark if the step that turns the frames into colours is one of the
  program's own compute shaders (not made yet). Not known which.

## E. Test
- Fork built, d3d12core.dll into weave\build, weave\build.cmd (27 tests), game test with -Show (visible, one run). PASS -> fork
  commits (resource.c, vkd3d_private.h, command.c, main.c, d3d12core.def - one file each), push; weave commit; FINDINGS + SEQUENCE;
  port: d3d12_xs.dll + d3d12core.dll, weave_files.txt. Then a start file for her.

## G. Taken from the reader (CHECK-13.md), and what changed in the plan
- Wording (ExCorvus's correction, 13:05): no "graphics side" label in new lines: "at an address the page record maps onto
  the pool". One memory with two addresses, tied by the program's own page list. "The video's frames" is my guess by their
  shapes; code and lines say "texture in rows". Who writes the pixels (processor or a GPU copy) is not measured.
- Fork: the heap's memory is marked when the caller's memory was really taken over (VKD3D_ALLOCATION_FLAG_XBOX_HOST_IMPORTED,
  memory.c); without the mark the texture is refused (vkd3d's own memory would be a second memory, silently). New resource
  flag VKD3D_RESOURCE_XBOX_ON_HEAP: destroy gives the heap back and frees the object; never with XBOX_ON_MEMORY. object->mem
  is the heap's slice (aliasing sees it). Refused with numbers: memory of its own needed, memory type, alignment, size.
- Weave: the texture's own lines (the buffers' "said once" line is not shared); pages marked only after the fork made it; a
  fork refusal after the record named the pages is said and the texture is a PC texture of its own - NOT the old road. Map of
  such a texture: refused as before (what the Windows console answers there is not measured), its own line. Measuring readers
  read the pool's address of the same bytes. kNone refusals said up to 32 times, with "the page record names none of its 64 KiB
  pages". Old d3d12core.dll: as before + one line.
- Driver probe (WORK\gpu_probe\heap_image_probe.cpp): binding a texture in rows inside one large taken-over memory works on
  her driver; the GPU reads exactly the bytes the processor wrote there.
- D, added: "not in a row" (pool pages that do not follow each other) is a likely result: neighbouring view pages got pool pages
  out of order at 10:14. After that the only road is sparse binding: her decision. A view by address of such a texture would
  take the archive road (none seen at 10:14). The new words extend a refusal line that already runs in the port: she hears it
  before the port gets it.
