# The shader store in both ways of starting: the whole road (draft for ExCorvus, NOTHING BUILT) - 2026-11-30 ~01:20

## Her words
- "i started it, and it feels like progressing backwards again, i started it with the script first and then the exe. the
  script worked better than the one in the install"
- "did you write the fixes into the script instead of the code again?"
- "the shaders draw the first frame..."
- Standing rule (AGENTS.md rule 5): the weave keeps the PC shaders it writes in a store and "loads it before the game's
  entry thread starts, because the time shaders take to be written falls on time the game's own clock already counts".

## A. Today (measured 2026-11-30 01:04-01:06)
- The boot tool (weave/tools/boot_image.cpp 518-527): after the program's imports are connected (d3d12_xs.dll among
  them) and before it resumes the entry thread, it calls the graphics library's export `whiwhi_d3d12_load_shader_store`.
  Game test 01:04 / 01:04, both runs: "[shader store] loaded 6565 written shaders (3130 of them refusals ...) in 0.02 s,
  before the program starts".
- The port (the program file started by Windows itself): nobody calls it. d3d12_xs.cpp has no DllMain; the export is
  called only by the boot tool (grep; d3d12_xs.cpp 6229 says so: "called by the boot tool"). Both port logs (22:44 and
  01:06) have no shader store line. So every PC shader is written again while the program's clock runs. The port still
  writes new records into the store: the store file translator-5680e1dfa3f29101-1.bin was last written at 01:06:22,
  during the port's run. CORRECTED after the second reader: the loader keeps EVERY record (g_translated is an
  unordered_multimap, d3d12_xs.cpp 6214, 6480; lookups walk equal_range, 6380/6399). The reader counted the record
  headers (counts only): 8,509 records of 1,944 different shaders; before 01:06 there were 6,565 records of the same
  1,944; the port run of 01:06 added exactly 1,944, none new. So the port wrote EVERY shader again on its clock; the
  boot runs of 01:04 wrote none.
- Outcome, side by side (not claimed as cause and effect): the boot runs never meet the weave's Map refusal of a placed
  texture and end at the user-interface fault image+0x161b994; the port meets that refusal (256 x 1, format 2) and falls
  right after it at image+0x13360a3 (the same as 22:44), crash note "Game Running", frame 39.
- Everything else the boot tool does, read in boot_image.cpp main (341-590) and own_process.cpp / xmem_start.cpp:
  - the package drive G:, the storage folder: the port gives the same answers (set_package_root from the program's
    folder; xcrdapi and xgameruntime fall back to the program file's folder when WHIWHI_GAME_DIR is not set);
  - the screen's own pixels: the boot tool's manifest, the port's SetProcessDpiAwarenessContext (taken in both port logs);
  - thread storage and its callbacks, relocations, imports: the boot tool's own loader does what Windows' loader does
    for the port;
  - the breakpoint stubs (loader.cpp 472 nop_loader_stubs, rule 4): only in the boot tool's own copy; in the port the
    program is Windows' copy and is not changed. Not seen to matter in the port so far (its stops are access faults);
  - fault report, call ledger, watchpoint, the watchdog read-out, the time limit, the end reports: measuring only.
  So the shader store is the one piece of the program's own road that lives only in the boot tool.

## B. The road with the fix (proposed)
- The graphics library loads its own store at its own start: in d3d12_xs.dll's process-attach (a DllMain of its own),
  which Windows' loader runs before the program's entry point in the port, and which the boot tool's loader runs while it
  connects the program's imports, also before the entry thread. Both ways then have the store "before the game's entry
  thread starts" (rule 5), from the library both carry.
- The boot tool's call (518-527) is taken out: the boot tool only measures. (Alternative, if she prefers: keep the export
  and make the load happen once only, so the boot tool's call does nothing.)
- Under the loader lock only: open and read one file, fill the library's own table, write one log line. No library is
  loaded, no thread started or waited for.
- Expected in the port log: the "[shader store] loaded ..." line; fewer shaders written on the program's clock. What
  the program does after that is measured, not guessed: whether the first pictures come sooner, whether the Map refusal
  and the fault at image+0x13360a3 still come. A failure stays standing and is written down.

## C. What changes
- weave/d3d12_xs.cpp: a process-attach that calls `load_shader_store()`; the comment at 6226-6237 ("called by the boot
  tool"); the log text "before the program starts" stays true.
- weave/tools/boot_image.cpp 518-527: the call taken out (or kept as a no-op, see B).
- Docs in the same commits: docs/SEQUENCE.md (the weave's own preparation, "The shader store is loaded": by its own
  library, in both ways), FINDINGS (entry + Current state), weave/README.md if it names the boot tool for it,
  docs/SHADER-TRANSLATOR.md if it does, docs/INDEX.md if it does.
- Order: the game test (her hand) on the exact build -> commits -> the port's d3d12_xs.dll copied by hand, hashes checked
  -> her port start.

## D. For the second reader
1. Is a process-attach in d3d12_xs.dll safe for what load_shader_store and store::open_path do (CRT, files, locks, the
   weave's own log in the port: is it ready when d3d12_xs.dll's process-attach runs)?
2. Does anything rely on the boot tool's moment of the load (time bases, the game test's judge, measure/, tests)?
3. Is the list in A complete: anything else of the program's own road that only the boot tool gives?
4. Which of the 27 tests touch the store or the export?
5. The store file written by the port (01:06:22): any risk in the records it added (kept twice, a record not whole)?
6. Which doc lines change?
7. Wording: "Windows console", never plain console/Xbox as a label for the program's parts.

## E. The second reader (WORK\port_test\CHECK-SHADER-STORE.md, Opus, read only): GO WITH CHANGES - all taken
Checked by me after it: g_translated is std::unordered_multimap (d3d12_xs.cpp 6214) -> the reader is right.
1. A corrected (above). Also only the boot tool has: its manifest's "made for Windows 10 and 11" (boot_image.manifest
   13-18); the port has only the screen-pixels statement. Whether it matters: U. A separate question for ExCorvus, later.
2. The process-attach catches every error (also out of memory on the 32 MB file) and always returns TRUE to Windows' loader:
   a failed load must not stop the port from starting (then shaders are written on the clock, as today).
3. One road: the boot tool's call (518-527) and the export whiwhi_d3d12_load_shader_store (d3d12_xs.cpp ~12967, d3d12_xs.h
   71-75) are taken out; load_shader_store has no once-guard, a second call would put every record in memory twice.
4. Reading the port's result: a plain port run prints no "[pipeline flow]" totals. Measure the store file's size before and
   after her start (01:06: +1,944 records); look for the "[shader store] loaded" line in the port log. The game test runs
   only the boot tool and cannot show what changes in the port.
5. Docs: d3d12_xs.h 71-75 (also its "one file per build", out of date since the store is named by the translator),
   d3d12_xs.cpp 6229, boot_image.cpp 518-527, SEQUENCE.md 73-77, INDEX.md 172-173, FINDINGS entry + Current state.
   The three code files are built and game-tested together, then committed one file per commit and pushed with the docs.
6. Smaller: test_d3d12_xs and the connect_imports tool load the library and would now read the store too (nothing breaks);
   a record cut off by a dying process would hide every later record (the file is whole today); the load line counts
   records (8,509), not different shaders (1,944). Wording: "the port gives the same answers" -> "the port has the same".

## F. Built 2026-11-30 ~01:30 (ExCorvus: "build it")
- weave/d3d12_xs.cpp: DllMain (extern "C", end of file) loads the store at DLL_PROCESS_ATTACH, catches every error, always
  returns TRUE; load_shader_store lets go of store::lock and g_translated_lock on every way out (an exception rethrown
  after the release); the export whiwhi_d3d12_load_shader_store removed; the store comment says who loads it now.
- weave/d3d12_xs.h: the export's declaration removed (with its out-of-date "one file per build").
- weave/tools/boot_image.cpp: the call removed; a two-line comment says the library loads it itself.
- No reference to the export left anywhere in the repository (grep).
- weave\build.cmd: 27/27. In the test log (test_d3d12_xs loads the library): "[shader store] loaded 8509 written shaders
  (4205 of them refusals ...) in 0.02 s, before the program starts" -> DllMain runs. Translator hash unchanged
  (translator-5680e1dfa3f29101-1.bin), so the store stays valid.
- Next: the game test by her hand; then commits; then the port's d3d12_xs.dll; store size noted before her port start.
