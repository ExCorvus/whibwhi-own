# Audit 6 — SOUND (AcpHal, xapu, chad)

MATCH: 15 | OWN DESIGN: 4 | MISSING: 0 | MAP OUTDATED: 3 | UNCLEAR: 0
1. The whole audio side is now answered for real (sound chip through FFmpeg XMA2, stream channel through libopus, chad round trip). The §6 answer tables and §7 "cannot be answered" claims in both map pages are stale; FINDINGS 2026-11-27 (14:46 / 17:41 / 19:15) supersede them.
2. The APU "address translation" is an identity map over a heap forced below 4 GiB — a stated weave choice, recorded in FINDINGS 2026-11-27 "APU side" (line 328) and 2026-11-28 INDEX, not described by the map.
3. chad's answer page is a TEST placeholder (input returned unchanged); no sound has played yet, so the libopus/chad answers are not tested on the program's own packets (FINDINGS 19:15, 17:41). All 9+5+5 exports are answered — no MISSING.

---

## A. AcpHal / xapu map page: docs/console-libs/acp-xapu.md

**E1. AcpHalAllocateShapeContexts (map §1, lines 39-61)**
- Map says: config struct at 0x9ae98d0, count 350 (0x15e) at +0x10; on success +0x38 receives a 350x64 array the image memsets to 0; negative -> audio setup fails.
- Weave does: acp_hal.cpp `AcpHalAllocateShapeContexts` (76-100) reads count at +0x10, VirtualAllocs count*64 zeroed bytes, writes +0x38, calls `set_records`, returns 0.
- Verdict: MATCH. (Map §6 table line 269 still says E_NOTIMPL, but the §6 correction at 262-265 already supersedes it.)

**E2. ApuCreateHeap (map §2.1, lines 65-70)**
- Map says: called with heap size 455 MiB or 267 MiB and a second size 0x226e00 (meaning unknown); negative -> int3.
- Weave does: acp_hal.cpp `ApuCreateHeap` (121-142) rounds the size up to 1 MiB and probes downward from 0xFF000000 for a free sub-4-GiB region; returns 0, or negative when none fits.
- Verdict: MATCH for the contract (real heap, negative on failure). The 1 MiB rounding and sub-4-GiB probing are weave choices, not in the map; the second argument is only logged.

**E3. ApuAlloc (map §2.2, lines 72-92)**
- Map says: wrapper calls `ApuAlloc(out, 0, bytes, 0x800, kind)`; site A 0x222e00/kind 2, site B 0 bytes/kind 1; result unchecked; relies on 0x800-granularity rounding.
- Weave does: acp_hal.cpp `ApuAlloc` (144-167) bump-allocates, rounds to the requested alignment, honours a nonzero offset, returns 0; negative on no heap/exhaustion.
- Verdict: MATCH. (Rounds to 0x800 as asked rather than the map's inferred granularity; enough for the carved 0x222f80.)

**E4. ApuFree (map §2.3, lines 99-103)**
- Map says: `void ApuFree(void*)` through thunk 0x43aea10, twice per block on teardown; result ignored.
- Weave does: acp_hal.cpp `ApuFree` (169-173) logs and returns; no memory is reused.
- Verdict: MATCH. The "bump allocator does not reuse" comment (170) is a stated weave choice; nothing in the map constrains the body.

**E5. AcpHalCreate and the device object (map §3.1, lines 105-140; §6 lines 267-282; §7 line 296)**
- Map says: creates an object whose vtable the image calls only at [0], [8], [0x10], [0x28]; map §6/§7 say the device "cannot be answered on a PC at all" -> E_NOTIMPL.
- Weave does: acp_hal.cpp `AcpHalCreate` (102-107) -> acp_chip.cpp `create_chip` (462-489) hands out a Chip with a 16-slot table; real methods at [0]=`chip_start`, [8]=`chip_stop_8`, [0x10]=`chip_door`, [0x28]=`chip_stop_28`; others `chip_not_covered`.
- Verdict: MAP OUTDATED — map §3/§6/§7 say E_NOTIMPL/unanswerable; FINDINGS 2026-11-27 14:46 "the sound chip answers" wins. Note: acp_hal.h line 37 claims slots 0x00..0x38 "are all used", contradicting the map's four slots; the code implements the four.

**E6. chip method 0 ("start", map §3.1 table line 114)**
- Map says: slot [0] called with edx=0x1000, r8d=0x1000; a negative answer fails audio startup.
- Weave does: acp_chip.cpp `chip_start` (341-356) returns 0 and starts a decoder thread; without FFmpeg returns NOT_PROVIDED.
- Verdict: OWN DESIGN for the decoder thread (acp_chip.cpp comment 16-19: "the weave's choice"); the answer value itself matches the map.

**E7. chip door opcode 2 (setup) (map §3.1 table line 115)**
- Map says: opcode 2, magic 0xf0f0f0f0, r9d=-1, stack {0xc0}, 0; eax>=0 is success.
- Weave does: acp_chip.cpp `chip_door` case 2 (386-390) logs value/block[0] and returns 0 without reading the magic.
- Verdict: MATCH. (Map §7 says 0xc0's meaning is unreadable; the weave does not claim one.)

**E8. chip door opcodes 5 / 7 / 0x12 (map §3.1 table lines 116-120; §7 line 296)**
- Map says: opcodes 5 (magic 0xf6f6f6f6, block {voice}), 7 (r8d=voice+1), 0x12 (magic 0xf1f1f1f1, block {voice, bytes>>8}); map §3.1/§7 say the opcodes "cannot be given meanings from our side".
- Weave does: acp_chip.cpp `chip_door` cases 5/7/0x12 (392-428): start/stop a voice, and move "taken out up to" by the block's second word; voice = value-1 for opcode 7, block[0] for 5 and 0x12.
- Verdict: MAP OUTDATED — FINDINGS 2026-11-27 "the remaining commands", "the sound chip's two ring positions", "the voice start hands the sound chip" read these meanings; the map's "unknown" is superseded. Argument layout matches.

**E9. XMA2 decoding inside the chip (map §3/§7: no counterpart)**
- Map says: the device is console hardware; what it computes on a page/ring is not read (§7 item 1, 4).
- Weave does: acp_chip.cpp `load_ffmpeg` (121-150), `Voice` (152-167), `open_voice` (180-232), `decode_more` (235-282), `fill_ring` (285-314), `chip_thread` (316-329) decode XMA2 packets into the voice ring with FFmpeg, moving "decoded up to".
- Verdict: OWN DESIGN — explicit comment at acp_chip.cpp 16-19 ("Not measured, the weave's choice"); the packet-aligned loop/start and ring refill are stated choices.

**E10. AcpHalReleaseShapeContexts (map §3.2, lines 141-146)**
- Map says: called with whatever rcx holds (no argument intended); result ignored.
- Weave does: acp_hal.cpp `AcpHalReleaseShapeContexts` (109-119) ignores config, VirtualFrees the array, returns 0.
- Verdict: MATCH (result ignored). The §6 table row at line 271 still says E_NOTIMPL — stale, but harmless to the image.

**E11. ApuIsVirtualAddressValid (map §4.1, lines 156-173)**
- Map says: byte answer tested with `test al,al`; image asks about 0x40, 0x80 and 0x800 byte buffers; invalid leaves the descriptor field unset (advisory).
- Weave does: acp_hal.cpp `ApuIsVirtualAddressValid` (175-184) returns 1 when VirtualQuery shows the start address MEM_COMMIT, else 0.
- Verdict: MATCH for the answer shape; the weave ignores the `bytes` argument (only the start page is checked) — a stated simplification, safe because the heap is one committed region.

**E12. ApuMapVirtualAddress / ApuMapApuAddress (map §4.1, lines 169-179)**
- Map says: CPU->APU is a 32-bit value stored with `mov dword ptr`; APU->CPU is a 64-bit pointer tested for null; two functions are advisories, not a gate.
- Weave does: acp_hal.cpp `ApuMapVirtualAddress` (194-206) returns the low 32 bits (0 above 4 GiB); `ApuMapApuAddress` (186-192) returns the 32-bit value as a 64-bit pointer (null only for 0).
- Verdict: OWN DESIGN — identity map is a stated choice (comments 9-11 and 187; FINDINGS 2026-11-27 "APU side" line 328), not the hardware translation the map describes.

**E13. XApuConnect (map §5.1, lines 194-202)**
- Map says: `XApuConnect(&0x9ae9890, &0x9ae98a8, &0x9ae8960)`; third argument receives the client handle; boot's third "cannot fail" step.
- Weave does: xapu.cpp `XApuConnect` (242-260) requires a client slot, writes `&g_client` to `*client`, returns 0.
- Verdict: MATCH. (Map §6 line 278 says E_NOTIMPL — stale; FINDINGS 2026-11-27 17:41 records the connect succeeding.)

**E14. XApuEnqueueCommand opcodes and result events (map §5.2-5.3, lines 204-248)**
- Map says: `(client, &command, 0)`; opcodes 1=open, 2=close, 3=buffer submit, 5=reset; result never read; results drive the state machine (types 1, 2, 3, 5).
- Weave does: xapu.cpp constants kOpen=1/kClose=2/kSubmit=3/kReset=5 (140-144) and `XApuEnqueueCommand` (275-336) push result events {type, id, payload}; unknown opcode -> E_NOTIMPL.
- Verdict: MATCH — the opcode-to-result mapping follows the map's state machine (FINDINGS 17:xx readings).

**E15. libopus decoding of a submitted packet (map §5.2, lines 218-227; no decode described)**
- Map says: opcode 3 copies packet bytes into the payload area and hands the output area back; what the channel computes is not read.
- Weave does: xapu.cpp `submit` (168-236) checks the packet with `opus_packet_get_nb_samples` and decodes with `opus_decode_float` only when it matches the samples asked; payload = bytes written (0 when refused).
- Verdict: OWN DESIGN — stated choice (xapu.cpp 17-23); FINDINGS 17:41 logs "results answered at once, 48 kHz, floats interleaved (the weave's choices)".

**E16. XApuGetResultCount / XApuDequeueResult (map §5.3, lines 229-248)**
- Map says: count must be 0 when empty (negative would loop two billion times); dequeue writes +0 type, +4 id, +0x34 dword; negative skips.
- Weave does: xapu.cpp `XApuGetResultCount` (338-346) returns `results.size()`; `XApuDequeueResult` (348-365) writes those three fields, returns WHIWHI_XAPU_NO_RESULT (negative) when empty.
- Verdict: MATCH.

**E17. XApuDisconnect (map §5.4, lines 250-253)**
- Map says: `void XApuDisconnect(void* client)`; result ignored.
- Weave does: xapu.cpp `XApuDisconnect` (262-273) drops decoders, clears streams/results, returns 0.
- Verdict: MATCH.

**E18. Map §6 answer table (lines 255-292) as a whole**
- Map says: table lists E_NOTIMPL/0 for all 14 exports; correction at 262-265 admits it is "older than the weave" for the APU memory functions only.
- Weave does: all 14 AcpHal/xapu exports now answer (E1-E17), including AcpHalCreate and the XApu* calls the table still marks E_NOTIMPL.
- Verdict: MAP OUTDATED — FINDINGS 2026-11-27 entries 14:46, 17:41 supersede the table beyond the map's own partial correction.

---

## B. chad map page: docs/console-libs/chad.md

**E19. XDspActivate (map §2, lines 46-72; correction lines 9-18)**
- Map says: live through fn 0x11d4720; args (channel, 0x1c-byte description, where status block goes = stream+0x68, where handle goes = stream+0x70); 0 = success; map's "proposed PC behaviour" was to keep refusing.
- Weave does: chad.cpp `XDspActivate` (111-131) validates the connection magic, allocates a Stream, writes `*status` and `*stream`, returns 0.
- Verdict: MATCH to the corrected map argument shape; the map's "keep answering 0/failure" proposal is stale — FINDINGS 19:15 records the channel and streams being answered.

**E20. XDspDeactivate (map §3, lines 74-98)**
- Map says: called with the stream handle at +0x70 (non-null, +0x60 not negative); result ignored; proposal: retire the stream and wake a worker.
- Weave does: chad.cpp `XDspDeactivate` (148-159) validates the magic, logs, returns 0. Comment 156-157: the stream object is deliberately kept.
- Verdict: MATCH on the measured contract (result ignored). Not retiring the object is a stated choice; no worker exists (see E22).

**E21. XDspConnectWithMaximumStreamLimit (map §4, lines 100-145)**
- Map says: args (ring ptr, 0x60000, 24/30 max streams, 0x80, 1, out handle at engine+0x488); 0 = success stored at +0x4c8; failure -> int3; proposal: validate args and create a channel with lock/queue/worker.
- Weave does: chad.cpp `XDspConnectWithMaximumStreamLimit` (133-146) checks only that the out slot exists, makes a Connection with max_streams, writes the handle, returns 0.
- Verdict: MATCH for the measurable contract (handle written, 0 = success). The map's proposed validation and worker are not implemented; the ring memory is only logged (map §5.1 line 200), not written.

**E22. XDspSubmitCommand (map §5, lines 147-185; §5.1 lines 187-202)**
- Map says: wrapper calls (handle, block, out); block {1.0, 1.0, 4096 in, 4096 out, 0}; out read only on success as a completion id; success means the answer page is complete before return.
- Weave does: chad.cpp `XDspSubmitCommand` (171-191) does `memmove(output, input, 4096)`, sets `*result` and `status.completed` to a counter, clears `status.error`, returns 0.
- Verdict: MATCH for the contract; the answer content is a stated TEST choice (chad.cpp 14-18, FINDINGS 19:15: "the input page unchanged (test)") — not a claim about what chad computes.

**E23. chad §6 "our skeleton" and §7 "what is left" (lines 204-225)**
- Map says: §6 "each export ... returns 0. Nothing allocates, nothing writes the caller's memory"; §7 item 2 "the connect the game actually makes fails today".
- Weave does: chad.cpp allocates a Connection and Stream objects, writes handle/status/result/output page (E19-E22); the connect succeeds.
- Verdict: MAP OUTDATED — FINDINGS 2026-11-27 "the silent answer" (19:15) supersedes both sections; the map's own top correction (lines 9-18) already flags the 0=success error.

---

## Code in this area the map does not mention at all

- `weave/acp_chip.cpp` — the whole sound-chip object: FFmpeg loader `load_ffmpeg` (121-150), `Voice` state (152-167), decoder `open_voice` (180-232), `decode_more` (235-282), ring writer `fill_ring` (285-314), decoder thread `chip_thread` (316-329), method table `Chip`/`create_chip` (335-348, 462-489), `chip_not_covered` (438-442). The map calls the device unanswerable.
- `weave/xapu.cpp` — libopus runtime binding `Opus`/`opus()` (65-114) and the validation decode inside `submit` (168-236); `Client`/`Stream`/`Result` state and the result deque (117-138). The map describes only the call channel, not decoding or state storage.
- `weave/chad.cpp` — `Connection`/`Stream`/`Status` structs and magic words (43-79); the test round-trip that writes the status block and answer page (111-191). Map §7 says what chad computes is not read.
- `weave/acp_hal.cpp` — `ApuHeap` global and below-4-GiB allocator (62-70, 121-167); the identity mapping rationale (comments 3-15).

## Measurement-only code (logging / counting / rings) — not an answer to the program

- `weave/acp_hal.cpp` `trace_enabled`/`first_call`/`report` (32-60) and all `WHIWHI_ACP_TRACE` logging.
- `weave/acp_chip.cpp` `note`/`note_once` (48-62); `chip_not_covered` logging (438-442).
- `weave/xapu.cpp` `trace_enabled`/`first_call`/`report` (39-63); counters `g_client.submits/decoded/refused` (133-135), `kLoggedPackets` and the 1/100/10000 and first-8 log points (144, 185-234, 296-317).
- `weave/chad.cpp` `say`/`trace_enabled` (33-50), `describe_input` (82-102), counters `g_streams`/`g_submits`, `kLoggedSubmits`, and the 100/10000 log points (77-79, 187-189).
