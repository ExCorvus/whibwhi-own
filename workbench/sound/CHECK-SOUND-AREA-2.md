# Check of FLOW-SOUND-AREA-2.md (second reader, read-only, 2026-11-30)

**VERDICT: GO WITH CHANGES.** The core holds, read again in the program file: the slot 0x9ae98a8 is read as a
64-bit address three times and written only by the start-up zeroing, so XApuConnect must write the area's address
there. Before building: correct the count rule in section E and in xapu.cpp's comment (finding 5, a reading
written as measured that is wrong), and let ExCorvus decide on the second-connect rule (finding 1; recommended:
leave it out). Scratch: WORK\sound\check2\check_area.py, check_free.py, out*.txt.

## The program file (MEASURED, pe_image.py, today)
1. Every address of D's thirteen checks is as the plan says, and pe_image can express each one:
   o(0x4f20afe) = 0x9ae98a8, mnemonic `add`; o(0x4f20b64) = o(0x4e64b45) = 0x9ae98a8 (mov, writes_memory False);
   writers of 0x9ae98a8 (rip_references + writes_memory) = [0x5a8797c] (vmovups); rip_references(0x9ae98b0) = [];
   o(0x5a8793a) = 0x617c360 (vmovaps, 16 bytes); o(0x5a87962) = 0x9ae9890; dwords at 0x617c360 =
   1, 0x100, 2, 0x104000 (then 3, 0xffffffff: the script must read four only); n(0x4f20a87) = 0x80;
   n(0x4f20af8) = 7; 0x4f20b71 is `lea rax, [rcx+rax+0x14000]` -> o() = 0x14000 (n() raises: use o, as the plan
   does); n(0x4f20b6b) = 0x1e00; 0x14000 + 0x80 x 0x1e00 = 0x104000 = dword(0x617c36c). callers(0x4f20ad0) =
   [0x4f20990]; 0x4f20a60 has no .pdata (function_of None): use reached_by(0x4f20a60) = [(0x4f209c3, 0x4f20990)],
   not callers (which gives the function start only); m.at(0x4f209ca).mnemonic = `je`, m.at(0x4f209cf).op_str =
   0x4f20ad0, 0x4f209c8 `test al, al` between them.
2. Wording for the script: rip_references sees only code with .pdata entries, so "0x9ae98b0 named by nothing" is
   proven there only for that code; the full byte scan (first check, item 3) is what covers the rest. Say so in
   the check's text, or the script claims more than it reads.
3. Section A's proof sentence is right: 0x4f20a60 returns 0 both when the head is 0x80 AND when the stream already
   holds an index (cmp -1 / jne 0x4f20abf at 0x4f20a6e); it answers 1 only after `mov [rcx], edx` (0x4f20aa2).
   Fault log L707, L1286-1306 as quoted (checked). Side note, INFERENCE only: the packet's first byte after the
   two skipped (rdx words, L1294) is 0xf8, which as an Opus TOC byte would be one 20 ms frame = 960 samples.
4. One packet per stream in flight (MEASURED, for section E/F): fn 0x4e64b10 after reading calls 0x4eaa940(id, 4)
   (0x4e64c0a) and frees the index through 0x4e64eb0 (0x4e64c1d); 0x4e64eb0 is also reached from 0x4eaa840
   (0x4eaa92a) and 0x4eaa970 (0x4eaa97b). So the next send of a stream waits until its result was read.

## Section E: the count rule is wrong (MEASURED)
5. 0x4e64b5b-0x4e64b6b do NOT refuse a count. When count/4 &~7 is 0 or count & 0x1c is not 0 the jump goes to
   0x4e64c31, a second copy path (test edi / jle; whole groups of 8 at 0x4e64c6e, then the remainder with masked
   loads, 0x4e64c9e-0x4e64ea2) that also ends at 0x4e64bd8. Only count/4 <= 0 skips the copy, and even then the
   state goes to 4 and the index is freed (0x4e64c01-0x4e64c1d). So: any positive count is taken; a multiple of 32
   takes the fast path. The weave's 960 x channels x 4 (0xf00 x channels; 0xf00 & 0x1c = 0) is fine either way -
   nothing to change in the submit. But the plan's E line 108-109 must be rewritten, and xapu.cpp lines 11-12
   ("when the count is a non-zero multiple of 32"; "a count of 0 is skipped") are the same wrong reading already
   in our code: correct them in this step (the top comment is touched anyway). A 0-byte answer therefore does not
   stall the stream: the program moves on and frees the index (good for the "0 bytes, logged" refusal).
6. The 960-sample rule (CODE 193-195): decoded only when libopus reads exactly +0x24 samples and samples x
   channels x 4 <= +0x34. Right as written.

## Section C, the behaviour (CODE xapu.cpp 129-138, 242-273; xapu.h 27-31)
7. E_INVALIDARG for no descriptor / no slot / size 0, VirtualAlloc of the fourth dword, E_OUTOFMEMORY, 8 bytes
   written (0x9ae98b0 left as the program zeroed it), XApuDisconnect keeps the area: each follows from what the
   program does or is plain rule 4. No own size limit: agreed (choice 2, "no").
8. The second-connect rule (same size -> same address; other size -> refused) is the weave's own design for a
   question the program never asks: XApuConnect has one call site (0x43ad945 in fn 0x43ad8b0, MEASURED: callers
   of 0x43aee50 = [0x43ad8b0], and fn 0x43ad8b0 has no direct caller); the shutdown wrapper only disconnects.
   Recommend leaving it out ("before we are overbuilding"): each connect asks Windows for the area the
   descriptor names, writes it, done - then `area`/`area_bytes` in Client and the test's "second connect -> same
   slot[0]" go too (the area pointer may still be logged). If kept, it is OWN and must be logged as such.
   ExCorvus's choice 3.

## Section D, test and records
9. test_acpxapu.cpp: lines 151-222 use only `client`, their own `packet` and `output` arrays; nothing reads
   `config` or `buffers`. They pass unchanged with the new connect (CODE). No other caller of XApuConnect in
   weave/ or scripts/ (grep: only xapu.cpp, xapu.h, the test). The size-0 check must run while `client` still
   holds kSentinel (before the good connect), else "client untouched" proves nothing. Optional: (config,
   nullptr, &client) < 0 for the "no area slot" case the plan names.
10. Line numbers right today: acp-xapu.md 196-202, 218-221, 231, 278-292, 304-310; SEQUENCE.md 194-197;
    weave/README.md 93; INDEX.md 263; FINDINGS 1675-1676, 1705-1707, 1747, 1948; audio.py 77-79.
11. Missed: (a) acp-xapu.md 190 "Only the first qword is the library's; the library writes nothing else" and
    305-306 ("we assume not") - after this step the library also writes the slot 0x9ae98a8; say it is a separate
    slot after the stream tables (first check, item 3: they end at 0x9ae9890). (b) acp-xapu.md 219/221 "+0x24 =
    0x3c0 (a byte count)" / "one AAC frame's worth of 16-bit stereo" contradicts xapu.cpp (960 samples, Opus
    inferred); inside the edited lines - do not leave it standing. (c) acp-xapu.md 198 "a small zeroed
    descriptor" (it is loaded from .rdata) - covered by 196-202, make sure it is changed. (d) measure/README.md
    line 43 (audio.py's coverage: add the sound area). (e) The new FINDINGS entry should give audio.py's new
    count (56 checks today -> 69).

## Traps
12. Nothing stacked on another fix; the change sits at the source. The only guess written as measured is
    finding 5. "0x104000 is the size" stays INFERENCE (numbers match exactly at both ends: 128 x 640 = 0x14000,
    0x14000 + 128 x 0x1e00 = 0x104000), as the plan says.
