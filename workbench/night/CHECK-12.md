# CHECK-12 - second reader on FLOW-12 (the loader's per-thread calls in the boot tool)

**VERDICT: GO WITH CHANGES** (the facts hold; one real trap in the first-thread skip, two sentences to correct, and stale lines elsewhere to fix in the same change).

Read only. Nothing built, run or committed. Program file read with measure/pe_image.py, look.py, ref.py (read only).

## The program file (point 1) - all MEASURED
1. Header: entry rva 0x56a1ec8 (it calls 0x56a1edc, then jumps to fn 0x56a1d54). Thread-local directory rva 0x6771dd0: 5,248 bytes of
   initial data, zero fill 0, characteristics 0x500000 (= 16-byte alignment), index variable rva 0x6e08b2c, callback list rva 0x6791a18
   = fn 0x55dd4f4, fn 0x55e2ebc, then 0. The plan is right.
2. fn 0x55dd4f4: it returns at once unless edx == 2. The guard byte is block+8 (the block is found through the index variable at
   0x6e08b2c). The list 0x6791960..0x67919e0 starts with a null entry, then holds 15 non-null functions (0x6791968..0x67919d8, end 0x67919e0).
   ref.py: the list is named only at 0x55dd528. So "reason 2 only" is RIGHT. The three example functions match: 0x2212f60 writes
   block+0x468 = 0; 0x169c630 calls an import, then writes block+0x1248; 0x14713b0 clears block+0x130.. and calls fn 0x55dc7f4
   six times. fn 0x55dc7f4 adds an entry to the list at block+0x10 (its destructors, mallocs a new chunk when one holds 0x1e entries).
   So "registers it" in the plan means: it puts its destructors on the per-thread list that fn 0x55e2ebc later runs. Say that.
3. fn 0x55e2ebc acts when edx == 3 or edx == 0, walks the list at block+0x10 backwards, frees each chunk and leaves block+0x10 null.
   "3 or 0" is RIGHT.
4. fn 0x56a1d54: _initterm_e at 0x56a1daa (import slot 0x6794500), _initterm at 0x56a1dcb (slot 0x67944f8). Then 0x56a1fcc gives
   0x5f41000, which holds fn 0x55dd4f4; at 0x56a1e11 that function is called with (0, 2, 0). Note: the FIRST argument is 0, not the
   image base. Then 0x56a1fd4 gives 0x5f42b50 (= fn 0x55e2ebc), and at 0x56a1e34 it is handed to
   api-ms-win-crt-runtime!_register_thread_local_exe_atexit_callback (slot 0x6794520). The order the plan states is RIGHT.
5. The INFERENCE "compiler runtime" can be made firmer. The shape is the MSVC start code that ships as public source with Visual Studio:
   __dyn_tls_init (thread start only, guard, the list of initializers), __dyn_tls_dtor, and the start code making the explicit
   THREAD_ATTACH call after the C++ initializers. That start code makes this call because the first thread gets only PROCESS_ATTACH.
   This supports the skip.

## The weave today (point 2) - CODE
6. tls_seat.cpp 109-115 calls the callbacks once, with reason 1, on the calling thread. Both callbacks ignore 1 (points 2 and 3), so
   today the program's callbacks do nothing in a boot-tool run. Nothing else calls them: grep finds start_thread_callbacks called only in
   boot_image.cpp 475 (connect_imports never starts). The order in boot_image.cpp is: load, prepare and start (468-482), then
   CreateThread(..., CREATE_SUSPENDED, nullptr) at 493-494, then ResumeThread at 520. --same-thread is at 486-491; --no-callbacks
   leaves g_started at 0.
7. HISTORY confirmed: 7a4eed3 (2026-11-26 00:36) whiwhi_thread_block_entry passed on reasons 2 and 3 when g_state was held and
   g_started was set. f1f46af (04:10:58) deletes shell/thread_block.cpp (168 lines). 6854802 / 2d13c3f put in tls_seat.cpp without
   that entry.
8. STALE LINES that say it still happens or name the old DLL. Fix them in the same change, not only thread_block.h:
   loader.hpp 71-73 ("whiwhi_tls.dll") and 80-82 ("and from then on for every thread"); loader.cpp 294 (error text "whiwhi_tls.dll");
   boot_image.cpp 41 ("thread_block.cpp"); docs/BUILD-AND-RUN.md 180-181 ("runs its thread-storage callbacks"); FINDINGS 131-132
   (an old diary line: leave it, but the new entry should name it).

## The linker way (point 3) - CODE / public MSVC knowledge
9. A callback in .CRT$XLB is the documented MSVC way. It sits between the runtime's __xl_a (XLA) and __xl_z (XLZ), and before the
   runtime's own XLC/XLD. Write it as: `#pragma section(".CRT$XLB", long, read)` and
   `extern "C" __declspec(allocate(".CRT$XLB")) const PIMAGE_TLS_CALLBACK whiwhi_seat_thread_callback = seat_thread_callback;`
   plus `#pragma comment(linker, "/INCLUDE:whiwhi_seat_thread_callback")`. Points to keep:
   - On x64 the name has no leading underscore.
   - It must be `extern "C"`: in C++ a const variable at namespace scope is internal, and /INCLUDE would not find it.
   - `_tls_used` is already linked, because of the __declspec(thread) block at tls_seat.cpp 24. `/INCLUDE:_tls_used` is harmless
     but not needed.
   - The pragma acts only in exes that pull in tls_seat.obj. Those are the ones that link loader.obj.
10. Globals: g_state, g_started and g_image are zero-initialized without a constructor, so there is no window before they are set up.
   g_state becomes 2 BEFORE g_image is copied (tls_seat.cpp 94 then 97). Only the g_started == 1 condition (set later, interlocked)
   makes reading g_image safe. Keep that condition; do not test g_state alone.
11. Loader lock: yes, Windows calls an exe's TLS callbacks under the loader lock, as in the port (public documentation; ReactOS
   LdrpInitializeThread calls the exe's TLS last, after the DLLs). The boot exe sits in the loader's list exactly where the program
   sits in the port, so the order (DLLs first, the exe last) is the same too. Threads made with "skip thread attach" (the loader's own
   worker threads) get no callback in either way of starting.
12. Process end (MISSING in the plan). In the port, Windows' loader also calls the exe's TLS callbacks with reason 0 at process end.
   On top, the program's UCRT calls fn 0x55e2ebc itself at exit(), through the registration at 0x56a1e34 (MEASURED import). The plan
   hands on only 2 and 3. The effect is probably nil: the UCRT call empties that thread's list first (point 3). Still, say it in the
   plan, and either hand 0 on as well or write down why not. ExCorvus decides.

## The first-thread skip (point 4)
13. Right in substance (points 4 and 5): the first thread gets PROCESS_ATTACH, and the start code makes the THREAD_ATTACH call itself,
   after the initializers. A suspended thread's loader start (TLS copy, THREAD_ATTACH) runs in that thread when it first runs after
   ResumeThread (INFERENCE, public knowledge). So a store between CreateThread and ResumeThread is race-free.
   - CreateThread is called today with lpThreadId = nullptr: take the id from GetThreadId(thread) or pass &id.
   - Use an interlocked or volatile store.
14. TRAP: thread ids are reused. After the entry thread ends, a later thread may get the same id and would then be skipped wrongly.
   Clear the stored id when that thread's DETACH comes (skip it, then forget it), or match on something unique, not the id alone.
   "Never 3" for the first thread is also INFERENCE: the start code ends through exit() (0x56a1eb7) and so ExitProcess. That holds
   only if the program ends that way.
15. A more exact variant (optional, same effect, MEASURED that both callbacks ignore 1): on the first thread, hand on reason 1
   instead of skipping. Windows' loader gives reason 1 on the program's first thread, not on the tool's main thread. Then
   whiwhi_thread_block_start would not call on the tool's main thread, except with --same-thread. Today's code gives reason 1 to
   the tool's own main thread.

## Who is affected (point 5) - CODE / MEASURED
16. whiwhi_seat goes into whiwhi_weave (CMakeLists.txt 17-19, 105). It reaches list_imports, describe_image, connect_imports,
   boot_image and every test that links whiwhi_weave. In all of these the callback stays idle unless start is called. None of the
   eight shared libraries (xmem, d3d12_xs, xg_xs, AcpHal, xapu, chad, xcrdapi, xgameruntime; lines 22-94) links it or tls_seat.cpp.
   The plan says "14 libraries", but CMakeLists builds 8. The port folder C:\whiwhi-alpha\game holds only game_scarlett_master.exe
   as an exe (listed read only). The port is not changed.

## The record (point 6)
17. Nothing in the record says the per-thread calls are handled since f1f46af. FINDINGS 128-133 (old DLL) said "for every thread
   that starts or ends", then 138-139 and 395-401 replaced the DLL without a word about it. That gap is what the plan found.
   FINDINGS 4788-4804 (the wall) names "sets up the copy's thread-local storage ... itself" as an unmeasured difference. It fits the
   plan and does not contradict it.
18. docs/SEQUENCE.md needs a line under "The weave's own preparation" (73-80, next to "Thread storage index 0 belongs to the program"):
   the program's per-thread start and end. Port: Windows' loader, WHOLE. Boot tool: missing since 2026-11-26 04:10, then handed on by
   the boot exe's own TLS callback (the weave's hand in the loader's place).

## Wording and assumptions (point 7)
19. Plan D, "Threads that already existed ... in the port no such thread exists", is an assumption written as fact. In the port, a
   thread made during a DLL's start (before the program's entry) also gets reason 2 from the loader once it runs. In the boot tool,
   threads made before start (for example during load_image's library loads) get nothing. Write it as "not measured".
   Also A line 21-22, "every thread gets reason 2 and 3": this comes from documentation, not measured in the port.
20. Unload: release (loader.cpp 604-605) comes before VirtualFree (611), but a thread already inside a DETACH callback can still be
   running program code when the image is freed. This matters only at the end of a run; write it down and do not patch it.
21. The plan's wording keeps "the program" throughout, with no "console" for its parts. The new header line for thread_block.h should
   say "the block lives in the exe's own thread-local section" without "console". The plan does not stack on another fix: it puts
   back a lost strand. Nothing simpler is exact: registering the placed image with ntdll's loader would need undocumented calls.
