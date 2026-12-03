# Check of FLOW-SOUND-AREA.md (second reader, read-only, 2026-11-30)

**VERDICT: GO WITH CHANGES.** The core reading is right: the program reads a 64-bit address OUT of the slot at
0x9ae98a8, nothing in the program ever puts one there, so XApuConnect is the one that must. The change sits at the
source (XApuConnect). Before building: fix the hand-made test that would break (finding 9), say the fault proof
fully (finding 3), drop or justify the 64 MiB bound (finding 10), and update the record lines listed at the end.

## Program file (all MEASURED with pe_image.py, read-only)
1. Call: wrapper fn 0x43aee50 hands rcx = 0x9ae9890 (lea 0x43aee54), rdx = 0x9ae98a8 (lea 0x43aee5b),
   r8 = 0x9ae8960 (lea 0x43aee62); called at 0x43ad945; a negative answer -> setns 0 -> the int3 at 0x43ad94e. Right.
2. Initializer fn 0x5a87480: 16 bytes loaded from .rdata 0x617c360 (load 0x5a8793a) = {0x1, 0x100, 0x2, 0x104000},
   stored at 0x9ae9890 (0x5a87962); 8 bytes to 0x9ae98a0 (0x5a8796e; the log shows {0x0, 0x1}); 16 zero bytes at
   0x9ae98a8 (0x5a8797c). Right. The descriptor is 0x18 bytes and ends exactly where the slot begins.
3. Every instruction naming 0x9ae9800-0x9ae98ff (a byte scan over all code, also code without .pdata): for
   0x9ae98a8 only 0x43aee5b (lea, to XApuConnect), 0x5a8797c (zeroing), and three READS: 0x4f20afe
   (add rdi, [slot]), 0x4f20b64 (mov rcx, [slot]) in fn 0x4f20ad0, 0x4e64b45 (mov r8, [slot]) in fn 0x4e64b10.
   No instruction names 0x9ae98b0. 0x9ae9890 is named only by the lea at 0x43aee54 and the store at 0x5a87962.
   Indirect writers: none found. No lea of either address is stored anywhere; in every function and piece that
   names the client block 0x9ae8960 no access uses an offset 0xf00-0xf60 (0x9ae98a8 - 0x9ae8960 = 0xf48); the
   stream table +0x330 + id*12 with id 0..255 ends at +0xf30 = 0x9ae9890, short of the slot. So: no other writer.
4. Index bound (MEASURED, closes plan D.1 better than the arithmetic): the index at [0x9ae8960 + id*12 + 0x338] is
   handed out only by the piece 0x4f20a60 (no .pdata): it pops a free list (head word 0x9ae8b6a, links at +0x20c,
   128 words up to +0x30c) and refuses when the head is 0x80 (cmp at 0x4f20a87) -> indexes 0..127. Freed by the
   piece 0x4e64eb0 (sets -1). Stream ids come from a second list ending at 0x100 (fn 0x4ee9990, cmp at 0x4ee999c)
   -> 256 ids. So 0x100 in the descriptor = the number of stream ids (INFERENCE, the numbers match), 2 = the
   channels one output part holds (0x1e00 = 2 x 0xf00; INFERENCE). Highest byte the program touches with index
   127: 0x14000 + 128 x 0x1e00 = 0x104000, inputs end at 128 x 640 = 0x14000. Arithmetic checked: right. Open:
   the counter 0x9ae8c6c starts at 0x100 (0x5a87a4d) although there are 128 indexes; what it counts is not read.
5. fn 0x4e64b10 reads floats at [slot] + index x 0x1e00 + 0x14010 - 0x10 = +0x14000 (0x4e64b97). Matches the plan.

## The fault (MEASURED, port-20261130-165000\run.err)
6. L707 XApuConnect line as quoted; L1286 open stream 0; L1287-1306 fault 14.993 s, thread 12584, write at 0,
   return image+0x4f20b1c (= after the memcpy call at 0x4f20b17), rcx 0, rdi 0, rdx = [obj]+2, r8 0xa0 =
   [obj+8]-2 (rsi words show 0xa2), rbx = 0x9ae8960. Right.
   ADD TO THE PLAN: fn 0x4f20ad0 has a second way to a 0 destination: a negative index jumps to 0x4f20bc6
   (edi = 0, the slot is skipped). That way is excluded here: fn 0x4f20990 calls fn 0x4f20ad0 (0x4f209cf) only
   after the piece 0x4f20a60 answered 1 (index 0..127), and the unwind shows return 0x4f209d4. So rdi 0 = slot 0
   and index 0. Without this sentence the fault does not prove the slot.
7. Side reading: the same rsi shows [obj+0x18] = 0xbb80 = 48000; the command's +0x1c float is float([obj+0x18])
   (0x4f20b9b), so the "float, meaning not read" of xapu.cpp line 13 was 48000.0 here (INFERENCE: the sample rate).
8. Port logs in %LOCALAPPDATA%\whiwhi\port-logs: 14 files; the 13 before 16:50 each have one XApuConnect and no
   open/submit line; 16:50 has one open. Right.

## The beat (MEASURED unless marked)
- fn 0x6d8da0 calls 0x4eaa820 at 0x6d8ede (jmp -> 0x4eaa830, jmp -> fn 0x4eaa840) and fn 0x4f20630 at 0x6d9140;
  callers fn 0x43ae230 (0x43ae2f2) and fn 0x537f810 (0x537f82d). Right. If byte [obj+0x3cdf8] bit 0 is set the pass
  only clears buffers and skips both (0x6d8df9 -> 0x6d9159).
- Threads: fn 0x43adb20 makes a thread through fn 0x1ad0fd0 (CreateThread import at 0x67934a0, start trampoline
  fn 0x2215ea0) whose body is the piece 0x5c60800 -> fn 0x1e95040: a loop of QueryPerformanceCounter, fn 0x5594650
  (a room check, >= 0x400; INFERENCE), fn 0x43ae230 (nine sites), Sleep (0x92eca0 is jmp to the Sleep import,
  0x1e951b6 with a computed time). fn 0x43ae230 either runs fn 0x6d8da0 inline or posts the job at 0x9ae9988 whose
  function is fn 0x537f810 (set at 0x43a64e7 in fn 0x43a6420) and then calls Sleep([0x9ae9988]) (= 2, 0x43a64dd).
  fn 0x537f810 runs the beat once per posted tick (lock cmpxchg on [obj+0x78]). In the fault the beat ran as that
  job on a job-worker thread (unwind 0x537f832 -> fn 0x221c1f0 at 0x221c29c, the worker loop -> fn 0x2215ea0).
  So the beat is per SOUND TICK, paced by the sound thread's own clock and Sleep, not per picture frame.
- HINT for ExCorvus's lead: none of the first-level callees of fn 0x6d8da0 calls an import or names a string, and
  none looks like a device/command-list/present call; the second fault (Bink, 15.757 s) is on another thread
  (12164). Not deep: the virtual calls [vtable+0x70]/[+0x78] in fn 0x43ae230 and [+0x80] at 0x6d9153 are not read.
  Neither supports nor refutes the lead.

## The weave
9. TRAP: weave/tests/test_acpxapu.cpp 145-150 connects with an all-zero 0x18-byte descriptor and expects 0. With
   the plan the size is 0 -> E_INVALIDARG, no client written -> every later check of test_xapu fails and
   build.cmd fails. The test must change in the same step (descriptor with the program's numbers, check the slot
   receives an address). Not a failure to "fix into passing": the test encodes the old, wrong behaviour.
10. 64 MiB bound: an own number. The program's own reach is 0x104000 (finding 4); VirtualAlloc itself refuses a
    size it cannot give -> E_OUTOFMEMORY is already honest. Recommend: no own bound (Windows answers), or ExCorvus
    decides. Size 0 / no descriptor -> E_INVALIDARG and nothing written: honest (rule 4); the program's int3 stops it.
11. VirtualAlloc is right: precedent acp_hal.cpp line 89 (the sound library's own memory from Windows); the program
    uses the qword as a 64-bit CPU address (add rdi, qword), so no below-4-GiB need as with ApuCreateHeap
    (INFERENCE). Keeping it at XApuDisconnect is right: nothing in the program clears the slot.
12. Threads: one call site at boot, before any stream. Keep the area pointer in g_client (or a static set once)
    so a second connect returns it; no other lock concern. submit() reads +0x2c/+0x38 with memcpy (unaligned-safe)
    and writes at most got x channels x 4 <= +0x34 bytes: safe for the 2-channel parts. If a command ever named
    more than 2 channels, the write would run into the next part; the weave writes where the program says (as now).
13. Game test: run-20261130-144941 L888 and run-20261130-145006 L1742 both have the XApuConnect line; no stream
    opened. scripts/*.ps1 have no xapu check; only test_acpxapu.cpp names XApuConnect.

## Record lines that must change with this step
- docs/console-libs/acp-xapu.md 196-202 (5.1: the slot receives the area's address; the descriptor now read),
  218-221 (5.2: [slot] + index*640, [slot] + index*0x1e00 + 0x14000), 231 + 309-310 (0x4eaa840 is reached from
  0x6d8ede via two jump pieces), 278 (XApuConnect row; already stale since 11-27, also rows 279-282), 284-292 (test
  and consequence text stale), 304-306 (item 5 answered).
- weave/xapu.h 27-31 ("the buffer area commands carry their payload in" is wrong: a slot that receives the area).
- weave/xapu.cpp top comment (add the area; line 13 float). weave/README.md line 93 if it names the connect.
- docs/SEQUENCE.md strand A, lines 194-197 (the area: the library's, from Windows; a stream opened in her start).
- FINDINGS: new entry correcting 1675-1676, 1705-1707, 1747 and 1948 ("payload area 0x9ae98a8" = the slot).
- measure/audio.py line 77 wording, and checks for the new reading (0x4f20afe adds the qword, the 0x80 end at
  0x4f20a87, the descriptor at .rdata 0x617c360) - rule: a reading of the exe gets a script in measure/.
