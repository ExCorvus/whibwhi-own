# CHECK-FLAG - second reader on PLAN-FLAG.md (2026-11-30, read only)

## In plain words

**Verdict: GO WITH CHANGES.** The changed line does what the plan says, and it is the only place where the weave
wakes Windows' own runtime. The user and the saves keep going to the weave's own objects. No test depends on the
old refusal. Before the game test, and so in the same build, I ask for:

1. **Make sure the run can show what it is meant to show.** Today the weave writes Windows' answer for the shared
   list of pairs only up to a fixed number of times, and that limit is shared by all of them. The base object uses
   most of it. Once the package part is given, the program asks more often, so the lines for the display mode and
   speech can fall out of the log. Write one line per pair as well (the way the other branches already do).
2. **Correct one sentence in the new comment.** "Woken without it, it gives them" is not true for permanent
   storage. Windows refuses that one in an ordinary PC program too, only with another code (start_probe_out.txt).
   Correct the older permanent-storage comment the same way. Its reason ("Windows refuses in this process") changes.
3. **Fix the header comment in weave/xgameruntime.h** (its own commit). It says the start is "passed through
   unchanged" and that networking is "held". After this change both are wrong.
4. **Optional, cheap, no game:** run the start probe through the newly built weave library with the program's
   flag word. All parts should be given. This checks the argument order in practice, not just on paper (rule 11:
   a check, not proof).
5. **Tell ExCorvus before her start (her decision):** her screen might really switch to HDR. A Windows sign-in
   window might appear, as it did in the registered start, and she must not sign in. Speech is unlikely to be
   heard, because the program plays the sound itself and its sound output is idle. The boot tool, which the game
   test uses, has no firewall rule, only the weave's own refusals.
6. **After the run:** rewrite the "NO" entries in SEQUENCE, INDEX and xgameruntime.md from what the run measured,
   not from the plan (list in E).

The log can show that a part was **given**. It cannot show what Windows then **answers** inside it (HDR yes or no,
the package answer, the voices). Those objects go to the program directly, with nothing of the weave in front.
Wrapping them in a pass-through listener would show it. That is a larger step and ExCorvus's call.

---

## A. Argument order, and other places that wake Windows' runtime

- MEASURED, weave/xgameruntime.cpp 1988-2013 (uncommitted diff, `git diff`): `InitializeApiImplEx2(a1, a2, a3, a4)`
  reads `a3` as the flag word, clears bit 0x8 unless `WHIWHI_START_AS_PACKAGED=1`, and calls Windows'
  `f(a1, a2, handed, a4)`. Order unchanged; only the third value changes.
- MEASURED, same order in the probe: start_probe.cpp 43-44, `init(0x633600002712, 0x65f400001edd, flags, nullptr)`.
  Same order in the record of the image: docs/console-libs/xgameruntime.md 422-429 (argument 3 = the flag word).
- MEASURED, start_probe_out.txt: flag word 0xA gives the start 0, then base, system and title are given and exactly the
  five are refused with 0x8924010d. Flag word 0x2 gives all parts except permanent storage (0x80004005). Flag word
  0x3 or 0xB makes the start itself fail with 0x89240100. "weave ex2 2" = same as direct.
- INFERRED: the program's own word is 0xA (its refusal pattern matches 0xA code for code, and its start answers 0 in
  runs, refocus/order_1911.txt line 20). It was never logged before. The new log line measures it. If it is not
  0xA, write that down before reading anything else.
- Bit 0: the weave leaves it as given. Clearing 0x8 cannot create the bit-0 failure. INFERRED from the probe.
- A second call: docs/console-libs/xgameruntime.md 443-445. When the runtime says it is already started and
  options are asked again, the program calls Ex2 again with "+0x6". The weave would then hand 0x6 or 0x7. Neither
  was probed. In the 19:11 run Ex2 was called once (order_1911.txt line 20, "1x"). The new log line covers any
  second call.
- Hard stop behind the start, MEASURED in the record: start_answers/notes.md line 7 and START-ANSWERS.md line 47. If
  the runtime's start fails, the program's next instruction is its own breakpoint (image+0x5a91c21). A failure of
  the changed start would show there at once.
- Other wake places, MEASURED in xgameruntime.cpp:
  - `InitializeApiImpl` (1967-1973) and `InitializeApiImplEx` (1974-1980) pass their values through. The program
    calls them only when Ex2 is missing (xgameruntime.md 55-57), and the weave exports Ex2, so the program never
    uses them.
  - The weave's own test calls `InitializeApiImpl` (test_gfx_stubs.cpp 49, 55). That start has no flag word, and
    Windows gives everything.
  - `windows_runtime()` (109-123) only loads System32\xgameruntime.dll. `windows_function()` (125-129) only looks up
    a name. Neither starts the runtime.
  - `user::windows_base()` (172-184) asks `QueryApiImpl` for the base object. It is first reached from the user and
    save jobs, after the program's start.
  - No other file in weave/ names the runtime (grep "xgameruntime|QueryApiImpl|InitializeApiImpl" over weave/).
  - Nothing fights with the change.
- Small note: the flag value is read as a full 64-bit register. If the program passes a 32-bit value, the upper half
  of the logged number could be noise. Read only the low byte. The handed value keeps those bits, as before.

## B. Does anything rely on the five being refused? The 27 tests

- `network::object` (xgameruntime.cpp 1912-1959), MEASURED. It has both paths. If Windows gives no object, it
  answers with Windows' code. If Windows gives one, it builds the one front object. The second path is already
  exercised by test_gfx_stubs.cpp 66-86, because in the test process Windows gives the object.
- `title::front` (1592-1602), MEASURED. The title pair is given with 0xA and with 0x2 alike (probe), so nothing
  changes there.
- Permanent storage, MEASURED at 2077-2087. It is not in `kWindowsAnswers`. It goes to the weave's object
  whatever Windows would say, and is unchanged. The plan's wording "routed before Windows" is loose: it is simply
  never asked of Windows.
- Tests, MEASURED: test_gfx_stubs.cpp 38-106 is the only test that touches the runtime (grep over weave/tests).
  - It starts the runtime with the two-value `InitializeApiImpl`, not with Ex2.
  - It checks an unknown pair (refused), the network pair (the weave's answer agrees with Windows' direct answer in
    the same process), and the system pair (identical to Windows).
  - None of this goes through the changed function. By my reading the 27 tests pass, and REAL-BOOT.md 416 reports
    "Build 27/27" with the change.
- Scripts, MEASURED: there is no match for 0x8924010d / xgameruntime / InitializeApi in scripts\. run_page.ps1 only
  names the library. Nothing judges a run by these refusals.

## C. What could act on the PC or toward the outside (ExCorvus decides first)

Which pairs go to Windows unchanged, MEASURED from `kWindowsAnswers` (xgameruntime.cpp 62-72):

| pair | entry in the list | name |
|---|---|---|
| base object | base object | base object |
| e349bd1a | system | system |
| af406016 | "state reporting" | the **package** interface, a wrong label (FINDINGS 3386-3390) |
| 03f0fe74 | 03f0fe74 | **display mode** |
| 3e241977 | 3e241977 | **speech**, earlier called accessibility |

The names come from Windows' own source paths (everywhere.md 114-115), from start_probe.cpp 17-19, and from
access/NOTES.md 9-25. The title pair (973a344e) goes to Windows behind `title::front`. The user, the saves,
permanent storage and the network front are the weave's (2018-2111). The change does not touch `QueryApiImpl`
(git diff). The routing of the user and the saves is unchanged.

- **The user:** the weave's own object, unless `WHIWHI_XUSER_ACCOUNT` names the account the process runs as
  (1394-1408, 2056). MEASURED: no script, start file or note sets it (grep over E:\whiwhi and whiwhi-work). There is
  no persistent WHIWHI_* variable in the User or Machine environment (read just now). The program cannot sign in
  through the weave.
- **The display mode (HDR):**
  - MEASURED: colours/NOTES.md 7-16 and START-ANSWERS.md 53. There are two callers. The display function passes
    (0, nothing), three times a run, and ignores the result. fn 0x5a38910 passes (0, three numbers). On 1 it sets a
    flag and lists formats 28, 24 and 10.
  - The public name, from the record: XDisplayTryEnableHdrMode with preference 0 = "prefer HDR".
  - NOT in the record: what Windows' runtime does with this on a PC, whether it really switches the screen and
    whether that goes back when the process ends. INFERRED risk: her screen switches to HDR during the run. Her
    decision.
- **Speech:**
  - MEASURED: access/NOTES.md 13-23. Windows makes a synthesizer handle and lists voices. "Say this" only makes a
    stream that the program reads back (size, data) and hands to its own playback, which was not read.
  - INFERRED: no sound is heard while the program's sound output stays idle (SEQUENCE 162-165).
  - Not read: when the program asks to say something.
  - Windows' text-to-speech is local (INFERRED, not measured).
- **The package interface:**
  - MEASURED: START-ANSWERS.md 51. It asks "am I a packaged program", then "my package identifier", a chunk
    "installed?" loop and install-progress methods (xgameruntime.md 307-324).
  - INFERRED, not measured: Windows answers "not packaged" for this process. That takes the same road as today's
    refusal (skip the chunk loop, files from G:).
  - Note the mismatch: the program's own load step decided "packaged" and loaded the runtime beside it
    (SEQUENCE 58-60). Windows will say otherwise. That is the true answer of a PC.
  - Unknown: whether any install method could reach the Store or Gaming Services. Only queries were ever probed,
    never methods.
- **Xbox services:**
  - MEASURED: the earlier probes asked for objects only and saw no network endpoint (xgameruntime.cpp 49-53;
    FINDINGS 4444-4447).
  - NOT measured: anything after methods are called. Also not measured: what Windows' runtime does as an ordinary
    PC program with the identity file beside the program file. The title comment (1456-1460) says that when started
    from the installation, Windows' Xbox part sees the title on the account.
  - In the registered start a sign-in request appeared, and its cause is in no log (FINDINGS 4435-4437, REAL-BOOT
    300-311).
  - So a sign-in window may come. She should close it and not sign in, and it should be written down.
  - INFERRED safer order: the game test first. In the boot tool the identity file is not beside the process's
    program file, so Windows is told title 1 (1458). The port start comes after.
- **Firewall:** MEASURED, SEQUENCE 42 and FINDINGS 3572-3573. The rule covers only the program file in the second
  copy. The boot tool has none; it has only the weave's own refusals of sending (docs/console-libs/network.md
  390-397). Adding a rule for the tool is her decision.
- **Process launch:** everywhere.md 115 names the title pair (973a344e) "process launch". All methods except +0x18
  already go to Windows. This change does not alter that.

## D. What the program does next on each strand (record only)

- **The start (R, first instruction of WinMain):** the start must answer 0, or the program stops at its own
  breakpoint (image+0x5a91c21, notes.md 7). The probe gives 0 for 0x2.
- **Package (beat 1, about three to four seconds, asked four times while the archives open):** described in C. If
  the answer is "not packaged", nothing new happens. Any other answer leads into the chunk loop and the progress
  methods, which were not read for a "not ready" case.
  - The one breakpoint known near this area is std::function's "bad function call" trap at 0x293be52. It follows a
    null check at 0x293be4d, near the progress callback fn 0x293bd70 (xgameruntime.md 375-377, 319-322).
  - That doc says it is not a check of the runtime's answer. INFERRED: it could be reached if the progress path
    runs with an empty callback.
- **Display mode (G/R/T, the display function, three times a run):**
  - A yes at fn 0x5a38910 opens formats 24 and 10.
  - INFERRED next "no": the picture hand-over. The swap chain has no colour space, and the colour-space number is
    not used (SEQUENCE 138-139, 228-229). vkd3d refuses to present unsupported HDR colour spaces
    (time_strand/VKD3D-TIME.md 216-227).
  - No breakpoint is known.
- **Speech (beat 3, about eleven seconds):** create, then list voices, then the "ready" bit. "Say this" runs only
  with a handle, and its bytes go to the program's playback, which was not read. No breakpoint is known. Not read:
  whether anything else reads the "ready" bit.
- **Network (beat 1, the main thread, very early, CHECK-NETWORK.md 76-96):**
  - The waiting place fn 0x1cf8f00 comes right before the program's WSAStartup function. With the part refused it
    returns at once. With "ready" it returns at once. With "not ready" it waits on its own event **without any time
    limit**.
  - The connection answer measured outside the program (FINDINGS 4446) is: internet, not metered, cable, ready. So
    with the same answer inside the process, nothing waits.
  - INFERRED: the answer comes from Windows' list of networks, which covers the whole system. So the firewall rule
    on the program file should not turn it into "not ready".
  - Behind the wait: WSAStartup goes to the real library (network.md 390-397). Then comes the program's own
    breakpoint `int3` **if WSAStartup returns non-zero** (network.md 112-125). That is the known hard stop on this
    strand. It is not new: it is reached today too, because the failed wait returns at once.
  - Then the network update says "internet: yes", walks its socket list, and `socket` is refused cleanly. Player
    slot states are set.
  - Request objects stop timing out and ask for the port (from Windows) and server security (the weave: "could not
    connect"). Each has the program's own 30 s limit and a clean failure path with no breakpoint (CHECK-NETWORK
    98-117).
  - INFERRED next "no": the user's token, method +0xb8 of the weave's user object, which answers "not implemented"
    (CHECK-NETWORK 137-139).
  - If the process stands still before its window, that is Windows' "not ready". Record it, and do not add a time
    limit (CHECK-NETWORK 165-166).
- **Permanent storage:** unchanged (the weave's).

## E. Lines that must change in the same commits (after the run, from what it measured)

- **weave/xgameruntime.cpp**
  - 1981-1987 (new comment): "woken without it it gives them" → four of them. Permanent storage is still refused,
    with 0x80004005 (start_probe_out.txt).
  - 1613: "Windows' own runtime refuses the question in this process (0x8924010d)" → also refused as an ordinary
    PC program (0x80004005), so the weave's answer stands.
  - 2041-2045: per-pair logging (change 1).
  - Optional, needs ExCorvus's word because log lines change: labels at 66, 68 and 70 → "the package interface",
    "the display mode", "speech".
- **weave/xgameruntime.h 5-8:** "the start ... passed through unchanged" is wrong; "networking held" was already
  wrong. Its own commit, before the game test, because a weave/ commit needs a PASS on that exact build.
- **weave/README.md 78-88:** already changed and correct. Optional: it still says "the game loads" (wording rule)
  and does not mention permanent storage.
- **docs/SEQUENCE.md**
  - 63: package interface "refused ... NO" → the run's answer.
  - 90-92: the start "Windows' own: WHOLE" → the start is Windows' own with one bit kept by the weave = **OWN**,
    the weave's choice. Say so plainly.
  - 93-96: package, beat 1.
  - 97-102: network, beat 1, "refuses ... NO".
  - 121-124: display mode "refused ... NO".
  - 161: "accessibility ... refused ... NO" → speech, and the run's answer.
  - 240-247: "the five interfaces Windows' runtime refuses"; "why ... not measured" → found: the 0x8 flag word
    (probe). Permanent storage is refused by Windows in both starts.
  - 262-264 (Not known): "the road on which Windows' runtime hands out the three refused interfaces" → answered.
- **docs/INDEX.md**
  - 218-219: add that the start's "packaged" word is kept by the weave.
  - 220-223: "Windows' runtime refuses to hand it out (0x8924010d)" → the run's answer, plus the reason found.
- **docs/console-libs/xgameruntime.md**
  - 13-15: "its start ... passed to Windows' runtime unchanged"; "accessibility" → speech.
  - 356-360 (3.17): "refuses to hand out its object there" → the reason, the weave's start, the run's answer.
  - 446-447 (§5): add, as a measurement with the test program and not a reading of the image, what 0x8 does at
    Windows' runtime.
  - Owed since tonight (colours/NOTES.md 22, access/NOTES.md 38): 3.4 at 190-196 (two callers, what a yes does)
    and 3.5 at 198-206 (the speaker).
- **FINDINGS.md** (not asked, but needed): Current state 34-35 ("three interfaces Windows' runtime refuses"), and a
  dated entry with the flag word as logged and each part's answer.
