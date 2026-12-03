# Flow: the shaders we have not found out yet, handed back to the program unchanged; nothing happens when they run
(written 2026-11-30 ~14:40, nothing built)

## Her words (verbatim)
- 2026-11-29 (FINDINGS 3690-3694): "some of the things that are compute shaders really are just little files with 'go
  ahead' written onto them and we are translating them in and out of spirv"; "maybe we don't need to do anything with
  them, but literally just hand them on unchanged from the install files right into the gamecode"; "if it is a shader
  something that our driver refuses, we need to make the weave accept it, but also not make it have a different shape
  when it gets handed back".
- 2026-11-30: "i was wrong, the watchdog isn't the weaver. the executable is. and not the key. your deduction is
  correct. we did build a library, but it was not a wrong one" -> "i know what is it with the shaders. the ones we
  didn't find out yet belong unchanged into the game logic" -> asked what should happen when the program asks to run
  one: "i think nothing should happen, it will kinda sort itself now. but we also have a better picture now on what to
  do if that isn't case".
Marks: MEASURED (run or file), READ (program file), CODE (the weave), INFERENCE, OPEN.

## A. Today
1. MEASURED (game test 13:39 / 13:40, both starts; wants.txt): the program asks device slot 62 with a container of its
   own 2,689 times in each start, all from image+0x247fe6d; every one is answered "not implemented" ("not covered
   yet", CODE d3d12_xs.cpp w_device_slot62 6030-6096). The 53 PC containers of the installation's builder library are
   made (returns into XboxBvhBuilder.dll). FINDINGS 2904-2908: 2,041 different compute shaders, 69 the reader cannot
   read, 55 hold the ray test.
2. MEASURED (port 13:44): the program then records dispatches on lists with no pipeline set; the weave holds them
   ("a dispatch asked with no pipeline state set ... NOT DRAWN", 8,192 and more; CODE pipeline_ready 4153-4229).
3. READ (CHECK-BOTH-ROADS 3.4): the program builds the container in a scratch area on its stack (fn 0x86f8e0) and asks
   slot 67 first only for keys in its compute table, then slot 62; when slot 62 fails nothing is kept. Whether it asks
   again later for the same shader: OPEN (2,689 asks for 2,041 different shaders in one start).
4. MEASURED: in no run of 11-29 or 11-30 and in no port start did the program call a pipeline object's own methods
   (no "pipeline state: method slot" line; made pipelines are wrap_object(pc, kPipeline, "pipeline state", 8,
   {{7, get_device}}), CODE 5299). It uses a pipeline as a handle: set on a list (list slot 25), released.

## B. The flow as pushes, with the change
1. The program puts its compute shader together in its scratch area and hands it to device slot 62 with its root
   signature.
2. [the weave] For a container of the program's own that the weave does not make: it copies the container's bytes
   unchanged (the scratch area is gone after the call) and hands back a pipeline object of the same kind as every
   pipeline it hands back. Nothing goes to the card. Said in the log, once per shader: "handed back unchanged".
3. The program keeps the object as it keeps any pipeline, and later records: this pipeline on a list (list slot 25),
   then a dispatch.
4. [the weave] List slot 25 with such an object: nothing is set on the card's list; the list remembers that a shader
   handed back unchanged is set. A dispatch then: nothing is passed to the card; counted, said at the first and at
   every power of two: "a dispatch of a shader handed back unchanged - nothing run (ExCorvus's decision)". It is not
   counted as drawn.
5. The program goes on. Whatever such a shader would have written stays as it was.

## C. The same shape
- The object is a pipeline wrap like a made one: the same kind (kPipeline), the same counting of references, GetDevice
  answered as for a made one. Methods 3-6 and 8 (private data, name, cached blob) have never been called on a pipeline
  (A.4); they answer as the made pipelines' wrap would if no PC object stands behind it: to be settled with the
  reader (a made pipeline forwards them to its PC object).
- The first way's kept objects (switch off in the port) are not used for this; they stay as they are.

## D. AGENTS rule 4
- Rule 4: "do not return success from a library function for work that was not done". ExCorvus decides here that for
  these shaders nothing is the work: "i think nothing should happen". Written as her decision, with her words, in the
  code comment and in FINDINGS; the log never calls such a dispatch drawn. Whether rule 4 gets one sentence naming
  this exception: her word.

## E. Which shaders - settled with her
- "the ones we didn't find out yet": the program's own compute shaders (slot 62), none of which was ever made or run.
  Asked "all of them, or a smaller group?" - ExCorvus: "yes, we found out the shaders that create the first frame, but
  the rest are the real actual shaders of the game OR the raytracing is being done by the weave and the GI by the game
  or vice versa, which is the reason that the agents who want to port the raw game had issue implementing
  raytracing". So: all of the program's own compute containers.
- Her picture, laid beside the record (for F): the installation's builder library (XboxBvhBuilder.dll, beside the
  program) brings 53 compute shaders of its own as PC DXIL; the weave makes them, none has run yet (SEQUENCE beat 1,
  IDLE). 55 of the program's own 2,041 compute shaders carry the chip's own ray test (MIMG 0xe6 / 0xe7, FINDINGS
  2863-2875, 2904-2905). INFERENCE: the structure the ray test reads is the one the builder library writes, in the
  console chip's own format, read directly by the program's shaders and not through the PC's ray tracing interface
  (where the driver builds a structure of its own). Which side does the ray tracing and which the lighting (GI):
  OPEN, as she says ("or vice versa").
- Graphics (slot 86) stays as today: its refusals name gaps of the weave's own writer in vertex and pixel programs.
- Slot 67 stays "not implemented" (then the program asks slot 62). The first way stays off.

## F. What may follow (said before)
- The dispatches are no longer "NOT DRAWN" but "nothing run". The program may ask slot 62 less often (if it keeps the
  object).
- What a compute pass would have written stays empty; the picture may stay black, or change.
- If a shader was a "go ahead" the program waits for (a value it watches), the program may wait and its watchdog may
  stop it: written down, not patched.
- The user-interface wall of the test tool may or may not move.
- If it does not sort itself: the plan of 2026-11-28 (the program's containers unchanged to vkd3d-xbox, a reading door
  in dxil-spirv-xbox) is what comes next for the ones that turn out to be work for the card. By her picture (E) those
  are the game's real shaders, and the ray part goes together with the builder library: the builder's structure and
  the program's ray test have to be carried as one thing.

## G. Test
- weave\build.cmd (27 tests), game test with both starts visible, then her port start. Read: how many shaders handed
  back unchanged, how many dispatches "nothing run", how often slot 62 is asked, the loading's end, the pictures, any
  stop or watchdog.
