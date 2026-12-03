# Why the picture went with the switch (reading, 2026-12-03)

ExCorvus, after the first start with the switch: "picture is completly gone"; "the picture was close and now it is gon... don't stop reasin the exe until you foun dout wha tis up".

## What was read

- The log of the start of 10:34 (`runs/2026-12-03-1034-port`), its summary lines only.
- The door: `bc/module_xbox_ir.cpp` of dxil-spirv-xbox 3edcc21c, the buffer accesses and `element_size`.
- The weave's own translator: `weave/shader_pc.cpp`, `buffer_load` and `indexed_constant_load`.
- The record: FINDINGS 2026-12-01 "element size: the door reads buffers by element number".
- The program file: only a count of the shader containers that lie in it.

## What it says

1. **One place holds almost everything.** Of the 26,107 times the door's reading stopped, 25,795 were at a load of four words from a buffer by element number (MUBUF opcode 14) where the door has no element size.
2. **Where the door takes an element size from.** From word 3 of the shader's second table, and only for read-only and writable resources. For a constant buffer that word is 0 (FINDINGS 2026-12-01), and the door answers 0 for every constant buffer. With 0 it stops.
3. **The weave's translator read exactly this access.** `indexed_constant_load`: a load by element number from a constant buffer is the PC's own read of a constant buffer at a place computed at run time, in elements of 16 bytes; the offset inside the instruction picks the words inside the element. Its comment says the 16 bytes are inferred: the program gives no element size when it makes a constant-buffer view, it loads four words for each number, and the public rule for such a read counts in 16-byte rows.
4. **So the switch took away something the port had.** Before the switch the drawing shaders with such a load were written by the weave's translator and drew. Since the switch they go to the door, which stops at that load, and their pipelines are held.
5. **The counts are visits, not shaders.** The door counts a shader every time a pipeline request brings it; the same fingerprints come again and again. How many different shaders stop there is not counted.

## What the program file does and does not hold for this

- It holds 10 shader containers. The drawing shaders that stop come from the archives and are only in the program's memory during a start.
- The element size of a constant buffer on the Windows console is written into the hardware's description by the console's graphics driver, when the program asks for a constant-buffer view. That driver is the library the weave stands in for; it is not in the program file. So the program file cannot say "16".

## Not established

- That every one of the 25,795 is a constant buffer. The door's line gives the size (0) and not the kind; a read-only resource whose table gives 0, or a place the table does not name, would read the same.
- The 16 bytes themselves, on the console. They are inferred, as before. What speaks for them: the picture ExCorvus saw before the switch was drawn by shaders read that way.
- Which pipelines draw the loading screen and the video, and whether they are among these.
