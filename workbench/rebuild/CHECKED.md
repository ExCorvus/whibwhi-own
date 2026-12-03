# What the coordinator checked in the helpers' results (2026-11-28 evening)

Rule: a helper's verdict is a lead, not a fact. Checked against the named source before it goes into the flow.

## audit_6_sound.md (15 match, 4 own design, 0 missing, 3 map outdated)
- Checked: acp_chip.cpp lines 9-19 says "Not measured, the weave's choice" (ring take, empty ring, packet-exact
  loop, ended voice) and the chip decodes XMA2 through FFmpeg -> OWN DESIGN confirmed.
- Checked: acp_hal.cpp lines 1-12: APU heap below 4 GiB, identity map -> OWN DESIGN confirmed (stated choice).
- Map pages acp-xapu.md section 6/7 and chad.md answer tables are older than the weave (FINDINGS 2026-11-27):
  map needs updating there, not the weave.
- Open for the flow: is "decode in the chip with FFmpeg" the program's expectation (the Windows console's chip
  decodes) - the comment says the program copies decoded samples out itself, so decoding IS the chip's job; the
  own-design part is only HOW (FFmpeg, packet-exact). ExCorvus's earlier direction: "AcpHal answers chip calls
  exactly, xapu streams; FFmpeg/libopus built by scripts/; no chip emulation".

## audit_7_runtime_network_watchdog.md (18 match, 0 own design, 10 map outdated)
- Checked: boot_image.cpp lines 741-790: every watchdog access is a const volatile READ; no WriteProcessMemory,
  no store -> rule 6 holds.
- Helper counted 0 own design. Coordinator's note: the XUser object (xgameruntime.cpp namespace user) is the
  weave's own object, but every answer it gives is Windows' measured answer on an account with no Xbox user
  (0x89245106, FINDINGS 2026-11-28 "the user"), decided by ExCorvus (her account must never pass XUser to Windows).
  -> "own object, Windows' answer, ExCorvus's decision", not a free design.
- xgameruntime.md sections 0/4 older than the weave (seven pairs now go to Windows' runtime): map needs updating.

## audit_5_textures_storage.md (16 match, 5 own design, 6 missing, 11 map outdated, 1 unclear)
- Checked: xg_xs.cpp bits_per_pixel lines 63-92: public list ends at 99, then 118-120; NO entry for 115.
  measure/texture_formats.py line 27 measures the program's own table: 115 = 16 bits (public DXGI 115 is a
  16-bit format too). FINDINGS 2026-11-28 13:52 (line ~2685): the program asks 2560x1440 format 115 flags
  0xc00001, gets "no size", then its own breakpoint image+0x344196. -> MISSING confirmed: a gap in the weave's list,
  not a decision (the comment only leaves out 121-124 and 127).
- Map pages xg-xs.md (no layout code written) and xcrdapi-dstorage.md (stage 0 forwarding to dstorage.dll) are
  older than the weave: map needs updating.

## audit_4_shaders_pipelines.md (7 match, 3 own design, 7 missing, 7 map outdated)
- Agrees with the coordinator's own record (INDEX "Shaders and pipelines", FINDINGS 2026-11-28): slots 57/67
  finished code never answered (so 55 never reached); program's own compute at 62 refused; slot 86 answered through
  the weave's own DXBC form and its own root-signature changes (unbounded ranges, added sampler-heap parameter) =
  OWN DESIGN, stated in shader_pc.hpp 56-72 and d3d12_xs.cpp ~4746-4791. SHADER-PATH.md "slot 67 cache lookup"
  outdated. Not re-read line by line (it repeats what the coordinator measured himself today).

## audit_1_memory_loader.md (27 match, 2 own design, 0 missing, 2 map outdated, 5 unclear)
- Checked: xmem.cpp 920-925 XMemTransferMemory answers 1 (success), "nothing to move on a PC". Rule 4 says: do not
  return success for work that was not done. On a PC there is no second memory partition to move between, so
  whether this is "work not done" or "no work exists" is a question for ExCorvus. Called 0 times in run 20:21
  (calls.tsv) -> not active. FINDINGS line 122/518 record it as a known choice.
- loader.cpp nop_loader_stubs = AGENTS rule 4's one stated exception (ExCorvus's) -> keep.
- MAP.md section 6 "one flat backing to the GPU" is not how memory reaches the GPU today (per heap/resource;
  hosting.cpp used only by tests) -> map outdated or weave not following the map: to decide in the flow.

## audit_2_device_descriptors.md (51 match, 3 own design, 6 missing, 8 map outdated, 2 unclear)
- Checked against run 20:21 run.err: device slots 71 and 148 are NOT called by the program (only device 57 and 67
  appear as "not implemented"; plus slot 62 program compute). So "missing" 71/148 are described in the map but
  not asked in runs so far.
- Unanswered in run 20:21 (all "not implemented"): device 57, 67; command list 44, 47, 48, 70, 71, 72, 74, 75,
  126, 131, 132, 142, 146; queue +0x30 (6x); texture object +0x50; XUser +0x108; slot 62 program compute.
- DESCRIPTORS.md E.5 (no way to keep two heap copies in step) outdated by FINDINGS 18:03-18:36.

## audit_3_lists_queues.md (19 match, 2 own design, 4 missing, 4 map outdated, 3 unclear)
- Checked the barrier point: the MAP DISAGREES WITH ITSELF. COMMAND-LIST-ORDER.md line 134: block built as
  {type 2, flags 0, pResource}, 24 bytes zeroed at rbp-0x68, "console record is 24 bytes; PC is 32; any wrapper must
  translate". COMMAND-LIST.md line 131: "16-byte block written with type 2 (transition)". Public D3D12 type 2 =
  UAV. COMMAND-LIST-ORDER.md line 331 itself asks a run to log a transition barrier's bytes: never done.
  Weave d3d12_xs.cpp 1220-1240 w_list_barrier reads the array as PC D3D12_RESOURCE_BARRIER (32-byte stride).
  For count 1 and a UAV barrier this reads only type/flags/pResource (first 16 bytes) = harmless; for transitions
  or count > 1 the stride and fields are NOT MEASURED. -> UNCLEAR, needs a measurement (log count + raw bytes of
  the first barriers of each type, as the map asks). Do not "fix" before measuring.
- Unanswered list slots 131/132/146 and queue frame-step 23/24 (map) confirmed as "not implemented" in run 20:21
  for 131/132/146 (queue 23/24 not seen in the run log grep; to check).
