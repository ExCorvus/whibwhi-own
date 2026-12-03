# Flow: the program's shaders on both roads, as one thing (written 2026-11-30 ~14:10; nothing built)

ExCorvus: "i think when you apply a fix, you have a hard time to group the same thing into 2 parts" -> "yes, but please
let us do it correctly, slowly" -> "ok, next step, let's go". Facts with sources: WORK\shaders\TWO-PARTS.md.
Marks: MEASURED (run or file), CODE (the weave's code), INFERENCE, NOT KNOWN.

## A. The flow as pushes, from the program to the card, both roads in one picture

### Graphics, at load time (the bare road)
1. The program's prepared finished code lies in a region of its own memory (MEASURED, FINDINGS 3145-3160).
2. A loading job (fn 0x24772f0 -> fn 0x24774c0) asks device slot 57 with a description: the root signature, then
   (pointer, length) pairs: the chip's fixed state as register values (pair 0), the input layout in the public form
   (pair 1), the pixel program and its note (2/3), the vertex program and its note (4/5), a third program in about a
   quarter (6/7) (MEASURED, FINDINGS 3713-3736, 2596-2601).
3. [the weave] Port today: the slot is not answered ("not implemented", CODE: first_way::on() false -> stub) -> the
   program stores nothing. With the trial switch (WHIWHI_FIRST_WAY=1): accept() (d3d12_xs.cpp ~3456-3528) keeps the
   pieces and ALWAYS returns success; make_pc() makes a PC pipeline when the weave's reader and writer can read the
   pieces, otherwise the object has nothing behind it and its draws are held (CODE) - a success for work not done.
4. A made base goes into the program's own table (MEASURED by reading, FINDINGS 2611-2612).

### Graphics, at draw time
5. fn 0x2479760 -> fn 0x2479f40 looks for a stored base in a hash table (read in the exe, FINDINGS 2606-2610):
   - found: device slot 55 with the base, a count and records of 0x14c bytes (kind 1 = public rasteriser
     description, kind 2 = public blend description; MEASURED 3797-3801). [the weave] trial: make_variant() makes a PC
     pipeline from the base's PC shaders with the records' settings (CODE ~8735).
   - not found: fn 0x86f090 builds a whole stream on the stack (one container per stage) and asks device slot 86
     (the package road). [the weave] translates each container's code into PC shaders, vkd3d-xbox makes the
     pipeline (port 10:14: 49,568 made, 8,192 refused with reasons).

### Compute
6. fn 0x247fd30: fn 0x86f8e0 fills the description and the container into a scratch area on the stack, THEN asks
   device slot 67 (bare piece), THEN slot 62 with the same description when 67 gave nothing (read in the exe,
   FINDINGS 3193-3200; order MEASURED in runs). [the weave] port today: 67 not answered, 62 'not covered yet' ->
   no pipeline -> every dispatch "with no pipeline state set - NOT DRAWN" (MEASURED, port 13:44).

### To the card (both roads end the same way)
7. A PC pipeline: the weave writes PC shader code (DXBC) from the chip's finished code, vkd3d-xbox turns it into
   SPIR-V, the driver writes the card's own code (the driver writes its own words, MEASURED 11-28).

## B. What "one thing in two parts" means here (MEASURED)
- The same shaders travel in two forms (INFERENCE of FINDINGS): 939 of 1,024 16-byte values taken from the container
  side were found among 8,192 notes of the bare side, from lists cut at a power of two (FINDINGS 3743-3744); the 85
  others were not looked at.
- The code inside is not the same for graphics, as far as compared: of the bare programs whose walk reached an end,
  none equals one of the 735 programs inside the slot 86 containers of run 03:47 (FINDINGS 2588-2595); 2,061 slot 57
  and 836 slot 67 pieces stopped earlier and were never compared (2602). E.g. the bare vertex program fetches its own
  input.
- The program chooses the road per pipeline (READ 2026-11-30, section G): graphics takes a stored base, or a variant
  of it from slot 55, and goes to slot 86 when no base matches OR slot 55 refuses; compute asks slot 67 only when its
  key is in the manager's compute table, and slot 62 when 67 gave nothing or was not asked.
- With the bare road accepted (run 03:52): slot 86 asked 11 times, the program's compute at 62 never; about 44 s of
  frames against about 14 s before; all 4,459 draws used two pipelines (FINDINGS 3705-3708).

## C. The proposal for ExCorvus to check (not built)
- Answer the bare road honestly, per request: "yes" only when a PC pipeline really stands behind the answer; "no"
  (not implemented) when the weave cannot make it yet. Then the program takes the package road for exactly that
  shader, by its own choice (INFERENCE from the read code: the fallback is per pipeline; a MIX was never run).
- So both parts work together: the bare road where the weave can serve it (the frame's two pipelines are among the
  ones it can, MEASURED 3787), the package road for the rest (most of them made today).
- Remove the trial's "kept with nothing behind it" (a success for work not done, AGENTS rule 4).
- Slot 55 the same: "yes" only when a PC variant was made; otherwise "not implemented" (the program then takes slot 86
  for that one request, READ, section G).
- Compute: slot 67 answers "not implemented", as it does with the switch off, until compute has its own step (with the
  switch on today it always says "yes", so slot 62 is never asked). Slot 62 stays as today.

## D. Not known (to read or measure before building)
1. What the program does when slot 55 says no for a base it has (a variant it cannot get): falls back to slot 86, or
   something else? (fn 0x2479f40 after the slot 55 call; not read).
2. Whether a "no" at slot 57 leaves the program's table without that base for good (then slot 86 at every draw of it)
   or whether the job asks again (fn 0x24774c0; not read).
3. Compute: whether the code inside the slot 62 container is the same as the slot 67 bare piece (never compared;
   one measuring-run hash, no behaviour change).
4. How many of the bare pipelines the weave can make today (run 05:43: 8 of about 16,000; the reasons census of run
   05:05: 59 reasons, the largest: a third program in place of the vertex program 9,640, colour formats other than
   8-8-8-8 about 4,600, stencil 1,460, other input layouts 1,114, depth test 811, more than four targets 722); with
   the later reader work (11-29) not counted again.
5. Whether a frame pipeline made from the bare road and the same shader made from the package draw the same.

## E. Slow order (each step: flow, reader, her check, then build)
1. Read D1 and D2 in the program file (read only).
2. Measure D3 and D4 (a measuring-only count; no answer changes).
3. Then the honest bare-road answer for graphics (C), in a game test and her port.
4. Compute after that, on what D3 shows.

## G. Taken from the reader (CHECK-BOTH-ROADS.md, GO WITH CHANGES) and checked by me in the program file
- READ (reader; I checked the marked places myself, read only): the loading job fn 0x24774c0 asks slot 57 at
  0x2477578, the result goes to fn 0x4e9b660, a negative result jumps to the next entry (0x247758b -> 0x2477a07): no
  retry, nothing stored, no flag. [checked]
- READ (reader): fn 0x4e9b660 stops the program only for the four device-lost codes 0x887A0005/6/7/20; "not
  implemented" passes through. So the honest "no" stays "not implemented". (My earlier reading of fn 0x4e9b660 for
  TMAP said the same.)
- READ: fn 0x2479760 asks fn 0x2479f40 at 0x24799c2 (only when the manager 0x75ddb90 exists); a result is cached at
  state+0x38 with flag 0x80 at +0x1d (0x2479ad7); null -> fn 0x86f090 builds the stream, slot 86 (+0x2b0) at
  0x2479a87, cached only on success (0x2479ace). fn 0x2479f40: a match whose node+0x20 equals the request returns the
  stored base itself (0x247a091-0x247a09e); otherwise slot 55 (+0x1b8) at 0x247a5c2 then fn 0x4e9b660. [checked]
  -> D1 answered: a refused variant goes to slot 86 for that one request. D2 answered: a refused slot 57 leaves that
  entry out; the program keeps asking for others (25,450 refused calls in one run, FINDINGS 2101).
- READ (reader): fn 0x2479f40 builds four record kinds (1, 0, 5 when a flag byte is 1, 2); the weave refuses kinds 0
  and 5 (d3d12_xs.cpp 8700-8702). Compute: slot 67 only for keys in the manager's compute table (fn 0x2480050).
- CODE (reader): a kept object has another shape than a slot 86 pipeline (wrap_object(nullptr, kPipeline, .., 2, {7}),
  3189-3192: slots 3-6 and 8 answer E_NOTIMPL, no PC object behind it). ExCorvus 11-29: "not make it have a different
  shape when it gets handed back". The trial's PC shaders are not in the shader store (rule 5). A "yes" rests on the
  weave's own choices (triangles, one sample, alpha-to-coverage off; 7745-7746) = OWN.
- New in D: D6 answer a repeated request from a refusal kept, not built again (after OPEN 3.6); D7 the object's shape;
  D8 the store for the first way's PC shaders; D9 record kinds 0 and 5; D10 what a mix changes in the sequence (beats 3
  and 5, the watchdog: with the first way on the late wave never came and the fault came later).
- Still OPEN: whether fn 0x24771a0 schedules the job again; whether callers of fn 0x2479760 ask again after a failure;
  where the manager's lists come from (fn 0x248e070); a mix of both roads was never run.
- Sources: FINDINGS entries 2604-2617 and 3696 lean on the old map (rule 13); the reading above re-reads them from the
  program file. It needs a measure/ script before anyone relies on it.
- E, the slower order: (1) the reading into FINDINGS with a measure/ script; (2) counts D3, D4 and the slot 55 kinds
  (measuring only); (3) one measuring run with the switch only, 57 and 55 honest, 67 "not implemented", count which road
  each pipeline took, let failures stand; (4) D5 on the two frame pipelines; (5) shape and store; (6) only then the game
  test and her port start.