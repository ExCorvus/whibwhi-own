# CHECK-WINDOWS-YES - second reader on FLOW-WINDOWS-YES.md (2026-11-30, read only)

**Verdict: GO WITH CHANGES.**

Marks: **V** = verified in a file or log (source given), **I** = inference, **U** = unknown.
What I did beyond reading files, all read-only: listed the Windows Firewall rules, the firewall profiles, four Windows
services and the DNS server count per network card; listed where program hosts lie on the PC (file names and times
only); read the import tables of two of the installation's libraries in memory, names only. Nothing was started,
built, written or changed except this page.

## In plain words

The plan is right about the main thing: the cut is one small place in the weave, and that one place serves both ways
of starting. Nothing in the record says that the program's socket and web calls are anything other than Windows
calls. The game test's judge does not look at the refusals, so it will not fail just because they are gone.

Before ExCorvus decides, these should change in the plan:

1. **Commit the flag step first.** Its three files are still uncommitted (git status: weave/xgameruntime.cpp,
   xgameruntime.h, weave/README.md), and its FINDINGS entry and SEQUENCE lines are not written yet. If the network
   change is built on top, one game test would carry two changes, and the commit gate would no longer match the
   flag step's own passing build.
2. **Name the right place in the code.** The change belongs in `own_answer` (weave/console.cpp lines 459-463). Both
   the boot tool and the port go through it. `resolve_console_import` is only the boot tool's door into it.
3. **Say up front where the first new "no" may come from.** On the program's web road, the next questions the
   program asks are likely the server questions. Those are the weave's own answer (0x80072EFD), not Windows'. The
   record says the certificate check can only be reached once WinHttpOpen works. So the run may stop at the weave's
   own "no" before Windows or the firewall ever answers. Keeping the server questions for a later step is fine. But
   the plan's reason ("never asked") is weak. The stronger reason in the record is rule 3: to answer them, Windows'
   runtime may have to ask Xbox services.
4. **The installation's web library calls the runtime itself.** Its file contains the texts "xgameruntime" and
   "QueryApiImpl", and it loads libraries while it runs. Once HCInitialize really runs, that library's own questions
   to the runtime will most likely reach the weave's runtime library, which is already loaded under that name.
   There, parts not measured yet get the weave's "no such thing". So "HCInitialize -> its own answer" (B1) may
   include answers from the weave. The run should read which parts are asked right after HCInitialize.
5. **Add the missing roads to section B:** the program's crash reporting after a stop (it tries WinHttpOpen in the
   port). Also the weave's own XErrorReport answer and the crash-reporting part it refuses.
6. **Section D, the firewall, needs three more lines.** A boot tool already lies, with no rule, in
   %LOCALAPPDATA%\whiwhi\port (made by scripts\install_port.ps1, which can make it again). Another lies in
   weave\build. A run under the second local Windows account puts the test tool in that account's own
   %LOCALAPPDATA%, which the rule does not name. And "nothing the program sends leaves the PC" is only true of the
   program's own process. Windows' helpers (name lookups, proxy search, error reporting, Gaming Services) are not
   covered.
7. **Section C5 misses the public README** (README.md line 58: "The network is refused: the game is offline, on
   purpose", and line 202). Changing those is ExCorvus's decision, because they are public. C5 also misses FINDINGS'
   Current state, lines 34-35. And docs/INDEX.md has no line about the refusal to change, contrary to what C5
   assumes.
8. **The port in C:\whiwhi-alpha\game is not current.** Its xgameruntime.dll is from 23:36 and its xmem.dll from
   21:20. The game test build is from 00:02. The weave's part of the change lives in xmem.dll. No script in the
   repository names that folder, so copying the files there is a hand step, and it should be written down.
9. **A test breaks:** weave/tests/test_console.cpp lines 57-81 check that the socket and WinHttpOpen are refused.

---

## Q1. Does anything in the record contradict sections A or B?

Section A matches the record in almost every point:
- **V** WS2_32: 17 refused, WSAStartup passed to Windows. Sources: port log 22:44 line 9; console.cpp 455-463;
  offline.cpp 45-73. `socket` answers WSAENETDOWN (offline.cpp 327-331). getaddrinfo answers EAI_FAIL, which equals
  WSANO_RECOVERY (offline.cpp 345-352). gethostbyname answers WSANO_RECOVERY (333-337).
- **V** WINHTTP: 8 refused, with ERROR_WINHTTP_CANNOT_CONNECT (offline.cpp 81-88, 356-402; port log line 11).
- **V** libHttpClient: 23 refused. HCInitialize, HCHttpCallCreate and HCHttpCallPerformAsync answer E_FAIL; the rest
  answer E_INVALIDARG or E_FAIL. The nine getters go to the installation's library (offline.cpp 100-122, 98-99; port
  log line 14).
- **V** The calls refused in the runs:
  - run-20261130-000449 run.err lines 1004 and 1009: getaddrinfo, HCInitialize.
  - run-20261130-000513 lines 2183, 2189, 3776: getaddrinfo, HCInitialize, socket.
  - Port log lines 818, 828, 1165: getaddrinfo, HCInitialize, WinHttpOpen.
- **V** A2: both runs say "Windows' own runtime gave its object", and +0x78 answered "3, 1, 6, ready 1" (run.err
  000449 lines 165-167). No line of a server question (+0x40 ... +0x70) is in either run.err (grep).
- **V** A3: in the weave's user object, +0xa8 and +0xb8 are not set in `first_table`, so they answer "not
  implemented" (xgameruntime.cpp 537-564). No "XUser, method +0xb8" line appears in either run (grep).
- **V** A4: four rules are on, Block, profile Any. Their paths are C:\whiwhi-alpha\game\game_scarlett_master.exe and
  %LOCALAPPDATA%\whiwhi\game-tests\work\boot_image.exe. All three firewall profiles are enabled (read just now).
- **V** A2 is about the game test only. In the port start of 22:44 the network part was still refused by the weave
  ("XNetworking: held ... E_NOINTERFACE", port log line 21). The port has never run the front object.

Where the record pulls against section B:
- **I** **B1** ("HCInitialize -> its own answer"). libHttpClient.GDK.dll contains the texts "xgameruntime" and
  "QueryApiImpl" (V, read in memory just now). It imports LoadLibraryExW, LoadLibraryW and GetProcAddress (V). It does
  not list xgameruntime.dll in its import table (V). So it finds the runtime while it runs. In the boot tool and in
  the port, the module already loaded under that name is the weave's xgameruntime.dll (run.err line 114 shows the
  library being loaded; xgameruntime.cpp 2021-2119 shows how the weave answers). Pairs not measured yet get the
  weave's E_NOINTERFACE (2118). The network pair gets the weave's front (2109-2117).
- **I** **B5** ("the firewall blocks ... Windows' own error"). On the program's web road, the request class asks
  +0x40 (security details for a server) when it starts. +0x70 (the certificate check) is called with a WinHTTP request
  handle, "unreachable while WinHttpOpen is refused" (WORK\real_boot\CHECK-NETWORK.md 101-108 and 115-116). Both are
  answered 0x80072EFD by the weave (xgameruntime.cpp 1863-1899). So the first "no" on that road may be the weave's
  own, given before any connect reaches Windows or the firewall.
- [a personal detail of ExCorvus's PC or day taken out]
  [a personal detail of ExCorvus's PC or day taken out]
  [a personal detail of ExCorvus's PC or day taken out]
- **V** Missing from B: after a stop, the program's own crash reporting asks one more part and tries to go online
  (SEQUENCE.md 216-217; FINDINGS 3655-3658: provider {b884675d-...} answered E_NOINTERFACE by the weave, then
  WinHttpOpen; port log lines 1164-1165). Under the boot tool, the tool ends the process before that (FINDINGS
  3657-3658). So this road shows only in the port. With the change, its WinHttpOpen goes to Windows: a proxy search,
  and a name lookup of the crash server's name.
- **V** A record line to correct, not a contradiction of the plan: network.md line 16-17 says libHttpClient "uses
  the shipped XCurl.dll underneath", and line 104 adds that libcurl "uses Winsock". Read just now: the text "XCurl"
  is not in libHttpClient.GDK.dll, and XCurl.dll imports WINHTTP.dll, not WS2_32. XCurl.dll does contain
  "xgameruntime", "QueryApiImpl" and "XNetworking". Who loads XCurl is unknown (U).

## Q2. Other places where the weave refuses or answers network things, which section A misses

- **V** `XErrorReport`: answered "success" by the weave itself, "Windows' own error report is not used: it may send
  a report" (xgameruntime.cpp 2128-2131; FINDINGS 2119-2120). Unchanged by the plan, but it belongs in A as one of the
  weave's network-related answers.
- **V** `QueryApiImpl`: every pair not measured yet is answered E_NOINTERFACE by the weave (xgameruntime.cpp 2118).
  The crash-reporting provider {b884675d-...} is one of them (port log line 1164). With the web calls now going to
  Windows, these answers come into play for the installation's library too (see Q1, B1).
- **V** The rest of the network part's table: every place other than +0x18 ... +0x88 answers "not implemented"
  (xgameruntime.cpp 1901-1910, 1930). A2 names only the server group.
- **V** XUser +0xa0 (privileges): the weave answers "had" for every privilege (xgameruntime.cpp 422-443; the runs
  ask 185 ... 255, run.err 000449 lines 1239-1253). The comment at 392-393 ties this to "the network stays refused
  (rule 3) at its own border". After the change that border is gone, so the "yes" to the online privileges will meet
  real Windows calls. Not a refusal, but A3 should name it, and the comment must change (Q7).
- **V** Two more places where the weave keeps a question away from Windows' Xbox part: the title's number
  (`title::front`, xgameruntime.cpp 2022-2036) and the user (2060-2085, Windows only on the account named in
  WHIWHI_XUSER_ACCOUNT, 1387-1408). The plan keeps both (D). Correct.
- **V** console.cpp has no other network answer. `own_answer` (452-508) holds the refusals, the input listener,
  VirtualFree, CreateWindowExA, the decoder listener and the file answers. `resolve_console_import` (514-529) adds
  only GetModuleHandleA/W. own_process.cpp `answer_for` (62-72) adds only GameInput and FidelityFX.
- **V** Not answered by the weave today either (network.md 5.4, lines 343-351): the installation's libraries make
  their own WinHTTP calls directly through Windows. libHttpClient.GDK.dll and XCurl.dll each import 15 WinHTTP
  functions (read just now).

## Q3. Does the port write its import table through the same code? Does the change reach both ways?

- **V** Yes, through `own_answer`, the one list both share:
  - boot tool: boot_image.cpp 424-425 -> `resolve_console_import` (console.cpp 514-515) -> `own_answer`;
  - port: xmem_start.cpp 119 -> `attach_to_own_program` (own_process.cpp 76-160) -> `answer_for` (62-72) ->
    `weave_answer_in_own_process` (console.cpp 510-512) -> `own_answer`.
  The refusal sits at console.cpp 459-463, inside `own_answer`. Section C1 should name `own_answer`, not
  `resolve_console_import`.
- **V** In the port, Windows' loader has already filled the slots with the real libraries, and the weave writes over
  only the entries it answers itself (own_process.cpp 137-149). Without the refusal, those slots stay as Windows
  filled them. The port log's lines "WS2_32.dll: 17 answered by the weave", "WINHTTP.dll: 8" and "libHttpClient.GDK.dll:
  23" (port log 9, 11, 14) will then be missing. That is the check for the port (add it to E).
- **V** The port's part of the weave is built into xmem.dll (CMakeLists.txt 22-23: console.cpp, own_process.cpp,
  offline.cpp). C:\whiwhi-alpha\game\xmem.dll is from 2026-11-29 21:20 and its xgameruntime.dll from 23:36. The
  build's xgameruntime.dll is from 00:02. So the change reaches the port only when these files are copied there. No
  script in the repository names C:\whiwhi-alpha (grep), so this is a hand step to write down.
- **V** `offline_report()` is called only by the boot tool (boot_image.cpp 139-142). The port has no end-of-run
  summary. That does not matter once nothing is refused.

## Q4. Is the firewall coverage in section D complete?

The rules cover (V, read just now): the port's program file in C:\whiwhi-alpha\game, and the boot tool in
%LOCALAPPDATA%\whiwhi\game-tests\work, of the account that runs the game test. Both directions, Block, every profile.

Program hosts that are on the PC and have no rule:
- **V** `%LOCALAPPDATA%\whiwhi\port\boot_image.exe` (2026-11-27) with its start.ps1. scripts\install_port.ps1 makes
  and starts exactly this host (24, 110-112). The plan mentions "install_port.ps1's old boot-tool way". It should
  also say that a new run of install_port.ps1 would put the new behaviour there with no rule.
- **V** `E:\whiwhi\weave\build\boot_image.exe`, started by hand from the build folder.
- **V** Any `-Out` other than the default (run_program.ps1 31, 39; test_common.ps1 4-7).
- **I** A run under the second local Windows account. FINDINGS 3574-3584 records port starts on "a local account
  with no Xbox account". The port exe is covered there, because the rule names the file path for every user. The
  boot tool is not: that account's %LOCALAPPDATA% is another folder.
- **I** The original program file in C:\XboxGames\GTA6.Xbox.v1.0.2.1 has no rule. It cannot carry the weave, because
  that folder is read-only and holds none of the weave's libraries.

Outside the program's process, and so outside any rule on its file (the plan's wording "nothing the program sends
leaves the PC" should say "nothing the program's own process sends"):
- **V/I** Name lookups: the DNS Client service is running (Dnscache, Running, Automatic; read just now). The lookup
  itself is done in that service (I).
- **V/I** Proxy search: WinHttpAutoProxySvc is running (Manual start, Running now). WinHttpOpen is called with access
  type 4, automatic proxy (network.md 194-196, V).
- **V/I** Windows Error Reporting: WerSvc is set to Manual and stopped now. If the port's process crashes, Windows
  may start it (I). That is Windows' own and is not changed by this plan.
- **V/I** Gaming Services are running (GamingServices, GamingServicesNet). Since the flag step, Windows' runtime is
  given inside the process (package, display mode, speech, network; FLOW-NETWORK.md 144-147). Whether those parts
  reach Xbox services on her account is not measured (U; CHECK-FLAG.md 133-141).
- **I** Windows Firewall does not filter traffic to the PC's own loopback address. A listening socket of the program
  (network.md 2.2: 0x28c734f, bind and listen) can be opened, and local programs could reach it. Nothing leaves the
  PC that way.

## Q5. Does the game test's judge depend on the refusals?

- **V** No. game_test.ps1 does not look at "[offline]" lines: the patterns it reads are at lines 121-141 and 157,
  and the only "refused" in them (157) is read from the wants ledger (wants.txt, the graphics side), not from run.err.
  No script runs or reads net_watch.ps1 (grep over scripts\). No script checks rule 3. No script in measure\ looks at
  offline.cpp (grep).
- **V** The call ledger records "provided" or "not provided" per import (game_test.ps1 143-152, 253-256). A real
  library is "provided" just as a refusal was, so no import gets worse.
- **V** Newly called network functions show as notes ("newly called", 259). They stay "in the map" as long as
  network.md keeps naming them (191-196). An unmapped one is only a note.
- **I** Where it could FAIL, and rightly: a meeting point of the whole (wants.txt) that was reached in the baseline
  and is not reached now (238). That happens if the run ends earlier: a new stop on the network road, or the time a
  real name lookup or proxy search takes on the program's threads. It would be judged correctly as worse, but the
  cause would be the network, not the graphics. Read the end line and the timing first.
- **V** net_watch.ps1 watches only a process named boot_image (line 16). For a port start it sees nothing. It also
  cannot see name lookups, which leave the PC from the DNS service (I).

## Q6. Which of the 27 tests break or need changing?

- **V** `test_console`, lines 57-81. It checks that `socket` (ordinal 23) and `WinHttpOpen` resolve to the weave's
  refusals and not to the real functions (72-73, 77), and it calls the refusal (79-80). After the change this fails.
  It must be changed to check the new state: ordinal 23 equals ws2_32's own `socket`, and WinHttpOpen equals
  winhttp's own.
- **V/I** `test_offline` calls offline.cpp directly (139-143, 540-561), not through console.cpp. It keeps passing if
  offline.cpp stays as it is (I). Its first comment (lines 1-4) should say that the table is now connected only by the
  switch.
- **I** If the switch WHIWHI_OFFLINE is kept, and it is read once and then kept, one test process can check only one
  of the two ways. Either the test sets the variable before the first call in a process of its own, or the switch is
  read on every call. Small, but decide it before building.
- **V** `test_gfx_stubs` (network part, line 66) is not touched.

## Q7. Documentation lines that must change in the same commits (C5)

Code comments (each file its own commit, as the rules say):
- weave/console.cpp 451-463: the "network boundary" comment, and the call itself.
- weave/offline.hpp 1-20: "what the game's network imports are connected to instead of the real libraries", "Project
  rule 3 says nothing online", "WSAStartup is refused first". After the change these hold only with the switch.
- weave/offline.cpp 1-6 and 50-52 ("the weave does not connect it ... kept for a stricter set-up"). Line 223 is a log
  text; leave it unless ExCorvus wants it changed.
- weave/xgameruntime.cpp 392-393 ("Nothing online follows from it: the network stays refused (rule 3) at its own
  border") and 1748 ("Sending stays closed as before (the network functions the program imports are refused by the
  weave)"). **C5 misses these.**
- weave/tools/boot_image.cpp 404 ("say first what the network boundary refused"): optional.
- weave/tests/test_console.cpp 57-59 (comment) and test_offline.cpp 1-4.

Pages:
- weave/README.md 24-25, 26-29, and 83-85 ("sending stays closed").
- docs/console-libs/network.md:
  - title (line 1) and lines 3-6;
  - section 0, lines 18-26;
  - section 3, lines 213-223;
  - section 4, lines 290-293;
  - section 5.4, lines 343-351;
  - section 6, lines 353-397 (what is connected);
  - section 7, lines 399-413;
  - the XCurl lines 16-17 and 104 (see Q1).
- docs/console-libs/xgameruntime.md 356-360 ("sending" is implied there; the "refuses to hand out" part belongs to the
  flag step).
- docs/SEQUENCE.md:
  - 42 (strand N; it also still names only one firewall rule);
  - 171 (beat 3);
  - 216-217 (beat 5, the crash reporting "tries to go online, which is refused"). **C5 misses this one.**
  - 97-102 and 240-242 belong to the flag step's own commit.
- FINDINGS.md 34-35, the Current state ("XNetworking stays held; the network stays refused"). **C5 misses it.** Plus a
  dated entry.
- docs/INDEX.md: **no line names the refusal** (grep for offline, refus, network: only 220-223, which is the flag
  step's). Add one line under "Windows answers" (216-223).
- README.md 58 and 202 (public). **C5 misses these.** ExCorvus decides how they are worded (AGENTS.md: "ExCorvus
  decides ... anything that changes how it is described in public").
- AGENTS.md 24 (rule 3) and the rule-3 lines in offline.hpp, network.md line 3 and net_watch.ps1 line 1: her decision,
  as the plan says.
- Leave as history: docs/EARLY-HISTORY.md 72-74, and the old FINDINGS entries.

## Q8. Is leaving the runtime's server questions for a later step (C4) sound?

- **V/I** As a way of working, yes. One change per game test fits "measure only when it has changed" and "let a
  failure stand". But the reason the plan gives is weak:
  - +0x20 (the port asked "tell me later") was already asked in both runs (run.err 000449 line 1016, 000513 lines
    2213 and 3775).
  - The request class asks +0x40 when a request starts, and +0x70 is called with a WinHTTP request handle, "unreachable
    while WinHttpOpen is refused" (CHECK-NETWORK.md 101-108, 115-116).
  - So "never asked" is a result of the refusals the plan removes. The next run may ask these questions.
- **V** The reason in the record that still holds: Windows' runtime may answer the security details from the title's
  network configuration, and on a PC that can mean asking Xbox services (CHECK-NETWORK.md 158-160, "from memory" = I).
  That is a rule-3 reason, and it stands until ExCorvus decides it.
- **Change asked:** write C4 with that reason. Say in B and E that if the program's first new "no" is 0x80072EFD at
  +0x40, +0x50 or +0x70, it is the weave's own no (OWN), not Windows' and not the firewall's, and record it that way.

## Q9. Wording

- **V** The plan does not use plain "console" or "Xbox" as a label for the program's parts. "Xbox" appears only as
  Windows' Xbox sign-in (lines 64, 84) and in quotes of her words. Both are fine.
- **V** It does not frame the program and Windows as two sides. The flow arrows go program -> Windows' library ->
  Windows' service. Fine.
- **V** No personal name, no account name; paths are written with %LOCALAPPDATA%.
- Small point: WORK\net_yes\NOTES.md, which the plan uses as a source, says "the start of the Xbox services library",
  "Xbox's online services start" and "publisher's / Xbox's services". Those describe the program's own code (its
  Xbl... functions) with Xbox words. If any of it goes into FINDINGS, write "the program's own online-services code
  (it names it XblInitialize)".

## Q10. Anything else before ExCorvus decides

1. **V** The order of commits (see "In plain words", point 1). git status: three files of the flag step are
   uncommitted, and FINDINGS has no entry for 00:04 / 00:05 (grep "flag word": none).
2. **I** Time on the program's threads. A real getaddrinfo, or a WinHTTP request with an automatic proxy search,
   can take seconds. The program's second lookup function (fn 0x41d3170) is reached from many callers
   (WORK\net_yes\NOTES.md 12-13), and its thread is not known (U). The program and Windows are one system: watchdog,
   pacing and these waits act together. Leave the watchdog alone (rule 6). If a watchdog stop or a new pause appears,
   write it down as it is.
3. **I** What leaves the PC is not only the name. When a lookup fails, Windows may also ask on the local network
   (multicast name methods). That reaches her local network, not the internet. The proxy search can do its own
   lookups. Both happen in Windows' services.
4. **U** Which error the program's connect gets from the blocked firewall: given at once, or later. The program's
   connect accepts only 10035 and 10036 as "in progress" (network.md 141-143), and `select` has no call site (71).
   Read it in the run, as the plan says.
5. **I** A read-only way to see which names were looked up, without changing anything on the PC: list Windows' DNS
   cache before and after the run (Get-DnsClientCache). Other programs' names will be in it as well. Turning on the
   DNS Client's own event log would be a change to her PC, and so her decision.
6. **V** The order of starts (CHECK-FLAG.md 142-143): the game test first, because in the boot tool the identity file
   is not beside the process's program file. The port comes after, with the files copied there first (Q3), and is
   started by her hand.
7. **V** The WHIWHI_OFFLINE switch (C2) is the weave's own design. Nothing in the record asks for it. Fine if she
   wants it. If she keeps it, it needs a test (Q6) and one line in weave/README.md.
8. **I** Since the flag step, the user's "yes" (adult, all privileges had) is the weave's own. The user's token (+0xb8)
   is "not implemented". With the web calls now real, the program's Xbl... code may reach +0xb8 as its next stop
   (CHECK-FLAG.md 186-187). That is the weave's "not implemented", not Windows'. B7 says so; E should list it as a
   place to look.
