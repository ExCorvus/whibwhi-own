# RFLAG: the start's flag word - the weave keeps the bit 0x8
Kind: the weave's own answer (OWN in docs\SEQUENCE.md beat 1)

1. The log lines (MEASURED)
   - port 01:35, lines 19-20: "[xgameruntime] InitializeApiImplEx2: the image's flag word is 0xa (it says: a packaged
     app); Windows' own runtime is woken with 0x2 (as an ordinary PC program, which is what the process is for
     Windows)" / "[xgameruntime] InitializeApiImplEx2: Windows' own runtime answered 0x00000000".
   - Line 18 before it: "[xgameruntime] Windows' own runtime: loaded (C:\Windows\System32\xgameruntime.dll)".

2. How often, in which runs (MEASURED)
   - Once per run, in all three: port lines 19-20, boot1 lines 145 and 160, boot2 lines 145 and 160. The same words.

3. What the program asks (MEASURED in the program file, RECORD docs\console-libs\xgameruntime.md 433-458)
   - It starts its runtime: `InitializeApiImplEx2(0x633600002712, 0x65f400001edd, flag word, pointer)`. The flag word
     is the caller's bit 0, plus 0x2 on the first start, plus 0x8 when its own load step chose "the runtime from
     beside me" (state word 0x6e04ea8 = 2, checked at 0x55e2ac2, the bit added at 0x55e2acc).

4. Where it asks from (MEASURED in the program file, read 2026-11-30)
   - fn 0x55e2a70 (the program's own runtime loader; it also holds the program's two `XErrorReport` calls). It first
     calls fn 0x55e29dc, its load step, which decides the state word once:
     a. fn 0x55e2910: `GetModuleFileNameW(NULL)`, cut after the last backslash, add the text at 0x67e2008
        ("xgameruntime.dll"), then `GetFileAttributesW`: does a file of that name lie beside the program file?
     b. only if yes, fn 0x55e28d8: fn 0x55e286c reads, through `RegGetValueW` taken by name from advapi32.dll,
        HKLM\Software\Microsoft\GamingServices value "ForceUseLocalServices" (a DWORD): not zero -> yes. If it is
        zero or missing, fn 0x55e2800 asks `GetPackagesByPackageFamily` (taken by name from kernel32.dll) for
        "Microsoft.WindowsStore_8wekyb3d8bbwe": no such package -> yes as well.
     c. both yes -> state 2: `LoadLibraryExW("xgameruntime.dll", NULL, 0xa00)` (the program's folder and
        System32); otherwise state 1: `LoadLibraryExW(..., 0x800)` (System32 only).
   - So the bit 0x8 says: "my runtime was taken from beside me, local services". The program file names no word
     "packaged" for it.

5. What the program does with the answer (RECORD xgameruntime.md 464-465, V there)
   - A failure is returned upward unchanged and the "runtime is up" bytes at 0x6e04e88 / 0x6e04e89 stay unset.
     Here Windows answered 0x00000000, so the runtime counts as up.

6. The Windows twin
   - The same export of Windows' own runtime, C:\Windows\System32\xgameruntime.dll (version 10.0.26100.9676 on this
     PC, MEASURED). Windows itself, given the word 0xa: the start succeeds, then the package, display mode, speech,
     permanent local storage and network parts are refused in this process with 0x8924010d; given 0x2: four parts
     are given, permanent local storage refused with 0x80004005 (MEASURED with the start test program, RECORD
     FINDINGS 4482-4490).
   - In state 1 (no runtime beside the program) the program would load Windows' runtime directly and pass 0x2
     itself; the weave would not stand there at all (MEASURED by reading fn 0x55e29dc; not run).

7. What the weave answers, and where (CODE)
   - weave\xgameruntime.cpp 1991-2016: if bit 0x8 is set and `WHIWHI_START_AS_PACKAGED` is not 1, the bit is taken
     away and Windows' runtime is woken with the rest; Windows' answer is handed back unchanged.

8. Why (CODE comment 1983-1990, RECORD FINDINGS 4480-4509)
   - Windows does not know the process as a package; woken with 0x8 its runtime refuses every part that hangs on a
     package. ExCorvus's word: "yes, build it please".

9. Is there a fix already? (CODE, MEASURED)
   - This line is itself the fix (2026-11-30, commit d1dc756). It is used in both ways of starting.

10. The record
   - FINDINGS 393-407 and 409-415 (2026-11-26: the load step; "ForceUseLocalServices ... was set on this machine
     with ExCorvus's approval"); FINDINGS 4480-4509; docs\SEQUENCE.md 57-64 and 94-100; docs\INDEX.md 221-227;
     docs\BUILD-AND-RUN.md 175-177; docs\console-libs\xgameruntime.md 12-18, 433-465.
   - Missing in the record: the second way to state 2 (no Store package, step 4b). The record names only the
     registry value.

11. Port only? (MEASURED)
   - No. In the port the program file is C:\whiwhi-alpha\game\game_scarlett_master.exe with the weave's
     xgameruntime.dll beside it (present, MEASURED). In the boot runs `GetModuleFileNameW(NULL)` gives the boot
     tool's path in its work folder, where the weave's xgameruntime.dll also lies (CODE boot_image.cpp 441-449:
     the program's path is only set when WHIWHI_PEB_GAME=1). The original installation has no xgameruntime.dll
     beside its program file (MEASURED: not there).
   - On this PC today: ForceUseLocalServices = 1; the Store package is there for this user (MEASURED, read only).

12. Data points still missing
   - The meaning of 0x8 for Windows' runtime is known only from what it then refuses; Windows' documentation for
     the word was not read.
   - What Windows answers inside the four parts it now gives is not logged.
   - The log line's words "(it says: a packaged app)", the weave's comment 1983-1985, FINDINGS 4484 and
     xgameruntime.md 457 call the bit "packaged app". The program file shows "runtime from beside me" (4c). Those
     texts rest on an interpretation (INFERENCE that the label is wrong; the conditions are MEASURED).

13. At the source, or stacked?
   - STACKED, in three layers. (1) The weave places a library named like Windows' runtime beside the program, so
     that it stands in front of Windows' runtime for the parts it answers itself (user, saves, permanent storage,
     title number, network front). (2) So that the program takes that library, the PC's switch
     ForceUseLocalServices was set to 1 (2026-11-26). (3) Because of (1) and (2) the program truthfully says 0x8,
     and the weave takes the bit away again before Windows hears it (2026-11-30).
   - The source is the program's load step (fn 0x55e29dc): there the program asks Windows two questions (a file
     beside me, the switch) and Windows answers both truthfully. The weave does not answer them.
   - INFERENCE: the bit follows from the weave's choice to stand in front of the whole runtime; the source to
     look at is which of the runtime's parts really need the weave in front, not the bit.
