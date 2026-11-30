# The program's shaders: one thing in two parts (looked up 2026-11-30 ~14:00, nothing built)

ExCorvus, 2026-11-30: "did you correctly include the different kinds of shaders we found? are the tiny ones that
secretly draw the first frame and those that really are shaders being shady? it's not your fault but i think when you
apply a fix, you have a hard time to group the same thing into 2 parts" -> "yes, but please let us do it correctly,
slowly".

## What the record already holds (with sources)
1. TWO ROADS, ONE ORDER (FINDINGS 2026-11-28 "slot 57 makes base pipelines" 2604-2617; "how the program's passes hand
   over their shaders" 3126-3144; 2026-11-29 "the first way: the program's finished shaders" 3696-3700):
   - first road (finished code, bare, with small notes): graphics at LOAD time through a job to device slot 57 (base
     pipelines into the program's own table); at DRAW time the program takes a stored one or asks slot 55 for a
     variant. Compute: slot 67, asked first.
   - second road (containers): graphics at draw time through slot 86 only when no base is stored; compute slot 62
     with the same description when slot 67 gave nothing.
2. SAME SHADERS, TWO FORMS (FINDINGS 3743-3744, 2026-11-29): the notes' 16-byte fingerprints are the containers' own
   HASH: 939 of the first 1,024 container fingerprints are among the first 8,192 notes -> "the two roads carry the
   same shaders in two forms".
3. DIFFERENT CODE (FINDINGS 2586-2603, 2026-11-28 run 03:47): 735 programs inside slot 86 containers; slot 57 6,543,
   slot 67 1,656 different programs; none the same as inside slot 86. E.g. the bare vertex program fetches its own
   input through a table of vertex-buffer records, a container's does not (3724-3726). So: compiled differently.
   Slot 67 vs slot 62 code: NOT compared (the 03:47 hash compared 57/67 with 86 only).
4. WHERE THEY LIE (3145-3200): the bare pieces lie in the program's own prepared region (memory library, committed);
   the containers are put together on the spot, on the asking thread's stack - graphics after the first road was
   refused; compute BEFORE slot 67 is asked (fn 0x247fd30: fn 0x86f8e0 fills description + container into a stack
   scratch area, then 67, then 62 with the same description).
5. WITH THE FIRST ROAD ACCEPTED (switch WHIWHI_FIRST_WAY=1, run 03:52, 3705-3708): slot 57 kept 21,302, slot 67
   2,689, slot 55 asked 41,545 times; slot 86 only 11 times, slot 62 (program's compute) not at all; frames ~62-106 s
   (before ~14 s); all 4,459 draws use only TWO pipelines. Then (3770-3831) PC pipelines from the bare pieces for the
   shapes read: the two frame pipelines made and drawn on every pixel; most others kept unmade (run 05:43: 8 made of
   about 16,000), their draws held.
6. IN THE PORT TODAY: the switch is off (first_way::on, d3d12_xs.cpp 3063-3069, environment only), so slots 57 / 67 /
   55 are refused and the program goes the second road: 49,568 graphics pipelines made from containers, compute
   containers 'not covered yet'.
7. PLAN OF 11-28 (spirv_flow.md, FINDINGS 2911): containers unchanged to vkd3d-xbox, a third door in dxil-spirv-xbox
   reading the machine code. It covered only slots 62 / 86 (spirv_flow.md 28-29: "Slots 57/67 hand bare code +
   descriptions; how those should reach SPIR-V is a different question, not designed").

## My mistakes to correct
- I told her "the program falls back and hands over the same kind of code again, wrapped": same SHADERS, yes
  (fingerprints); same CODE, no (measured different for graphics; compute not compared).
- I offered to "measure whether the bare piece and the wrapped package of the same shader hold the same code": the
  record already answers it for graphics (3 and 2 above). Look it up first.
- Every fix so far chose ONE road: the switch (first road only) or the translator (second road only).

## Next slow step
- A flow of BOTH roads as one thing: which form the program hands when, what each needs to become a PC pipeline,
  where the weave sits, what is measured and what is not; for her to check before anything is built.
