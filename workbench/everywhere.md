# Looking everywhere (run 14:15, read only, 2026-11-28 ~14:25)

Method: every kind of log line, by when it is first seen; what starts after the first picture (line 967) and before
the fault (line 3519). Raw: everywhere_1415.txt.

Candidates outside graphics (not followed yet):
1. XUser held: QueryApiImpl XUser -> E_NOINTERFACE (line 162, at start; rule 3, ExCorvus decides). Also XNetworking
   held (line 160). On the console a user is always signed in; the UI's empty script value could be a per-user value.
2. Online refused right after the first pictures (~57.6 s): getaddrinfo, libHttpClient HCInitialize.
3. Memory: queue slot 31 CopyPageMappingsBatchX first call: 1 batch (pool of 99,776 pages); the weave records which
   view page shows which pool page, but "nothing reads this record yet": the GPU's views do not follow it (code
   d3d12_xs.cpp ~6079-6133). A GPU-side gap (pictures through such views show nothing), not a CPU fault cause.
4. Texture library: xg texture method +0x50 not provided (line 1969).
5. Sound starts at ~line 1188 (AcpHal, xapu, chad) - answered.
6. Frame pacer: frame waits ~30 ms each, statistics answered; watchdog reports every ~0.07 s; crash callback armed.
7. Device slot 61 (samplers) called just before the fault on thread 26824.

## XUser, read in the exe (2026-11-28 ~14:40, read only; raw xuser1-3.txt)
- The XUser provider id (.rdata 0x5f41110) is used by 21 small functions, one per user method. Each asks the runtime
  for the user interface (fn 0x55de048 -> QueryApiImpl), and if that fails RETURNS THE FAILURE to its caller without
  calling anything; else it calls one method (+0x18 .. +0x110, 21 different) and lets go of the interface.
- So with XUser held, every user question of the program gets "this part does not exist" (E_NOINTERFACE), not a
  user's answer and not "nobody is signed in".
- Callers sit in several places (0x5615xxx/0x5616xxx block, 0x3db0xxx-0x3db1xxx, 0x2211xxx-0x2219xxx, 0x41e4xxx,
  0x190a050, 0x1a339e0, 0x1dbc550, 0x580bb70, 0x5886050, 0x59257e0, 0x5abc9xx). Method names NOT read (the interface
  layout is not in the exe; naming them from the public header order would be a guess).
- The run log shows XUser only once (logged once per pair), so which of the 21 the program asks, how often and when,
  is not measured.

## The 21 user questions, named where the exe lets it be (2026-11-28 ~15:10, read only; raw xuser_map*.txt, xuser_ifaces.txt, gw_*.txt)
- Provider id {01acd177-91f9-4763-a38e-ccbb55ce32e0} (.rdata 0x5f41110). 20 of the 21 thunks ask for
  interface {01acd177-...} itself; ONE (fn 0x55de420) asks for a second interface {cef4fac0-7676-4a94-a119-4c43f9eb5b74}
  (.rdata 0x5f41120). Both ids exist in Windows' own xgameruntime.dll.
- Method slots used on {01acd177}: +0x18, +0x20, +0x28, +0x38, +0x40, +0x48, +0x50, +0x58, +0x60, +0x68, +0x70,
  +0x98, +0xa0, +0xa8, +0xb0, +0xb8, +0xc0, +0xc8, +0x108, +0x110 (20 distinct).
- Named by the program's own error texts / code shape (measured):
  * +0x20 close the user (the dispose function calls it once and frees the handle).
  * +0x28 compare two users -> "the same" (fn 0x5886050 returns eax == 0; same pointer answers 1 without a call).
  * +0x48 the user's LocalID ("Failed to get User LocalID with HRESULT").
  * +0x58 the user's ID / xuid ("Failed to get User ID with HRESULT").
  * +0xa8 resolve a privilege with UI ("XUserResolvePrivilegeWithUiAsync" in fn 0x3db0700).
  * +0xb8 get token and signature ("XUserGetTokenAndSignatureAsync" in fn 0x41e49f0).
  * +0x38 register a change-event callback (fn 0x1dbc550 builds {user, type tag 0x9ab3020, callback 0x2219490}).
  * +0x98 a number 1..3 kept only when in 1..3 (fn 0x3db13a0) -> shape of an age group (inference).
  * +0x18 (interface {cef4fac0}) gamertag into a caller buffer, capacity 0x15 ("Getting Gamertag failed with HR", fn 0x5616820).
- NOT named (11): +0x18 (interface {01acd177}), +0x40, +0x50, +0x60, +0x68, +0x70, +0xa0, +0xb0, +0xc0, +0xc8, +0x108, +0x110.
  Their callers carry no text; naming them needs either the vtable order of Windows' own copy (not yet read) or the
  run-time observer (which of them is called, when, with what).
- In run 14:15 only interface {01acd177} was asked (the second one is only asked when a user is actually there).

## Probe 15:20 (Temp\opencode\user_probe, local tool, not in repo; no program, no method called)
- InitializeApiImpl(0x6336, 0x2712) = 0; QueryApiImpl(provider {01acd177}, iid {01acd177}) = 0, object given, methods in
  Windows' xgameruntime.dll, let go; QueryApiImpl({01acd177}, {cef4fac0}) = 0, same. UninitializeApiImpl = 0.
  0 TCP, 0 UDP during the probe.
- So Windows HAS both user interfaces: the weave's "does not exist" (E_NOINTERFACE) is an answer Windows never gives.
- Whether a user is signed in can only be asked by adding the default user (silently or with UI) = signing in. Not done.

## Windows' own runtime read (15:40; probe_vt.txt, gw_vtnames.txt, xuser_add.txt, gw_8915.txt)
- Probe printed the method tables of both interfaces Windows hands out (no method called): interface {01acd177} 48+
  entries (vtable rva 0x31b780), {cef4fac0} vtable rva 0x31b910.
- Anchors by Windows' own texts inside the methods: +0x40 'XUserAddAsync' (its result), +0x80 GamerPictureAsync, +0x90
  its result, +0xa8 ResolvePrivilegeWithUiAsync, +0xc8 TokenAndSignature result, +0xd0/+0xe0 TokenAndSignatureUtf16,
  +0xe8 ResolveIssueWithUiAsync, +0xf8 its Utf16, +0x128/+0x130 AddByIdWithUiAsync + result, +0x138/+0x140
  MsaTokenSilently, +0x150 IsStoreUser; +0x78 jumps into the second interface's +0x18 (gamertag). Results without a
  payload fold into one shared function (rva 0xadf20) at +0xb0, +0xf0, +0x100.
- The anchors agree slot by slot with the order of the public XUser API, so between anchors (inference with every
  anchor agreeing): +0x18 Duplicate, +0x20 Close, +0x28 Compare, +0x30 GetMaxUsers, +0x38 AddAsync, +0x40 AddResult,
  +0x48 GetLocalId, +0x50 FindUserByLocalId, +0x58 GetId, +0x60 FindUserById, +0x68 GetIsGuest, +0x70 GetState,
  +0x98 GetAgeGroup, +0xa0 CheckPrivilege, +0xb0 ResolvePrivilege result, +0xb8 TokenAndSignatureAsync, +0xc0 its
  result size, +0x108 RegisterForChangeEvent, +0x110 UnregisterForChangeEvent.
- CORRECTION of 15:10: program's +0x38 is AddAsync (fn 0x1dbc550 builds an async block {queue, context, callback
  0x2219490}), not a change-event registration; the callback 0x2219490 calls +0x40 AddResult.
- The program's start: fn 0x5bb5390 calls fn 0x1dbc550 with option 1 (= add the default user silently), only when it
  has no user yet. The callback: if AddResult fails or gives no user -> frees the block, sets byte 0x71b9550 (rip
  0x22194d4) = 0, nothing else (no UI, no retry there). If a user: fn 0x5abc920 / 0x2212190 take it in.
- Program's GetState use (fn 0x2211400): state 2 or failure -> treats as signed out (four user slots checked).
- Windows' 'nobody signed in' answer: AddAsync completes through the sign-in service asynchronously; no fixed code in
  AddAsync/AddResult (only 0x80070057 invalid argument). The user error family 0x89245100.. is used in the dll; which
  number is 'no default user' is NOT in this PC's Windows SDK winerror.h -> not named (would be a guess).

## Windows' answer in a local account without an Xbox account (14:59, account 'claude', C:\Users\Public\claude_probe)
- InitializeApiImpl = 0; QueryApiImpl(user) = 0 object; AddAsync(option 1 silent) = 0 (accepted); completion came;
  AddResult = 0x80070002, no user. UninitializeApiImpl = 0.
- 0x80070002 is the generic 'file not found' code, not one of the user family 0x89245xxx. Open: whether Windows means
  'no default user' or 'no game identity' (the probe is not a registered title, no MicrosoftGame.config with it). The
  program in the weave is not registered either. Not separable without more measuring.

## Second probe in 'claude', next to a temporary copy of the program's MicrosoftGame.Config (15:02; copy deleted after)
- Same steps; AddResult = 0x89245106, no user (user error family). So the first 0x80070002 was the missing identity
  file, not the user. 0x89245106 is Windows' measured 'no user' answer for this title in an account without Xbox.
  (Its public name, I believe 'no default user', is from memory, not read.)
- Network during it: gamingservices -> 13.69.141.149:443 at 15:02:51 (Windows' Gaming Services itself, with the
  title identity); the probe process opened nothing itself (as far as the 0.5 s watch saw).

## How Windows delivers the answer back (15:20, measured; Temp\opencode\user_probe\async_probe.cpp, on the main account,
## base object only - no user, no title)
- The program's async block for 'add the user' carries the program's own queue (fn 0x1dbc550: block +0 = fn 0x5925880
  = global 0x71b90a0). The program pumps that queue itself: fn 0x63ad90 calls fn 0x55dd9b0 = base object {073b7dcb}
  method +0x80 (queue, port 0 then port 1, wait 0) = the work port then the completion port, until empty.
- The task queue and the async calls are methods of Windows' runtime base object (already passed to Windows).
- Measured by doing: base +0x38 = begin an async call (block, context, identity, name, provider) -> 0; the provider's
  begin step calls base +0x50 = complete (block, 0x89245106, 0); the block's callback came (null queue -> Windows'
  own thread); base +0x18 = status -> 0x89245106; base +0x58 = result (block, identity, 0, null, &used) ->
  0x89245106. Provider steps seen: begin 1, cleanup 1.
- So the weave can answer 'add the default user silently' through Windows' own path: begin on the program's block with
  Windows' base object, complete it with 0x89245106, and the program's own queue delivers the callback when the program
  pumps it; its 'result' question reads it back through Windows' result method.
- Still open for the weave's user object: what to answer the user questions the program asks without a user (e.g.
  +0x108 register for change events in fn 0x59257e0). Not measured.

## 2026-11-28 22:10 - is the screenshot feature asked? (pair_probe, Windows' runtime, no method called)
Pairs the program asks and the weave passes to Windows, named by the source paths inside Windows' methods:
system (system.cpp), "state reporting" = actually the PACKAGE interface (packageapi.cpp, installmonitor.cpp - label in
xgameruntime.cpp is wrong), {03f0fe74} = display mode (displaymode.cpp, gameevent.cpp), {3e241977} = game accessibility,
{973a344e} = process launch ('Create new game process'); one-time init refused by Windows itself. Plus XUser, XGameSave,
XNetworking (held). None is AppCapture (screenshots); Windows' runtime has it (AppCaptureImpl). The exe holds no
'screenshot'/'appcapture' text. -> the program does not ask for the screenshot feature before the fault.
