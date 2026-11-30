# Check of FLOW-BOTH-ROADS.md (second reader, read only, 2026-11-30)

**VERDICT: GO WITH CHANGES.** Section A is mostly right, and the main inference in C ("a 'no' sends exactly that
pipeline to slot 86") now holds up when the program file is read. But B says some things more strongly than they were
measured. C leaves compute unclear. And four traps are missing from D: the shape of the object handed back, the
shader store, repeated refusals, and record kinds 0 and 5.
Marks: MEASURED (run or record), READ (read in the program file today, read only), CODE (weave), INFERENCE, OPEN.

## 1. Sections A and B against the record
1. B line 43 "none of 6,543 / 1,656 bare programs equals one of the 735": the hash only covered pieces whose walk
   reached an end (FINDINGS 2588-2590). 2,061 slot 57 pieces and 836 slot 67 pieces stopped earlier and were never
   compared (2602). The 735 are only the containers translated in run 03:47. Say "of those the walker could end".
2. B line 41 "the note carries the container's own fingerprint": what was measured is 939 equal 16-byte values out
   of 1,024, from lists cut at a power of two (FINDINGS 3744). "Same shader" is FINDINGS' own inference. Nobody
   looked at the 85 that did not match.
3. B line 45 "package only when no base is stored or 67 gave nothing" is incomplete (READ, item 3). Graphics also
   goes to slot 86 when slot 55 refuses a variant. Compute asks slot 67 only when its key is in the manager's compute
   table (fn 0x2480050); otherwise it goes straight to slot 62.
4. A line 24 "kind 1 = rasteriser, kind 2 = blend": these are only the kinds seen in run 05:58 (FINDINGS 3797). The
   program file builds FOUR kinds in fn 0x2479f40 (READ): kind 1 (from table 0x75a5070), kind 0 (table 0x75a58c0),
   kind 5 (only when a flag byte is 1) and kind 2 (eight target entries from table 0x75a7ed0). try_variant refuses
   every kind except 1 and 2 (d3d12_xs.cpp 8700-8702).
5. B line 48 "frames ~62-106 s (before ~14 s)": FINDINGS 3707 means about 44 s of frames, against about 14 s
   before. As written, it reads as if the start time moved.
6. A lines 19 and 22 cite FINDINGS 2604-2617 and 3696. Those entries themselves point to docs/exe-map pages (2617,
   3696), and the code's slot 55 signature says "old map; not re-read" (d3d12_xs.cpp 3538; FINDINGS 4580). Rule 13:
   the reading in item 3 re-reads all of these from the program file, and they match. That reading needs a
   measure/ script (for example next to measure/stops.py) before anyone relies on it.
7. Look it up first: part of D2 was already on record. FINDINGS 2520-2521 says "negative -> 0x2477a07", and 2101
   says 25,450 slot 57 calls per run, all refused.
8. A.1, A.2, A.6 and section B's fourth bullet (run 03:52) match FINDINGS 3151-3159, 3713-3736, 2596-2601,
   3193-3200, 3134 and 3705-3708.

## 2. The weave's code with the switch on (CODE)
1. Yes: if the description can be read, accept() always returns 0 (d3d12_xs.cpp 3456-3528). Slot 55 also returns 0
   whenever the base is one the weave kept, even when make_variant fails (3539-3589). Slot 67 never gets a PC
   pipeline: make_pc runs only for slot 57 (3507-3509).
2. What happens at a draw with such an object: SetPipelineState sets nothing on the PC list (4057-4072). Each draw
   is held "no PC pipeline: <reason>" (4162-4163), and each dispatch is held "compute is not carried yet"
   (4160-4161). They are counted (3902-3916), and the program is told nothing. So this is success for work not done
   (rule 4), as the flow says. Run 03:52 shows the cost: the program's compute at slot 62 was never asked.
3. Shape trap (missing from the flow): a kept object is wrap_object(nullptr, kPipeline, .., 2, {7}) (3189-3192).
   Its slots 3-6 and 8 answer E_NOTIMPL, and Wrap::pc is null, so to_pc gives null. A slot 86 pipeline forwards
   slots 3-8 to its PC object (5299). So even an honest "yes" hands back an object of a different shape than the
   other road does. ExCorvus, 11-29: "not make it have a different shape when it gets handed back".
4. A "yes" also rests on the weave's own choices: the primitive type taken to be triangles, one sample, and
   alpha-to-coverage off (7745-7746). That is OWN, not WHOLE, and has to be said in SEQUENCE beat 3. Even with a PC
   pipeline, a draw can still be held later: no vertex buffers, or a root signature laid out differently
   (4164-4174).
5. Rule 5 gap: the PC shaders of the first way are kept only in memory (g_pc_written, 7754, 8413-8501). They are not
   in the shader store (load_shader_store 6459). Under C, about 21,000 to 25,000 slot 57 asks would write shaders on
   the program's clock in every start.

## 3. D1 and D2 read in the program file (READ unless marked)
1. fn 0x24774c0 (the job). For each list entry it writes the job's root signature at entry+0x40 and asks slot 57
   (device global 0x8759d00, +0x1c8) with entry+0x40. So the description already lies in the manager's list. The
   result goes to fn 0x4e9b660. On a negative result: next entry (0x2477a07). No retry, nothing stored, no flag
   written. On success: under the manager's lock (+0x2c8) it adds a table node keyed by entry+0x18. The pointer is
   stored halved and doubled again in fn 0x2479f40, so the object's address must be even; the weave's objects are.
2. fn 0x4e9b660 calls the stop fn 0x2474500 only for 0x887A0005, 0x887A0006, 0x887A0007 and 0x887A0020. Every
   other failure passes through, including E_NOTIMPL (stub_thunk, d3d12_xs.cpp 1048). So the honest "no" must stay
   "not implemented" (or another code that is not device-lost). Note: docs/console-libs/xg-xs.md:45 still calls this
   function a "fatal result" check.
3. fn 0x2479f40 (D1):
   - No match in the table: returns 0.
   - Match, and node+0x20 equals the request: returns the stored base itself (AddRef). Slot 55 is not asked.
   - Match otherwise: builds the records and asks slot 55 (+0x1b8; stored, count, records, IID, out set to 0 first),
     then fn 0x4e9b660. Returns out, which is null after a refusal.
   fn 0x2479760: a null result (no base OR a refused variant) leads to fn 0x86f090 and slot 86 (global 0x75df000,
   +0x2b0). A result from either road is cached at state+0x38 with flag 0x80 at +0x1d. If slot 86 also fails,
   nothing is cached.
   **D1 answered: a refused variant goes to slot 86 for that one request.**
4. Compute (fn 0x247fd30, fn 0x2480050): slot 67 (+0x218) is asked only when the key is in the manager's compute
   table, with the description that lies in that table's node. A refusal gives 0, then slot 62 is asked with the
   stack description. If slot 62 fails, nothing is kept.
5. Global flag: none found. None of these functions writes a flag on a refusal. The manager pointer 0x75ddb90 is
   written only in fn 0x938790 (created on a message, not on a result) and cleared in fn 0x248b570.
   MEASURED: 25,450 refused slot 57 calls in one run (FINDINGS 2101) against 21,302 accepted (3705). The program
   does not stop asking after the first refusal.
6. OPEN:
   - whether fn 0x24771a0 schedules the job again for the same list;
   - whether callers of fn 0x2479760 ask again after a failure (each time would repeat slot 55, make_variant and
     slot 86);
   - the manager's own reader fn 0x248e070 (fn 0x248f400 on manager+0x550; its count sets byte 0x75e7c14): where the
     lists come from;
   - a mix of the two roads was never run.

## 4. Section C against the rules
1. Rule 4: C removes the always-"yes". Good, and it fixes the answer at its source. Then the road a pipeline takes
   is chosen by the program's own fallback (READ), not by the weave. But a mix still needs D5: one frame drawing the
   same shaders from two compilations.
2. Compute: C line 57 says "stays as today", but with the switch on, slot 67 is always "yes" today. C must say
   plainly that slot 67 answers "not implemented" (as with the switch off) until its own step. Otherwise slot 62 is
   never asked.
3. Slot 55 has to be honest too: a "no" when try_variant fails (kinds 0 and 5, raster or blend refused, PC refusal).
   It is safe (item 3.3).
4. Rule 11 is fine: the test runs on the program's own code. Rule 13: re-read sources (1.6). Rule 6: the mix changes
   timing. With the first way on, the late wave was never asked and the fault came later (FINDINGS 4145; SEQUENCE
   beat 5). Record what changes, and do not take it for progress.

## 5. Missing from D, and a slower order for E
- D1 and D2: move to "read" (item 3). Keep 3.6 open.
- D6: when the same pieces or records come back after a refusal, the weave should answer from a refusal it kept, as
  the shader store keeps refusals, instead of building again. Read 3.6 first.
- D7: the object's shape (2.3). D8: the store for the first way's PC shaders (2.5). D9: record kinds 0 and 5 (1.4).
- D10: what a mix changes in the sequence (beats 3 and 5, the watchdog). D3 also: slot 67 only for listed keys.
- E: (1) write item 3 into FINDINGS, with a measure/ script. (2) D3 and D4 counts, plus a count of the slot 55 kinds
  and refusals. (3) One measuring run with the switch only: 57 and 55 honest, 67 "not implemented". Count, per
  pipeline, which road it took. Let any failure stand. (4) D5 on the two frame pipelines. (5) Shape and store.
  (6) Only then the game test and her port start.
