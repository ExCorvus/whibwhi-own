# Check of FLOW-UNCHANGED-SHADERS.md (second reader, read only, 2026-11-30)

**VERDICT: GO WITH CHANGES.** Section B can be built, but only with four changes to the code that the plan does not
name yet (items 1.2-1.5). Rule 4 must have ExCorvus's sentence before anything is built (item 3.1). The ledger must not
count the handed-back objects or their dispatches as carried out (item 4.1). A.4 is wrong in one point: the program
does read inside a pipeline object (item 2.3). Section E has a fact that counts against a partial group (item 5).
Marks: MEASURED (run or record), READ (read in the program file today, read only, with measure/pe_image.py), CODE
(weave/d3d12_xs.cpp), INFERENCE, OPEN.

## 1. The weave's code: is B possible, and where would the change go
1. Place: d3d12_xs.cpp, w_device_slot62, the branch for console containers (6056-6096). Today it returns 0x80004001
   at 6094-6095. The measuring-only notes (log_console_shader_parts 6059, note_compute_ray_census 6060, which runs
   only in a measuring run, 6710) and the want line can stay. flow::done (6094) must record the new answer. The
   three test hand-overs to vkd3d (6079-6093) are a separate measurement. Say whether they stay.
2. The object CANNOT be `wrap_kind(nullptr, kPipeline)` (5299: forward_last 8). forward_thunk calls
   `self->pc`'s vtable (1037), so slots 3-6 and 8 would read through a null pointer and crash. A made pipeline
   forwards slots 3-6 and 8 to vkd3d's object (CODE). With nothing behind the object, the only shape possible is the
   one first_way::object_for already uses (3189-3192: forward_last 2, slot 7 = w_get_device). Slots 3-6 and 8 then
   answer E_NOTIMPL and log "method slot N" (stub_thunk 1042-1048, log_slot 716-717). Two differences from a made
   pipeline remain:
   - QueryInterface (w_qi 1330-1338): with pc == null, every identifier is refused, even IUnknown and
     ID3D12PipelineState. A made pipeline answers through vkd3d.
   - Reference counting, GetDevice and kind_id (kPipeline) are the same.
   MEASURED (run 03:52, FINDINGS 3705): 2,689 + 21,302 such objects existed, and no "pipeline state ...: method slot"
   line was written. That is evidence for objects of this shape only, because forwarded calls on made pipelines are
   never logged. So "no method was ever called on a made pipeline" (A.4) is not measured.
3. List slot 25 (w_list_set_pipeline 4050-4095): first_way::is_kept is false with the switch off (3591-3594), so such
   an object goes down the kPipeline branch. That branch calls `SetPipelineState(to_pc(state))`, which is
   SetPipelineState(nullptr) on vkd3d's list (4089, to_pc 1020 gives a wrapper's pc, which is null), and then sets
   pipeline_set = true (4090). Every later dispatch would then go to the PC list with no pipeline or with an old one.
   The new branch must come BEFORE line 4074. It must set nothing on the PC list, clear pipeline_set and pipeline_pc,
   and set a list flag of its own (in Wrap 915-931).
4. pipeline_ready (4153-4229) must check that flag for EVERY caller, not only for "a dispatch". The callers are
   w_list_draw<12/13/14> (4660; slot 14 is Dispatch, "a dispatch") and w_list_execute_indirect (4941, "an indirect
   execution").
   READ: fn 0x248cd20 runs the program's compute setter fn 0x248c6b0 and then calls list +0x1e8 (slot 61,
   ExecuteIndirect) at 0x248cdef. Its signature comes from 0x75e75e8 and its count is 1. So the program's compute
   work also arrives as indirect executions. If that signature is a PC one, pipeline_ready is the only thing that
   holds it (a console signature is held earlier, at 4923-4929).
5. List slot 139 (5020-5033) must clear the new flag, like kept_pipeline. w_release (1363-1392): with kPipeline and
   pc == null it already calls first_way::forget and forget_console_signature, and both are harmless for an object
   they do not know. The store of copies needs its own "forget" there. Nothing else uses to_pc(pipeline): rectangles
   (4678-4689) is graphics only and uses pipeline_pc, the ray census reads bytes, windows_check runs only on the made
   path (6117), and the compute root signature (list slot 33) is set by the program on its own (READ, 0x248c74a).

## 2. What the program does with the answer (READ, fn 0x247fd30 / 0xf9f650 / 0x248c6b0)
1. Slot 62 is `call [r10+0x1f0]` at 0x247fe66. The out argument is the program's own compute object +0x120
   (lea rax,[rsi+0x120] at 0x247fe40), so the object is kept there and nowhere else. On a negative result
   (0x247fe72) the program calls fn 0x108660, which is Release through the vtable +0x10, on its root signature at
   +0x118. It does not clear that pointer, and the function returns 0. Either way fn 0x2a1fb0 then frees the
   program's own source buffers (+8, +0x10). So the container exists only for the length of the call, and the plan
   is right to copy it.
   With an object handed back, the program keeps its reference on the root signature (root signatures come from a
   cache, fn 0xfa09f0 at 0x75e7760; INFERENCE).
2. Does the program ask again? fn 0xf9f650 sets +0x120 to 0 (0xf9f69d) and asks once, through the job fn 0x247fd00 or
   directly (0xf9fb81). The job ignores the result. There is no retry in these functions (READ). The record agrees:
   no repeated request up to the 32,768th (FINDINGS 2437-2438), and slot 67 and slot 62 were asked 2,689 times each
   (2101). "2,041 different" was counted at the 2,048th request (2869). So "2,689 asks for 2,041 shaders" compares
   two different cut points. It is not evidence of asking again. Whether fn 0xf9f650 runs twice for the same object
   (its caller is fn 0x247cfb0): OPEN.
3. The program's compute setter, fn 0x248c6b0 (callers 0x94360, 0x13e340, 0x248cd20): P = [obj+0x120] (0x248c6e9) is
   compared with the context's cache [ctx+0x31cc8]. If it differs, the program reads 32 bytes INSIDE the pipeline
   object, P+0x10 and P+0x20 (vmovaps, which needs P 16-byte aligned), writes them into the list at +0x544/+0x554,
   and calls list slot 25 (+0xc8). There is NO null check.
   - With P == null and the cache null, nothing is set, and the dispatch is still recorded. This explains today's
     "no pipeline state set - NOT DRAWN" lines.
   - So A.4 "a handle only" is wrong. For every Wrap those bytes are image_area zeros (Wrap 881-883). Made pipelines
     hand the program the same zeros, so the shape is the same. But what the Windows console's object carries there
     is not known (INFERENCE: the chip's state for the program). It is OWN, never WHOLE.
   - The Wrap comment (866-871) still credits the +0x544/+0x554 writes to the deleted map. This reading needs a
     measure/ script (next to stops.py 103-105).

## 3. Rules
1. Rule 4 says: "do not return success from a library function for work that was not done". A success from slot 62
   for a pipeline that was not made is exactly that. The plan leaves the rule sentence to her (D). By AGENTS.md
   ("ExCorvus decides ... rule exceptions"; nothing unwritten is a rule), her sentence in rule 4 has to come first,
   in its own commit, with her words quoted.
2. Rules 10 and 11: "little files with 'go ahead'" was never measured. No census of what the compute programs do
   exists in FINDINGS. Write it as her reading (INFERENCE), not as a finding. Rule 11 is met: the test runs on the
   program's own containers.
3. Rule 6: if a shader is something the program waits on, its watchdog may stop it. That has to be written down and
   left standing (the plan says so in F). Rule 5: not touched. The copies are in memory only, and nothing goes to the
   store or to disk.
4. What has to be written down so that nothing looks done: in FINDINGS, SEQUENCE beat 3 (lines 169-172) and the beat 4
   note (210-211), say "the object is handed back, nothing stands behind it, every dispatch is held, nothing is run".
   Mark it OWN by her decision, never WHOLE. The 32 bytes the program reads are zeros (OWN).

## 4. Risks the plan does not name
1. The game test's ledger (scripts/game_test.ps1 157-173) counts a want line as a gap only if it contains one of
   'not made|not provided|not implemented|held|not passed on|not one|refused'. If the slot 62 want says "handed back
   unchanged" and the dispatch says "nothing run", the test reports both as **attached** and calls it "better in the
   whole". Both texts must carry a gap word (e.g. "not made: handed back unchanged", "held: nothing run").
   No game test check fails on "NOT DRAWN" or "not covered yet". The slot 62 "answered not implemented" line drops out
   of not-provided.txt (a note only, 262). No sample test in weave/tests touches slot 62 (searched).
2. Threads: slot 62 is asked from the job workers, by up to 8 of 14 threads at once (FINDINGS 2439, 3220-3221). The
   copy store needs a lock.
3. Memory: the containers' sizes are not recorded. Examples are 1,264 and 1,376 bytes (1486, 1622), and each fits in a
   0x32000-byte scratch area, so at most about 540 MB in theory; a few MB is more likely (INFERENCE). Keep one copy
   per fingerprint, as first_way already does (3150-3161), and free it on release.
4. Behaviour change: the program now takes its "pass present" branches. One reading (FINDINGS 4350-4352) says it
   skips a copy job when its compute pass is missing. With an object handed back it records that job, and nothing
   runs. More dispatches and indirect executions will be held than today.
5. Precedent: run 03:52 (switch on) already handed objects for all 2,689 compute pipelines (through slot 67) and held
   their dispatches. The program went on, with frames from 62 to 106 s and the same stops. Graphics changed in the
   same run, so this is not separable, but it should be cited in A/F.

## 5. Section E: the honest options (not decided)
- (a) All of the program's own compute containers (2,689 asks per start). There is no mix of null and non-null.
  Fact: none was ever made or run, and 55 hold the GPU's ray test (FINDINGS 2904-2905).
- (b) All except the 55 with the ray test. That leaves a mix. READ: fn 0x248c6b0 has no null check, so a null P after a
  non-null one on the same context reads address 0x10 (a fault; INFERENCE, since the cache reset was not read:
  [ctx+0x31cc8] is written only at 0x248c6f9, and 0x3aa5b00 takes its address). The same holds for (c) and (d).
- (c) Only the 69 unread. The record says only that they reach a second end and run out of words (2905-2906); nothing
  says what they do.
- (d) A group chosen by a property measured first (a measuring-only census: length, whether the program writes memory,
  whether it ends at once). None exists today. It would turn "go ahead" from a reading into a measurement.
- Graphics (slot 86) and slot 67 stay as they are: agreed with FLOW-BOTH-ROADS C.
