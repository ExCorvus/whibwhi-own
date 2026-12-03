# The executable (ExCorvus, 2026-11-29 ~02:00) - FLOW FIRST, nothing built

ExCorvus: "we are treading along the threads for too long now. we have already mapped what the shell does. what you must
write is not a script, but an executable. but slowly". Before: "a script is just a different language for code than
a shell"; "you have become the weaver. with this script".

## What exists today (looked up)
- weave/tools/boot_image.cpp -> boot_image.exe: a TOOL. Arguments: image file, folder with the image's own
  libraries, --seconds N (default 120), --no-callbacks, --same-thread. It reads the exe into memory, connects its
  imports (HostLibraries: beside the process first, special cases GameInput/FidelityFX, then Windows + added folder),
  answers G:\ from the installation, starts the entry thread, reports faults, reads the watchdog (read only), ends
  the run after N seconds. Log to stderr; ledgers and measuring switched by environment variables.
- Everything else a run needs is done by scripts around it: which libraries stand beside it (work folder, copy rule
  'the installation ships it itself'), priority, log file, record (run.txt), game-folder-unchanged check, T: check,
  port folder + start.ps1/start.cmd (scripts/install_port.ps1).

## The executable: one program that is started, and does the start itself (steps for ExCorvus's check)
 1. It is started (double-click, shortcut, or by the test). Nothing has to be prepared around it each time.
 2. It knows where the installation is (written down once, when the port is installed; else it asks/says so).
 3. It checks what it needs and says in plain words what is missing: installation, T:, the weave's libraries beside
    itself, the PC graphics library, the sound libraries.
 4. Its own process: normal priority set by itself; its own log file; nothing switched off, no window moved.
 5. Who answers which library is decided INSIDE it, one rule in one place (today split between loader and script):
    the installation's own library when the installation ships it; the weave's for the Windows console's system
    libraries; Windows for everything Windows has.
 6. It reads the original exe from the installation into memory, unchanged, and connects it (today's boot tool).
 7. It starts the program's entry thread and stays as long as the program runs (no time limit by itself).
 8. When the program ends or stops, it writes the record itself (what today run.txt + the log hold).
 9. The test uses THE SAME executable with a switch for a time limit and for the measuring notes: the test tests
    the real thing. A script may then only read the record and judge it.
What does NOT move into it: building the weave, building the PC libraries (vkd3d, FFmpeg, AMD address library),
measuring the installation (measure/), commits. Those stay tools beside it.

## Slowly: order
 A. This flow checked by ExCorvus.
 B. Smallest first piece: the executable exists and does steps 4-8 for a run as today's (boot tool grown into it or
    a new small program using the same code - to decide), started by hand; game test still judges.
 C. Step 5 (who answers) into the loader. D. Steps 2-3 (installation known, plain messages). E. Test on the same
    executable; scripts shrink to judge + build.
Open for ExCorvus: its name (public-facing).

## ExCorvus 2026-11-29 ~02:35: "before we overthin... we have done a lot of work from in... could it be just that... we need to use the original executable of the game?"
My reading (to confirm with her): the thing that is started is the game's own exe, as the process's own program;
Windows itself places it, connects its libraries, gives it its thread storage, runs its entry - no boot tool.
Looked up / measured (read-only):
- The exe is an ordinary 64-bit Windows program file: machine 0x8664, subsystem 2 (Windows GUI), OS version 6.0.
- It imports 68 libraries: Windows' own (api-ms-*, ext-ms-win-rtcore-ntuser-*, advapi32, bcrypt, mfplat, mfreadwrite,
  winhttp, ws2_32, msvcp140, vcruntime140(_1), gameinput), the installation's own (bink2scarlett, libhttpclient.gdk,
  xboxbvhbuilder, amd_fidelityfx_loader_xbox) and seven Windows-console system libraries (acphal, chad, d3d12_xs,
  xapu, xcrdapi, xg_xs, xmem) = exactly the ones the weave builds under those names.
- Pieces of the weave that exist ONLY because the exe is not the process's own program today: the whole loader
  (place, connect, protections, exception table, TLS callbacks, entry thread), tls_seat (to get storage index 0, which
  Windows gives the main program by itself), GetModuleHandle(NULL) answered in Windows' place, the main-program path
  (FINDINGS 2026-11-26: the program takes its install folder from GetModuleFileNameW(NULL); WHIWHI_PEB_GAME), the DPI
  manifest on the boot tool.
- What needs care: (1) Windows looks for libraries beside the exe first = her read-only game folder; (2) the program
  looks for xgameruntime.dll beside the exe and otherwise takes System32's = Windows' real Xbox runtime on HER
  signed-in account (she forbade that) -> NO blind try; (3) the answers the weave gives in place of single Windows
  functions (G: drive, window without frame, network refusals, VirtualFree) are chosen today while the weave
  connects imports; (4) the installation's own C++ runtime copies clashed with the weave's libraries (measured
  earlier, cause not known). Earlier (2026-11-26) a work folder with links to the game folder's entries was used and
  then dropped; a link to the exe (same file, no copy) beside the weave's libraries would answer (1) and (2).
- Never tried in this project: starting the exe itself. Nothing built.
## ExCorvus 2026-11-29 ~02:45 (verbatim)
- "can we not "install" it. with our code applied and place the executable inside it?"
- "yes, the port folder becomes the real installation. i was a bit wrong again. not the executable is the web, the
  entire software is. the executable is the key"
Decided by her: the port folder becomes the real installation; the original exe itself is what is started.
Not yet answered by her: how the exe (and the installation's own libraries) get into the port folder - link or
copy; and whether 'the entire software' means the whole installation (archives too) lies in the port folder, or
the archives stay in her game folder and are reached as G: as today. ASK, do not assume.
Theory wording to change with her word (public texts): README / docs/CODEWEB-THEORY.md say the program/executable
is the web; her correction: the entire software is the web, the executable is the key.
## ExCorvus 2026-11-29 ~02:55: "no we must have the full actual installation. but it should be on my C drive... tho i think there already are a few"
Decided by her: the real installation is the FULL installation, on C:.
Looked for existing ones on C: (read-only, 2026-11-29 ~03:00):
- C:\XboxGames\GTA6.Xbox.v1.0.2.1 - her game copy (109 files, 208.6 GB). Read-only rule.
- C:\whiwhi-alpha\game - a second FULL, separate copy (not links): same names and sizes as her copy (0 listing
  differences), exe identical by hash, made 2026-11-24. Beside it: shell\ (14 files), build\ (164), logs\ (5),
  run.ps1 / run_alpha_old.ps1 of 2026-11-26 ("Starts the game from this folder's copy, inside this folder's shell";
  boot_image from shell\, already with DISABLE_RTSS_LAYER / DISABLE_VULKAN_OBS_CAPTURE). This project's own early
  alpha; not in my records until now.
- C:\Users\<user>\AppData\Local\Temp\opencode\boot_b*-work: 174 leftover work folders of 2026-11-26; e.g. b51-work
  = old weave binaries + 31 hard links + 2 junctions to her game folder's entries. Links, not copies. Her exe has
  14 names because of them. NOT cleaned: needs her word, and junctions must be removed as junctions (never a
  recursive delete through them).
- %LOCALAPPDATA%\whiwhi\port - the weave-only port folder of scripts/install_port.ps1.
- C: has 668 GB free.
The installation ships beside its exe: amd_fidelityfx_loader_xbox, amd_fidelityfx_upscaler_xbox, Bink2Scarlett,
libHttpClient.GDK, XboxBvhBuilder, XCurl, and its own C++ runtime copies (msvcp140*, vcruntime140*, concrt140,
vccorlib140, vcomp140). With the exe started from its folder Windows takes those runtime copies for the whole
process - the weave's libraries faulted with them earlier (BUILD-AND-RUN; cause to look up before building).
## ExCorvus 2026-11-29 ~03:05 (verbatim): "second copy yes, the name is correct too. we have found an error there. and then we fixed it correctly. we followed along the web, measured every corner of it and now we are at the place where we can tie it together"
DECIDED: the real installation = C:\whiwhi-alpha\game (the full second copy); the folder keeps its name.

### THE FLOW with the exe as the key (written for her check; NOTHING built, NOTHING run)
Install, once:  build the weave and the PC libraries (as today) -> put the weave's libraries BESIDE the exe in
  C:\whiwhi-alpha\game. No file of the game is changed; files are only added beside them.
Start:  the exe itself.
 1. Windows makes the process with the exe as its own program: places it, thread storage (index 0 by itself), main
    program name and folder by itself.
 2. Windows connects every library the exe names: Windows' own from Windows; the installation's own from beside
    the exe (video, AMD loader + upscaler, http, BVH builder, its C++ runtime copies); the seven Windows-console
    system libraries = the weave's, from beside the exe.
 3. Each weave library gets its start-up moment from Windows BEFORE the program's first instruction (the program's
    clock does not count yet): here the weave does what the boot tool did before the entry thread - shader store,
    heap memory, its own log file, fault report, and attaching the answers it gives in place of single Windows
    functions.
 4. Windows runs the program's entry. From here on everything is as today: call by call.
 5. The program asks for xgameruntime.dll beside itself -> finds the weave's (registry ForceUseLocalServices = 1 on
    this PC, checked 03:05). Never Windows' real one.
 6. The weave writes its record itself; a script only reads it and judges.
What falls away: boot_image's loader work, tls_seat, GetModuleHandle(NULL) answer, main-program path, the DPI
manifest on a tool, the run script's 'place the build in a work folder'.
OPEN POINTS (each needs her word; ask ONE at a time):
 A. C++ runtime. Installation ships 14.29 beside the exe; Windows has 14.52; the weave is built with 14.52 and nine
    of its libraries lean on the shared runtime (AcpHal, d3d12core, d3d12_xs, whiwhi_addr, xapu, xcrdapi,
    xgameruntime, xmem use MSVCP140; chad, d3d12_vk, opus, xg_xs, XboxBvhBuilder only VCRUNTIME140). FINDINGS
    2026-11-26: with the installation's copies the weave's libraries got an older runtime than built for, a lock
    read address 0. Since then the PROGRAM has been running on Windows' newer runtime, not on its own. Ways:
    (1) the weave's libraries carry their own runtime inside (built static) - installation stays exactly as
    shipped, program gets its own runtime back; to check: nothing C++-shaped crosses between weave libraries;
    vkd3d/whiwhi_addr builds too. (2) take the installation's runtime copies out of the real installation -
    as today, but the installation is no longer whole.  Recommendation (1).
 B. Network. Today the refusals are given while the boot tool connects the exe's imports. Started by Windows, the
    installation's own http library would reach Windows' network for real. Must be closed BEFORE the first start:
    the weave attaches its refusals at step 3; as a safety net a Windows firewall rule for this exe (system
    setting, admin, hers to decide) = Windows itself gives the 'no network' answer.
 C. The single Windows functions answered in Windows' place (G: drive file calls, frameless window, VirtualFree ->
    memory library, GameInput -> 4.0, AMD loader -> driver's library): today chosen at connect time. With Windows
    connecting: either the weave re-points those entries of the exe's import table at step 3 (the table Windows
    itself fills; not program code), or Windows is made to give the answer itself where it can (G: as a real
    drive letter like T:; GameInput/AMD: the installation now has its own loader beside it - is the swap still
    wanted?). nop_loader_stubs (rule 4) moves to step 3 unchanged.
 D. Tests: game_test starts the exe in C:\whiwhi-alpha\game; her copy in C:\XboxGames stays the untouched
    reference for measure/. AGENTS/BUILD-AND-RUN/install_port wording ('nothing of the game is copied',
    'game folder read-only') to be rewritten with her.
## ExCorvus 2026-11-29 ~02:15 (verbatim): "our libraries. our runtime"  -> point A decided: way (1)
DONE 02:20 (built, NOT committed, no run yet):
- weave/CMakeLists.txt: CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded (comment with her words) -> every weave library,
  tool and test carries its own runtime; weave\build.cmd 27/27.
- scripts/setup_addrlib.ps1 (MultiThreaded, /MT), scripts/setup_opus.ps1 (-DOPUS_STATIC_RUNTIME=ON),
  scripts/install_port.ps1 (meson -Db_vscrt=mt, also 'configure' for an existing build folder),
  docs/BUILD-AND-RUN.md (meson line). vkd3d-xbox rebuilt with `meson configure build -Db_vscrt=mt` (no source
  change in the fork); opus.dll, whiwhi_addr.dll rebuilt by their scripts; all copied to weave\build.
- Checked with dumpbin: none of the 15 libraries in weave\build asks for msvcp140 / vcruntime140 / concrt / vcomp.
- Between weave libraries only C-shaped functions cross (whiwhi_d3d12_*, whiwhi_xmem_*, whiwhi_addr_*,
  vkd3d_xbox_*), nothing C++-shaped.
TO DO: one game test (two runs, still through the boot tool) on this build -> commit CMakeLists + the scripts
(also the bare run script of 01:50). Then point B (network) with her, then C.
## For the docs, once the exe start works (ExCorvus 2026-11-29 ~02:35, her word given)
- The split: the exe in the real installation is how the program runs; the boot tool is how we measure
  ("not it wasn't wasted at all, it was a measurement tool").
- She wants a sarcastic remark with it "about us definitely finding that out and planning it by ourselves". Draft:
  "Starting the exe by itself was, of course, the plan from the very first day, and certainly not something we
  noticed after a thousand commits spent teaching our own tool to do what Windows does when you double-click."
- Place: docs/BUILD-AND-RUN.md (how to run) and the boot_image line in weave/README.md. Show her the wording first.

## Safety check before the first exe start (2026-11-29 ~02:50) - HELD, waiting for ExCorvus
- Confirmed: registry ForceUseLocalServices = 1; the program loads xgameruntime.dll with the application folder
  first when the file is beside the exe (FINDINGS 2026-11-26) -> it takes the weave's. None of the installation's
  own libraries names xgameruntime.dll (dumpbin: http -> winhttp/crypt32/advapi32, video -> xmem/XAudio2_9,
  builder and upscaler -> d3d12_xs/xmem).
- NOT confirmed: the weave's runtime hands some questions on to Windows' own runtime (base object, system,
  package, display, accessibility, launch; Initialize*). Until now that ran in a process whose program folder had
  NO MicrosoftGame.Config (test work folder holds only the build). Started from the real installation, the title's
  identity file is beside the exe -> Windows' runtime sees the title for the first time ON HER SIGNED-IN ACCOUNT.
  Measured only on the local account 'claude' (runs with -Identity, 2026-11-28 21:06; probe with config: Gaming
  Services connected once by itself). The firewall rule covers the exe only, not Windows' Gaming Services.
- So: first exe start on the account 'claude' (no Xbox account), or her explicit word for her own account.
  The account's password is not kept anywhere (as promised) - she has to give it again or start it there herself.

## FIRST START OF THE EXE ITSELF (2026-11-29 02:40, account 'claude', run C:\Users\Public\claude_probe\runs\exe-20261129-024024)
- Before: import check (Temp exe_start_imports.txt): all 68 libraries; every file library (7 weave, 5 installation
  incl. its own msvcp140/vcruntime140) exports everything the exe asks; the rest are Windows API sets.
- Installed: 14 weave DLLs copied beside the exe in C:\whiwhi-alpha\game (list + hashes C:\whiwhi-alpha\weave_files.txt;
  XboxBvhBuilder.dll stayed the installation's own); installation files unchanged (109, 0 differences), exe hash same.
- weave/xcrdapi.cpp (UNCOMMITTED): game_folder() = WHIWHI_GAME_DIR, else the folder of the process's own program
  file (was a fixed path). Build 27/27.
- Start script C:\Users\Public\claude_probe\exe_start.ps1 (nothing set; stderr kept; ends the process at the time
  limit); started through a console window with runas /user:claude (she types the password there).
- RESULT: Windows started the exe and connected everything; the program ran ~1 s through the weave's libraries:
  D3D12ConfigureVirtualMemoryX, Windows' runtime loaded + InitializeApiImplEx2 0x0, base object, XNetworking held,
  XUser (weave's own) + change registration, storage factory + staging size, then base object / {973a344e} /
  system interface x3 / provider {b884675d-b738-4a9c-815d-9a9a1e0c6c9b} -> 'not measured ... E_NOINTERFACE'.
  Then the process ended BY ITSELF, exit code 0x80000003 (a breakpoint). No Windows error box record (event log).
- Different from every boot-tool run: (a) no OpenFile "G:\appdata0.rpf" after the storage set-up (boot runs open
  the archives right there); (b) {b884675d} is asked - never asked in boot-tool runs (0 lines). Looked up:
  docs/console-libs/xgameruntime.md 3.11: one entry point fn 0x55dea0c, method +0x18 fills a caller buffer, result
  not tested; called in fn 0x2478440 at 0x2478635 only when byte 0xa9438f4 == 1 (read 02:50: cmp at 0x24785cd, jne
  0x247869e); night survey: 0x90-byte struct, +8 host OS version (analytics-info shape). D3D12XboxCreateDevice was
  NOT logged before it, so the question may come from another caller - not read.
- Known answers the boot tool gave that Windows' start does not: G: drive file calls (console.cpp shim), the
  breakpoint stubs (nop_loader_stubs, rule 4), window, VirtualFree, GameInput redist, AMD loader swap, network
  refusals. WHICH one is the stop is NOT measured: without the boot tool there is no fault report.
- NEXT: the fault report (first-chance exception note with address + registers) inside a weave library's start-up,
  so the next start says where it stopped. One thing at a time; each start needs her to type the password.

## ExCorvus 2026-11-29 ~02:55: "you need to replace everything that has the same name. we have updated things into our stuff. nothing of that day must stay that we wrote. all needs to be current."
- Checked: C:\whiwhi-alpha\game = the 109 original files + the 14 weave libraries built tonight (no old weave file
  inside). Old things we wrote on 2026-11-26 lay beside it: shell\ (old boot tool + old weave libraries), build\
  (old build tree), logs\, run.ps1, run_alpha_old.ps1 -> MOVED aside to Temp\opencode\whiwhi-alpha-old-20261126
  (not deleted; delete on her word). C:\whiwhi-alpha now holds only game\ and weave_files.txt.
- The one same-name pair: XboxBvhBuilder.dll. The installation's is the real builder (the program runs with it:
  53 compute pipelines); the weave's (weave/xbox_bvh_builder.cpp/.h) is a SKELETON of the early days ("each export
  logs once and answers failure"; its header still says the shipped one cannot load on a PC - disproven). NOT
  replaced. Root: the weave should not build it at all (CMakeLists targets + dependencies of connect_imports,
  boot_image, test_gfx_stubs; scripts skip it). Asked her: remove the skeleton from the weave? Waiting.
- She said "yes" (~03:05): the placeholder is REMOVED from the weave (UNCOMMITTED): weave/xbox_bvh_builder.cpp/.h
  deleted (git rm), CMakeLists targets + dependencies gone, tests/test_gfx_stubs.cpp no longer loads it, weave/README
  line gone, docs/INDEX.md line corrected. Build 27/27; the build folder has 14 DLLs = exactly the 14 in the
  installation (hash-checked, all current). Root README line 128 still lists it (her file; tell her).
- Uncommitted now: weave/xcrdapi.cpp, weave/CMakeLists.txt, weave/README.md, weave/tests/test_gfx_stubs.cpp,
  the two deletions, docs/INDEX.md. Needs one game test (boot-tool way) before commit.
- PLAN: build the fault report into the weave first, then ONE game test for everything, then the next exe start.
- BUILT ~03:20 (UNCOMMITTED, 27/27): weave/fault_report.hpp/.cpp (the report moved out of boot_image.cpp: place,
  registers, stack candidates, unwind, C++ exception record; FaultImage {base,size,prefix}); boot_image.cpp uses it
  (prefix "[boot]", fault_image()) and sets WHIWHI_HOSTED_BY_TOOL=1 before connecting libraries; weave/xmem_start.cpp
  = DllMain of xmem.dll: unless hosted by the tool, AddVectoredExceptionHandler -> "[fault] at X s of the process,
  on thread N:" + report (each (code, place) once, max 64; breakpoint, access fault, in-page, stack overflow, heap
  corruption, fail fast; C++ throws recorded); logs "[fault] the fault report is attached; this process's own
  program: <path>". CMake: xmem = xmem.cpp xmem_start.cpp fault_report.cpp; whiwhi_weave + fault_report.cpp.
  weave/README.md two lines. NEXT: say what the game test is for, run it (boot-tool way, two starts), commit all,
  copy the 14 libraries to the installation again, then the second exe start (she types the password).

## SECOND START OF THE EXE (2026-11-29 03:01, account 'claude', runs\exe-20261129-030108) - the stop is the package drive
- Committed before it: 1166-1177 (head c7fe354; game test 02:56/02:57 PASS): fault_report.*, xmem_start.cpp, boot
  tool uses it, builder placeholder removed, xcrdapi folder, README/INDEX/FINDINGS. UNCOMMITTED after it: one-write
  lines in weave/fault_report.cpp (+ print_place no longer public in .hpp) and weave/xcrdapi.cpp logf (27/27).
- Result: "[fault] the fault report is attached; this process's own program: C:\whiwhi-alpha\game\game_scarlett_master.exe";
  at 1.093 s exception 0x80000003 at image+0x2237178, return image+0x677c997, unwind +0x2236dae +0x2240eab
  +0x81b253 +0x53ec04f +0x53ebf3a +0x661f0 +0x1d109c9 +0x5a91c0d +0x56a1e5a then Windows' thread start. Lines whole.
- LOOKED UP: FINDINGS 2026-11-26 (lines 373, 440-451): image+0x2237178 = the package check. fn 0x2236e00 mounts the
  program's packages and requires that at least one was mounted; it first asks whether G:\appdata0.rpf exists.
  No G: drive -> nothing mounted -> the program's own stop. The boot tool answers the program's G: file calls
  from the installation folder (weave/console.cpp, read-only by construction).
- Measured in the file-trace run 2026-11-27 21:12: on G: the program only asks attributes (62), opens (61),
  one attributes-ex, three listings; nothing was refused -> up to the UI fault it writes nothing on G:.
- DECISION FOR HER (point C, first item): who answers G:.
  (a) recommended: at its start-up moment the weave tells Windows that G: is the installation folder
      (DefineDosDeviceW, for this logon session, no admin; refused in plain words when a G: already exists; taken
      back when the process ends). Then Windows answers every G: call itself; no call of the program is re-pointed.
      Differences to say: other programs of that logon see G: while it runs; not read-only by construction.
  (b) the weave re-points the program's file calls as the boot tool does (the table Windows fills).

## ExCorvus ~03:10: "we can do way 2, it's not doing it instead of windows, it is giving the correct answer in a different language"; "besides, it could very well be the shell code who decides where the drive goes to"
- BUILT (UNCOMMITTED, 27/27): weave/console.cpp own_answer(host*, library, fn) = the ONE list of what the weave
  answers itself (network refusals except WSAStartup, VirtualFree -> memory library, CreateWindowExA as on the
  Windows console, the G: file shims); resolve_console_import (tool) = own_answer + GetModuleHandle(NULL) shims +
  host.resolve; new weave_answer_in_own_process(). weave/own_process.hpp/.cpp attach_to_own_program(): package root
  = the program's folder, set_hosted_image_base, connect_allocation_hooks(), then walks the program's import table
  and writes the weave's answers into the import address table (VirtualProtect per entry; one log line per
  library "[weave] <library>: N answered by the weave: ..."); plus GameInput.dll GameInputCreate -> lazy shim to
  GameInputRedist.dll (else what Windows connected), amd_fidelityfx_loader_xbox.dll -> whiwhi_ffx_* border in
  d3d12_xs.dll. weave/xmem_start.cpp: attaches (fault report + own_process) only when the process's own program
  exports __XMemAllocationHooks__ (= a program made for the Windows console); the WHIWHI_HOSTED_BY_TOOL marker is
  removed from boot_image again. CMake: xmem += own_process.cpp console.cpp offline.cpp host_libraries.cpp.
- NOT attached: the breakpoint stubs (rule 4: a change to program code in memory in a new place needs her word).
  Read in the exe's load configuration: no dynamic relocation table (offset 0, section 0), guard flags 0 -> Windows'
  loader has no instructions to rewrite those places itself. If the program stops at one, the report shows it.
- Difference to the tool's order (noted, not measured): the program's allocation routines are handed to the memory
  library in its start-up moment, i.e. before the other libraries' start-up moments; the tool did it after them.
- Exe facts: DllCharacteristics 0x8160 (dynamic base: Windows places it at a random address, the tool at 0x140000000).
- ExCorvus ~03:25 on G: read-only: "but why read only. it might answer back into the thing by writing" -> explained
  (2026-11-26: G: was her original folder; public docs say the package is read-only on the Windows console - from
  memory, not measured in the exe; no write ever attempted in the traced run; every refusal is always logged).
  Her decision: "we need to test 1 first, because they might have changed it since" = KEEP read-only and WATCH the
  log for a refused write ("[file] ... refused"); if one shows, present it to her.
- Third start: password window opened ~03:20, waiting for her to type.

## THIRD START OF THE EXE (2026-11-29 03:09, account 'claude', runs\exe-20261129-030911) - IT RUNS AS ITS OWN PROGRAM
- 58 s, ended by itself, exit 0x80000003; 1023 log lines; no device loss; no refused write on G:; no stop at a
  breakpoint stub (stubs NOT patched in this way of running - none was reached in 56 s).
- Attached at start: "[weave] ... G:\ is answered from C:\whiwhi-alpha\game (read-only)"; the program's allocation
  routines (image+0x4deb420, image+0x4e38ec0) answer XMemAlloc/XMemFree; 66 import-table entries: file 10+1,
  VirtualFree, CreateWindowExA, WS2_32 17, WINHTTP 8, GameInput #1, FidelityFX 4, libHttpClient 23.
  GameInputCreate answered by System32 GameInputRedist.dll.
- The program then did what it does under the boot tool: archives, runtime, user (privileges), saves ('Player' not
  there), window, device, heaps on one memory, builder compute pipelines, pipelines, first picture.
- WINDOW: "[window] ... over the main screen \\.\DISPLAY1 at 0,0, 2560 x 1440" = the 3840x2160 screen seen scaled
  (150 %): the process is not DPI aware (the manifest was on the boot tool; the exe has none). TO DO at the source:
  where the weave makes the window (console.cpp shim_CreateWindowExA), in the screen's own pixels.
- THE STOP at 56.2 s: breakpoint image+0x14a6390 on a job worker thread; unwind +0x14a6252 +0x14a61b6 +0xf7db62
  +0xf7c8c1 +0xcc1f00 +0x570009b +0xcba84a (= lighting set-up fn 0xcba630) +0x56fdc26 +0x63e78 +0x4eaa05a +0x221c29c
  +0x2215eca. fn 0x14a62e0: calls fn 0x5204e60, result null -> int3. The line before it: "device slot 133: the PC
  device refused a texture for 0x2b16a130000 (dimension 3, 768 x 768 x 6, mips 1, format 53, samples 1, flags 0x6,
  initial layout 0x3, clear value format 55): 0x80070057" (r14 at the stop points at that address + 0x800000).
  Flags 0x6 = depth-stencil + unordered access together: the PC device (D3D12 rule) refuses, the Windows console
  allows. Same pair (refused 768x768x6 + breakpoint 0x14a6390) in boot-tool run 02:57, there after the UI fault;
  runs 02:56, 02:29, 01:39 had neither.
- The UI fault image+0x161b994 did NOT occur in this run (the lighting stop came first; whether it is gone is NOT
  known - under the tool both come within the same seconds).
- CORRECTION to the first-start notes: provider {b884675d} (+ launch + system interface x3) is asked AFTER the stop
  (line 1022 of 1023, then WinHttpOpen refused) = the program's own crash reporting collecting system information
  and trying to send; not a different road at start. Under the tool the tool ended the process before that.
- Other answers still not given, as under the tool: list slots 44,47,48,70,72,74,75,126,132,142,146; device 57, 67;
  slot 62 program compute; slot 70 texture views; XGSuggestSwizzleMode; xg texture +0x50; XNetworking held.
- UNCOMMITTED: weave/console.cpp/.hpp, own_process.cpp/.hpp, xmem_start.cpp, fault_report.cpp/.hpp, xcrdapi.cpp,
  tools/boot_image.cpp (marker removed), CMakeLists.txt. Needs one game test (boot-tool way).
- ExCorvus ~03:45: asked whether the refused canvas is "a 3D'd version of the textures from the textureproof ...
  normals and masks" -> answered no (archive pictures vs an empty depth canvas of six faces the program draws
  into; they meet in the lighting). Then: "yes, we need to find it out. the solution is in the intro" (= go on:
  game test, window size, then read what the program does with the canvas; her view: the solution lies in the
  intro - the intro video she has seen, the 'folding book' of layers).
- weave/own_process.cpp: SetProcessDpiAwarenessContext(PER_MONITOR_AWARE_V2) at the start-up moment, logged.
- After a connection error (~03:22) checked: the DPI edit was saved, the build finished after it (27/27), the note
  was written. Game test (boot-tool way, two starts) started 03:23 in the background for the commit.
- READ (Temp canvas_chain.txt): the chain of the stop: lighting set-up fn 0xcba630 -> fn 0x56fffa0 (texts
  "shadowZCM", "shadtexture_ld") -> fn 0xcc1a70 -> fn 0xf7c7b0 -> fn 0xf7d7c0 -> fn 0x14a6140 -> fn 0x14a61f0 ->
  fn 0x14a62e0 (fn 0x5204e60 gives nothing -> int3). So the refused canvas (768 x 768 x 6, format 53, clear format
  55 = 16-bit depth, flags depth-stencil + unordered access + console bits 0x80300000) is the SHADOW DEPTH CUBE MAP
  of the lighting ("shadow Z cube map"). weave: placed_texture() in d3d12_xs.cpp ~6502 hands the description to
  CreateCommittedResource3 with the console bits removed; D3D12 refuses depth-stencil together with unordered
  access. What the program does with the unordered access on it: NOT read. Which views it asks on it: cannot be
  seen while the creation fails.
- COMMITTED 1178-1188 (head c5e2737, releases build-1180/1185; game test 03:22/03:23 PASS, lines whole): console
  list, own_process, xmem_start, fault_report lines, xcrdapi, boot tool marker removed, CMake, FINDINGS "the
  executable runs as the process's own program". The installation's 14 libraries = this commit's build (with the
  DPI statement). UNCOMMITTED: weave/README.md (lines for xmem_start/own_process; the commit gate wants a game test
  after any weave/ file change - goes with the next one).
- NEXT (her yes): read what the program does with the shadow depth cube map's unordered access, then FLOW FIRST
  for the answer. Still to do for the exe way: test scripts that start the exe (point D), the time limit and the
  record inside the weave, offline_report at the end, AMD loader question (installation's own vs the driver's).

## 2026-11-29 ~03:45 - the shadow depth cube map: what is measured about its 'unordered access' mark (read-only)
- ExCorvus: '"a compue shader may write into this directly" a few compute shaders aren't what they say they are' - my sentence
  was the PUBLIC meaning of the flag, taken as a fact about the program. Not measured.
- Read in the exe (Temp shadow_cube*.txt): "shadowZCM" is an EFFECT name (handed to fn 0x1adcbd0, beside the effect
  loader fn 0x1adcc20), "shadtexture_ld" a name looked up by fn 0x19f3f90; then fn 0xcc1a70 -> 0xf7c7b0 -> 0xf7d7c0
  -> fn 0x14a6140 -> 0x14a61f0 -> 0x14a62e0 -> fn 0x5204e60 (= jmp fn 0x34beb0, the program's texture maker).
- fn 0x14a6140 is a general maker with 7 call sites in 3 functions (fn 0xf7d7c0 x3, fn 0x327d180 x3, fn 0x5707ba0 x1).
  It builds the flags as: (description byte +0xd & 0x10) << 3 | the caller's flags | 0x48. So two bits of the
  program's OWN flag set are added to EVERY target this maker makes; the shadow cube did not ask for them itself.
  Where the program's own flags become the description's flags (inside fn 0x34beb0's callees) is not read.
- Logs: the same mark set (0x80300006) is on the 2560 x 1440 depth texture format 118 (FINDINGS 2026-11-27, second
  stop). Other marks seen on textures in runs: 0x300001, 0x300004, 0x300005 (the picture), 0x2 alone (format 19,
  made fine), 0x20004 on a buffer. So the mark is per kind of target, and both depth targets with the top bit carry it.
- NOT known: what uses the mark on a depth target. Whether anything ever writes into it that way: not measured.

## 2026-11-29 ~03:55 - ExCorvus: some compute shaders are 'little files with "go ahead" written onto them' (measured part)
- Her words: "maybe that is too simple expressed, but some of the things that that are compute shaders really are
  just little files with 'go ahead' witten onto them and we are translating them in and out of spirv".
- Builder library's 52 PC compute shaders (read from the installation with measure/dxil_bitcode.py, counts only,
  Temp builder_small.py/.txt): the smallest five hold 11 to 19 instruction records (thread id, one constant read,
  ONE buffer store; one also a buffer load); eight hold under 40; the largest holds 4,800. So a handful are tiny
  fill/copy steps - not empty, each writes one value per thread. They go DXIL -> SPIR-V -> driver code today.
- Program's own compute shaders (slot 62 containers, GPU code inside): smallest seen in logs 49 and 66 instructions;
  no distribution measured. None of them is answered today (refused), so nothing of them goes through SPIR-V yet.
  The PLAN (machine code -> SPIR-V -> driver's machine code) would be the 'in and out' she describes.
- Not measured: how many of the program's ~2,000 compute programs are tiny, and what the tiny ones do (stores,
  loads, nothing). Would need a counting note in the measuring run (counts only) and ONE single measuring run.
- Open thought (inference only, do not build on it): a depth target marked for direct writing + a tiny compute
  step could be a fill/clear, whose Windows twin is a clear call. Not measured.

## 2026-11-29 ~04:05 - ExCorvus's idea: hand them on unchanged
- Her words: "maybe we don't need to do anything with them, but literally just hand them on unchanged from the
  install files right into the gamecode".
- Looked up: slots 57 (base graphics pipeline, from a job at load time), 67 (compute, asked first) hand FINISHED
  code (pointer,length pieces from the memory library's region); the weave answers neither (nor slot 55, variants
  of a stored pipeline), so the program falls to its second way: parcels at slots 62 / 86, tens of thousands in a
  wave. After a slot 57 success the program keeps the result in its own table and asks slot 55 for variants
  (GRAPHICS-CALLS.md rows 55/57/67). Measured before the fault: no dispatch at all, one rectangle draw per picture.
- My reading (to be confirmed by her): answer the first way as the Windows console does - keep the handed code
  unchanged in the pipeline object and give it back; nothing translated when it is asked. Limit (measured, GPU
  probe 11-28): her card's driver writes its own code words, so at the moment a pipeline is USED the border to
  the driver still needs the driver's language - only for those used, when used. Rule 4 point: the call's work on
  the Windows console is keeping the code; a later failed handover must hold the draw and be logged. Her decision.
