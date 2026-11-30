# CHECK-8 - second reader on FLOW-8 (the port says when it loads)

**VERDICT: GO WITH CHANGES** (the reading itself is sound and safe; three things to settle first: the size proof in
measure/, the measuring switch, and run_page's reading of the new lines).

1. **Offsets: confirmed as image-relative, sizes NOT confirmed.** CODE: measure/pe_image.py works in image offsets
   (`function_of(rva)`, `rip_references(target)`); boot_image.cpp 527, 568-574 adds the same numbers to `loaded.base`.
   measure/watchdog.py 39-55 confirms WHO writes: stamp 0x71b6338 (reporter fn 0x22159f0 only, plus the watchdog's own
   re-arm stores), open-scope count 0x71b6334 (fn 0xb5b6b0, 0xb5b6f0, 0x22161b0), pause 0x71b6330 and stop 0x71b6340
   (fn 0x22161b0), kick 0x71b6331 (nobody besides the watchdog), crash callback 0x71b6348 (fn 0x22161f0 stores `rcx`,
   so 8 bytes follows from that one instruction). The script never checks the WIDTH of a store: byte for pause/stop,
   4 bytes for the count, 8 bytes for the stamp are the boot tool's reading (its comment 523-524, 554: "old map, not
   re-read"), not a measurement. The reporter calling QueryPerformanceCounter (watchdog.py 88-89) makes 8 bytes for
   the stamp likely (INFERENCE), not shown.
   CHANGE: add to measure/watchdog.py one check per word: the memory-operand size of each writer's store
   (capstone `op.size`: 1, 1, 4, 8), so the new reader stands on the executable (rules 10/13). Then the new code's
   comment cites measure/watchdog.py, not "old map".
2. **The plan reads less than the boot tool, and that is right.** CODE: it leaves out kick, crash callback and the
   two gate bytes. MEASURED (run-20261130-061747 run.err 1036-1454): the crash callback flips between image+0x4380 and
   image+0x258b000 again and again after 54 s; it would use up the line limit. Keep it out.
3. **The thread start from note().** CODE: d3d12_xs.cpp 7086-7129, note() runs at the top of D3D12XboxCreateDevice
   (13255), on the program's thread; the image is noted once (compare_exchange 7111), so start the thread right after
   that succeeds. DllMain (13682-13699) only loads the shader store and never calls note(). The style to follow is
   rhythm::start (281-306): `std::call_once` + `std::thread(...).detach()`, logging through logf (92-100, one mutex).
   INFERENCE: no loader-lock problem (the device is asked long after the program's start, from image+0x24785bc; and
   nothing waits for the new thread). The cost on the program's clock is one thread creation inside its device call.
4. **Reading without locks.** CODE/INFERENCE: the image base is 64 KB aligned, so 0x...334 is 4-aligned and
   0x...338 8-aligned; aligned 4/8-byte volatile reads on x64 are single moves, not torn. The four words are not read
   as one snapshot (a line may mix two moments: harmless). Nothing is written, nothing goes to the watchdog (rule 6
   kept). 20 reads a second touch two cache lines the program writes: a negligible cost, the same the boot tool already
   puts on every boot run (boot_image.cpp 599, 50 ms). Note: the new thread is one more thread the program's own
   thread-storage callbacks see on thread attach in the port (INFERENCE; the same as vkd3d's and the input poller's).
5. **Boot way: same image.** MEASURED: run.out line 1 "placed at 0x140000000 ... 184995840 bytes"; run.err 195
   "the program's image: 0x140000000 to 0x14b06d000 (184995840 bytes)". The device is created (run.err 195-236) after
   the watchdog's 0.1 s line (171) and before the first scope opens (482, "3.2 s"), so the reader sees every scope.
6. **Two clocks - a trap for run_page.** CODE: the boot tool's "watchdog state ... at X s" counts from the entry
   thread's resume (boot_image.cpp 588: `now - started`), NOT the process clock. MEASURED: run.err 701 "new report 1
   at 5.6 s (the report itself at 7.987 s of the process)" - about 2.4 s apart. run_page.ps1 26 already takes both
   as one clock, and 65 finds loading only in lines containing "watchdog state". So: the new "[program state] N s of
   the process" lines give run_page clean anchors, but its KEY MOMENTS will not show the port's loading unless 65 also
   reads "[program state] ... open watch scopes"; and in boot runs it must not count the same scope twice.
   CHANGE: say in the plan how run_page reads the new line (and that boot-tool times are entry-clock).
7. **Port: confirmed nothing is there.** MEASURED: port-20261130-035931 run.err (1384 lines) has no watchdog,
   loading, "[rhythm]", "[listen]", "[players]" or "s of the process" line; the only times are frame numbers and
   microsecond offsets. Line 49: "the program's image: 0x7ff61dc50000 to 0x7ff628cbd000 (184995840 bytes) ... asked
   from image+0x24785bc ... game_scarlett_master.exe" - another base (Windows placed it), same size, same call site;
   base + offset works there.
8. **The measuring switch - a decision for ExCorvus.** CODE: d3d12_xs.cpp 106-117: "Measuring is a run of its own"
   (ExCorvus 11-28); measuring notes are on only with WHIWHI_MEASURE=1. MEASURED: the 03:59 port ran without it (no
   [rhythm] lines). So the reader reaches the port only if it is ALWAYS on, which bends that rule; the plan does not
   say so. Options: (a) her word that this one read-only reader is always on (precedent: the fault report is always
   on, port run.err 2); (b) the port start file sets WHIWHI_MEASURE=1, which turns on ALL measuring notes on the
   program's threads (more delay, a different run). Recommendation: (a), said plainly to her before building.
9. **Existing carriers - none fits better.** CODE: "[rhythm]" (271-341) and "[listen]" (2544-2637) are
   measuring-only and start from present/submit; input_border.cpp's "[players]" reader is measuring-only
   (input_border_on, 463-470) and sits in front of Windows' input object; fault_report speaks only at a fault. A
   small own thread in d3d12_xs.cpp, next to program_image, is the least code and the least reach.
10. **The 29 s marks mean little inside a scope.** MEASURED: run.err 700-784: a scope open from 5.6 s to 53.1 s,
    and the "unchanged for 10/20/25/29 s" marks (772-779) all fell inside it; watchdog.py 58-59: limits 2 s and
    300 s (watch scope). The line should carry the open-scope count with each mark, so the page does not read
    "29 s" as "about to stop" while loading. The boot tool also skips marks while the stamp is still 0 (653): keep.
11. **Per-tick loop switch left out: right.** CODE: input_border.cpp 207-212 cite fn 0x2257700 "read in the image";
    no measure/ script repeats it (rule 13). Leave it out.
12. **Nothing stacked or own design found** beyond 6/8. Line limit 200 (boot tool: 100) is fine.
