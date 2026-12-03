# Audit 7 — runtime library (xgameruntime), network refusal, watchdog

MATCH: 18    OWN DESIGN: 0    MISSING: 0    MAP OUTDATED: 10    UNCLEAR: 0

Three most important findings:
1. The xgameruntime map's "every pair refused except the system interface" picture is superseded: the code passes seven pairs (base object, system interface, state reporting, one-time init, {03f0fe74}, {3e241977}, {973a344e}) to Windows' own runtime, and FINDINGS 2026-11-27 "every runtime interface the program asks for..." (FINDINGS.md:2093-2101) is the newer record.
2. XUser is no longer refused: the code gives the program its own object that completes "add a user" with 0x89245106, per FINDINGS 2026-11-28 "the user" (FINDINGS.md:2721-2743); the map's "refusing keeps no signed-in user" (xgameruntime.md:370-371) is outdated.
3. Watchdog rule 6 holds: boot_image.cpp only reads the state words, progress stamp and scope count (boot_image.cpp:741-889); no code in this area writes or disables the program's watchdog. Network refusals match network.md including the WSAStartup exception.

## Points of the map, side by side

### xgameruntime.md

**1. Six runtime exports resolved at run time**
- Map says: the program loads xgameruntime.dll at run time and resolves six exports by name (xgameruntime.md:30-49).
- Weave does: exports exactly InitializeApiImpl, Ex, Ex2, QueryApiImpl, UninitializeApiImpl, XErrorReport (xgameruntime.cpp:328-401; xgameruntime.h:25-30).
- Verdict: MATCH.

**2. The shared query helper and the "E_NOINTERFACE everywhere" note**
- Map says: fn 0x55de048 rewrites its result only on REGDB_E_CLASSNOTREG; note says the skeleton's E_NOINTERFACE means that path never runs (xgameruntime.md:51-58).
- Weave does: unmeasured/held pairs still return kNoInterface 0x80004002 (xgameruntime.cpp:41, 383-389), but seven pairs return Windows' answer (354-366).
- Verdict: MAP OUTDATED — map xgameruntime.md:58 vs FINDINGS 2026-11-27 "every runtime interface..." (FINDINGS.md:2093-2101). The rewrite path may no longer be unreachable for Windows' answers.

**3. Pair 2, the base object {073b7dcb}**
- Map says: first thing asked, 18 methods, 58 wrappers poke +0xe8 first; "the object either exists or it does not" (xgameruntime.md:140-160, 362-367); §0 says all pairs refused except pair 6 (12-13).
- Weave does: base object is in kWindowsAnswers (xgameruntime.cpp:50, 59) and its queries, like the start calls, pass through to Windows unchanged (328-366).
- Verdict: MAP OUTDATED — xgameruntime.md:12-13, 362-367 vs FINDINGS 2026-11-27 "the runtime's start and base object answered by Windows' own runtime" (FINDINGS.md:2066-2077).

**4. Pair 6, the system interface, and the sandbox name**
- Map says: +0x20 with (32, buffer, size); the caller compares the text with RETAIL etc. and hits its own int3 if none match; "the weave answers the sandbox name this PC stores, or RETAIL" (xgameruntime.md:12-24, 195-201).
- Weave does: pair is in kWindowsAnswers (xgameruntime.cpp:60-61) and passed to Windows; the weave's own "RETAIL" object was removed.
- Verdict: MAP OUTDATED — xgameruntime.md:21-24 and FINDINGS 2026-11-26 boot b80 (FINDINGS.md:762-787) vs FINDINGS 2026-11-27 16:52, "The weave's own system object, which answered 'retail', is gone: it was a stitch" (FINDINGS.md:2098-2100). Note xgameruntime.md:345-355 already corrects the map's §4(a) "none is fatal" claim for this pair.

**5. Pair 15, state/progress reporting {af406016}**
- Map says: one of six pairs asked before the device; "can stay refused" is the map's framing (xgameruntime.md:99, 294-311, 357-376).
- Weave does: in kWindowsAnswers, passed to Windows (xgameruntime.cpp:62-63, 354-366).
- Verdict: MAP OUTDATED — xgameruntime.md:12-13, 372 vs FINDINGS 2026-11-27 16:52 (FINDINGS.md:2097, 2107-2108: Windows answered 0x8924010d in the program's process).

**6. Pair 16, one-time initialisation {f4faf4d4}**
- Map says: refusal is retried because "done" is recorded only on success (xgameruntime.md:100, 313-318, 373-374).
- Weave does: in kWindowsAnswers, passed to Windows (xgameruntime.cpp:64-65, 354-366).
- Verdict: MAP OUTDATED — xgameruntime.md:12-13, 373-374 vs FINDINGS 2026-11-27 16:52 (FINDINGS.md:2097, 2107-2108).

**7. Pair 4 {03f0fe74}/{35f07670}**
- Map says: two-argument call, result ignored in the sampled caller; "the cheapest one to answer with a no-op that returns success" (xgameruntime.md:89, 177-183, 375-376).
- Weave does: in kWindowsAnswers, passed to Windows; no weave no-op (xgameruntime.cpp:66-67, 354-366).
- Verdict: MAP OUTDATED — xgameruntime.md:375-376 vs FINDINGS 2026-11-27 16:52 (FINDINGS.md:2097-2101, 2107-2108: 0x8924010d for this pair).

**8. Pair 5 {3e241977}/{d722b373}**
- Map says: ten entry points, "late or behind a feature flag", can stay refused (xgameruntime.md:90, 185-193, 387-390).
- Weave does: in kWindowsAnswers, passed to Windows (xgameruntime.cpp:68-69, 354-366).
- Verdict: MAP OUTDATED — xgameruntime.md:387-390 vs FINDINGS 2026-11-27 "the runtime's start and base object..." (FINDINGS.md:2078-2079: the program newly asks for {3e241977} once the base object is answered) and 16:52 (2097-2101).

**9. Pair 7 {973a344e}/{2549f142}**
- Map says: +0x18 asked for one 32-bit number, result unchecked, "Not answered" (xgameruntime.md:25-26, 203-207).
- Weave does: in kWindowsAnswers, passed to Windows (xgameruntime.cpp:70-71, 354-366).
- Verdict: MAP OUTDATED — xgameruntime.md:25-26 vs FINDINGS 2026-11-27 16:52 (FINDINGS.md:2106-2107: this pair answered S_OK).

**10. XUser, pair 3 {01acd177} and pair 9 {cef4fac0}**
- Map says: asked early for identity/privilege; "refusing keeps exactly that state" of no signed-in user (xgameruntime.md:162-175, 241-247, 370-371).
- Weave does: weave's own objects (xgameruntime.cpp:92-96, 152-322); +0x38 begins on the program's block with Windows' base object, the provider completes with 0x89245106 (202-246); other methods logged and "not implemented" (249-258, 282-307).
- Verdict: MAP OUTDATED — xgameruntime.md:12-13, 370-371 vs FINDINGS 2026-11-28 "the user" (FINDINGS.md:2721-2743: Windows hands out both interfaces; the weave now answers as a no-Xbox account).

**11. Pair 17, XNetworking {37e56907}**
- Map says: asked early, honest PC answer is "no network", keeping it refused is likely correct (xgameruntime.md:320-332, 368-369).
- Weave does: held (kHeld) and answered E_NOINTERFACE with the comment "held (rule 3, ExCorvus decides)" (xgameruntime.cpp:74-79, 383-386).
- Verdict: MATCH — both refuse; the code records ExCorvus's decision as the reason, which the map leaves as a decision.

**12. The other nine pairs (XStore x2, XGameUi, {8836fe87}, {a4f1aee2}, {b884675d}, {1b339674}, {704c3f58}, {bbfbdcc7})**
- Map says: can stay refused; no public name or few callers, late or behind a flag (xgameruntime.md:381-390).
- Weave does: not in any list, so QueryApiImpl logs once and returns E_NOINTERFACE, "not measured with Windows' runtime yet" (xgameruntime.cpp:388-389).
- Verdict: MATCH.

**13. Initialisation arguments and variants**
- Map says: Ex2 called with four arguments, two packed version pairs plus a flag and a pointer; variant chosen by which exports exist (xgameruntime.md:392-422).
- Weave does: the three init exports pass their arguments straight through to the Windows functions (xgameruntime.cpp:328-348), interpreting none of them.
- Verdict: MATCH.

**14. XErrorReport**
- Map says: only two call sites, always a code and a message; answering success changes nothing the program reads; the query-helper call path is not reached (xgameruntime.md:424-434).
- Weave does: returns 0 with a once-logged stated reason, "Windows' own error report is not used: it may send a report" (xgameruntime.cpp:20-27, 398-401).
- Verdict: MATCH — the answer is the success the map describes; the stated reason is extra prose, not a different behaviour.

### network.md

**15. The old "all network libraries connected to the real libraries" statement**
- Map says: "Today all of them are connected to the real libraries" (network.md:18-19).
- Weave does: the boundary is built — 49 refused, 29 passed (kEntries xgameruntime boundary in offline.cpp:45-123, console.cpp:390-401).
- Verdict: MAP OUTDATED — network.md:18-19 vs its own §6 (390-397) and FINDINGS 2026-11-26 "the network boundary" (FINDINGS.md:562-577).

**16. Which error channel the refusals use**
- Map says: set both the Winsock per-thread error via the real WSASetLastError and the Windows error, because the program reads WSAGetLastError (network.md:225-233).
- Weave does: set_wsa_error calls the real ws2_32.dll's WSASetLastError when loaded, then SetLastError (offline.cpp:227-239).
- Verdict: MATCH.

**17. WS2_32.dll refusals and their values**
- Map says: 18 functions refused; socket answers WSAENETDOWN after the WSAStartup exception, WSAStartup's replacement stays for a stricter setup (network.md:235-252, 390-397).
- Weave does: 18 WS2 rows (offline.cpp:53-73); socket sets WSAENETDOWN (327-330), WSAStartup returns WSASYSNOTREADY (341-342), getaddrinfo EAI_FAIL with null output (345-351).
- Verdict: MATCH.

**18. WINHTTP.dll refusals**
- Map says: 8 functions refused with documented failure values and ERROR_WINHTTP_CANNOT_CONNECT (network.md:254-272).
- Weave does: 8 WinHTTP rows (offline.cpp:81-88); each offline_winhttp_* sets that error and returns NULL/FALSE (356-400).
- Verdict: MATCH.

**19. libHttpClient.GDK.dll refusals**
- Map says: 23 refused — three E_FAIL, the rest E_INVALIDARG except the five retry/timeout setters (E_FAIL); the nine request getters with no public prototype are not refused (network.md:273-288, 314-326).
- Weave does: 23 rows (offline.cpp:100-122), implementations return those values (410-526); the nine getters are absent so offline_replacement returns nullptr (587-603).
- Verdict: MATCH.

**20. The 29 imports passed to the real library**
- Map says: offline_replacement returns nullptr for these; they only read or release what was never handed out, or are pure helpers (network.md:290-310).
- Weave does: library/name lookup returns nullptr for any import not in kEntries (offline.cpp:587-603); console.cpp then resolves it normally (402-403).
- Verdict: MATCH.

**21. The WSAStartup exception**
- Map says: §5.3 the one refusal that can stop the program in its own assert; §6 records that WSAStartup goes to the real library — ExCorvus's decision, reversible (network.md:338-341, 378-397).
- Weave does: is_socket_library_start recognises the name/ordinal 115 and the guard sends it to the real library (console.cpp:382-401); the replacement is kept and tested in offline.cpp:72, 341-342.
- Verdict: MATCH — the code is the option the map records as connected.

**22. HCHttpCallPerformAsync refusal shape**
- Map says: refused with a synchronous E_FAIL; no completion is synthesised (network.md:328-337).
- Weave does: offline_hc_call_perform_async returns E_FAIL and does nothing else (offline.cpp:423-425).
- Verdict: MATCH.

### MAP.md sections 2 and 4 (the watchdog)

**23. The watchdog is the program's own thread; rule 6**
- Map says: fn 0x2215a60 is a thread started by fn 0x2215a20 and stopped by fn 0x22161b0; AGENTS.md rule 6 forbids disabling it or reporting progress to it (MAP.md:180-184, 204-211).
- Weave does: boot_image.cpp never calls or writes the watchdog; all pointers to its memory are `const volatile` reads (741-745, 786-790).
- Verdict: MATCH — the program's thread runs untouched.

**24. The state cluster (pause, kick, scopes, stop, crash callback, progress stamp)**
- Map says: words at 0x71b6330/331/334/340/348, progress stamp at 0x71b6338 written only by fn 0x22159f0 (MAP.md:213-229, 264-270).
- Weave does: read_state reads all five words and the stamp (boot_image.cpp:745, 784-794); logs changes (795-843). The other fields in the table (0x71b62f0, 0x71b6308, 0x6844a20) are not read — they are measurement details, not answers.
- Verdict: MATCH.

**25. One pass, crash callback and progress reporter**
- Map says: 30 s unscoped / 300 s scoped budget, QPC sleep, callback installed by the run loop, reporter fn 0x22159f0 (MAP.md:231-270).
- Weave does: boot_image.cpp logs the callback as an image RVA, counts new reports and the longest unchanged gap with exactly those budgets in its text (795-887); no writes.
- Verdict: MATCH.

**26. The watch-scope table and its open/close functions**
- Map says: 64 slots x 72 B at 0x6844a20, opened/closed by fn 0xb5b6b0 / 0xb5b6f0, count in 0x71b6334 (MAP.md:243-252).
- Weave does: only the count 0x71b6334 is read (boot_image.cpp:788); no code opens or closes a scope. FINDINGS 2026-11-28 "the watchdog's whole state" records what the count did over a run (FINDINGS.md:2455-2467).
- Verdict: MATCH — the table is the program's own; the map does not require the weave to read it.

**27. The frame-event path and the "avoid long blocks" reading**
- Map says: the watchdog is not on the frame-event path; it stays armed, the program's loop reports progress, and the weave only avoids holding the program's thread beyond the budget (MAP.md:272-291).
- Weave does: only reads in this area; no watchdog hook, no progress report written by the weave (boot_image.cpp:741-889). Whether a given shim call is short is measured elsewhere (FINDINGS.md:3045-3063), not in this area's code.
- Verdict: MATCH for the read-only part; the "avoid long blocks" item is a rule, not a hook here.

**28. The kick byte as an injection point**
- Map says: 0x71b6331 has no writer in the image; "the measured behaviour of LEONIDA_TITLE_WATCHDOG=0 (boots survive) matches that" (MAP.md:219, 228-229).
- Weave does: the kick byte is read only (boot_image.cpp:787); no LEONIDA variable or write to that byte exists anywhere under weave/ (grep across weave/).
- Verdict: MATCH — the code does not raise the kick; the map's LEONIDA observation is outside this code.

## Code in my area the map does not mention at all

- xgameruntime.cpp:112-132 `windows_runtime()` / `windows_function()` — loads System32's runtime and resolves its exports (the newer pass-through path).
- xgameruntime.cpp:99-110 `find_pair()` — matches provider and interface GUIDs against the three lists.
- xgameruntime.cpp:152-322 `namespace user` as a whole — the object the program is given for XUser (structs 155-166, `windows_base`/`base_method` 175-191, `provider` 202-209, `query_interface`/`add_ref`/`release` 211-218, `add_async`/`add_result` 220-247, `not_measured_*` 249-258, tables and `object()` 260-320). Described in FINDINGS.md:2721-2743, not in xgameruntime.md.
- offline.cpp:131-172 `lower_ascii` / `same_text` / `same_library` / `library_index` / `find_by_name` — name and ordinal matching helpers.
- offline.cpp:174-206 `append` / `append_number` / `write_error` — fixed-buffer stderr line builder without allocation.
- offline.cpp:528-583 `replacement_for()` — a switch mapping each table row to its refusal; comment states the choice: "a table of addresses would be initialised by a dynamic initialiser at start-up, and nothing here may run before the C++ runtime."
- boot_image.cpp:760-771 `run_seconds_of()` — turns a QPC progress stamp into seconds since process creation for side-by-side logs.
- boot_image.cpp:795-809 `log_state()` — formats a watchdog-state change line, resolving the callback address to an image RVA.

## Measurement-only code (not an answer to the program)

- xgameruntime.cpp:18-27 `once()`/`g_log`, 29-38 `text_of()`, 134-150 `log_windows_answer()`/`log_once_per_pair()`, 193-200 `user::log_method()`, 361-365 the 32-line cap on query logs — stderr logging only.
- offline.cpp:128-129 `g_calls`, 208-225 `refuse()` (first-call stderr line), 605-642 `offline_refusals()`/`offline_report()` — counters and reporting only; network.md §7 describes them.
- boot_image.cpp:104-136 `WatchLine`, `g_watch_ring`, `remember_watch()`, `report_last_watch()` and 138-144 `end_of_run_report()` — in-memory ring of the last 10 s; no effect on the program's watchdog.
- boot_image.cpp:741-889 the whole polling block — progress-stamp and state reads, change logs with caps (`changes <= 200`, `state_lines < 100`), `most_scopes` — observation only; every pointer is `const volatile` and nothing is written.
