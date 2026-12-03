# Plan: the lens (the texture proof as a decoder for everything that has bytes) - 2026-11-29 night

ExCorvus: "in a way, what this texture proof is only a decoder- i think it reveals what these idiots lie about";
"let's test it" (= build it, then one measuring run with her word).

## What it is
A measuring-run-only addition (WHIWHI_MEASURE=1 and WHIWHI_TEXTURE_PROOF=<result file>, as the texture proof today).
It LOOKS FROM THE SIDE: it copies bytes the weave already has in ordinary memory, or reads the program's memory with
guarded reads, and sends them through the existing pipe to the existing helper window (weave/tools/texture_proof.cpp),
which shows them as tiles with a caption. Nothing in any answer of the weave changes. No new work for the graphics
card (no read-back from the card in this step). Nothing of the game is written to disk: pictures in memory and on
her screen only; the result file gets numbers (size, format, smallest/largest value, how many bytes not zero).

## What is shown (step 1)
1. Every archive texture the weave answers (file_textures, layout 0x105): level 0, the rows after AMD's rule - the
   rows exist in ordinary memory at that moment anyway. Caption: 'archive, rearranged'.
2. Every texture the program made itself that the weave hands on as it lies (own_rows): level 0 / slice 0, incl. the
   one-pixel stand-ins as small swatches. Caption: 'made by the program'.
3. Textures that lie in the program's own memory in rows (device slot 133, texture_in_program_memory: the two large
   one-channel ones that stay zero, the burst of small ones before the fault): looked at once a second by the lens's
   own thread, a tile whenever their bytes changed (at most 3 per texture). Caption: 'the program writes here'.
4. For placed textures the card holds (shadow slots among them): what Windows says about the ADDRESS the program
   chose (memory there or not, page record), once, as a log line; a tile only if bytes are really there.
Tiles capped (about 60); the rest counted in the result file.

## What it cannot show today, said plainly
The shadow slots, the canvas the compute shaders write and the format-118 texture are filled by the graphics card,
and today nothing fills them: the program's own compute shaders are not carried over, and in a boot-tool run the
frames stop (user-interface fault) before the shadow slots are even made. Looking at what the card holds for them
(a read-back) is step 2, after the reader's page: it needs the texture's state handled properly and is new work on
the card (two device losses of unknown cause are in the record), so not in this step.

## Where the code goes
- weave/d3d12_xs.cpp: namespace lens (after namespace texture_proof): a queue + its own thread; hooks: file_textures
  archive path and own_rows (copy level 0 into the queue: a memory copy on the asking thread, no waiting),
  texture_in_program_memory / placed_texture (remember address, size, format). texture_proof: one lock around the
  pipe and one place that starts the helper.
- weave/tools/texture_proof.cpp: a second message kind (rows as they are + caption), decoders for the plain formats
  (8-bit, 16-bit, 32-bit float as grey between smallest and largest; 4 x 8-bit as colour; block formats as today),
  a grid of tiles instead of four columns.
- Then: game test (two starts, switch off) before any commit; the lens run itself is ONE measuring run with her word.

## Questions for the second reader
a. Does anything here contradict the record or a rule (AGENTS.md 2, 5, 11; 'no way back'; measuring must not change
   answers)? b. Is any of it already there under another name? c. Is anything unsafe (threads, the program's clock,
   reading memory the program may take away)? d. Is the 'cannot show today' paragraph true by the record?
