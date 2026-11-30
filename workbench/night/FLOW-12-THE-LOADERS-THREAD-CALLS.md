# Night step 12 - the test tool calls the program's per-thread start and end, as Windows' loader does (boot tool only)

Written 2026-11-30 ~08:05 during the night. For the second reader, then for her.

## A. What is measured
- The user-interface wall (fault at image+0x161b994) stands only in the boot tool's way: all 88 boot-tool runs that came as far
  as the save container 'Player' fell there; none of the five port starts did (FINDINGS 2026-11-30 "the user-interface wall
  stands only in the test tool's way of starting"). Which boot-only difference brings it: not known so far.
- The program file (read now, read only): its thread-local storage directory (rva 0x6771dd0) has 5,248 bytes of initial data,
  no zero fill, alignment 16, and TWO callbacks (list at 0x6791a18):
  - fn 0x55dd4f4: acts only when the reason is 2 (a thread starts). If the thread's byte at block+8 is not 1, it sets it and
    calls the 15 functions listed at 0x6791968..0x67919e0, one after the other. Each writes the thread's own block (e.g.
    fn 0x2212f60 sets block+0x468 to 0; fn 0x14713b0 builds a structure from block+0x130 and registers it; fn 0x169c630 seeds
    a number at block+0x1248 from QueryPerformanceCounter). The list is referenced from nowhere else in the program.
  - fn 0x55e2ebc: acts when the reason is 3 (a thread ends) or 0 (the process ends): runs the list kept at block+0x10.
  - The program's start code (entry +0x56a1ec8 -> fn 0x56a1d54) calls the first callback itself once, for its first thread,
    with reason 2 (0x56a1deb-0x56a1e11).
  (By their shape these are the compiler runtime's per-thread construction and destruction of thread-local objects. INFERENCE.)
- So on every OTHER thread the 15 run only if someone calls the callback with reason 2 when the thread starts. Public PE format
  documentation (Microsoft, "The .tls section", "TLS callback functions"): Windows' loader calls a module's TLS callbacks with
  DLL_PROCESS_ATTACH, DLL_THREAD_ATTACH, DLL_THREAD_DETACH and DLL_PROCESS_DETACH. In the port the program is the module
  Windows loaded, so every thread gets reason 2 and 3.
- In the boot tool the program is placed by the weave, so Windows' loader does not know its callbacks. CODE:
  weave/tls_seat.cpp whiwhi_thread_block_start (109-115) calls them ONCE, with reason 1, on one thread; nothing calls them when
  a thread starts or ends. weave/thread_block.h 50-51 still says: "from then on they are also called for every thread that
  starts or ends". HISTORY: the first block library (commit 7a4eed3, 2026-11-26 00:36, shell/thread_block.cpp, its entry
  whiwhi_thread_block_entry) did call them with reason 2 and 3 for every thread; commit f1f46af (2026-11-26 04:10, "Remove the
  separate TLS DLL: the block now lives in the exe") moved the block into the exe and that part was lost.
- So since 2026-11-26 04:10, in every boot-tool run, every thread of the program except its first has run without its 15
  per-thread constructions. Whether that is what brings the wall: NOT known; only a run shows it.

## B. The flow as pushes, and where the weave sits
1. A thread is created (by the program, by Windows' thread pool, by the driver, ...). Windows makes the thread's storage blocks
   for every module its loader knows; boot_image.exe's block is copied from its template, which tls_seat.cpp wrote with the
   program's initial data (unchanged).
2. Windows' loader calls every known module's TLS callbacks with DLL_THREAD_ATTACH - among them boot_image.exe's.
3. NEW: boot_image.exe's own callback (tls_seat.cpp) hands the same call on to the program's callbacks: (image base, 2, null).
   The program's fn 0x55dd4f4 then builds its 15 per-thread objects in that thread's block, as in the port.
4. At the thread's end Windows calls DLL_THREAD_DETACH; boot_image.exe's callback hands it on (reason 3); the program's
   fn 0x55e2ebc runs its list.
The weave sits in boot_image.exe's TLS callback: it stands where Windows' loader stands for a module, for the program it placed.
It adds nothing of its own: the reasons and the order are Windows'.

## C. The change (weave/tls_seat.cpp only; boot tool and tools; NOT in the port's libraries)
- A TLS callback of the exe's own: `void NTAPI seat_thread_callback(PVOID, DWORD reason, PVOID)`; for DLL_THREAD_ATTACH and
  DLL_THREAD_DETACH, when the block is held (g_state == 2) and the image was started (g_started == 1) and it has callbacks, call
  each with (image base, reason, null) - the same conditions as the first library (7a4eed3) had.
- Registered in the exe's TLS callback list (section .CRT$XLB, kept with a linker /INCLUDE so it is not dropped).
- The program's FIRST thread is skipped (both reasons). In the port that thread is the process's first thread: Windows' loader
  gives it reason 1, never 2 or 3, and the program's start code builds its per-thread objects itself, AFTER the program's
  global constructors have run (fn 0x56a1d54: the two constructor lists at 0x56a1d9c-0x56a1dcb come before the call at
  0x56a1e11). In the boot tool that thread is a new thread made by the tool (boot_image.cpp 493-494, CREATE_SUSPENDED), so
  Windows would give it reason 2 when it first runs - before those constructors. So the tool tells tls_seat that thread's id
  (a new `whiwhi_thread_block_first_thread(id)`, called between CreateThread and ResumeThread, race-free while it is
  suspended) and the callback leaves that one thread alone. With --same-thread nothing is skipped (that thread existed before).
- whiwhi_thread_block_start unchanged (reason 1, once). thread_block.h then is true again; its line 1 "Interface of
  whiwhi_tls.dll" corrected to say the block lives in the exe.
- tests/test_thread_storage.cpp: one check with a callback list: after claim and start, a new thread's start and end reach the
  callback with 2 and 3, on that thread (a piece test, not proof - rule 11).
- whiwhi_seat is linked only into exes (whiwhi_weave -> boot_image, connect_imports, tools, tests); none of the port's 14
  libraries links it (weave/CMakeLists.txt 22-94). The port is not changed.

## D. What may follow, said before
- The boot runs' threads get the program's per-thread objects, as in the port. The wall may stay (then it is not this: written
  down, nothing patched) or move.
- These calls run under Windows' loader lock, as they do in the port.
- Threads that existed before the program was started (the boot tool's own) do not get reason 2 for the program - as in the port,
  where no thread exists before the program.
- Threads that already existed when the program was started and later run its code (for example a Windows thread-pool thread
  made earlier) still miss the program's per-thread objects - as before; in the port no such thread exists. Not changed here.
- If the skip of the first thread were missing, the byte at block+8 would make the program's own second call do nothing, so the
  objects would be built once, but before the global constructors: that is why the skip is part of the change.

## E. Test
- weave\build.cmd (27 tests, test_thread_storage with the new check), game test with -Show (I start it, visible, one run).
  PASS -> commit (tls_seat.cpp, thread_block.h, tools/boot_image.cpp, tests/test_thread_storage.cpp), push, FINDINGS entry +
  SEQUENCE. The port's folder is not touched (no library changes).
- One line in the boot tool's log says it: "[boot] the program's per-thread start and end are handed on for every thread but
  its first (as Windows' loader does for a module it loaded)", so a run's log shows the way it ran.

## G. Taken from the reader (CHECK-12.md, GO WITH CHANGES), before building
- Thread ids are used again: the program's first thread is skipped only at its START; its END is handed on (reason 3, as
  Windows' loader gives a module's first thread when it ends without ending the process), and then its id is forgotten. The id
  is taken with GetThreadId between CreateThread (suspended) and ResumeThread, stored interlocked.
- Process end (reason 0): Windows' loader also gives a module's callbacks reason 0 when the process ends; the program's runtime
  runs fn 0x55e2ebc itself at exit (registered at 0x56a1e34), which empties that thread's list first. Reason 0 is NOT handed on
  in this step (its effect would be nil, and at the end of a run the image may already be given back); ExCorvus decides.
- Optional variant not taken (her decision): give reason 1 on the program's first thread instead of on the tool's main thread.
  Both callbacks ignore reason 1 (MEASURED), so it changes nothing in a run.
- Corrected sentences: "in the port no such thread exists" -> NOT measured (in the port a thread made while a library starts,
  before the program's entry, also gets reason 2 once it runs; in the boot tool threads made before the start get nothing);
  "in the port every thread gets reason 2 and 3" -> by Microsoft's public documentation, not measured in a port run.
- fn 0x55dc7f4 (called by the 15) puts each object's destructor on the thread's list at block+0x10, which fn 0x55e2ebc runs.
- The stale lines fixed in the same change: weave/loader.hpp 71-73 and 80-82, loader.cpp 294, tools/boot_image.cpp 39-43,
  thread_block.h 1-6 and 50-51, tls_seat.cpp 3; docs/BUILD-AND-RUN.md 180-181; docs/SEQUENCE.md one line under "The weave's own
  preparation".
- Linker: `#pragma section(".CRT$XLB", long, read)`, `extern "C" __declspec(allocate(".CRT$XLB")) const PIMAGE_TLS_CALLBACK
  whiwhi_seat_thread_callback = ...;`, `#pragma comment(linker, "/INCLUDE:whiwhi_seat_thread_callback")` (x64: no underscore).
  The condition is g_started == 1 (set after g_image is copied), never g_state alone.
- The weave builds eight shared libraries (weave/CMakeLists.txt 22-94); none links whiwhi_seat. The port's folder is not changed.
- Written down, not patched: a thread already inside its end call can still be running the program's code when the image is
  given back at the very end of a run (loader.cpp 604-611).