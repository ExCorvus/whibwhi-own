# The sound area, final flow: XApuConnect gives the area the program's slot waits for (2026-11-30, planner)

Frame (ExCorvus): "IT ALL IS A SINGLE PATTERN. the answers of the heart talk to every piece of the software" /
"before we are overbuilding something we don't need to". First flow: FLOW-SOUND-AREA.md; check: CHECK-SOUND-AREA.md
(GO WITH CHANGES, all taken in). Raw readings for this page: sound\planner\read_area*.txt (scripts beside them).
Marks: MEASURED (program file or log), CODE (our code), RECORD (our notes), INFERENCE (my reading).

## A. What is measured
- Her port start 16:50 (port_test\port-20261130-165000\run.err), MEASURED: L707 XApuConnect(config {0x1 0x100 0x2
  0x104000 0x0 0x1}, buffers=image+0x9ae98a8, client=image+0x9ae8960) "connected"; L1286 the first stream ever opened
  in a port start (stream 0); L1287-1306 fault 14.993 s, thread 12584, write at 0 in VCRUNTIME140 memcpy, return
  image+0x4f20b1c, rcx 0, rdi 0, r8 0xa0, rbx = image+0x9ae8960, unwind 0x4f20b1c 0x4f209d4 0x4f20962 0x4f20645
  0x6d9145 0x537f832 (the beat, run as a job). L1307-1334: 8 Map refusals, then Bink writes at 0 (15.757 s, thread
  12164): the pictures' step, not this one.
- The call, MEASURED: wrapper fn 0x43aee50 (called once, from fn 0x43ad8b0 at 0x43ad945; a negative answer -> setns 0
  -> int3 at 0x43ad94e): rcx = 0x9ae9890 (lea 0x43aee54), rdx = 0x9ae98a8 (0x43aee5b), r8 = 0x9ae8960 (0x43aee62),
  call 0x5f40110 = jmp to the import xapu.dll!XApuConnect.
- The descriptor, MEASURED: fn 0x5a87480 loads 16 bytes from .rdata 0x617c360 (0x5a8793a; .rdata is the read-only
  constants) = {0x1, 0x100, 0x2, 0x104000} and stores them at 0x9ae9890 (0x5a87962); 0x5a8796e writes 8 bytes at
  0x9ae98a0 (log: 0x0, 0x1); 0x5a8797c zeroes 16 bytes at 0x9ae98a8. 0x9ae9890 is named only by 0x43aee54 and
  0x5a87962; 0x617c360 only by 0x5a8793a. So the program always passes size 0x104000, never 0.
- The slot, MEASURED: every instruction naming 0x9ae98a8: 0x43aee5b (lea, to XApuConnect), 0x5a8797c (the zeroing, its
  only write) and three READS of the qword in it: 0x4f20afe `add rdi, [0x9ae98a8]` and 0x4f20b64 `mov rcx, [..]`
  (fn 0x4f20ad0, the send), 0x4e64b45 `mov r8, [..]` (fn 0x4e64b10, the reader). 0x9ae98b0: named by nothing. No
  other writer (the reader's byte scan, check item 3). So XApuConnect is the one that writes the area's address there.
- Size, MEASURED: an index comes only from the piece 0x4f20a60 (a free list, head word 0x9ae8b6a, refused at 0x80,
  cmp 0x4f20a87) -> 0..127. Input part: index x 640 (shl 7 at 0x4f20af8, x5 at 0x4f20afb); output part: + 0x14000
  (0x4f20b71) + index x 0x1e00 (0x4f20b6b). Highest reach 0x14000 + 0x80 x 0x1e00 = 0x104000 = the descriptor's
  fourth dword (computed from those three numbers, checked). That it IS the area size: INFERENCE (numbers match).
- Proof sentence (reader, checked myself, MEASURED): fn 0x4f20ad0 has a second way to a 0 destination: a negative
  index (js at 0x4f20af2 -> 0x4f20bc6 xor edi,edi -> back to the copy). Ruled out at 16:50: fn 0x4f20ad0 is reached only
  from fn 0x4f20990 (0x4f209cf), and there only after `call 0x4f20a60` (0x4f209c3) answered 1 (je 0x4f209ca skips the
  send on 0); 0x4f20a60 answers 1 only after writing a free index 0..127 into [0x9ae8960 + id x 12 + 0x338] (0x4f20aa2),
  the very word 0x4f20ae9 reads. The unwind shows 0x4f209d4 (return from 0x4f209cf). So rdi 0 = slot 0 + index 0.
- CODE: weave/xapu.cpp 242-260 writes the client handle, only logs `buffers`, answers 0: success with the area not
  given (rule 4). RECORD wrong: acp-xapu.md 198-200, 218-220, FINDINGS 1675-1676, 1705-1707, 1747, 1948 take the
  slot's own address for the area.

## B. The flow as pushes (weave = [W])
1. Program, start-up (fn 0x5a87480): copies its descriptor from its constants to 0x9ae9890, zeroes the slot.
2. Program (fn 0x43ad8b0, the boot's third "cannot fail"): XApuConnect(&descriptor, &slot, &client).
   [W] xapu.dll (on the Windows console: the system's sound library) asks Windows for the area (VirtualAlloc), writes
   its address into the slot and the client handle into the client slot. Windows answers the memory; nothing else.
3. Sound thread (fn 0x1e95040) or a job worker (fn 0x537f810) runs the beat fn 0x6d8da0 (RECORD HEART.md):
   a. 0x6d8ede -> fn 0x4eaa840 collects results: XApuGetResultCount / XApuDequeueResult [W];
   b. 0x6d9140 -> fn 0x4f20630 -> 0x4f20950 -> 0x4f20990 -> 0x4f20ad0: the PROGRAM copies the packet into
      area + index x 640 (memcpy, VCRUNTIME140 = Windows' C runtime) and sends command 3 [W] naming +0x2c that copy,
      +0x34 room = byte[obj+0x24] x 0xf00, +0x38 = area + 0x14000 + index x 0x1e00.
4. [W] submit (xapu.cpp 168-236): libopus reads the packet; if it is exactly the 960 samples asked, floats are
   written to +0x38; result type 3 with the bytes written (else 0 bytes, logged).
5. Program, a later beat: fn 0x4eaa840 stores the result's +0x34 in the stream's entry +0x334, state 4 -> 5
   (0x4eaa8d0-0x4eaa8e8, MEASURED); fn 0x4e64b10 reads the floats from area + 0x14000 + index x 0x1e00 (0x4e64b97),
   x 32767.0, packs to 16-bit, into its own ring (+0x100); then mixes itself and hands it to Windows' spatial audio
   (RECORD FINDINGS 1983-1985). The weave makes no sound output.

## C. The change (weave/xapu.cpp, XApuConnect only)
- Refused, nothing written, logged, answer E_INVALIDARG: no client slot (as today), no descriptor, no area slot, or a
  descriptor whose fourth dword is 0. Why for 0: the program never passes it (A, MEASURED); the call asks for an
  area that its later reads use; with 0 there is no area to give, and a "connected" would be success for work not
  done (rule 4). XApuConnect has no public documentation (not looked up elsewhere, rule 12), so nothing more is said.
- Else: VirtualAlloc(nullptr, size, MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE) (zeroed by Windows; precedent
  acp_hal.cpp 89). If Windows gives none: E_OUTOFMEMORY, nothing written, logged with GetLastError. No own size limit.
- Then write the area's address into *buffers (8 bytes; the next qword 0x9ae98b0 is left as the program set it),
  write the client handle, answer 0.
- One area per client, kept in g_client (`void* area; size_t area_bytes`): a second XApuConnect with the same size
  gets the same address (logged); a different size is refused (E_INVALIDARG, logged). The program connects once.
- XApuDisconnect keeps the area (nothing in the program clears the slot, MEASURED; it ends with the process).
- Log (once): `[xapu] XApuConnect(config=.. {0x1 0x100 0x2 0x104000 0x0 0x1}, area slot=.., client=..): connected,
  client handle .. written; the sound area: 0x104000 bytes from Windows, zeroed, at .. (the size the descriptor's
  fourth word names), its address written into the program's slot`.
- Unchanged: submit, open/close/reset, results. Nothing of the program is changed or checked differently.

## D. Files and lines (all read today; current text -> new)
- weave/xapu.cpp 242-260 XApuConnect: today `*client = &g_client; report(... "connected, client handle %p written")`
  -> C. Top comment 3-5 "it connects once, hands in commands" -> add "XApuConnect gives the area the program copies
  packets into (index x 640) and reads decoded floats from (0x14000 + index x 0x1e00): its size from the descriptor's
  fourth word, memory from Windows". Line 13 "+0x1c a float ... (meaning not read)" -> "+0x1c float([obj+0x18]), 48000.0
  at 16:50 (INFERENCE: the sample rate)". Struct Client 129-136: + area, area_bytes.
- weave/xapu.h 27-31: "a small descriptor, the buffer area commands carry their payload in, and a slot that receives
  the client handle" / "0 and the client handle written to *client; negative when there is no slot" -> "a descriptor
  (its fourth word: the area's size), a slot that receives the area's address, a slot that receives the client
  handle" / "0, the area's address and the client handle written; negative and nothing written otherwise".
- weave/tests/test_acpxapu.cpp 145-150: today an all-zero config and a 0x200-byte `buffers`, expects 0. New (still
  hand-made, the program's shape): config dwords {1, 0x100, 2, 0x104000, 0, 1}; `unsigned long long slot[2] = {0, 7}`;
  checks: connect(nullptr..) < 0 (kept); a size-0 config -> < 0 with slot and client untouched; the real config -> 0,
  client written, slot[0] != 0, slot[1] == 7, the area's first and last byte (0x103fff) read 0 and can be written; a
  second connect -> the same slot[0]. Later lines 151-222 unchanged.
- docs/console-libs/acp-xapu.md: 196-202 (descriptor from .rdata 0x617c360, the slot receives the area's address,
  size answered); 218-221 ([slot] + index x 640, [slot] + 0x14000 + index x 0x1e00); 231 + 309-310 (fn 0x4eaa840 reached
  from the beat at 0x6d8ede through two jump pieces); 278-282 table rows (XApuConnect etc. answered since 11-27);
  284-292 (test and "consequences" text stale); 304-306 item 5 answered.
- docs/SEQUENCE.md strand A 194-197: add "XApuConnect gives the sound area (the library's, from Windows), size from the
  program's descriptor: WHOLE; no stream started in the boot runs: IDLE; in her start of 16:50 a stream opened (the
  first)". weave/README.md 93 and docs/INDEX.md 263: one phrase each ("gives the sound area").
- FINDINGS: dated entry "the sound area: the slot is the program's, the area the library's" with A's proof and
  corrections of 1675-1676, 1705-1707, 1747, 1948 (named, not rewritten: the diary stays).
- measure/audio.py 77-79: "functions that use the payload area 0x9ae98a8" -> "functions that name the slot 0x9ae98a8
  (it holds the area's address)"; new checks: o(0x4f20afe)=0x9ae98a8 with mnemonic add; o(0x4f20b64), o(0x4e64b45) =
  0x9ae98a8, reads; slot writers = [0x5a8797c]; rip_references(0x9ae98b0) = []; o(0x5a8793a)=0x617c360,
  o(0x5a87962)=0x9ae9890, dwords at 0x617c360 = [1, 0x100, 2, 0x104000]; n(0x4f20a87)=0x80; n(0x4f20af8)=7;
  o(0x4f20b71)=0x14000; o(0x4f20b71)+n(0x4f20a87) x n(0x4f20b6b) = dword(0x617c36c); callers(0x4f20ad0)=[0x4f20990]
  (kept) and 0x4f20a60 reached only from 0x4f209c3, with je at 0x4f209ca before the send at 0x4f209cf.

## E. After the area: the rest of the beat
- Packet into area + index x 640: the program's own copy (MEASURED). Submit [W]: whole IF the packets are Opus; the
  first byte, length, and libopus's reading are logged for the first 8 (CODE 185-192). Decoding was never tested on
  the program's packets (RECORD FINDINGS 2230-2231). 48 kHz, results at once, floats interleaved: OWN (logged once).
- The program accepts a count only when count/4 is non-zero after &~7 and count & 0x1c is 0 (0x4e64b5b-0x4e64b6b,
  MEASURED); the weave's 960 x channels x 4 meets it (CODE 235). Whether the program wants left/right interleaved:
  not read (CODE 22 says so).
- fn 0x4e64b10 is reached from fn 0x4e641f0 (0x4e6434b); fn 0x4e641f0 has no direct caller (MEASURED): through an
  object (INFERENCE).
- One pattern (INFERENCE): the beat no longer dies in its job -> the sound thread's room checks and Sleep pacing
  (HEART 2) keep running; the video player is given the sound system (BinkSetSoundSystem, RECORD HEART 3), so the
  video's pictures may now be asked again - their Map is refused (separate step); the frame pacer and the
  watchdog's stamp only see a program that goes on. Nothing of this is measured.

## F. What may follow (said before)
- Game test: one more log line (the area) in every boot; the boot runs never open a stream (RECORD), so nothing else
  should change. If anything else changes there, that is a finding, not a fix.
- Her port start, if a stream opens again (once in 14 starts, why: unknown): the first packet lands; "opus.dll
  loaded" and "submit 1: ..." lines appear (opus.dll is in C:\whiwhi-alpha\game, MEASURED); decoded, or 0 bytes. Then
  most likely the 8 Map refusals and Bink's write at 0 (about 15.7 s) again: the next stop, the pictures' step.
  Whether anything is heard: not this step's aim; her ears decide.

## G. Test, and what stays unknown
- weave\build.cmd: 27 tests, test_acpxapu with the new shape. Game test (visible): PASS, the area line present; it
  cannot show a submit. Her port start: the only test of the send, the decode and the collector.
- Unknown: that 0x104000 is meant as the size (numbers match only); whether the packets are Opus; the counter
  0x9ae8c6c starting at 0x100 with 128 indexes; channel order; why a stream opened only at 16:50; the ~70 calls of the
  beat through objects; whether the program expects results later than at once.

## ExCorvus's choices
1. Build it as written (yes / no).
2. Keep an own size limit? (Recommended: no; Windows answers what it can give, the program asks 0x104000.)
3. A second connect with another size: refuse (as written) or her word.

## H. Taken from the second check (CHECK-SOUND-AREA-2.md, GO WITH CHANGES; written in by the coordinating agent)
- E corrected (finding 5, MEASURED by the reader): 0x4e64b5b-0x4e64b6b do NOT refuse a count. A count that is a
  non-zero multiple of 32 takes the fast copy; any other positive count takes a second, slower copy (0x4e64c31,
  ending at 0x4e64bd8); only a count of 0 skips the copy, and even then the stream moves on (state 4) and its index
  is freed (0x4e64c01-0x4e64c1d). So a 0-byte answer does not stall a stream. weave/xapu.cpp lines 11-12 hold the
  same wrong reading and are corrected in this step (comment only; the submit stays as it is).
- One packet per stream in flight (MEASURED by the reader): the next send of a stream waits until its result was read.
- C, the second-connect rule: the program connects in one place only (0x43ad945 in fn 0x43ad8b0, no other caller);
  the rule would be the weave's own design. Recommended: leave it out - each connect asks Windows for the area the
  descriptor names and writes it; no area fields in Client; no 'second connect' check in the test. ExCorvus's choice 3.
- D, measure/audio.py: 0x4f20a60 has no function entry - use reached_by (= [(0x4f209c3, fn 0x4f20990)]), not callers;
  0x4f20b71 by its rip-style operand (o), not number; read four dwords at 0x617c360 only; the text of 'nothing names
  0x9ae98b0' says it covers code with a function entry (the byte scan of the first check covers the rest). 56 -> 69 checks.
- D, the test: the size-0 refusal runs first, while the client slot still holds its starting marker; optional
  (config, no area slot) -> refused.
- D, records also: acp-xapu.md 190 and 305-306 (the library now also writes the slot, a separate slot after the
  stream tables), 219/221 (960 is samples, Opus by inference - not a byte count, not AAC), 198 (the descriptor is
  loaded from the program's constants, not zeroed); measure/README.md line 43 (the sound area); FINDINGS entry with
  the new check count.
- Side reading (INFERENCE): the crash's packet starts with a byte that as Opus would mean one 20 ms frame of 960 samples.