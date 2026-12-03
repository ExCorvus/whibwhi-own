# Second reader: the shader store in both ways of starting (check of FLOW-SHADER-STORE.md) - 2026-11-30

**Verdict: GO WITH CHANGES.**

Marks: **V** = verified in a file or a log, **I** = inference, **U** = unknown.
Read-only check: nothing was built, nothing was started, nothing was written except this page. The store file was
only walked by its record headers and lengths (counts only, nothing of it copied). Log paths are written with
%LOCALAPPDATA% / WORK; no account name is on this page.

## Why "with changes"

The idea holds. The graphics library loading its own store when Windows (or the boot tool) connects it is safe
for what the load does, it comes before the program's entry point in both ways of starting, and nothing in the
game test, the measure/ scripts or the 27 tests depends on the boot tool's moment. Before ExCorvus decides, these
need to be fixed in the plan:

1. **Section A has two errors of fact.**
   - "Kept twice; the loader keeps the first" is wrong. The loader keeps **every** record: it puts each one into a
     table that allows the same key many times (d3d12_xs.cpp 6214, 6480). V. The file
     translator-5680e1dfa3f29101-1.bin now holds **8,509 records of only 1,944 different shaders** (V, header
     walk). It already held 6,565 records of the same 1,944 before the port run of 01:06 (the boot runs at 01:04 say
     "loaded 6565"; the first 6,565 records hold 1,944 different ones, V). The port run of 01:06 added exactly
     1,944 records, all of them shaders already in the file, none new (V). So the port wrote **every** shader again
     on the program's clock, and earlier port runs did the same (I: the earlier repeats came from runs that did not
     load the store).
   - "The shader store is the one piece of the program's own road that lives only in the boot tool" is not quite
     right. The boot tool's manifest also tells Windows the process is **made for Windows 10 and 11**
     (weave/tools/boot_image.manifest 13-18; FINDINGS 2026-11-28 "the shell's process tells Windows what it is").
     The program file has no manifest of its own (manifest comment line 4, FINDINGS 2732), and the port only gives
     the screen-pixels half of it (own_process.cpp 100-110). V for the difference; whether it changes anything the
     program sees: U. This is a separate question for ExCorvus, not part of this change.
2. **The process-attach must never fail the start.** If anything in the load throws (for example running out of
   memory on a 32 MB file), an exception out of the library's start makes Windows refuse to start the port at all.
   The process-attach should catch everything and always say "yes". I.
3. **One road, not two.** If the boot tool's call stays as well, the store is loaded twice and every record sits in
   memory twice: load_shader_store has no "only once" guard (6415-6490, V). So either take the call out (the plan's
   first choice, recommended) or add a guard. With the call out, nothing else uses the export (V: the name appears
   only in boot_image.cpp 522, d3d12_xs.cpp 12967 and d3d12_xs.h 75), so it can go too.
4. **How the port's result is read.** The plan expects "fewer shaders written on the program's clock". A plain run
   (the port is one) prints no "[pipeline flow]" totals: they come only in measuring runs (V: the plain game-test
   run 01:04:23 has none, the measuring run 01:04:47 has them). The honest measure in the port is the store file
   itself: its size and time before and after her start. At 01:06 it grew by the 1,944 records; after the change it
   should not grow (I). Plus the new "[shader store] loaded ..." line in the port's log.

## The questions

### 1. Is a process-attach safe here? Does the line reach the port's log? Which order?

- What the load does: reads one environment variable, makes two folders, opens and reads one file, fills its own
  table, takes its own two locks, writes one log line (d3d12_xs.cpp 6286-6307, 6415-6490). V. It loads no library,
  starts no thread, waits for no thread, touches no registry, no user32/gdi32, no COM. V.
- Microsoft's DllMain page ("Dynamic-Link Library Best Practices", learn.microsoft.com) lists as safe: "Open, read
  from, and write to files", "Allocate memory", "Create and initialize synchronization objects", "Call functions in
  Kernel32.dll". Its warning about the C runtime is about the shared (dynamic) one. V (public page).
- The C runtime: d3d12_xs.dll carries its own (CMakeLists.txt 12, "MultiThreaded"), and Windows' start of a
  library first starts that runtime and builds the library's global objects, and only then calls the library's
  own start function. So the table, the locks, the strings are ready. V for the build setting; I for the order
  (standard behaviour of the Microsoft runtime).
- There is no process-attach in d3d12_xs.dll today, and none of the files built into it has one (CMakeLists 29-31;
  the only DllMain in weave/ is xmem_start.cpp 124). V.
- Locks: when the library starts, no other weave thread exists yet. In the boot tool the first extra thread (the
  call ledger) is made after load_image (boot_image.cpp 427-440); in the port nothing of the program has run. So
  the two locks cannot meet another thread. I.
- Time under Windows' loader lock: 01:04 read 6,565 records in 0.02 s (run.err line 138, V). The file is now 32 MB,
  8,509 records. Still a fraction of a second, before the program's clock. I.
- **Does the log line reach the port's log file?** The library writes through its own runtime's error stream
  (logf, d3d12_xs.cpp 92-100). A runtime looks for the error handle once, when it starts (own_log.hpp 4-8). In the
  port the log file is made the error handle by the memory library's start (xmem_start.cpp 74-102). The graphics
  library's lines do reach the port's file (22:44 log line 16, after the memory library's lines 1-15), so its
  runtime started after that (I, from the log). The new line is written right after the same runtime start, so it
  lands in the same file, after the memory library's lines. I.
- **Order in the port:** Windows connects every import of the program first, then starts the libraries one by one,
  each after the ones it needs, all before the program's entry point. The memory library's start writes into the
  program's import table that Windows "has just filled" (own_process.cpp 141). The graphics library needs nothing
  of the memory library at its start (it looks it up by name later, d3d12_xs.cpp 46). So the order does not matter
  for the load itself, only for whether the line is seen, and the log shows that order is fine. I.
- **Order in the boot tool:** its own loader loads the libraries with LoadLibraryExA while it connects the
  program's imports (host_libraries.cpp 64): the memory library first (run.err line 78), the graphics library
  later (line 90), then the thread-storage callbacks (136-137), then the entry thread (139). The new process-attach
  would run inside the load at line 90, on the boot tool's main thread, before the entry thread is even made
  (boot_image.cpp 493). V for the order of today's lines; I for where the new line lands.

### 2. Does anything rely on the boot tool's moment?

- Time bases: "[pipeline flow]" counts from the process's creation time (flow::run_seconds, d3d12_xs.cpp
  5504-5514); microseconds_since only measures a span (5516-5525); the boot tool's progress stamps also use the
  process's creation time (boot_image.cpp 541-561). None uses the moment of the load. V.
- The game test's judge (scripts/game_test.ps1) reads no "[shader store]" line; neither do run_program.ps1,
  test_common.ps1, measure/ or WORK's scripts (search: no match). V.
- No test calls the export (V, question 4).
- What changes: in the boot tool's log the store line moves up, from after "[boot] thread-storage callbacks done"
  to right after "[libraries] d3d12_xs.dll: loaded". Nothing reads it by its place. I.
- The words "before the program starts" stay true in both ways. I.

### 3. Is section A complete?

Checked: boot_image.cpp main 341-710, own_process.cpp, xmem_start.cpp, console.cpp 451-529, host_libraries.cpp,
xcrdapi.cpp 63-75, xgameruntime.cpp 1469-1481.
- G: and the storage folder: the port gives the same (set_package_root, own_process.cpp 91; WHIWHI_GAME_DIR
  falls back to the program file's folder in xcrdapi.cpp 65-74 and xgameruntime.cpp 1471-1480). V.
- What the weave answers in the import table: both ways use the same list (own_answer, console.cpp 452-508); the
  boot tool adds only GetModuleHandle for itself (520-527) and a measuring-only input listener (466-470). V.
- Breakpoint stubs (loader.cpp nop_loader_stubs): boot tool only, as the plan says. V.
- **Missing from the list: the manifest's "made for Windows 10 and 11"** (see "Why", point 1). V for the difference,
  U for its effect.
- The rest of the boot tool (fault report, ledger, watchpoint, watchdog read-out, time limit, OutputDebugString
  record, end reports) only measures. V.

### 4. Which of the 27 tests touch the store or the export?

- None calls the export or writes a shader through the library. V (search of weave/tests).
- One test loads the library: test_d3d12_xs (tests/test_d3d12_xs.cpp 24, LoadLibraryA). With the change its load
  would read the store of the current build (or find none and log "loaded 0"), make the store folder if it is
  missing, and print the line with the PC's local path into the build output. Its checks do not look at that, so
  it would not break (I) - unless the load throws, which point 2 above prevents. Note for ExCorvus: the sample
  tests would then read a file on the PC that comes from the program's shaders. Harmless, but new.
- test_console and test_gfx_stubs load other libraries only (test_console.cpp 37-136, test_gfx_stubs.cpp 22-51).
  V. The tool connect_imports would also read the store when it loads the libraries. I.
- The game test builds and runs the 27 tests first (game_test.ps1 line 55). V.

### 5. A shader already in the store written again, and torn records

- Written again: only when it was not found in memory (translated_shader 6379-6392). Then the library writes a
  new record at the end of the file (store::keep 6316-6343, append mode, flushed after each record). V. It does not
  look whether the file already has it. V.
- On the next load both records go into memory (6480); the lookup takes whichever it meets first (6380-6390);
  which one that is: U. They should be the same answer, because the same translator code wrote both (I).
- What it costs today: the file is 32 MB for 1,944 shaders, and the load line will say "loaded 8509 written
  shaders (4205 of them refusals)" when there are 1,944 different ones (1,075 different refusals). V for the counts.
  The line counts records, not shaders: worth saying in FINDINGS, or a later change could skip a record already
  in memory. ExCorvus decides; not needed for this change.
- Torn record: the file is whole today (V, header walk to the last byte). But if a process ends in the middle of
  writing a record (the boot tool's time limit ends the process at once, boot_image.cpp 685; the port ends at a
  fault), the next load stops at that record (6457-6474), and **every record written after it in later runs is
  never read again**: new records go after the broken one (append). The log would say "the file ends in a record
  that is not whole", though it then would not be the end. V for the code; how likely: U, lower once the port
  stops rewriting everything. Worth writing down; no change needed now.
- The change does not touch the store's name: d3d12_xs.cpp is not in the translator's hash (CMakeLists 36-38),
  so the same file is used after the change. V.

### 6. Which doc lines change

- weave/d3d12_xs.cpp 6229: "(whiwhi_d3d12_load_shader_store, called by the boot tool)" -> loaded at the library's
  own start. The new process-attach itself, and 12967-12969 (export kept or dropped).
- weave/d3d12_xs.h 71-75: "Called before the program's entry thread starts, this loads the store" (and "one file
  per build of this library", already out of date: the file is per translator version since FINDINGS 2026-11-28
  16:09 entry, line 2870). Missing from the plan's list.
- weave/tools/boot_image.cpp 518-527 (the call and its "not loaded yet" line).
- docs/SEQUENCE.md 73-77 ("The shader store is loaded, so that this time is not on the program's clock" - today
  true in the boot tool only): say it is loaded at the graphics library's own start, in both ways. Lines 78-82 (two
  ways of starting) can stay.
- FINDINGS.md: a new dated entry (the old entry 2441-2445, "the boot tool loads it", stays as diary), and the
  Current state block (lines 7-57; "Two ways of running", 12-15, is the natural place).
- docs/INDEX.md 172-173: add the new FINDINGS entry's name.
- Not affected: AGENTS.md rule 5 (34-37, "loads it before the game's entry thread starts" stays true),
  weave/README.md, docs/SHADER-TRANSLATOR.md, docs/BUILD-AND-RUN.md (no mention of the store, V by search),
  weave/CMakeLists.txt 34-35.
- One file per commit: d3d12_xs.cpp, d3d12_xs.h and boot_image.cpp are three commits, but they must be built and
  game-tested together, then committed and pushed together with the doc commits. "In the same commit" in SEQUENCE.md
  can only mean "in the same push" here. I.

### 7. Wording

- No plain "console" or "Xbox" as a label for the program's parts; the only "console" is the reminder in D7. V.
- No "the program asks / the shell answers" framing. One small spot: A, line 25, "the port gives the same answers"
  - it is the weave inside the port; "the port has the same" reads better. Minor.

### 8. Other things to flag

- The gate: the game test runs the boot tool only. It will pass and shows only that the boot tool still loads the
  store. Whether the port now has it is shown only by her start (the port log line and the store file's size). The
  plan's order already has her start last; say in the FINDINGS entry which of the two shows what. I.
- The port's copy of d3d12_xs.dll in C:\whiwhi-alpha\game is outside the build; the plan copies it by hand with
  hashes checked. scripts/install_port.ps1 does not fit here: it makes a different folder
  (%LOCALAPPDATA%\whiwhi\port) whose start file runs the boot tool (install_port.ps1 24, 110). V.
- Keep the process-attach to exactly the load: no first touch of the PC's Direct3D (pc_d3d12, which loads
  libraries, d3d12_xs.cpp 12760-12809), no measuring switches, nothing on process detach. I.
- Section A's outcome line (boot runs vs port, Map refusal, image+0x13360a3) is rightly not claimed as cause and
  effect; the store change should not be sold as the fix for it. I.

## Sources read

AGENTS.md; WORK\port_test\FLOW-SHADER-STORE.md; weave/d3d12_xs.cpp (1-180, 5494-5613, 6190-6499, 12755-12984);
weave/d3d12_xs.h 60-84; weave/tools/boot_image.cpp 1-710; weave/tools/boot_image.manifest; weave/own_log.hpp;
weave/xmem_start.cpp; weave/own_process.cpp; weave/host_libraries.cpp; weave/console.cpp 440-531;
weave/xcrdapi.cpp 58-82; weave/xgameruntime.cpp 1462-1486; weave/CMakeLists.txt; weave/tests (search, and
test_d3d12_xs.cpp whole); weave/shader_pc.hpp 80-103 (the size of a binding, for the header walk);
scripts/game_test.ps1, run_program.ps1, install_port.ps1, test_common.ps1 (search); measure/ (search);
docs/SEQUENCE.md; docs/INDEX.md 168-175; FINDINGS.md 1-57, 2441-2470, 2729-2743; logs: game-tests
run-20261130-010423 and -010447 (run.err, run.txt), WORK\port_test\port-20261130-010610\run.err,
port-logs 20261129-224408-10500.log; the store folder's listing and the header walk of
translator-5680e1dfa3f29101-1.bin (counts only); Microsoft Learn, "Dynamic-Link Library Best Practices".
