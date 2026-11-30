# What the program asks about its own start, and who answers (read-only reading, 2026-11-29)

Marks: **MEASURED** = read in the exe, in Windows' own runtime file, or in a run's log (place given).
**PUBLIC** = public Microsoft documentation (URL). **INFERRED** = my reading (says from what).
Exe addresses are image offsets (fn = function start). Runs read: run-20261129-170626 (boot tool, measuring run).
Scripts and working notes: this folder (s*.py, c*.py, b1.py, w*.py, a1.py, e1.py, notes.md). Nothing was changed.

## 1. In plain words

- The program asks Windows very little about how it was started. It reads its command line only for a few
  switches for its own memory and one for skipping ahead. The console's installation file gives no switches, so
  with no switches a mouse start and a console start look the same here.
- It ignores the "how should the window be shown" value that Windows hands every program. It decides that itself.
- It never asks which window is in front, never asks whether it has the focus, reads no environment settings.
- It never asks "who started me, and how" in the activation sense. Windows' runtime has those questions; the
  program asks none of them.
- It does register to be told when the system puts it in the background, holds it, or wakes it again. On the
  console the system does that. On a PC nobody ever tells it. It starts in its own "full, in front" state and
  stays there, which is what the console's start gives too.
- It asks for "the user who launched me, without any window". On the console that is the person who pressed A in
  the system's shell. Today the weave answers with the signed-in Windows user.
- It does NOT ask the system which controller belongs to that user, although the public papers say the console
  hands that over with the user. The program finds the controller itself instead: it watches every controller
  that has no owner yet, and the first one on which a button is pressed and let go becomes the player's
  controller. That is the "press A" moment. It is the program's own, and only a real person can give it.
- Questions nobody answers today (Windows' runtime refuses them): the install package (so it takes its "not
  installed as a package" road), the folder for permanent local saves (so it skips its settings folder there),
  the screen's HDR mode (so it stays without HDR), and the accessibility settings.
- The language and region come from the Windows user's settings, as on the console.

## 2. The list

| # | What is asked (plain words; place in the exe) | When | What the program does with the answer / with a refusal | Who answers today | What the console's shell would give (public) | Mark |
|---|---|---|---|---|---|---|
| 1 | The raw command line: "is this switch there?" for three memory switches (`+disableSharedPools`, `+enableSharedPools`, `+randomDebugMemoryFilling`). GetCommandLineA, one site, fn 0x22107b0; callers fn 0x1e1ced0, fn 0x2240da0, fn 0x220fca0 | Memory start-up, before main | Switches memory pools on or off. No switch: the default | Windows (3 calls in run 17:06). Under the boot tool it is the boot tool's command line | The installation's config names the program with no arguments (`Executable` element has no argument attribute; read in MicrosoftGame.Config). Whether the console's shell adds any: not publicly documented in what I read | MEASURED (exe, ledger); console side INFERRED from the config |
| 2 | The argument list (argc/argv from the C runtime). WinMain fn 0x5a91bd0 hands them to the program's main fn 0x1d109b0; fn 0x2216220 keeps them (globals 0x71b6358/0x71b6360), stores argv[0] as the program's name ('unknown' if there is none), and checks argv[1] for `-skipToIIS` | Very start of main | `-skipToIIS` sets a flag (0x74fc238). One getter fn 0x540ea60 hands the list to three places (fn 0x8c6db0, fn 0x2748f20, fn 0x402faa0) - not read | Windows / the C runtime | As row 1 | MEASURED; the three readers not read |
| 3 | WinMain's own line and show value. WinMain fn 0x5a91bd0 keeps only the instance handle (0x75e7018); it never reads the command line text or the show value it is handed | Start | Nothing is done with them | - | - | MEASURED |
| 4 | Start-up information (GetStartupInfoW, one site, fn 0x55e9b14) | C runtime start (fn 0x56a1d54) | Only "was a show value given": the C runtime's standard way to make WinMain's show value, which WinMain ignores (row 3). The window is shown with a value from the program's own setting byte (ShowWindow at 0x2478553 takes byte 0xa943954) | Windows | - | MEASURED |
| 5 | Its own file name: GetModuleFileNameW at fn 0x55e2910, in the runtime library's loader: takes its own folder, adds a file name, asks whether that file exists | Before the runtime is loaded | Picks how to load xgameruntime.dll (beside the exe too, or System32 only) = "am I a packaged program" | Windows (1 call) | - | MEASURED (exe; xgameruntime.md section 1) |
| 6 | Its own file name again: GetModuleFileNameA at fn 0x29306f0, then the title interface's second method (wrapper 0x55e2e38) with three arguments | Not at start: 0 calls in run 17:06. Caller fn 0x2930530 names `config` | Starts itself anew | - | PUBLIC NAME by shape: XLaunchNewGame(exePath, args, defaultUser) - "Games that need to know the path to the calling executable can call GetModuleFileNameA with a nullptr" https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xgame/functions/xlaunchnewgame | MEASURED (sites); name INFERRED from shape + PUBLIC text |
| 7 | Front window, focus, activation messages: GetForegroundWindow / GetFocus / GetActiveWindow / SetForegroundWindow are not imported. The window function is DefWindowProcA only (known) | - | The program never asks | nobody (not asked) | Windows' runtime has an error "the window must be in front" (0x89240103); the program's code holds that number nowhere | MEASURED (import summary; byte scan of the code for the number) |
| 8 | Environment settings: no GetEnvironmentVariable, no getenv imported | - | - | not asked | - | MEASURED (imports) |
| 9 | "Tell me when I am held or woken" (RegisterAppStateChangeNotification) and "tell me when I am made small / full again" (RegisterAppConstrainedChangeNotification). Both in fn 0x1d10a30, from WinMain, callbacks 0x2217c70 / 0x2217c90 | Second step of WinMain, before main | Failure: the handle is set to empty, nothing else. The program keeps its own life state (byte 0x71b9048, set to 2 at build, fn 0x5bf9a40). States read from the code: 2 full, 4 going small, 8 small, 0x10 going to sleep, 0x20 asleep, 0x40 waking, 0x80 woken, 1 going full. It goes to sleep only from "small". Each frame fn 0x313560 -> fn 0x2218410 / fn 0x22185a0 acknowledges, and for sleep stops and restarts its own threads | Windows takes both registrations (1 call each in run 17:06; result not logged). A PC program that is not a store package is, as far as I know, never held, so the callbacks never come | PUBLIC: "Xbox has callbacks for the Suspend, Constrain, and Resume PLM states"; "Activation is N/A (Activation is not part of the programming model)" https://learn.microsoft.com/en-us/gaming/gdk/docs/gdk-dev/intro/introduction?view=gdk-2604 | MEASURED (exe, ledger); PC never calling back INFERRED |
| 10 | A second "held / woken" registration, fn 0x55f6360, inside the built-in online service library (next to HCInitialize) | Not reached (ledger: 1 registration in total) | - | - | - | MEASURED |
| 11 | Language and region: GetUserDefaultLocaleName (fn 0x2217550, compares with `en-001`; second site fn 0x56383c0), GetUserDefaultGeoName (fn 0x2212f80, sets 0x7453dbc) | Early | Chooses language / region | Windows (12 and 1 calls) | The console's user settings (INFERRED) | MEASURED |
| 12 | Which machine am I (device type): fn 0x55deb88 reads the registry value ConsoleMode itself | Memory start-up | Two questions only: "one of PC / Series S / Series X / dev kit?" and "Series S?" | Windows' registry: no value, so "PC" | Series X = 7 by the public list https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xsystem/enums/xsystemdevicetype ; PC and Series X give the same answers to both questions | MEASURED (record: fault_161b994.md, FINDINGS 2026-11-26) |
| 13 | The runtime's start (InitializeApiImplEx2), WinMain's first step (fn 0x55dcf74 -> fn 0x55e2a70) | First | Failure: the program stops at its own breakpoint (0x5a91c21) | Windows' runtime: success | - | MEASURED |
| 14 | "Give me the user who launched me, without any window" (XUser +0x38, options 1) from fn 0x1dbc550, guarded by an "already asking" byte 0x71b9550; result read in callback fn 0x2219490 (XUser +0x40) | About 15 s into run 17:06 (after the first pictures) | Success: keeps the user (fn 0x5abc920: id, local number) and re-sorts its players (fn 0x2212190, the same function the "a user changed" callback uses). Failure: frees the request, clears the byte, nothing else in that function | The weave: the local Windows user | PUBLIC: "AddDefaultUserSilently: Gets the user who launched the game without popping up any UI" https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xuser/enums/xuseraddoptions ; "If the sign-in happened automatically without UI ... the input devices assigned to the user in the system are propogated to the title" https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xuser/functions/xuseraddasync | MEASURED; PUBLIC |
| 15 | "Tell me when a user changes" (XUser +0x108) from fn 0x59257e0, callback fn 0x2211c80; then each frame per player slot "is this user still signed in" (XUser +0x70 from fn 0x2211400; answer 2 = signed out -> fn 0x1c3a0f0) | 2.4 s, together with the controller registration | Signed out: that player is let go | The weave (no change ever comes) | PUBLIC: XUserState SignedIn 0, SigningOut 1, SignedOut 2 https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xuser/enums/xuserstate | MEASURED |
| 16 | "Which controller belongs to my user?" - NOT ASKED. None of the 21 user calls, none of the input calls. Windows' runtime offers 22 interface families; five of them the exe never names (their identifiers are not in the file at all); one of those sits beside Windows' own text for user-device associations | - | The program binds the controller itself (part 3) | nobody (not asked) | PUBLIC: XR-112: "the title should use the associated gamepad assigned to that user"; and "The title displays an engagement prompt" for the advanced model https://learn.microsoft.com/en-us/gaming/gdk/docs/store/policies/xr/xr112?view=gdk-2610 | MEASURED (exe, Windows' runtime file); which of the five is which: INFERRED, weak |
| 17 | The install package, pair {af406016}: "am I a packaged program" (wrapper 0x55e0044, returns yes/no) then "my package identifier" (wrapper 0x55dffc8, size 0x21) at fn 0x2237720, called from the package check fn 0x2236e00; also fn 0x1ce6e20; and install-progress methods (fn 0x2936xxx, 0x293bxxx) | 3-4 s (log lines 172-176) | Refused = "not packaged": fn 0x2236e00 skips its chunk-by-chunk "is this part installed" loop (fn 0x22377e0, chunk answer compared with "ready" or "not unavailable") and takes the other road (files on G:, which the weave answers) | nobody: Windows' runtime refuses in the program's process (0x8924010d) | PUBLIC: XPackageIsPackagedProcess, XPackageGetCurrentProcessPackageIdentifier (XPACKAGE_IDENTIFIER_MAX_LENGTH), XPackageFindChunkAvailability (Ready / Pending / Installable / Unavailable) https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xpackage/functions/xpackageispackagedprocess ; .../xpackagefindchunkavailability | MEASURED (exe, log); names INFERRED from shapes + PUBLIC |
| 18 | Permanent local storage, pair {f4faf4d4} ("one-time initialisation" in the weave's log): +0x20 (size 0x100, buffer, used) and +0x28 (one out). Callers fn 0x22367a0, fn 0x28cafc0, piece 0x28cb050, fn 0x28d0e00, fn 0x28d2200 | Start (log line 181) | No path: fn 0x22367a0 skips building `<path>settings/`; fn 0x28d0e00 sets its "done" byte only on success, so it asks again later | nobody: refused (0x8924010d in the process; 0x80004005 in the earlier probe) | PUBLIC: XPersistentLocalStorageGetPath(pathSize, path, pathUsed) / GetPathSize: "For Xbox devices, we provide access to a folder mounted to the root of a drive" https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xpersistentlocalstorage/functions/xpersistentlocalstoragegetpath ; the installation's config asks for permanent local storage | MEASURED; name INFERRED from shape |
| 19 | Display / HDR mode, pair {03f0fe74}, one method, from fn 0x2481ca0 (with 0 and nothing; result not looked at) and fn 0x5a38910 (result compared with 1) | Window / graphics start, again later (log lines 183, 262, 1225, 1653) | Not 1 = not "HDR on": stays without HDR | nobody: refused (0x8924010d) | PUBLIC: XDisplayTryEnableHdrMode(PreferHdr = 0, info); result Unknown 0 / Enabled 1 / Disabled 2 https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xdisplay/functions/xdisplaytryenablehdrmode | MEASURED; name INFERRED from shape; Windows' own text calls it "display mode" (FINDINGS 2026-11-28) |
| 20 | Accessibility, pair {3e241977}, ten methods (fn 0x5a75f80, fn 0x5a76030, fn 0x3e40c60, fn 0x3e41a30..0x3e41ab0, fn 0x3e40e80) | Around 11 s (log line 1603) | Failure: the object stays empty / "no" | nobody: refused (0x8924010d) | PUBLIC: XGameRuntimeFeature lists XAccessibility https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xgameruntimefeature/enums/xgameruntimefeature | MEASURED; Windows' text "accessibility" (FINDINGS 2026-11-28) |
| 21 | The title's own number, pair {973a344e} +0x18 | ~14 s (log 2050-2052) | Names the save folder | The weave, from the installation's identity file | PUBLIC: XGameGetXboxTitleId https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xgame/functions/xgamegetxboxtitleid | MEASURED; name INFERRED from shape |
| 22 | System: console id (size 0x27), sandbox, a third method, pair {e349bd1a} | ~14 s | Sandbox text compared (fn 0x3dda560) | Windows' runtime, unchanged | PUBLIC: XSystemGetConsoleId https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xsystem/functions/xsystemgetconsoleid | MEASURED (xgameruntime.md, log) |
| 23 | "Is this feature there?" pair {8836fe87} with 10 and 20; game events pair {bbfbdcc7} (six arguments) | Not in the start log | Not there: that branch is skipped | - | PUBLIC: XGameRuntimeIsFeatureAvailable; 10 = XNetworking, 20 = XGameEvent; XGameEventWrite has six parameters https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xgameevent/functions/xgameeventwrite | MEASURED shapes; names INFERRED |
| 24 | Pair {b884675d}: asked only by the crash reporting after a stop | After a stop | - | refused ("no such interface") | - | MEASURED (FINDINGS 2026-11-29 03:09) |

Also MEASURED: the program's code holds none of these error numbers as a fixed value: "window not in front",
"runtime held", "no default user", "signed out", "not packaged", 0x8924010d. So it reacts to refusals only as
"failed", never to which failure. 0x8924010d is not in Microsoft's public error list (it ends at 0x8924010C;
https://learn.microsoft.com/en-us/gaming/gdk/_content/gc/reference/errorcodes, edited 2026-06-23). PUBLIC.

## 3. The first thing the program waits for from the player, and the tie user <-> controller

MEASURED (read backwards from the device callback fn 0x2211cc0 and the per-frame function fn 0x539470):
- One object keeps the players (called "the player table" here). It holds eight slots of the same shape: four
  that the Windows-side callbacks write into and four that the frame works with; each frame (fn 0x539470) copies
  a changed slot over and raises an event (fn 0x58f96e0). A slot holds a user handle (copied with XUser
  "duplicate", fn 0x580bb30 -> fn 0x580bb70) and a list of controller records (0x48 bytes each, holding the
  input device; fn 0x2211d10 / fn 0x2211310). Plus one list of controllers that belong to no slot (+0x564/+0x568).
  The same object holds the "a user changed" registration (+0x550) and the controller registration (+0x558).
- The controller callback (fn 0x2211cc0 -> fn 0x2211da0): a controller that goes away is taken out of every slot;
  a new one that is in no slot goes to the "no owner" list.
- Each frame, fn 0x6aeb00: if a player slot has no controller (the first such slot; slot 0 when nobody is there
  at all), the program reads every owner-less controller (current reading, then the reading before it;
  GetGamepadState) and takes the first one where the buttons CHANGED and now no button is held (one bit, Y in the
  public list, is not counted). With a flag of the table set (+0x661), any held button is enough. That controller
  is taken out of all lists and put into that slot (fn 0x2211520, fn 0x22115f0, slot marked changed +0x9d).
- So the program's first wait for the player is: a press-and-release on a controller nobody owns yet. That
  controller becomes the player's. This IS the tie between "the user who started me" (the slot's user) and "the
  controller that pressed" - made by the program itself, not asked of the system.
- PUBLIC: button bits https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/input/gameinput/enums/gameinputgamepadbuttons
  (A = 4, Y = 0x20). XR-112 (link in row 16): with the advanced user model the title "displays an engagement prompt";
  the installation's config names no simplified-user-model entry (MEASURED: no AdvancedUserModel element), which by
  the public sign-in page means the advanced model (INFERRED; https://learn.microsoft.com/en-us/gaming/gdk/docs/gdk-dev/pc-dev/tutorials/pc-e2e-guide/e2e-services/e2e-user-sign-in?view=gdk-2604).
- INFERRED: on the console the shell would have handed the user's controller along with the user (row 14,
  PUBLIC), but this program does not read that hand-over; it waits for the press anyway. On a PC the same press
  from her real controller reaches it the same way (Windows reports the controller at 2.4 s, readings are given:
  FINDINGS 2026-11-29 "the controller border"). No substitute can give this press.
- Not read: whether the user-interface screen waits for A in particular (that is inside the interface movie's
  scripts), and which slot the silently added user is placed in (fn 0x2212190 -> fn 0x2212200 / 0x2212310 /
  0x22123e0, depending on the table's state).

## 4. Where reading stopped, and what could not be established

- argv's three readers behind fn 0x540ea60 - not read.
- The "held / woken" registrations: Windows' return value is not in the log; that Windows never calls back on a
  PC is INFERRED, not measured.
- Which player slot gets the silent user; what flags +0x660 / +0x661 of the player table mean; why the Y bit is
  left out. Stopped there (it was becoming guessing).
- Names of interfaces in Windows' runtime: each provider identifier is returned by a small function in one table
  of Windows' file (rva 0x3108a0); the texts nearby bleed between neighbours, so I named nothing from them. The
  names above come from the earlier probe (FINDINGS 2026-11-28) and from matching argument shapes to public pages.
- What 0x8924010d means: not public. Why Windows refuses in the program's process but not in a small test program
  (FINDINGS 2026-11-27 16:52): not established.
- Microsoft's console life-cycle page ("Xbox Game Life Cycle") is behind the developer agreement (NDA); it was
  not opened (rule 12). Only public pages were used.
- The command line under the boot tool is the boot tool's own; under the program's own process it is the exe's.
  Both were not compared in a run.

## 5. One proposed measurement (read-only, one run, the coordinator starts it, she holds the controller)

In a measuring run, the weave's existing input listener notes the context pointer the program hands with its
controller registration (INFERRED to be the player table; check that first by comparing with the function that
registers, fn 0x59257e0). From then on, once a second, it only READS and writes down: for each of the player
slots, "has a user" and "how many controllers", the length of the "no owner" list, and the program's own life
state byte (image+0x71b9048). She presses A once, at a moment she chooses, and says when.
What it decides: whether the press makes the tie (a slot goes from no controller to one controller, and that slot
holds the local user) - the console's "press A" step happening on the PC - and whether the life state stays
"full" for the whole run. Nothing is answered differently; only memory is read.
