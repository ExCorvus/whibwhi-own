# Flow: every shader through to the graphics card, one road

Written 2026-11-30 evening for ExCorvus to check. Nothing built.

## Her words (spelling corrected)

- "the first frame is meant to be drawn by shaders, but these shaders are not all of them"
- "I think I might have gone wrong with the shaders, with the direction we took with them. We split shaders into two
  parts, but really they are only one. The thousands of tiny shaders are those that are in the frame in this very
  moment, and the normal ones get thrown into the game, which then spits out these thousands of tiny ones with every
  single frame it produces"
- "that is why no frame appears... none of them are touching the game code, but are pushed outside of it through the
  CPU into the GPU"
- "yes, the shaders get pumped into the game. The game decodes them and throws the little calculating shaders at the
  frame, where they 'vanish' into a picture. It is a constant rotation of that, following the beat of the heart"

## The rotation, step by step

Each step: who answers it, what happens today, what happens in this flow.

1. **In.** The program's effect loader (fn 0x1adcc20 -> fn 0x247b6c0) takes its shaders from its archives (Windows
   reads the files, the storage library's queue carries the requests) and decodes them itself into pieces of the
   Windows console chip's finished code with small notes. The program's own work; nobody else touches it.
   [docs/INDEX.md "Who hands them over"; FINDINGS 2026-11-28 "how the program's passes hand over their shaders",
   2026-11-29 "the first way"]
2. **Pumped in.** It hands each piece to its graphics library: drawing pieces to device slot 57, calculating pieces
   to slot 67 (then 62 when 67 gives nothing). Slot 86 comes only when no stored base exists.
   - Today: 57 and 67 answered "not implemented" (the first-way switch is off in the port); 62 handed back with
     nothing behind it; 86 rewritten by the weave's own writer into DXBC, which vkd3d then turns into SPIR-V (two
     rewrites). Fewer than half of the program's different shaders can be written (shader store: 869 of 1,944).
   - Flow: the weave passes each piece on unchanged. It is only the go-between of the graphics library. The pieces
     go to the graphics runtime (vkd3d-xbox), and at the door where every shader becomes SPIR-V (dxil-spirv-xbox)
     the chip's code is rewritten in the card's own words: one rewrite, the same shader. The runtime makes the PC
     pipeline; the program gets its pipeline back and keeps it in its own table. (The plan of 2026-11-28, FINDINGS
     "plan (not a finding): the program's own shaders unchanged to vkd3d-xbox", agreed and never built.)
3. **The rotation, every frame.** At draw time the program takes a stored pipeline as it is, or asks slot 55 for a
   variant: the base plus public raster and blend records.
   - Today: 55 is never reached, because 57 gives nothing.
   - Flow: the runtime makes the variant from the base.
4. **Thrown at the frame.** The program sets its calculating shaders on its command lists and runs them (its
   lighting passes, set up one after another in fn 0xcba630: bvh_skinning, indirect_light_probes,
   indirect_diffuse_lighting, sr_tracing / sr_denoising and others), and it draws.
   - Today: every dispatch of a handed-back shader is held, and every draw without a PC pipeline is held. In her
     start of 20:15 the first dispatch came between the 64th and the 128th frame; all were held.
   - Flow: they run on the card, and what they write goes into the frame's pictures: they "vanish into a picture".
5. **Out.** The frame goes to the screen (PresentX), and the next round begins.
   - Her reading: the rotation follows the beat of the heart (fn 0x6d8da0, the sound engine's tick). Measured so far:
     the weave's frame clock gives one round per frame (since the game test of 2026-11-30 13:39).

Where the weave sits: only as the go-between of the graphics library (steps 2 to 4). The rewriting happens in the open
source runtime, where every other shader is rewritten. The weave writes no shaders of its own (its DXBC writer steps
back), and nothing goes back into the game.

## What has to be built

a. **The door in dxil-spirv-xbox** for the program's own shaders. The reader of the chip's code (weave/shader_isa,
   shader_walk, shader_program: this project's own code) moves there, and a writer is added that says every
   instruction in SPIR-V, including the wave steps and the ray tests, which today's DXBC writer cannot express.
   This is the big piece.
b. **vkd3d-xbox takes the program's pieces:** the containers of 86 and 62 through the D3D12 call the program makes;
   the bare pieces of 57 and 67, and the variants of 55, through the fork's own entry, handed over by the weave
   unchanged.
c. **The weave stops holding:** dispatches and draws run once their pipeline exists. The "handed back unchanged"
   path goes.

## Not known yet (read in the program when the step needs it)

- How the ray tests reach the PC card. The program's code tests rays against the tree the builder library builds;
  the PC card's own ray tests take trees its driver builds.
- Whether the rotation really follows the heart's beat.
- The first road's notes in full. Only the two frame pipelines are read; 59 reasons were counted on 2026-11-29.

## Rules changed with it

- AGENTS.md rule 9 "Every shader goes through to the graphics card"; safety rule 4 without the afternoon exception.
