# What stops the drawing shaders (reading of the measuring start of 11:03, 2026-12-03)

ExCorvus: "Yes, measuring start"; "did one normnak and one wiht the script". Nothing was built. The reading ends with what it says.

## What was read

- The door's notes of the measuring start (`analysis-12364.txt` on the PC): for every visit of a shader, its fingerprint, its size, counts of what its code does, and "made" or where the reading stopped. 12,332 visits, 5,863 different shaders. The notes are not in the repository.
- The start's log (`runs/2026-12-03-1103-port`), its summary lines and the lines around the first rectangle request.
- The door's rule for the scalar register a pixel shader gets at its start (`bc/module_xbox_ir.cpp`).

A shader is counted as a drawing shader when it exports (a calculating shader never does): 1,521 different ones.

## What limits the counts

The graphics library takes a pipeline it made before from its cache and does not ask the door again. So the door saw every shader of a pipeline that is not made, and only few of the made ones. "Made" below is not the number of shaders on the card.

## Where the door stops, by different drawing shaders

| Different shaders | Where the reading stops |
|---|---|
| 346 | a description taken from the resource heap by number and only read: whether it is read-only or writable is not known (a typed buffer load, MUBUF opcode 0) |
| 277 | a sampler that comes from no sampler table, built in the code or fixed (MIMG opcode 39) |
| 225 | a vertex shader reads a start register nothing is known to give it (v3) |
| 215 | a scalar register read at the start beyond the user registers: s9 in 92, s11 in 74, s32 in 23, others in 26 |
| 87 | a sampler that comes from no sampler table (MIMG opcode 32) |
| 59 | a packed 16-bit vector operation (VOP3P opcode 32) |
| 22 | a sampler that comes from no sampler table (MIMG opcodes 36 and 71) |
| 15 | a typed buffer access by byte address |
| 11 | a pixel shader reads a start register past its weights and the x and y of its position |
| 39 | fourteen further reasons, none more than 7 |
| 225 | made (of those the door was asked for) |

Five kinds hold 1,172 of the 1,296 stopped drawing shaders: the heap description (346), the sampler from no table (386 in all), the vertex start register v3 (225), the scalar start register (215).

## The first rectangle pipeline

- Its request lies between the door's sums at 512 and at 1,024 visits; the first held draw follows in the next frame.
- In those visits the drawing shaders the door stopped at for the first time are nine pixel shaders, all at the scalar start register s9. Three drawing shaders stopped at earlier are visited again there: one at the scalar start register s11, two at a sampler from no table (MIMG opcode 32).
- So the rectangle pipeline's shader stops at one of two things: the scalar start register (s9 or s11), or a sampler from no sampler table. Which of the twelve shaders is its own is not in the notes: they name shaders, not pipelines.

## The door's rule for that scalar register

For a pixel shader the door takes one scalar register as given at the start: the one after the last register the shader's first table names, and not below s8. It accepts it only where the shader moves it into M0 and does nothing else with it. That rule came from the weave's translator, measured 2026-11-28 on 146 pixel shaders. A pixel shader that reads another register there, or uses that one differently, stops. The smallest such shader has 28 instructions, one table place and one export.

## Not established

- Which shader belongs to the first rectangle pipeline, and so which of the two stops holds the loading screen.
- What a pixel shader finds in s9, s11 or s32 at its start. The notes give counts, not the instructions.
- What the mark 24 means (reading "the start with the switch", point 6); those pipelines do not reach the door and are not in these notes.
- Whether the weave's translator wrote the shaders that now stop at the scalar start register, before the switch. Its rule was the same; its log of reasons was not compared.

## The door's second note file (read afterwards, ExCorvus: "Yes, read it")

`readings-12364.txt` on the PC holds, for the first shaders of each lane kind, the container's header words, the module's two tables, the setup words and which registers are read at the start. It holds no list of instructions, and it holds no shader that stops at the scalar start register: its places were taken by shaders seen earlier. So it cannot say what a pixel shader does with s9 or s11.

What it does say, about one of the two pixel shaders that stop at a sampler from no table and are visited around the first rectangle request (3,936 bytes, 781 instructions):

- Its first table names three fixed samplers, one table arriving in s8, four root constants in s9 to s12 and the resource heap in s13. It reads s14 at its start, the register after the last one the table names. That is the register the door's rule expects, and the door accepts it there: the reading goes on and stops later, at the sample.
- So for this shader the rule for the start register holds, and what stops it is how the sampler's words reach the sample. The table says the samplers are fixed ones; the door reads a fixed sampler only where its words are loaded from the pair s0:s1 at the sampler's number.

What follows for the stop at s9 and s11: with one table arriving in s8 the register after it is s9, and with root constants up to s10 it is s11. So in those shaders the register read is most likely the very one the rule expects, used in another way than moved into M0 and nothing else. That is reasoned from the layout of one shader, not read from the shaders that stop.

The door's line for a user register already names the instruction that first reads it and where. Its line for the start register does not.
