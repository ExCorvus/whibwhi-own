# CHECK-NETWORK - second reader on FLOW-NETWORK.md (2026-11-29, read only, nothing run, nothing sent)

## In plain words

- The flow reads the program correctly. The waiting place really waits with no time limit, on its own
  event, until Windows says "the network is ready". It sits in the program's network start; the first
  time it is reached is on the main thread, very early, before the device. Two more places reach it later.
- One sentence is not right: the program does not ask for its network part only once. It asks for it
  again for every question and lets go right after, and once its network layer is up it asks "is there
  internet" on every pass of its network update. Our log prints only the first time. So the weave's
  object in front must not be made new for every question, or it piles up.
- A risk: if Windows answers "not ready", the program stands still on its main thread, before the window.
  That is the program's own behaviour with Windows' true answer: let it stand, write it down.
- The small test program cannot promise Windows' answer inside the program's process (Windows already
  refuses some interfaces there that the test program gets). The first start shows the real answer.
- The server questions are safe to keep with the weave: when they fail, the program writes a line, cleans
  up and carries on, with a time limit of its own. No stop, no endless retry. The certificate check is
  only reached from the program's web path, which never gets a handle today.
- Missing: the unused second form of the same server question must stay with the weave too.
- Your account: this asks about the PC's connection, not who is signed in, and other runtime questions
  already go to Windows on your account. Not measured: whether Windows' Xbox part reaches its services for it.
- After the yes, the next "no" is most likely the player's sign-in token: your decision when it shows.

GO WITH CHANGES: correct "asked once"; one front object per Windows object; keep the whole server group
with the weave, the unused form included; write the waiting place and its risk into the flow; read Windows'
answer in the first start too; change every "networking is held" line of the record in the same commits.

## The points

### 1. The [M] statements

- **fn 0xf9d80** (MEASURED, disassembled myself): calls fn 0x4f942e0 (a leaf: `mov al, [image+0x9a43a4a]; ret`);
  when that byte is non-zero returns 0. Otherwise calls the +0x78 wrapper fn 0x55e0e30 with a 16-byte stack buffer,
  returns (HRESULT >= 0) AND (first dword - 3 < 2), i.e. level 3 or 4. Flow statement TRUE.
  It is reached only through fn 0xf9d50 (piece 0xf9d70 -> 0xf9d80), which also checks the same byte first.
- **fn 0x18e7260** (MEASURED): +0x78, returns (HRESULT >= 0) AND byte at +0xc. TRUE.
- **fn 0x1cf8f00** (MEASURED), in order:
  1. +0x78 into [rsp+0x40]; HRESULT < 0 -> return; byte +0xc (rsp+0x4c) != 0 -> return. TRUE.
  2. fn 0x5bf9d30(rsp+0x28): a small object of the program's own (table rva 0x6187a88, two dwords 1,1, handle 0).
     fn 0x1d109e0(obj, 3, 3): if obj+0x10 already holds a handle it closes it and returns false; else stores 3,3 and
     calls fn 0x55dd794(3, 3, &obj+0x10). fn 0x55dd794 asks the BASE OBJECT pair (rva 0x5f41040 used for both GUIDs)
     and calls its method +0x60 with (3, 3, out), then +0x10 Release. INFERRED: +0x60 = public XTaskQueueCreate,
     3 = Immediate (public enum, from memory: Manual 0, ThreadPool 1, SerializedThreadPool 2, Immediate 3).
     So YES: the program makes a task queue of its own for the notice, both ports Immediate (the callback runs at
     once on whatever thread Windows signals it from). fn 0x2212c80 at the end closes it (via 0x55dda98 /
     0x55dd9b0 / 0x55dda38: by shape terminate, dispatch, close handle - INFERRED).
  3. `CreateEventA(NULL, 1, 0, NULL)` (import read from the slot: api-ms-win-core-synch-l1-1-0 CreateEventA):
     manual-reset, not signalled. Failure -> GetLastError, skip.
  4. +0x80 wrapper fn 0x55e0ea0(queue = [rsp+0x38], context = event, callback = image+0x22188a0, &token rsp+0x20).
     The wrapper passes the four unchanged to method +0x80 (MEASURED). Failure -> CloseHandle, close queue.
  5. **`WaitForSingleObjectEx(event, 0xFFFFFFFF, FALSE)`** at 0x1cf8f87 (import read from the slot). INFINITE,
     not alertable. "Waits without a time limit": TRUE. A non-zero return only calls GetLastError and goes on.
  6. +0x88 wrapper fn 0x55e0f44(token, dl = 1) (by public shape: unregister, wait = true), CloseHandle(event),
     close the queue.
- **piece image+0x22188a0** (MEASURED, no .pdata): `cmp byte [rdx+0xc], 1; jne ret; jmp [rva 0x6793b18]`, the slot
  is **SetEvent**. rcx = context (the event), rdx = the hint. TRUE.
- **byte image+0x9a43a4a** (MEASURED): in .data beyond the file's raw bytes (starts 0). Read only by leaf
  0x4f942e0. Written only in a piece without .pdata at 0x41f0580 (reached by a tail jump from fn 0x41f0450, a
  dispatcher that hands one message to five handlers; fn 0x41f0450 is called from fn 0x2205fd0): message kind 0x24
  (with field +8 == 0) sets it to 1 and then calls fn 0x41f0100 (which, when the network layer is up, closes the
  program's socket list and clears byte 0x9a43a49); kind 0x25 sets it to 0. fn 0x3dadc30 reacts to kind 0x25 as
  well (asks "network ready" there). INFERRED guess, not checked: kinds 0x24/0x25 are the system's suspend /
  resume (the "held / woken" call-back SEQUENCE lists as NEVER coming) - so today the byte stays 0.
- **"asked once, at the very start"** (flow line 13): the log line is written by `log_once_per_pair`
  (weave/xgameruntime.cpp line 1848 path), so it shows the FIRST ask only. MEASURED in the program: every wrapper
  (fn 0x55e0e30, fn 0x55e0ea0) asks the pair anew (fn 0x55de048 with rva 0x5f41170 / 0x5f41180), calls one method,
  and calls +0x10 Release right after. Today only the first ask is reached on the paths read (the start's wait fails
  at once; the network update is gated, see point 2), so "once" may be true TODAY, but it is not what the program
  does with a yes. Statement to correct.

### 2. Who calls fn 0x1cf8f00, and when

`reached_by(0x1cf8f00, 2)` (MEASURED): fn 0x5a61140 (at 0x5a61164); fn 0x1d400d0 (at 0x1d400d9); a chain of three
jump pieces 0x58211d0 -> 0x58211e0 -> 0x58211f0 -> fn 0x1cf8f00, entered from fn 0x41e9e70 at 0x41e9e8f.

- **fn 0x5a61140** = the program's WSAStartup function (docs/console-libs/network.md 2.1). MEASURED: a counter at
  rva 0x78d5488 is incremented on every call and the work is done only when it was 0; the work is
  `fn 0x4daa2b0; fn 0x1cf8f00 (THE WAIT); WSAStartup(2, ...); int3 when non-zero`. So the wait comes right BEFORE
  WSAStartup, the first time only. Reached from:
  - piece 0x5a61130 <- fn 0x221edc0 at 0x221ee26 <- fn 0x1d109b0 <- fn 0x5a91bd0. fn 0x1d109b0 MEASURED: stores an
    argument, calls fn 0x221edc0, then loops `fn 0x4eacc70` while it returns true, then fn 0x221ef90, returns a
    stored exit value. INFERRED: that is the program's main function (start-up, run loop, shut-down) on the
    process's MAIN THREAD. In fn 0x221edc0 the call at 0x221ee26 comes after only four calls and a thread-storage
    set-up, before the rest of the start-up. INFERRED: this is the "asked at the very start, before the device" of
    the 22:44 log. So with a yes the first possible wait is on the main thread, very early. Where exactly the
    watchdog thread is started relative to this was not read.
  - fn 0x5bf0410 at 0x5bf0439 (the network update's "switch on", only when "is there internet" says yes, see 4).
    By the counter this second call does nothing.
- **fn 0x41e9e70** (MEASURED): the program's network-layer start, guarded by byte rva 0x9a43a48 (0 -> runs once,
  sets it to 1 right after the wait). Reached from fn 0x41e99a0 <- fn 0x22082d0 (at 0x220843a) <- fn 0x1dcc620
  (twice) and fn 0x220f4c0. fn 0x22082d0 also stores fn 0x2208b90 (the network update chain) into a structure as a
  function pointer. Thread not determined. STOPPED here (third level).
- **fn 0x1d400d0** <- fn 0x5af53b0, which has no direct caller; its address lies once in read-only data
  (rva 0x654cf30), so it is a virtual method of a class not identified. STOPPED here.

So: three places can wait; each once. With Windows saying "ready" none waits.

### 3. When the server and port questions fail

All MEASURED; none has an `int3` on its failure path.
- **+0x40, fn 0x41e1860**: before asking it prepares the program's own request (fn 0x41e19a0, then fn 0x41e1a30
  with 0x7530 = 30000 and two fields; fn 0x41e1a30 stores that number and the current time - INFERRED: a 30 s
  time limit of the program's own). A negative HRESULT from +0x40 -> one log line via fn 0x2675a0 naming
  "XNetworkingQuerySecurityInformationForUrlAsync" with the code, fn 0x189bf90 (cleans the request), returns false.
  fn 0x41e1860 has no direct caller; its address is in a table (rva 0x65b5960) - a virtual "start" of a request
  class. Who retries after false: NOT read. But the class's tick fn 0x41e1d40 (reached from fn 0x41e16b0, the
  table's own entry) counts a field +0x120 down by the elapsed time while "network ready" (fn 0x18e7260) says no,
  and fails the request when it runs out (MEASURED shape; INFERRED meaning). So no endless wait inside the program.
- **result, fn 0x41e15d0** (table rva 0x65b5978): +0x48 (size) failing -> fn 0x57d1ec0 (a report function: 176
  bytes, no int3, a per-thread re-entry flag, returns) and returns; +0x50 failing -> the same. Carries on.
- **Port +0x20, fn 0x41f1150**: identical shape to fn 0x41e1860 (same preparation, same 30000, same log with
  "XNetworkingQueryPreferredLocalUdpMultiplayerPortAsync", clean-up, false). **+0x28, fn 0x41f10a0**: failure ->
  fn 0x57d1ec0, return; success writes the 16-bit port to two places. **+0x18, fn 0x1ddac00**: failure -> one log
  line, return false (as xgameruntime.md 3.17 says).
- **+0x70, fn 0x41e0bd0**: called with a WinHTTP request handle (field +0x90); failure -> log, store the code,
  `WinHttpCloseHandle`, carry on. INFERRED: unreachable while WinHttpOpen is refused (network.md 3.3).
- So step 4 is safe both ways: a failure at the start (synchronous) and a completion with a failure are both handled.
  Completing through Windows' base object (as user::add_async / provider / add_result do) matches how a real
  network error would arrive; the failure code chosen is the weave's own and must be written as OWN.

### 4. What a yes opens (first steps only)

Callers of fn 0xf9d50 (MEASURED): fn 0x266ea0 (twice), fn 0x5bf0410, fn 0x3dd4e10 (twice), fn 0x1d26d80 (twice),
fn 0x93cdc0. Of fn 0x18e7260: fn 0x18e7220 (piece), fn 0x3dadc30, fn 0x41e1d40.
- **The network update** fn 0x266ea0 (runs only after the network-layer start set byte 0x9a43a48, checked in
  fn 0x266cf0; reached through fn 0x2208b90, the function pointer of point 2): asks "is there internet" on EVERY
  pass. With state 0 and a yes -> fn 0x5bf0410: state on (fn 0x1dec210(1)), WSAStartup function (no-op, counter).
  fn 0x1dec210 walks the program's own socket list through its socket wrapper fn 0x41e6680 -> `socket` is refused
  by the weave (network.md 2.2: checked, fails cleanly). Next pass with a yes: state 2. A later no: log + fn
  0x41ef490 (tear down). MEASURED shape.
- **fn 0x3dd4e10, fn 0x1d26d80, fn 0x93cdc0**: after the yes they look at the program's own table of four player
  slots (fn 0x4fb0ea0: a bit of a per-slot byte; fn 0x51180f0: a per-slot record) and set small state numbers
  (7, 8; 5, 7). INFERRED: the program's own "can this player go online" state machine. What fills those slot bits
  was NOT read; no runtime wrapper and no import is called directly inside these three functions.
- **The program's request objects** (port, server security) stop timing out on "network ready" and go on to ask +0x20
  / +0x40 (fn 0x41e1d40).
- NOT seen within two levels: the user's token and signature (+0xb8 of the user, fn 0x41e49f0 per xgameruntime.md
  3.x) or libHttpClient. INFERRED next "no": the token, asked of the weave's own user object, which answers "not
  implemented" for that place today.

### 5. Against the record

- FINDINGS Current state ("XNetworking stays held; the network stays refused"), FINDINGS 2026-11-27 ("The user and
  networking interfaces are held (rule 3 ... ExCorvus decides)"), docs/INDEX.md "Networking is held",
  xgameruntime.md section 0 and 3.17 ("the honest answer is and stays 'not available'"), weave/README.md, the
  kHeld comment, SEQUENCE strand N ("refused by the weave"): all say held. Not a contradiction of a RULE - rule 3
  forbids going online, and the record names this a decision of ExCorvus. Her words of tonight are that decision;
  they must be quoted in FINDINGS and every one of those lines changed in the same commits. The flow's commit list
  misses INDEX.md and weave/README.md.
- The user precedent (xgameruntime.cpp lines 80-90, 201-206, 1389-1393; FINDINGS 2026-11-28): the user goes to the
  weave on her account because Windows would answer with her Xbox user (ExCorvus: "no signing in while testing").
  The title's number was taken off Windows "so that the question does not reach Windows' Xbox part on the user's
  signed-in account" (xgameruntime.md section 0). +0x78/+0x80/+0x88 are about the PC's connection, not the user; the
  base object, system interface and state reporting already go to Windows' runtime on her account. So passing them
  is CONSISTENT with the record, as far as the record goes. OPEN (not measured): whether Windows' runtime, for this
  question, reaches its Xbox services on her account. From memory, Windows builds the hint from its own network list;
  step 0's network watch checks the "nothing sent" part only.
- My view on what should stay with the weave: the whole server group (+0x40/+0x48/+0x50, +0x58/+0x60/+0x68, +0x70).
  From memory, Windows' runtime answers the security information from the title's network security configuration,
  which on a PC can mean asking Xbox services - so the weave keeping it is right by rule 3. The ports: either is
  defensible; nothing downstream can use them (sockets refused). Keep them with the weave until step 0 says Windows
  answers them without sending anything, as the flow says.
- Rule 4: completing with a failure is not "success for work not done". OK. Rule 6 (watchdog): the wait is the
  program's own; nothing in the plan touches the watchdog. OK.
- Negative verification (her rule): if the start stands still at the wait, that is a finding about Windows'
  answer in the program's process - record it, do not add a time limit or answer "ready" in Windows' place.

### 6. What the flow forgot

- **The front object's life** (MEASURED in the wrappers): every question = ask the pair, one method, Release.
  title::front makes `new Front` per ask and deletes only when Windows' Release returns 0. If Windows' network object
  is long-lived (its count never reaches 0 - not measured), one front leaks per question, and "is there internet" is
  asked on every pass of the network update. Make one front per Windows object pointer (or measure Windows' count in
  step 0).
- **QueryInterface (+0x00)** passed on returns Windows' bare object, past the front. The ten wrappers never call it
  (MEASURED), so harmless; worth one comment.
- **The places the program does not use**: +0x30/+0x38 (by public order: port-changed notice on/off; Windows' own
  text at +0x30 names the port query), +0x58/+0x60/+0x68 (the wide-text security information - a server question:
  keep with the weave, log, fail), anything after +0x88 (by public headers, from memory, further functions such as
  statistics and configuration settings may follow; not measured). The 64-place pass-on table hands all of them
  to Windows unless overridden.
- **The public hint** (FROM MEMORY, public XNetworking.h; check against Microsoft's page): `XNetworkingConnectivityHint`,
  16 bytes: +0x0 connectivityLevel (u32: 0 Unknown, 1 None, 2 LocalAccess, 3 InternetAccess, 4
  ConstrainedInternetAccess), +0x4 connectivityCost (u32: 0 Unknown, 1 Unrestricted, 2 Fixed, 3 Variable), +0x8
  ianaInterfaceType (u32), +0xc networkInitialized (bool), +0xd approachingDataLimit, +0xe overDataLimit, +0xf
  roaming. The program's reads (+0x0 as level 3/4, +0xc as a byte, a 16-byte buffer) agree (MEASURED). Public
  signatures (from memory): GetConnectivityHint(hint*); RegisterConnectivityHintChanged(queue, context, callback,
  token*); callback(context, const hint*); UnregisterConnectivityHintChanged(token, bool wait) - match the argument
  shapes measured. Also from memory: Microsoft's page says the console's network may not be initialised when a
  title starts and titles should wait for networkInitialized; on a PC it is normally already true.
- **A possible race** (INFERRED): if "ready" turns true between the first ask and the registration, the program
  relies on Windows calling back; whether Windows calls back once at registration is not known (not measured).
- **The callback thread**: Immediate queue -> SetEvent runs on Windows' thread. Nothing for the weave to do; the
  flow's "onto the program's own queue" is right in that the queue is the program's.

## Where I stopped reading

- fn 0x1d400d0's class (virtual, table at rva 0x654cf30) and fn 0x41e9e70's thread: not followed past three levels.
- Who calls the request classes' "start" (tables at rva 0x65b5960 / 0x65b5860) and what it does after "false":
  not read; only the time-limit tick fn 0x41e1d40.
- What fills the player-slot bits read by fn 0x4fb0ea0 / fn 0x51180f0: not read.
- Where the watchdog thread is started relative to fn 0x221edc0's early network call: not read.
- Message kinds 0x24 / 0x25 (suspend / resume guess): not confirmed.
- No log of a run was read; the "line 21" and the hidden probe results are taken from REAL-BOOT.md as written.
