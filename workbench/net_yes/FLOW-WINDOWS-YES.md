# Windows answers the network: the whole road (draft for ExCorvus, NOTHING BUILT) - 2026-11-30 ~01:00

## Her words (verbatim, in order)
- 2026-11-29 (comment in weave/xgameruntime.cpp, network part): "the weave needs to answer 'yes i am logged in' at every
  step. saying it's offline is a no"
- "refung the network calls is a not, but the weave needs to answer yes in some form x.x"
- "i think the weave needs to say yes itself because the yes might not come from inside the house when it gives network calls"
- "read the program file. to create a real "yes" we might be able to utilize Z: which is a seedbox server"  (Z: not touched)
- "is the solution that you need to answer them?"
- "calm down" / "you were thinking about console only things again"
- "before we tread along you need to take a deep breath, fable's context wasn't good for you-"
- "ok, we need to make windows answer yes."

Correction taken: the program's network calls are Windows calls. Windows' socket library (WS2_32.dll), Windows' web
library (WINHTTP.dll), the installation's own web library (libHttpClient.GDK.dll) and the network part of Windows' own
runtime (the program's name for it: XNetworking). All of them are on this PC.

## A. The road today (measured)
Sources: game test 2026-11-30 00:04 / 00:05 (both PASS, run-20261130-000449 and -000513), port log 2026-11-29 22:44,
weave/offline.cpp, weave/console.cpp line 460, weave/xgameruntime.cpp namespace network and user tables,
docs/console-libs/network.md, docs/SEQUENCE.md strand N.

1. The program's import table -> console.cpp `resolve_console_import` -> `offline_replacement` (offline.cpp `kEntries`)
   -> the weave answers in Windows' place. The same in both ways of starting (boot tool and the port: the port log says
   "WS2_32.dll: 17 answered by the weave", libHttpClient 23).
   - WS2_32: 17 refused. The socket functions answer WSAENOTSOCK; `socket` answers WSAENETDOWN ("the network subsystem has
     failed"); `getaddrinfo` / `gethostbyname` answer WSANO_RECOVERY. `WSAStartup` already goes to Windows.
   - WINHTTP: 8 refused (Open, Connect, OpenRequest, SendRequest, ReceiveResponse, ReadData, WriteData,
     QueryDataAvailable) with ERROR_WINHTTP_CANNOT_CONNECT. The local calls on a handle already go to Windows.
   - libHttpClient.GDK.dll: 23 refused (HCInitialize, HCHttpCallCreate, HCHttpCallPerformAsync answer E_FAIL; the rest
     E_INVALIDARG or E_FAIL). The nine request getters already go to the installation's own library.
   - Asked and refused in the runs: getaddrinfo, HCInitialize (both runs), socket (second run); in the port: getaddrinfo,
     HCInitialize, WinHttpOpen. network.md section 2: at each of these places the program checks the failure, logs it and
     carries on (read in the program file; 24 smaller socket call sites not read one by one).
   - network.md 5.2 already says it: the weave's refusal is a synchronous failure, "not a network error".
2. The runtime's network part (xgameruntime.cpp `namespace network`): one object of the weave's in front of Windows' own.
   What the connection is (+0x78, notices +0x80/+0x88) and the local port (+0x18/+0x20/+0x28): Windows. The questions about a
   server (+0x40 ... +0x68) and the certificate check (+0x70): kept by the weave, answered 0x80072EFD "cannot connect" (the
   weave's own choice). Both runs: Windows answered "internet (3), ready"; NO server question was asked (IDLE).
3. The player's part (the weave's own user object, first table): +0xb8 = XUserGetTokenAndSignatureAsync (named by the
   program at fn 0x41e49f0, in the same family as its own web client fn 0x41db790 which names the headers 'Authorization'
   and 'Signature') and +0xa8 = XUserResolvePrivilegeWithUiAsync are not answered by the weave ("not implemented"). Never
   asked in the two runs.
4. Outside the weave: Windows Firewall, 4 rules on (checked 00:55): 'whibwhi: no network for the program' (the port's exe,
   in and out) and 'whibwhi: no network for the test tool' (%LOCALAPPDATA%\whiwhi\game-tests\work\boot_image.exe, in and
   out). scripts/run_program.ps1 starts the boot tool from <Out>\work, by default that same folder.

## B. The road with Windows answering (proposed)
1. The web library's start: program -> libHttpClient.GDK.dll (the installation's own) `HCInitialize` -> its own answer.
   Whether it starts on this PC: the run shows it (not guessed).
2. A connection point: program -> WS2_32 `socket` -> Windows -> a real socket. Opening one sends nothing.
3. A name: program -> WS2_32 `getaddrinfo` -> Windows' name helper (the DNS Client service, in svchost, NOT the program's
   [a personal detail of ExCorvus's PC or day taken out]
4. A web session: program -> WINHTTP `WinHttpOpen` (access type 4, automatic proxy) -> a session. When a request is made,
   Windows' proxy search (the WinHTTP proxy auto-discovery service, also not the program's process) may look for a proxy.
   MAY LEAVE THE PC: the proxy search's questions.
5. Reaching a server: program -> `connect` / `sendto` / `WinHttpSendRequest` -> Windows' network stack -> the firewall
   blocks the program's process -> Windows' own error back (which code: read in the run, not guessed). Nothing the program
   sends leaves the PC. This step is a real "no", and it is Windows' own; a "yes" here could only come from the server.
6. The runtime's server questions: unchanged in this step (see C3). If the program starts asking them once the steps
   above are Windows', the run shows it, and that is the next step.
7. A token and signature for a signed request (player's part +0xb8): unchanged. The user stays the weave's; Windows'
   XUser never sees her account. Still "not implemented" (NO). This is where a "yes" would have to come from outside
   (an Xbox sign-in). Her decision, later.

## C. What changes in the weave (thin)
1. console.cpp `own_answer` (lines 452-463; both ways of starting go through it: the boot tool through
   `resolve_console_import` line 515, the port through `weave_answer_in_own_process` line 511, built into xmem.dll):
   `offline_replacement` no longer consulted, so the program's imports from WS2_32, WINHTTP and libHttpClient go to the
   real libraries like every other import. (Corrected after the second reader; first draft named resolve_console_import.)
2. A switch for a comparison run: WHIWHI_OFFLINE=1 puts the old refusal back as it was (so its effect can be measured
   against Windows' answers). Her choice whether to keep a switch at all.
3. offline.cpp / offline.hpp / tests/test_offline.cpp stay (nothing deleted without her word); the test still checks
   the refusal table, which only the switch connects. boot_image's `offline_report` stays (silent when nothing refused).
4. xgameruntime.cpp network part: unchanged in this step (server questions never asked: IDLE). One thread at a time.
5. Docs in the same commits: weave/README.md (offline.cpp line), docs/console-libs/network.md (sections 3, 4, 6: what is
   connected), docs/SEQUENCE.md (strand N, line 42; beat 1 lines 97-102 are also behind: since the flag step the network
   part IS given; beat 3 line 171), docs/INDEX.md where it names the refusal, FINDINGS entry. AGENTS.md rule 3 ("Nothing
   online") and offline.hpp's header cite rule 3: how rule 3 is worded in public is HER decision.

## D. Safety before any start
- The 4 firewall rules on (checked before each start, as now).
- Only these two hosts carry the program: the port's exe, and the boot tool in game-tests\work (game test, measuring
  runs with the default -Out). Not covered: a boot tool started from anywhere else (weave\build, another -Out,
  install_port.ps1's old boot-tool way). Not to be used without a rule of its own.
- Unchanged: the game folder read-only; XUser never passes to Windows on her account; no Xbox sign-in.
- What leaves the PC: names (and maybe the proxy search's questions), through Windows' own helpers. Rule 3: her decision.

## E. What the run shows (measuring, nothing fixed)
- no "[offline] ... refused" lines; the game test's call ledger shows which network functions the program called.
- scripts/net_watch.ps1 beside the game test: the boot tool's own connections and remote ends (expect: none open).
- whether the stops move: the user-interface fault image+0x161b994 (boot tool), the port's stop image+0x13360a3.
- anything new that fails stays standing and is written down.

## F. For the second reader
1. Does anything in the record contradict A or B?
2. Is any network refusal of the weave missing from A (other libraries, other places)?
3. Is the firewall coverage in D complete?
4. Which doc lines exactly change (C5)?
5. Is leaving the server questions for later (C4) sound?
6. Wording: "Windows console", never plain console/Xbox as a label for the program's parts.

## G. The second reader (WORK\net_yes\CHECK-WINDOWS-YES.md, Opus, read only): GO WITH CHANGES - all taken into the plan
Checked by me after it (00:15): own_answer console.cpp 452/460/511/515; the two boot tools without a rule exist
(%LOCALAPPDATA%\whiwhi\port\boot_image.exe of 11-27, weave\build\boot_image.exe); test_console.cpp 57-81 checks the refusal.
1. ORDER: commit the flag step first (3 files + its doc lines from CHECK-FLAG.md section E + FINDINGS entry), so each game
   test carries one change and the gate matches the build that passed. Needs her word.
2. C1 corrected (own_answer).
3. B5/E: the first new "no" is likely the weave's OWN: the program's request class asks the runtime's server question +0x40
   when a request starts, and the certificate check +0x70 comes with a WinHTTP request handle (WORK\real_boot\CHECK-NETWORK.md
   101-116). Both answered 0x80072EFD by the weave. If the run stops there: write it as OWN, not Windows', not the firewall.
4. C4 reason rewritten: not "never asked" (that was a result of the refusals) but rule 3: to answer the security details,
   Windows' runtime may have to ask Xbox services (CHECK-NETWORK.md 158-160, inference). Stays for her decision.
5. B1: libHttpClient.GDK.dll finds the runtime while it runs (texts "xgameruntime", "QueryApiImpl"; LoadLibrary +
   GetProcAddress imports) -> its questions reach the weave's xgameruntime.dll; parts not measured get E_NOINTERFACE
   (xgameruntime.cpp 2118). The run should read which parts are asked right after HCInitialize.
   Record line to correct later: network.md 16-17 and 104 (libHttpClient uses XCurl, XCurl uses Winsock) not supported:
   XCurl.dll imports WINHTTP, not WS2_32; "XCurl" is not in libHttpClient.GDK.dll.
6. Missing roads added: the port's crash reporting after a stop asks provider {b884675d-...} (E_NOINTERFACE by the weave)
   and then WinHttpOpen (SEQUENCE.md 216-217; port log) -> now Windows: a proxy search and a lookup of the crash server's name.
   XErrorReport stays the weave's "success" without Windows' report (xgameruntime.cpp 2128-2131). The weave's "had" for every
   privilege (+0xa0) will now meet real Windows calls; comment 392-393 must change.
7. D: two boot tools have no rule (port\boot_image.exe, weave\build\boot_image.exe); another -Out; a run under the second
   local account (its %LOCALAPPDATA%). Proposal: two more rules (she accepts a prompt) and use only the game-tests one.
   Wording: "nothing the program's OWN PROCESS sends leaves the PC". Windows' helpers outside every rule: name lookups
   (Dnscache), proxy search (WinHttpAutoProxySvc), error reporting (WerSvc, manual, stopped), Gaming Services (running).
   [a personal detail of ExCorvus's PC or day taken out]
8. The port C:\whiwhi-alpha\game: copy xmem.dll (the weave's port part incl. console.cpp/offline.cpp) and xgameruntime.dll
   by hand after the commits; write the hand step down (no script names that folder).
9. Tests: test_console.cpp 57-81 changes to the new state (ordinal 23 = ws2_32's own socket, WinHttpOpen = winhttp's own);
   test_offline stays (calls offline.cpp directly), its first comment updated. If the WHIWHI_OFFLINE switch is kept, decide
   how a test checks both ways (read once vs every call). The switch is the weave's own design: her choice.
10. Docs C5 additions: README.md 58 and 202 (PUBLIC: her wording), FINDINGS Current state 34-35, xgameruntime.cpp 392-393
    and 1748, SEQUENCE.md 216-217 (+42, 171), INDEX.md: a NEW line (none names the refusal today), console.cpp 451-463,
    offline.hpp 1-20, offline.cpp 1-6 and 50-52, weave/README.md 24-29 and 83-85, network.md (title, 3-6, 18-26, 213-223,
    290-293, 343-351, 353-397, 399-413, XCurl lines), xgameruntime.md 356-360. AGENTS.md 24 (rule 3), net_watch.ps1 line 1:
    her decision.
11. E additions: the port log lines "WS2_32.dll: 17 answered by the weave", "WINHTTP.dll: 8", "libHttpClient.GDK.dll: 23"
    must be gone; Get-DnsClientCache before/after (read only) shows which names were looked up; watch the time real lookups
    take on the program's threads (watchdog left alone, rule 6); the user's token +0xb8 may be the next stop (OWN).
12. Wording in NOTES.md: "Xbox's online services" for the program's own code -> "the program's own online-services code
    (it names it XblInitialize)".
