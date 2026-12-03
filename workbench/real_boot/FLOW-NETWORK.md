# FLOW: the program's network part gets a yes (one thing added to the weave's runtime)

Written 2026-11-29 ~23:35 for ExCorvus to check. NOTHING BUILT. Marks: [M] measured, [I] inferred, [OWN] the weave's
own choice, [?] not known.

Her words this is built on:
- "we don't need to completely rework the runtime, only add some stuff to it"
- "the weave needs to answer "yes i am logged in" at every step. saying it's offline is a no"
- [a personal detail of ExCorvus's PC or day taken out]
  [a personal detail of ExCorvus's PC or day taken out]

## What is there today [M]
- The program asks the runtime for its network part (pair {37e56907-...}/{bf2346b2-...}; the program's own name for it:
  XNetworking) once, at the very start, before the device. The weave answers "there is no such thing" (E_NOINTERFACE).
  Log of her port start 22:44, line 21.
- Windows' own runtime, asked for the same pair in a small hidden test program (no method called): gives the object.
  So the weave's answer is one Windows never gives.
- Every question on the player's side is already answered yes.

## What the program asks of that part [M: places and shapes; names: Windows' own texts + public order = I]
| place | what | who asks in the program |
|---|---|---|
| +0x18 | which local port (answer at once) | fn 0x1ddac00 |
| +0x20 / +0x28 | the same, asked "tell me later" / its result | fn 0x41f1150 / fn 0x41f10a0 |
| +0x40 / +0x48 / +0x50 | security details for an address: ask / size / result | fn 0x41e1860 / fn 0x41e15d0 |
| +0x70 | check a server's certificate | fn 0x41e0bd0 |
| +0x78 | "what is my connection" | fn 0xf9d80, fn 0x18e7260, fn 0x1cf8f00 |
| +0x80 / +0x88 | "tell me when it changes" on / off | fn 0x1cf8f00 |

## What the program does with "what is my connection" [M, read in the program file, net_hint.txt]
- fn 0xf9d80 "is there internet": yes when the call worked AND the first number of the answer is 3 or 4 (by the public
  list: internet access / limited internet access) - unless one byte of the program's own (image+0x9a43a4a) is set.
- fn 0x18e7260 "is the network ready": yes when the call worked AND the answer's byte at +0xc is set (public name:
  network initialised).
- fn 0x1cf8f00 "WAIT until the network is ready": asks; when the call FAILED it returns at once (today's case: the part
  "does not exist", so this step is skipped); when the answer says "ready" it returns at once; otherwise it makes an
  event, asks to be told when the connection changes (+0x80, with a small piece of its own at image+0x22188a0 that sets
  the event when the new answer says "ready"), and WAITS WITHOUT A TIME LIMIT for that event, then takes the notice off
  again (+0x88).
  So the program's start holds a place where it stands still until the system says "the network is ready". With us it
  never stood there. (ExCorvus earlier this evening: "the original boot ... has a delay ... it gets triggered by the
  runtime" - this is a place of exactly that shape. Whether it is THE place: not measured.)

## The flow
P = the program, W = the weave's runtime, Win = Windows' own runtime on this PC.

1. P asks for its network part.
   W: gives an object of the weave's own at Windows' method places, with Windows' own object behind it (the same way
   the title's number is done today: Windows' object, the weave in front). [NEW - this is the one thing added]
2. P asks "what is my connection" (+0x78) and "tell me when it changes" (+0x80 / +0x88).
   W: hands the question on to Win unchanged and hands Win's answer back unchanged. Win answers from this PC's own
   [a personal detail of ExCorvus's PC or day taken out]
   queue. [WINDOWS ANSWERS; nothing leaves the PC for a question about the PC] [? to be measured first, step 0]
3. P asks "which local port" (+0x18, +0x20 / +0x28).
   W: hands on to Win the same way IF step 0 shows that Win answers it without sending anything; otherwise the weave
   keeps it and says so. [?]
4. P asks for the security details of an address (+0x40 / +0x48 / +0x50) or a certificate check (+0x70).
   These belong to really talking to a server. W keeps them: the "tell me later" question is BEGUN and FINISHED properly
   through Windows' base object (as the user and save jobs are today), so the program never waits for something that
   does not come; its result says the request did not succeed. Logged every time. [OWN, rule 3: the weave sends nothing]
5. Everything else stays as it is: the network functions themselves stay refused by the weave, the firewall rules stay on.

## What is NOT known and decides the next step
- With a yes at step 2 the program will know "there is internet" and go further along that road than it ever has with
  us. The first thing it asks there that needs real sending is the next "no" on the strand. Which one it is: the log of
  one start will show. Each of those is decided when it shows, by ExCorvus (rule 3).
- What Win's answer is on this PC (the numbers), and whether asking it sends anything.

## Order
0. MEASURE (hidden, no game): the small test program asks Windows' own object "what is my connection" once and "which
   port" once, with the network watch beside it. Result: the answer's numbers, and whether anything was sent. Needs her
   word (it is a call into Windows' Xbox part on her account; it does not touch the player).
1. Second reader checks this flow against the record.
2. Build step 1, 2 (and 3 if step 0 allows), 4. The weave's own tests. One game test (two starts).
3. Commit (weave/xgameruntime.cpp, docs/SEQUENCE.md strand entry, docs/console-libs/xgameruntime.md 3.17, FINDINGS).
4. The port made current; her start; the log read.

## STEP 0 RESULT (2026-11-29 ~23:45, hidden test program pair_probe\net_hint_probe.exe, with her word "run it") [M]
- Windows' own runtime gives the networking object and answers both questions at once, with success:
  "what is my connection": 16 bytes written: first number 3, second 1, third 6, then the bytes 1 0 0 0.
  By the public names (from memory = I): level 3 = internet access; cost 1 = not metered; line kind 6 = cable
  (Ethernet); network ready = yes; near data limit / over limit / roaming = no.
  "which local port": 3074.
- Sent during the 12 s watched: NO new TCP connection by any process; no UDP endpoint by the test program or by
  Windows' gaming services (one by an unrelated program of hers).
- So for the program: "is there internet" = yes (3), "is the network ready" = yes -> the wait without limit is passed
  at once. Step 3 of the flow (the port) can go to Windows too.
- [a personal detail of ExCorvus's PC or day taken out]
  [a personal detail of ExCorvus's PC or day taken out]
  the 'ready' byte.) What really goes over which line is a different thing and nothing goes out anyway.

## Changes taken from the second reader (CHECK-NETWORK.md, 2026-11-29 ~23:55; verdict GO WITH CHANGES; all taken)
1. CORRECTED: the program does not ask for its network part once. Every wrapper asks for the part again, calls one
   method and lets go of it. Once its network layer is up it asks "is there internet" on every pass of its network
   update. (The log shows one line only because the weave writes the first ask per interface.)
2. ONE front object per Windows object, kept and counted, not a new one for every question (title::front makes a new
   one each time; with a question on every pass they would pile up).
3. The WHOLE server group stays with the weave: +0x40 / +0x48 / +0x50, the wide-text form +0x58 / +0x60 / +0x68 (the
   program does not use it), +0x70.
4. RISK written down: if Windows answers "not ready" inside the program's process, the program stands still on its
   main thread before the window (the wait without limit: WaitForSingleObjectEx(event, no limit); event by
   CreateEventA; its own task queue for the notice through the base object's +0x60 with (3, 3)). That would be Windows'
   true answer: let it stand, write it down, never patch it.
5. Windows' answer is READ AND LOGGED in the first real start too (inside the program's process Windows already refuses
   interfaces a small test program gets): the weave logs the result code and the answer's numbers, first asks only.
6. Every "networking is held" line of the record changes in the same commits: docs/SEQUENCE.md, docs/INDEX.md,
   weave/README.md, docs/console-libs/xgameruntime.md 3.17 (+ FINDINGS).
- Also from the reader [M by the reader]: WHO waits: one caller of the waiting function is the program's own WSAStartup
  function - it waits right before WSAStartup, the first time only; that path starts in what reads as the program's main
  function, on the main thread, very early. The other callers: the network layer's own start and one method of a class
  not identified. Step 4 is safe: failed requests are logged, cleaned up, 'false' returned; no breakpoint on those
  paths; request objects carry a 30 s limit of their own; the certificate check is reached only from the WinHTTP path
  (WinHttpOpen refused). What a yes opens next: the network update walks the socket list (socket refused, handled); an
  online state machine reads the program's player-slot table; the reader's guess at the next "no": the user's sign-in
  token (not seen within two levels).
- Not measured (said by the reader): whether Windows' runtime reaches its Xbox services to answer the question inside
  the program's process (step 0 saw nothing sent from the test program).

## BUILT 2026-11-30 ~00:10 (ExCorvus: "build it, test" / "like you recommended"); UNCOMMITTED; build 27/27
- weave/xgameruntime.cpp: kHeld gone; `namespace network` (after `permanent`): ONE object (g_front) at Windows' method
  places, Windows' own object asked for once and kept; +0x18 / +0x20 / +0x28 (port), +0x78 (connection: logged at the
  first ask, at every NEW answer (up to 48) and at powers of two), +0x80 / +0x88 (notice) handed to Windows; server
  group +0x40 / +0x48 / +0x50, +0x58 / +0x60 / +0x68, +0x70 kept by the weave: asked-later ones begun on the program's
  block through Windows' base object (save::begin_job / plain_job) and finished with 0x80072EFD ('could not connect',
  the weave's OWN choice); every other place 'not implemented', logged. If Windows gives no object, the program is
  told the same and it is said. Log lines start '[xgameruntime] the network part:'.
- weave/tests/test_gfx_stubs.cpp: it had pinned the old decision (networking refused) and failed; now it checks the
  new one (given when Windows gives it, one object of the weave's, the same when asked again; no method called).
- weave/README.md: the runtime line.
- Start file for the game test by her own hand: WORK\start_game_test_myself.cmd (-NoBuild; says into
  WORK\game_test_by_hand.txt).
- RISK stands as written: if Windows says 'not ready' inside the program's process the program waits before its window.

## RESULT 2026-11-29 23:38 (game test started by her own hand through WORK\start_game_test_myself.cmd; both runs PASS)
- INSIDE THE PROGRAM'S PROCESS WINDOWS' RUNTIME GIVES NO OBJECT FOR THE NETWORK PART: 0x8924010d (the same code as for
  package, display mode, speech). The program is told the same. The "no" stands, now Windows' own. Left standing.
- The program asks for the part > 2,000 times in the measuring run (one object, counted).
- Nothing else changed: UI fault image+0x161b994 at 12.6 s (plain run); no device lost.
- MEANING: the fifth interface refused in the process but given to a small test program. The open question is ONE:
  what differs between the test program and the program's process for Windows' runtime (how the runtime is started;
  what process it is). Never measured.
- Committed: head fe42509 (1280 commits, releases build-1275 / build-1280). Port made current.

## 2026-11-30 ~00:20 - after the flag (game test 00:04 / 00:05, both PASS, both runs with the new start)
- Both runs: flag word 0xa -> Windows woken with 0x2; package, display mode, speech, network GIVEN every time; connection
  'internet, ready, cable'. Same UI stop image+0x161b994 (12.8 s plain, 26.9 s measuring). Refused by the weave (offline.cpp):
  getaddrinfo, HCInitialize (installation's libHttpClient), socket.
- ExCorvus (model now Opus again; her words): "noo, claude, my fable limit ran out. you are opus again. we need to be carefuller now"
- ExCorvus: "refung the network calls is a not, but the weave needs to answer yes in some form x.x"
- Offered three forms (1 Windows answers for real behind the firewall, 2 the weave says yes itself, 3 between); recommended 1.
- ExCorvus: "i think the weave needs to say yes itself because the yes might not come from inside the house when it gives
  network calls" (MEANING as I take it: on the Windows console the 'yes' to a network call comes from OUTSIDE the machine (a
  server); there is no outside here, so the weave stands where the outside would stand. Not yet confirmed with her.)
- Rule touch: AGENTS rule 4 ('do not return success for work that was not done') and rule 3 (nothing online). Her decision.
- NOTHING BUILT. Next: read only what the program does after each yes, flow first.

## 2026-11-30 ~00:40 - her question after the reading (nothing built, nothing started)
- ExCorvus: "is the solution that you need to answer them?"
- While I read (network.md 2.2-2.7, 5; port log 22:44: the weave answers 17 WS2_32 imports there too and refused getaddrinfo,
  HCInitialize, WinHttpOpen), ExCorvus: "calm down" / "you were thinking about console only things again".
- CORRECTION TAKEN: the program's network calls are plain Windows calls (Windows' socket library WS2_32, Windows' web library
  WINHTTP, plus the installation's own libHttpClient). All are on this PC. The weave's refusal (offline.cpp) stands in Windows'
  place. Not 'servers / Xbox services / what a console would say'.
- Fact kept for her decision (rule 3): Windows' name helper does the name lookups; the program's firewall rule does not cover it.
