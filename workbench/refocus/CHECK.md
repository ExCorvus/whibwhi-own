# CHECK of SEQUENCE.draft.md against the project's own record (2026-11-29, read only)

## Summary in plain words

- The draft's shape is good. Most lines match the record. Some marks are too kind, and some sentences are not in the record at all.
- Package: the record has a whole earlier layer that the draft leaves out. The program asks ITSELF whether it is a packaged program, using a Windows registry switch and a file beside it. That switch is set on this PC. The install folder, the G: drive, the package check and the identity file were all answered too. The draft's "NO" is only about one runtime interface, which Windows refuses to hand out inside the program's process. That is a neighbouring question, not the same one.
- Colours: the record has an answered display path. The program asks for the screen's list of modes in "format 0". The weave asks Windows in format 28 instead, which is the format of the program's picture (a stated choice). The draft does not mention this path at all. The record has nothing on HDR, and no "wide colour mode" sentence anywhere.
- The draft's wording "switch on the wide colour mode; is it on?" and "the program only compares the answer with 'on'" is not in the record. The record says something else: the one call of the pair that belongs to the display function passes (0, 0) and ignores the result.
- The record also says that a refused runtime interface never reaches any method. So the program never gets a "no" to a colour question. It gets "no such object" for the whole interface.
- "Where every run ends" is wrong. Some runs had no user-interface fault: an early run, the run with the first way on (110 s), and the exe started by Windows itself, which stopped somewhere else (the shadow depth texture the PC refuses).
- "After the start nothing else is pushed" is wrong. Windows reports the controller through a call-back, and a held A button reaches the program.
- The weave's own choices are marked WHOLE in a few places: the sound's answers, the constants' size, the pictures (their draws are held with the first way off), and the user and saves.
- The draft leaves out the "second stop" breakpoints, the device-loss runs, the heaps held twice with the weave's copy back, the fences, the rectangle list, the sandbox-name check, the identity of the four refused interfaces (one of them is now answered by the weave), and more (section C).
- Several record pages are older than the newest diary entries (section D).

Note added after AGENTS.md changed during this check (new rule 13, 2026-11-29): `docs/exe-map/` is locked and is being redone, and until then its pages are "a list of questions, not answers". So every place below that cites only docs/exe-map (MAP.md, GRAPHICS-CALLS.md, CHANNELS.md, COMMAND-LIST.md) is a question, not a RECORD fact. Where I could, I gave a FINDINGS place beside it. D11-D13 are covered by that redo. The draft itself cites exe-map/MAP.md twice (l.74, l.140), so it should mark those as questions too.

---

## A. Contradictions (draft line -> record)

A1. Draft l.46-48 "With us it is one start ... and after it nothing else is pushed. NEVER, beyond that one start." and l.83 of ONE-SEQUENCE ("no call-back, no event").
- RECORD: FINDINGS 2026-11-29 afternoon "the controller border" (l.3874-3884): the program registers a device call-back with GameInput, and "Windows reports the controller to the program 2.4 s after start". FINDINGS 2026-11-29 evening (l.4134-4139): in run 2 "A held: slot 0 gets the controller at once". Windows' task queue also delivers the user and save completions, but only when the program pumps it (weave/xgameruntime.cpp l.86-90). That is a pull, not a push.
- Suggested: "After the one start, the only things that come from outside on their own are Windows' controller report (a GameInput call-back, about two to four seconds in) and the player's button presses. The system's own pushes (held / woken, small / full, a user changed) never come."

A2. Draft l.132 "the fault at image+0x161b994, where every run ends."
- RECORD: FINDINGS 2026-11-27 game test 18:49 (l.2234-2239): "This run had NO fault at all". FINDINGS 2026-11-29 03:09 (l.3636-3645): the third start of the exe by Windows itself stopped at the breakpoint image+0x14a6390, after device slot 133's shadow depth cube map was refused by the PC device (0x80070057, depth-stencil plus unordered access). "The user-interface fault ... did not occur in the third start." FINDINGS 2026-11-29 "the black frame" (l.3810): run 13:14 with the first way on ran 110 s, "ended by its time limit, no fault".
- Suggested: "...the fault at image+0x161b994, where the game test's runs end (boot tool, first way off). In the third start of the exe by Windows itself the run stopped first at the program's own breakpoint image+0x14a6390, after a refused shadow depth texture. With the first way on, one run of 110 s had no fault."

A3. Draft l.91-92 "The display-mode question ('switch on the wide colour mode; is it on?'): NO ... The program only compares the answer with 'on'."
- RECORD: no sentence anywhere in the repository or the two local pages says "wide colour mode", "is it on", or that the program compares with "on" (grep over all .md/.cpp/.py/.ps1). docs/console-libs/xgameruntime.md §3.4: pair {03f0fe74}/{35f07670} has ONE call site, at 0x2481d68 in fn 0x2481ca0, called with (0, 0), and the program "ignores the result, then goes on to call a method at +0xa8 of another object". FINDINGS 2026-11-27 20:05 (l.2293-2296) shows that fn 0x2481ca0 is the display function (IDXGIDevice -> GetAdapter -> EnumOutputs -> +0xa8 the mode list). INFERRED: this pair is the "display mode" interface named by the 2026-11-28 probe. The record never says which of {03f0fe74} / {3e241977} is display mode and which is accessibility.
- RECORD on how a refusal acts: xgameruntime.md §1 ("if the query failed, return the query's failure code ... the method is never touched"); FINDINGS 2026-11-27 16:52 (l.2116-2118): the refusal is 0x8924010d at the interface request.
- Suggested: "The display-mode interface (its one call sits in the program's display function, just before it asks for the screen's mode list): Windows' runtime refuses to hand it out in this process (0x8924010d), so its method is never called. At that call the program passes (0, 0) and does not look at the result. What the method asks is not in the record."

A4. Draft l.76-77 "'Am I a package?' and 'which package?' ... NO, each time. The program then skips checking its own parts one by one and takes its plain-files road."
- RECORD: what is refused is the interface FINDINGS 2026-11-28 "by name" (l.3378-3380) calls the "PACKAGE interface (package and install monitor)". It is pair 15 {af406016} (weave/xgameruntime.cpp l.65 still labels it "state reporting"). Its 18 methods are listed in xgameruntime.md §3.15 (one is a progress ratio). No record sentence names "am I a package" / "which package" as its questions. None says "skips checking its own parts one by one" or "plain-files road" either (grep: "plain files" occurs only for the installation's files, FINDINGS l.4160). The "four times" may come from the run log (ONE-SEQUENCE l.32 marks it [M]). It is not in the repository.
- Suggested: "R: the package interface (Windows' own name for it: package and install monitor) is asked for while the archives open. Windows' runtime refuses to hand it out in this process (0x8924010d), so none of its methods is called. What the program does on that road is not in the record."

A5. Draft l.51-53 "Windows' runtime was never given a package, so to 'am I a package?' it says: NO".
- RECORD: the cause of 0x8924010d is open. FINDINGS 2026-11-27 16:52 (l.2118-2119): "What 0x8924010d means was not found; that it depends on which process asks is a guess, not measured." The "never given a package" is ExCorvus's reading (ONE-SEQUENCE l.100-108). It is not a measurement. One of the same four refusals (permanent local storage) is now answered by the weave the PC way (FINDINGS 2026-11-29 evening l.4167-4176).
- Suggested: "Windows' runtime refuses the package interface inside the program's process (cause not measured; ExCorvus's reading: the package layer was never laid in front of it, so it has nothing to say yes about)."

A6. Draft l.153 "R, the three questions refused early. Package, colour mode, accessibility."
- RECORD: FOUR pairs were refused with 0x8924010d (FINDINGS 2026-11-27 16:52 l.2116-2118: state reporting = package, the one-time start, {03f0fe74}, {3e241977}). REFOCUS l.93-95: the fourth is permanent local storage, which the weave answers since 2026-11-29 evening. The 2026-11-28 probe also names a fifth object, "process launch" (FINDINGS l.3381). The draft never places it.
- Suggested: "The four interfaces Windows' runtime refuses in this process: package, display mode, accessibility and permanent local storage. The fourth is answered by the weave since 2026-11-29 (the PC's place for it), and the program then made its three folders. The other three stand."

A7. Draft l.102-103 "Constants (device slot 17) ...: WHOLE, with one stated choice in the constants' size."
- RECORD: FINDINGS 2026-11-29 "the first way, step by step" (l.3777-3781): "Stated choice: the PC's view covers up to 255 bytes more". By the draft's own table, a stated choice is OWN.
- Suggested: "Constants (slot 17): the program's own memory and address: WHOLE; the size rounded up to 256: OWN."

A8. Draft l.102 "the first clears and pictures: WHOLE".
- RECORD: with the first way off (the game test), the draws are held. FINDINGS 2026-11-28 12:43 (l.2634-2635): "Every draw of those frames is held". FINDINGS 2026-11-29 "the black frame" (l.3830): "(13:20, the first way off, draws held)". Every picture read back is 0x00000000 (FINDINGS 2026-11-28 22:09, l.3325-3326). The present's rectangle, colour space, frame token and parameters are not used (weave/d3d12_xs.cpp l.11695-11698).
- Suggested: "the first clears: WHOLE. The draws: held while no PC pipeline stands behind them (first way off): NO. Every picture handed over is empty."

A9. Draft l.107 "A The sound chip and the stream channel are set up: WHOLE."
- RECORD: weave/xapu.cpp l.21 "Choices of the weave, logged once: results are answered at once (on the console they come later)". weave/acp_chip.cpp l.16 has the ring rules as the weave's choice. FINDINGS 2026-11-27 17:41 (l.2176): 48 kHz, floats interleaved. FINDINGS 2026-11-27 19:15 (l.2255-2258): chad (the fourth sound part, not in the draft) answers with "the input page unchanged" as a TEST. FINDINGS 2026-11-27 l.1937-1939: the program opens Windows' spatial sound itself.
- Suggested: "A: the sound chip, the stream channel and chad are set up. Their set-up answers are what the program was read to expect; the timing (answered at once), the rate and the answer page are the weave's: OWN. Windows' spatial sound is opened by the program itself. After that nothing is played: IDLE."

A10. Draft l.125-127 "The weave's own answers ... OWN in what the player may do."
- RECORD: that a user is there at all is the weave's choice. Windows itself answers "no user" (0x89245106) on a local account without an Xbox user (FINDINGS 2026-11-28 21:04/21:06 l.3241-3243). The weave gives "someone is there, locally" by ExCorvus's word (FINDINGS 2026-11-28 21:12/21:16 l.3248-3253). The saves are the weave's own too (FINDINGS 2026-11-28 21:28 l.3262-3268). The "a user changed" registration is taken by the weave's own object, which "gives a token, never calls back" (FINDINGS l.3235-3236).
- Suggested: "P: the user (the local Windows user, signed in) and the saves (on T:, the box 'Player' is the drive): the weave's own answers by ExCorvus's decision: OWN. Windows itself would answer 'no user' here."
- And for l.151-152 (the call-backs): "'a user changed' is registered with the weave's own user object, which never calls back (OWN). 'held / woken' and 'small / full' are registered through the program's own runtime path (fn 0x1d10a30) and never come."

A11. Draft l.104-105 puts "The frame clock is set: 30 a second, depth three" in beat 3, after the display-mode question of beat 2.
- RECORD: the frame interval is set by fn 0x247ab10 from the graphics set-up fn 0x2478440 (FINDINGS 2026-11-27 12:42 l.1913-1914). fn 0x2481ca0, the display function where the display-mode pair is called (xgameruntime.md §3.4), has the frame-interval setter fn 0x247ab10 as its only caller (FINDINGS l.2293). It is asked three times (FINDINGS 2026-11-27 20:27 l.2311-2313). So the display-mode question, the mode list and the frame clock are ONE step that is done three times. INFERRED placement: the first time belongs with the graphics set-up (beat 1/2), next to the display-mode question.
- Suggested: "G/T/R: one step, done three times: the display function asks the display-mode interface (refused), then Windows' screen-mode list through IDXGIDevice (answered, see B2), then sets the frame clock: 33,333 us, period 3."

A12. Draft l.63 cites "2026-11-29 'the exe started by Windows itself'".
- RECORD: no FINDINGS heading has that name. The entries are "2026-11-29 02:40 - the first start of the executable itself" (l.3565) and "2026-11-29 03:09 - the executable runs as the process's own program" (l.3609).
- Suggested: cite those two headings.

A13. Draft l.100 "about 49,500 made" (under "times from the game test of 2026-11-29 19:11").
- RECORD: 49,560 is from FINDINGS 2026-11-28 15:55 (l.2818, "Up to request #53,656: 49,560 made, 4,096 not"), not from the 19:11 test. This is minor, but the page says its times come from 19:11.
- Suggested: "(count of 2026-11-28 15:55)".

A14. Draft l.117-118 "Texture views (device slot 70): flat archive textures and the program's own are answered: WHOLE."
- RECORD: FINDINGS 2026-11-29 "a shader is a rule" (l.4098-4101, 4114-4116): 136 of 256 answered. 14 of the program's own are all zero (possible canvases). "Not built: views of textures the program placed itself ..., the empty volumes, and archive textures with slices or depth." The archive textures are copied into a PC texture over the weave's own queue (INDEX l.165-167), not laid on one memory.
- Suggested: "...flat archive textures (copied to the PC card by AMD's rule) and the program's own row textures: WHOLE. Views of textures the program placed itself, volumes and stacks from the archives: NO, by name."

---

## B. "Already solved": package and colours in the record

### B1. The package

| # | what the record has | place | same question as the draft's NO? |
|---|---|---|---|
| 1 | The program's OWN "packaged?" probe. fn 0x55e286c reads HKLM\Software\Microsoft\GamingServices!ForceUseLocalServices. With 1, and xgameruntime.dll beside the exe, it loads the runtime with the app-folder search (0xa00); otherwise System32 only. **Set to 1 on this PC with ExCorvus's approval.** | FINDINGS 2026-11-26 "install path and the Game Runtime" l.388-391; "the install folder and xgameruntime" l.395-399; docs/BUILD-AND-RUN.md l.167-169 | NEIGHBOURING, and earlier. This is the program asking itself (registry + file), not the runtime's package interface. |
| 2 | That probe also decides "packaged app" for the runtime's start: the flag word of InitializeApiImplEx2 gains 0x8 when the state word 0x6e04ea8 equals 2. INFERRED: with the switch at 1 and the weave's xgameruntime.dll beside the exe, the program takes the "packaged" road and tells Windows' runtime so at its start. Not measured in a run. | docs/console-libs/xgameruntime.md §1 l.44-47 and §5 l.430-431 | NEIGHBOURING. It is a package "yes" that the program itself hands to Windows' runtime. It matters for the open question of why Windows' runtime then refuses the package interface. |
| 3 | The install folder, which the program takes from "what is my own program file" (fn 0x55e2910). First the PEB patch, then a staged folder, now the exe itself started from the second copy. | FINDINGS 2026-11-26 l.379-383, l.395-406; 2026-11-29 03:09 l.3609-3635; weave/xcrdapi.cpp (FINDINGS l.3588-3589) | Neighbouring (layer before). Answered. |
| 4 | The package drive G:. fn 0x2236e00 mounts the packages and requires at least one (asks G:\appdata0.rpf first). The weave answers G: read-only, also in the exe-started way (own_process.cpp writes it into the import table). | FINDINGS 2026-11-26 "runtime version, the package drive" l.442-451; 2026-11-29 03:09 l.3611-3635; weave/console.cpp l.34-40 | Neighbouring. The draft has it (WHOLE). The package check itself (the breakpoint image+0x2237178) is passed: worth naming. |
| 5 | The identity file MicrosoftGame.Config. It was once placed beside the process (run_program.ps1 -Identity) so that Windows' runtime takes the program's identity from it. That option is gone from scripts/ today (no match). The title's number is now read from it by the weave. Windows answers 1 without the file and the real number with it. | FINDINGS 2026-11-28 21:04/21:06 l.3237-3238; 2026-11-29 afternoon l.3888-3894; weave/xgameruntime.cpp l.1459-1526 | Neighbouring: identity, not package. It shows Windows' runtime DOES read the installation's files when they lie beside the exe. INFERRED: whether the package interface is still refused in the exe-started way (identity file beside it) is not written anywhere. |
| 6 | The installation's package manifest names a dependency on Microsoft.GameOs (a sealed file, not opened), an entry point that is a proxy of the system's, a virtual-machine section, and 2,048 MB of permanent storage. | FINDINGS 2026-11-29 evening "the real boot" l.4159-4165; 2026-11-27 "the T: drive" l.1971-1972 | Neighbouring (the layer the draft calls "the title's own operating system"). |
| 7 | The package interface itself: named by Windows' own texts (2026-11-28). It is passed to Windows unchanged and refused inside the process with 0x8924010d. A test program gets S_OK. | FINDINGS 2026-11-27 16:52 l.2112-2119; 2026-11-28 "by name" l.3377-3382; xgameruntime.md §0 l.12-15 | SAME question as the draft's NO. Not solved in the record; cause open. |
| 8 | Chunks / XPackage / "mount" in any other sense: nothing found in the record. | grep | none |

Suggested wording for draft l.51-53:
"The package (R, S). The program first asks ITSELF whether it is a packaged program: a Windows switch (ForceUseLocalServices, set to 1 on this PC) and the runtime file beside the exe. That answer is yes, and the program loads the runtime from beside itself (INFERRED: it also tells Windows' runtime 'packaged' at the start). Its archives come from drive G:, answered by the weave from the installation: WHOLE, and the program's package check passes. Windows' runtime itself refuses the package interface inside the program's process: NO (cause not measured)."

### B2. Colours, display mode, formats

| # | what the record has | place | same question as the draft's NO? |
|---|---|---|---|
| 1 | IDXGIDevice and the screen's mode list. The device now hands out IDXGIDevice -> GetAdapter (Windows' adapter by LUID) -> EnumOutputs (Windows' output) -> +0xa8 GetDisplayModeListX (Windows' list in the console's 32-byte entries, flags word 0). **The program passes format 0, for which Windows lists nothing; the weave asks Windows in format 28 (R8G8B8A8_UNORM), the format of the picture: a stated choice.** 369 modes, 30 to 180 Hz. | FINDINGS 2026-11-27 20:05 l.2291-2300; 2026-11-27 20:27 l.2301-2317; weave/d3d12_xs.cpp l.1096-1112, l.1225-1271; INDEX l.215 | NEIGHBOURING. It is the display path, answered (OWN in the format). It sits in the same function as the display-mode interface call (A3, A11). The draft leaves it out. |
| 2 | What the program does with it: the 120 Hz check sets a byte and the refresh, then the frame interval from the table at 0x61ece60 (30 a second either way, INFERRED). | same entries, l.2295-2298, l.2314-2317 | Neighbouring (time strand). |
| 3 | The picture's format: the two display surfaces are 3840 x 2160, format 28, heap flag 8 (can be displayed), from device slot 127. Every presented picture is format 28 and all 0x00000000. The swap chain is made in the surface's format, alpha ignored, flip-discard, three buffers. No colour space is set on it. | docs/exe-map/GRAPHICS-CALLS.md l.196, l.215-221; FINDINGS 2026-11-27 19:50 l.2271-2273; 2026-11-28 22:09 l.3325-3327; weave/d3d12_xs.cpp l.11880-11891 | Neighbouring: the format is answered; the colour space is not. |
| 4 | The present's colour-space number (+0x28 of the plane record) is not used: a "stated limit" since 2026-11-26. It is printed by "[present fields]" in measuring runs, but no FINDINGS entry writes down its value. The evening entry reports the rectangle and the sixteen bytes {0,0,1.0,1.0} only. | FINDINGS 2026-11-26 b75-b79 l.739-741, l.766-768; 2026-11-29 evening l.4150-4152; weave/d3d12_xs.cpp l.11683-11698, l.12177-12183 | SAME as the draft's "colour number not used": the record agrees, nothing solved. The value is not in the record. |
| 5 | "The program checks the colours": the record says the opposite of known: "Whether the program checks the values of its own picture is not read." Draw 1's colour (0,0,0,0) comes from the program's own constants. | FINDINGS 2026-11-28 22:09 l.3327; 2026-11-29 "the black frame" l.3818-3820 | Open in the record. |
| 6 | Windows' screenshot / recording feature (AppCapture): the program does not ask for it, and the exe names it nowhere. | FINDINGS 2026-11-28 "by name" l.3383-3384; INDEX l.45-46 | Neighbouring: the screenshot route to a colour check is ruled out. |
| 7 | Colour format codes: the program's own format table gives the sizes of the console-only formats 118-120 (16 bits), answered by weave/xg_xs.cpp. The slot 57 fixed state holds the colour format codes (AMD's public register names). With the first way, "colour formats other than 8-8-8-8 unorm" were about 4,600 of the refusals at first. | FINDINGS 2026-11-27 23:39 l.2376-2383; INDEX l.66-70; FINDINGS 2026-11-29 l.3749-3751 | Neighbouring (pipeline/texture formats, not the display's colour mode). |
| 8 | One address with two formats: a canvas placed as a 32-bit number per pixel and viewed as a colour format of the same size. | FINDINGS 2026-11-29 "file textures" l.4038-4042 | Neighbouring. |
| 9 | HDR, "wide colour", colour mode: nothing in the repository. The weave declares the swap chain's CheckColorSpaceSupport / SetColorSpace / SetHDRMetaData methods but calls none of them. | grep; weave/d3d12_xs.cpp l.11732-11734 | No record. |

Suggested wording for draft l.59:
"The colour mode (R, G). Three neighbouring pieces. (1) The display-mode interface of the runtime: refused by Windows inside the process: NO. (2) The screen's mode list, through IDXGIDevice from Windows' adapter and screen: answered; the program asks in format 0, the weave asks Windows in format 28, the picture's own format: OWN. (3) The colour-space number the program hands with each picture: not used: OWN (its value is not written down yet)."

Suggested wording for draft l.145: "...its frame token, rectangle and colour-space number are not used, and the swap chain is given no colour space: OWN."

---

## C. Missing from the draft (one line each: what, where it belongs, record place)

Before the first instruction / weave's preparation
- C1. The C++ runtime: the installation ships its own (14.29). The weave's libraries carry their own runtime, so the program runs on its own copies again. Preparation. FINDINGS 2026-11-26 b46-b51 l.429-434; 2026-11-29 02:29 l.3547-3555.
- C2. The exe-started way: own_process.cpp writes the weave's answers into the program's import table (66 entries) at the memory library's start-up moment. This happens only when the program exports __XMemAllocationHooks__. The breakpoint stubs of rule 4 are NOT attached there. The process is told it counts in screen pixels. Preparation. FINDINGS 2026-11-29 03:09 l.3619-3631.
- C3. The fault report is attached before the first instruction (fault_report.cpp, xmem_start.cpp). Preparation. FINDINGS 2026-11-29 02:56 l.3599-3603.
- C4. The firewall rule on the second copy's exe, under the weave's own refusals. N strand. FINDINGS 2026-11-29 02:29 l.3563-3564.
- C5. The start from Windows' Xbox overlay by the player: in the agents' notes (ExCorvus 2026-11-29), NOT in the repository record. O strand.

Beat 1
- C6. Thread storage: thread-local storage for the placed image, index 0 (tls_seat.cpp). Runtime. FINDINGS 2026-11-26 "thread-local storage" l.83, "TLS slot 0" l.276, "thread storage at index 0" l.351.
- C7. The program's allocation hooks (__XMemAllocationHooks__): the allocator class chains, the descriptor-heap address check (fn 0x1cf3280), and the display surfaces' 64 MiB block check. G/S, beat 1. docs/exe-map/GRAPHICS-CALLS.md l.193, l.206-221; FINDINGS 2026-11-29 03:09 l.3623-3624.
- C8. The sandbox name: the system interface's +0x20. One caller compares it with RETAIL/CERT/RKTR and stops at its own breakpoint otherwise. Now Windows' own answer. R, beat 1. xgameruntime.md §0 l.26-36; FINDINGS 2026-11-27 16:52 l.2105-2109.
- C9. The runtime's start values InitializeApiImplEx2(0x6336/0x2712, 0x65f4/0x1edd) and its flag word (B1 #2). R, beat 1. xgameruntime.md §5.
- C10. Queues: main queue slot 8 and four console queues through device slot 48; command lists slot 73; structure-returning methods with swapped arguments (slots 25, 26, 43). G, beat 1. FINDINGS 2026-11-26 b46-b51 l.452-465; GRAPHICS-CALLS.md l.183-187.
- C11. Fences as live numbers: the program reads the fence's completed value at an address, and all ones = device lost. G, beat 1-3. FINDINGS 2026-11-26 b75-b79 l.713-719.
- C12. Device slot 74 = the 6,236 MiB page pool opened as a heap (no copy); queue slot 31 = page mapping. G/S, beat 1 (pool) and beat 3 (mappings). GRAPHICS-CALLS.md l.201; FINDINGS 2026-11-26 l.548-567; MAP.md §1.2-1.4.
- C13. Heaps the shaders do NOT see are held twice; the weave listens and "speaks" the library's bytes back into the program's memory. G, beat 1 onward. FINDINGS 2026-11-28 "the shell listens" l.3023, "the shell speaks" l.3040; INDEX l.152-155.
- C14. The builder library's root signature flags 0x3000000: Windows refuses them, vkd3d takes them. G, beat 1. INDEX l.123-128.
- C15. The version gate: device slot 49 is switched off by the program's own byte. G, beat 1. FINDINGS 2026-11-28 02:24 l.2465.

Beat 2-4
- C16. The display step (A11, B2 #1): display-mode interface -> mode list -> frame interval, three times. G/R/T.
- C17. Samplers through Windows' sampler heap (slot 61) and the shader store / vkd3d cache in use. G, beat 3. INDEX l.140-143.
- C18. The rectangle list (topology 0x11) drawn through a geometry shader that adds the fourth corner. G, beat 3. FINDINGS 2026-11-28 13:47 l.2673.
- C19. Draws held with the first way off; every picture one value (A8). G/T, beat 3 onward.
- C20. The storage library's third request shape (destination in the graphics view, 0x200000) is refused if met (never met). S, beat 3-4. xcrdapi-dstorage.md §9 corrections l.223-226.
- C21. Plain Windows reads of every archive's beginning, besides the storage library. movies.rpf, appdata0.rpf and navmeshes.rpf are never read through it. S, beat 3-4. FINDINGS 2026-11-28 23:05 l.3391-3395; 2026-11-29 "black frame" l.3815-3817.
- C22. The weave decodes the zlib pieces itself (inflate.cpp, into its own memory, one copy). This is why the loading minute is gone. S, beat 2. INDEX l.226-233.
- C23. Sound: about 140 MB of sound data loaded, no voice started. Chad (the fourth part). Windows' spatial sound opened by the program. A, beat 3-5. FINDINGS 2026-11-28 23:05 l.3397-3398; 2026-11-27 19:15 l.2242-2262; l.1937-1939.
- C24. GameInput: Windows' in-box library hands on to the installed 4.0 (own_process routes GameInputCreate to 4.0 when it is installed). Keyboards and mice are registered at about 63 s. P, beat 1-3. FINDINGS 2026-11-29 afternoon l.3877-3884; weave/own_process.cpp l.32-35.
- C25. FidelityFX: the import is answered by Windows' own AMD library (driver), never called before the fault. G (the "upscaler" of "Ready and idle"). INDEX l.196-198.
- C26. The T: drive contents: telemetrycache.dat (made at 2 MiB), studiocache, crash log and dumps, saves (box 'Player' = the drive); D: developer folders not there (true answer). S/P, before the first instruction. FINDINGS 2026-11-27 "the T: drive" l.1962-1983; 2026-11-28 21:38 l.3276-3284; 2026-11-29 afternoon l.3896-3898 (T: cleared of old crash logs).
- C27. The program's command line ('-skipToIIS' sets a flag, not used) and its own life-state byte. O/R, before beat 1. FINDINGS 2026-11-29 evening l.4122-4126.

Beat 5 and across
- C28. The second stop image+0x344196: the program's own stop on a "no size" answer for a texture (formats 118-120 now have a size). G. FINDINGS 2026-11-27 l.2352, l.2374-2383.
- C29. The breakpoint image+0x14a6390: device slot 133's shadow depth cube map (768 x 768, six faces, depth-stencil plus unordered access) is refused by the PC device. It follows the fault in many runs and is the first stop of the exe-started way. G, beat 5 (NO, by the PC's rule). FINDINGS 2026-11-29 03:09 l.3636-3643; 16:12 l.4102-4103.
- C30. The first way on changes beat 5: the late wave is never asked, and the fault came later or not at all in 110 s. G/U, beat 5. FINDINGS 2026-11-29 16:12 l.4109-4111; 13:14 l.3810.
- C31. Device loss: twice in the first frames (2026-11-28 20:44, 2026-11-29 00:52), program's own stop image+0x2474606, process stuck; not reproduced on a clean PC; cause open (ExCorvus's lead: a value never written). G, beat 3. FINDINGS l.3213, l.3483-3509.
- C32. The watchdog scopes: one loading scope (the shader database, fn 0x374f2d0) open from about 3 s to about 61 s (old timing); the budget is 30 s unscoped / 300 s scoped. T, beat 1-4. MAP.md §4.3-4.4; FINDINGS 2026-11-29 afternoon l.3900-3902.
- C33. The crash marker: the crash callback is empty from the start; the run loop arms the fail-fast marker for part of each frame. The user-interface fault came while it was armed. T, across. FINDINGS 2026-11-28 02:24 (REFOCUS l.66-69); MAP.md §4.5.
- C34. Progress reports stop while a wave of pipelines is answered. T/G, beat 3. FINDINGS 2026-11-28 00:36 l.2413.
- C35. Below the frame clock for about 13 s after the window comes; with real draws (first way) the program presents less often than its clock asks. T, beat 3-4. FINDINGS 2026-11-29 afternoon l.3900-3902; "black frame" l.3829-3832.
- C36. The program's own crash reporting ({b884675d}, then WinHttpOpen refused) runs after a stop. N/R, after beat 5. FINDINGS 2026-11-29 03:09 l.3646-3649.
- C37. Window: 3840 x 2160 asked on a 2560 x 1440 screen; the process is aware of screen scaling (manifest / own_process). G, beat 1. FINDINGS 2026-11-27 23:56 l.2384-2391; 2026-11-28 14:15 l.2716; 2026-11-29 03:09 l.3625-3627.

---

## D. Stale places in the record itself

- D1. FINDINGS.md "Current state" is dated 2026-11-28 22:52 (l.7). It lacks every 2026-11-29 change: first way, file textures, layout answer, permanent storage, title number, exe started by Windows, loading minute gone, user with all privileges.
- D2. docs/INDEX.md l.11: "at about 57 to 106 s". 2026-11-29 16:12 has the fault at 12.2 s (plain run) after the loading minute was gone (FINDINGS l.4102).
- D3. docs/INDEX.md l.171: "their layout number is 0 because XGSuggestSwizzleMode is not answered". It is answered since 2026-11-29 16:12 (INDEX l.173 itself, FINDINGS l.4088).
- D4. docs/console-libs/xgameruntime.md §0 l.16-17: the user has "no privileges". Since 2026-11-29 17:06 the user is "an ordinary adult who may" (FINDINGS l.4146-4147). §0 l.18: saves under T:\users\<user>\saves\...; since 2026-11-29 evening the box carrying the drive's name IS the drive (FINDINGS l.4178-4183). §0 does not mention pair 16 = permanent local storage, now the weave's.
- D5. xgameruntime.md §3.15 "nothing in the image names it" and §4(b) item 4 "state/progress reporting": Windows' texts name it the PACKAGE interface (FINDINGS 2026-11-28 l.3378-3380). weave/xgameruntime.cpp l.65 still labels it "state reporting" (FINDINGS calls it a wrong label).
- D6. xgameruntime.md §3.16 and §4(b) item 5 "one-time initialisation (U)": it is permanent local storage (weave/xgameruntime.cpp l.1608-1622; FINDINGS l.4167-4176).
- D7. xgameruntime.md §1 names the probe "fn 0x55e2910 plus fn 0x55e28d8"; FINDINGS 2026-11-26 l.388 names the registry probe fn 0x55e286c. Not necessarily a contradiction (one may call the other); not resolved in the record.
- D8. docs/BUILD-AND-RUN.md l.192: "VKD3D_SHADER_CACHE_PATH ... The weave sets it to 0 (off)". Since 2026-11-28 01:32 it is kept in %LOCALAPPDATA%\whiwhi\vkd3d-cache (FINDINGS l.2446; weave/d3d12_xs.cpp l.12415-12431; AGENTS.md rule 5).
- D9. docs/BUILD-AND-RUN.md l.29: the T: partition label "T". Since 2026-11-29 evening the label is 'Player' (FINDINGS l.4180).
- D10. docs/BUILD-AND-RUN.md "Run the weave against the game" describes only the boot tool way. The exe-started way (second copy, own_process) is not described there.
- D11. docs/exe-map/CHANNELS.md l.5-6 and l.35: "off-thread async pipeline builds" still listed as banned. That ban was withdrawn 2026-11-26 (AGENTS.md rule 7).
- D12. docs/exe-map/GRAPHICS-CALLS.md l.190 (slot 80 "not reached by a run yet"), l.194 (slot 70 "not provided"), l.200 (slot 61 "not provided"), l.202 (slot 86 "not provided"): all answered since (INDEX l.62-117, l.140-168). The table also writes the weave's answers into exe-map, which ExCorvus wants to be the program alone (REFOCUS l.149-153).
- D13. docs/exe-map/MAP.md 4.2 (earlier attempt's switch, "port-side injection point"), 4.7 (frame-loop call sites "U", named in FINDINGS 2026-11-27: fn 0x2481e90), 4.8 ("unchanged in cadence"): as REFOCUS l.124-128 already lists. Also MAP.md §6 l.311-312 "no shadow copies, no 'waiting for a copy'": contradicted by the heaps held twice with the weave's copy back, and by archive textures copied to PC textures (INDEX l.152-155, l.165-167).
- D14. docs/console-libs/xcrdapi-dstorage.md has two sections numbered 9 (l.200 and l.215); the first one's "our queue is synchronous" stands, but its unknowns partly answered by the second.
- D15. weave/d3d12_xs.cpp header l.25-27 (PresentX "... of the frame clock") vs the presentation comment l.11696-11697 ("no rhythm of the weave's own"): the header line is cut in this read; check whether it still names the old present pacer removed 2026-11-27.

---

## What I could not check

- The run logs (run-20261129-191158 / -191221, order_1911.txt) are not in the repository, so I did not open them. I could not check: the "four times" of the package question, the beat times, the order within beats, "it comes right before the program places its full-screen surfaces", and the first "yes, I am running" in beat 3.
- Which of the two pairs {03f0fe74} / {3e241977} is "display mode" and which is "accessibility". The record names the objects (2026-11-28 probe) but does not tie each name to its identifier. My tie of {03f0fe74} to the display function is INFERRED from its one call site.
- Whether the package / display-mode / accessibility refusals still happen in the exe-started way, where the identity file lies beside the exe. No entry says.
- The value of the present's colour-space number ("[present fields]" prints it; FINDINGS does not).
- Whether ForceUseLocalServices is still 1 on this PC today, and which state word the program takes in a run (not measured in the record).
- The whole of FINDINGS 2026-11-26 to 2026-11-27 beyond the entries opened here; d3d12_xs.cpp beyond the grepped places; acp_hal.cpp, xmem.cpp and offline.cpp beyond their choice lines.
