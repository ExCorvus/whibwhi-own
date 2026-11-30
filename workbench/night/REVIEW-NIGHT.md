VERDICT: no crash or deadlock found in code that runs in a plain run. Two of the night's changes give a different answer than before, and the boot tool cannot show it (findings 1-2). Two record lines are out of date (finding 5), and one plan rule says "measured" where only some cases were measured (finding 6).

Read-only review, 2026-11-30 morning. Marks: MEASURED = seen in a log or file, CODE = read in the source, INFERENCE = my reading.
Paths: d3d = E:\whiwhi\weave\d3d12_xs.cpp at HEAD 2ace1f3; fork = E:\vkd3d-fork (HEAD 2f0934f2). Logs: plain = game-tests\run-20261130-072000,
meas = run-20261130-072024, port = WORK\port_test\port-20261130-035931 (built from commit b5a82e8, so only steps 1-2 are in it).
Process note: by mistake I wrote one scratch file (night\_review_d3d.diff, a copy of the git diff). I deleted it again. Nothing else was written.

## A. Things that can make the port worse than before

1. **Some views by address are now left unwritten. Before, they were empty but valid.** (CODE + MEASURED, INFERENCE for the GPU)
   - Where: d3d 11746-11753 and 11703. When a texture was placed at the address and the view does not fit it, `answer`
     returns false. Device slot 70 (d3d 11954) then writes nothing into the program's descriptor place.
   - Before step 3, the same view went to own_rows, which made a PC texture (all zero) and wrote a valid descriptor.
   - Measured: in meas there are 6 such views ("not answered, 6 time(s): ... format 67 on a texture drawn into as a
     target ... of format 42").
   - Why it matters: a shader that reads that place now reads whatever was there before. That could be an old
     descriptor of a released resource. INFERENCE: on a GPU that can be a page fault or a lost device. So far it was
     only a black read.
   - Only the measuring run got past view 256. A port start that runs for minutes will meet these views more often.
     The game test cannot show the effect, because the program's compute shaders are not made.

2. **The format rule in placed_view_fits is wrong for textures in rows.** (CODE)
   - Where: d3d 11651-11653 ("read in any plain format of its size") is applied to every placed texture that is not
     drawn into. That includes the textures in rows (noted at d3d 10251).
   - The fork makes a texture in rows with `image_info.flags = 0` and no MUTABLE_FORMAT
     (fork libs/vkd3d/resource.c 4447-4463).
   - So a view in another format of the same size would be an invalid Vulkan image view on a linear image. INFERENCE:
     the result is undefined, a driver fault is possible.
   - The rule holds only for committed textures (resource.c 787-838). FINDINGS 04:38 and SEQUENCE.md:199 state it for
     both kinds. CHECK-3 missed this.
   - No such view was seen yet: every view of an in-rows texture so far had the same format (MEASURED, meas).
     The video textures exist only in the port.

3. **Slot 133 at an address in the view for the graphics side only now returns E_INVALIDARG to the program.** (CODE, not measured)
   - Where: d3d 9750-9753 (span_heap kRefused) and 10393-10397.
   - Before, the call succeeded, with memory of vkd3d's own behind it.
   - Now, when the record names only some pages, or pages not in a row, CreatePlacedResourceX fails. The console never
     fails that call. INFERENCE: the program may take a path it never takes on the console, or fall.
   - The log line then says "could not be opened as a heap", which is not what happened (wording).
   - The same refusal reaches list slot 48 (vertex buffers, d3d 4757) and slot 17. No run has shown any of them there
     (CHECK-10 point 11, MEASURED).

4. **A new PC buffer is made for every constant view in that view, and kept forever.** (CODE, not measured)
   - Where: slot 17 now goes through pc_address_of -> span_heap kOnPool -> view_buffer (d3d 9843-9846, 10465-10520).
   - One placed buffer is made per (pool address, rounded size). g_view_buffers is never emptied, and it is searched
     one by one on every slot 70 / 48 / 17 call.
   - The program makes about three constant views a frame (FINDINGS 2026-11-29). If they ever lie in that view,
     memory grows and the search gets slower every frame for as long as the port runs.
   - Before, the same view was refused with words.
   - The same growth already existed for addresses directly in the pool. It is new for addresses in the view.

## B. Record (FINDINGS / SEQUENCE) not supported, or out of date

5. **Two lines still say the port made no pipelines.** (MEASURED)
   - FINDINGS.md:63 (Current state, Shaders): "about 49,500 pipelines made in the boot tool's runs, none in the port
     starts so far". The same block (lines 29-31) and the 03:59 entry (4645) say the port made "49568".
   - docs/SEQUENCE.md:163 says "not yet seen in a port start". The 03:59 port start saw it.
6. **"WHOLE ... read in any plain format of its size, as the PC library makes it"** (SEQUENCE.md:199; FINDINGS 4664-4670)
   is CODE-true only for committed textures. See finding 2.
7. **FINDINGS 07:20 and SEQUENCE.md:255 "since the game test of 07:20 both lie on the pool's own pages".**
   - Seen only in the measuring run, and only after the fault at image+0x161b994 (fault at meas line 5107, the
     "[page record]" lines at 10215-10216). The plain run has no "[page record]" line (MEASURED).
   - "14348 and the next" is taken from the code's in-a-row check, not printed (INFERENCE, acceptable, but say so).
8. **night\MORNING.md (not committed) overstates.**
   - "Four fixes, each tested in the game test (both starts ...)": fix 2 (the 256 x 1 texture) is not reached by the
     boot tool (FINDINGS 4630-4631). Fix 4 was reached only in the measuring run.
   - "copied into your port" is true. C:\whiwhi-alpha\game\d3d12_xs.dll (07:19:39) and d3d12core.dll (06:08:04) match
     the build. That also means her next start runs steps 3 and 5-10, which have never run in a port. Step 8 was
     planned, not built (FLOW-8, MORNING question 2).
9. **d3d 10433, the slot 70 comment, changed from "docs/exe-map/DESCRIPTORS.md B" to "Measured in the image (FINDINGS
   2026-11-26)".** That FINDINGS entry (1154) itself takes the call shape from DESCRIPTORS.md B. The shape is old-map
   knowledge now labelled "measured" (CODE, rule 13 wording).

## C. Measuring in plain runs and the port (the rule: measuring is a run of its own)

10. **The fork's pieces dump runs in every run.**
    - vkd3d_xbox_log_host_memory_pieces (fork memory.c 1237-1303; called at 1328, 2582, 2656) runs on every refused
      take-over: up to 4,096 VirtualQuery calls, on the program's thread and its clock.
    - FINDINGS 06:17 calls it "A measurement only". It is not gated: ERR, plain runs and the port.
    - The per-memory-type ERR (memory.c 1114-1120) is also unbounded, and it is printed even when a later memory type
      succeeds (so it says "refused" for memory that was taken over).
    - The weave's memory_at (d3d 10131, called on a refused texture in rows) is likewise a measurement in the plain path.
      It is bounded (told<4 || first per format), but it calls into xmem.dll's region list.
    - MORNING asks her permission for step 8's watcher with exactly this rule, but steps 6-7 put measurements into the
      port without asking (CODE).
11. **record_road counting runs in plain runs.** apply_page_mappings (d3d 12700-12720) now takes g_under_lock once per
    changed page while holding g_view_pages_lock exclusively. g_under (12568) never shrinks. It is counting only, but it
    sits in the streaming path of every run (CODE; the cost is INFERENCE).

## D. Smaller code points

12. **Hot-path cost.**
    - record_road::place runs before the cache check in view_buffer (d3d 10468-10482). So every IASetVertexBuffers
      (list slot 48, per draw) and every slot 70 buffer view now takes g_view_pages_lock shared and walks every 64 KiB
      page of the range.
    - This holds up against streaming's exclusive lock (INFERENCE: stalls, no deadlock).
    - There is no upper bound on pages (d3d 12530-12531): a wrapped address+bytes would loop a very long time under
      the lock. Slot 17 (rounded ≤ 0xffffff00) and slot 48 (UINT size) are bounded; slot 70 and slot 133 widths are
      64-bit (CODE).
13. **A placed texture the program fills with its processor is now never filled on the PC.**
    - Examples: 128 x 72 with seven levels, format 41, flags 0; 1D 128 x 1, format 61 (meas views 470/473).
    - Those views now name a committed PC texture that nothing fills. Before, own_rows copied the program's bytes at the
      moment of the view.
    - Up to 256 views, the 8 now named were all-zero before as well (035333 vs 072024 "so far" lines: 46 non-zero
      either way, MEASURED). Beyond 256 there is no earlier run to compare with. So there is no measured loss yet, but
      the copy path is gone for every placed address (INFERENCE).
14. **Lock order checked, no cycle found** (CODE):
    - placed_textures::g_lock is a leaf. It is taken under file_textures g_lock in `at`, and alone in note/forget.
    - record_road takes g_view_pages_lock, then g_under_lock, in both place and apply_page_mappings.
    - place reads g_view_pages directly, not through whiwhi_d3d12_view_page, so there is no double shared SRW.
    - span_heap and view_buffer are never entered with g_spans_lock or g_view_pages_lock held.
    - note_new_part is measuring-only and holds no lock.
15. **Lifetimes checked, all right** (CODE):
    - w_release (d3d 1359-1388) runs forget before the PC Release and before `delete`.
    - `at` AddRefs under the lock, and answer releases each reference (11749-11751). Balanced.
    - A concurrent release between fetch_sub and forget is safe, because the Wrap is deleted only after forget.
16. **program_image works in both ways of starting** (MEASURED). Plain/meas: "0x140000000 ... the file Windows knows
    there: none". Port 03:59: "game_scarlett_master.exe", 49,568 made. Nothing else calls D3D12XboxCreateDevice
    (grep; only the unit test). g_base is set before g_end, so for a moment holds() answers false, which is harmless.
17. **row_texture_pixel_bytes now uses xg_xs.cpp's table** (65-94). Planar and video formats give 0 there, so they
    stay out (CODE).
    - New in rows: 16-byte, 8-byte, 85/86 and 115. The fork asks the row pitch, but not whether the driver supports
      LINEAR + SAMPLED for that format (resource.c 4447-4465, no format-properties query). INFERENCE: small risk on
      exotic formats.
18. **span_asker and note_new_part are gated by measuring()** (d3d 121, 9780). Nothing of them runs in a plain run (CODE).

## E. Rules

19. **Clean** (MEASURED, grep):
    - No account name, user path or personal name in the night's diff (E:\whiwhi bd0b268..HEAD), in its commit
      messages, or in the fork diff and commits.
    - The author on every commit is "whiwhi". No game bytes seen: addresses and prose only.
20. **The old map's facts are still kept in code comments, labelled "old map; not re-read"** (d3d 33, 734, 1663 and
    others). That is honest, but by rule 13 they are no answers until a measure/ script repeats them.
