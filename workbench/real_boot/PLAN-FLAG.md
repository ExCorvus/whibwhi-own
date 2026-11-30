# PLAN - wake Windows' runtime without the 'packaged app' flag (2026-11-30 ~00:00)

ExCorvus's word: "yes, build it please" (after the proposal in plain words; she is discouraged tonight, the step
is meant to be small and sure).

## What is measured (record: FINDINGS 2026-11-29 night 'the network part'; WORK\real_boot\REAL-BOOT.md '~23:50 - THE SPOT';
WORK\pair_probe\start_probe.cpp / start_probe_out.txt)
- The image calls the runtime library beside it (in the port: the weave's xgameruntime.dll) at
  InitializeApiImplEx2(0x633600002712, 0x65f400001edd, flag word, pointer). Flag word = caller's bit 0 | 0x2 (first
  start) | 0x8 when the image's own load step decided 'the process is a packaged app' (docs/console-libs/xgameruntime.md 5).
- The weave hands all four values to Windows' own runtime (System32 xgameruntime.dll) unchanged.
- Small test program, each way in a process of its own: flag word 0x2 -> every part given (permanent storage:
  Windows' own 0x80004005); flag word 0xA -> start answers 0, base object / system / title's interface given, and
  exactly five parts refused with 0x8924010d: package, display mode, speech, permanent storage, network = what the
  image's process gets, code for code.

## The change (ONE place: weave/xgameruntime.cpp, InitializeApiImplEx2)
- The flag word the image gives is logged; when it has 0x8 the weave hands Windows' runtime the word without 0x8.
  Everything else unchanged. WHIWHI_START_AS_PACKAGED=1 hands the word on as given (the earlier behaviour, for
  comparison).
- Nothing else is changed: the pairs' routing stays (user, saves, permanent storage, title's number, network front
  = the weave's objects; package / display mode / speech pairs are in kWindowsAnswers and go to Windows).

## What it is expected to open (each to be SEEN in the log, none assumed)
1. network part: Windows gives its object -> the weave's front object stands; connection answer (measured outside:
   internet, ready, cable) is Windows'; the server group stays with the weave (finished as 'cannot connect');
   network functions refused by the weave; firewall rules on.
2. display mode: Windows' own answer to 'try to enable HDR' (the image ignores it at one site; at the other a yes
   adds two picture formats (24, 10) to its list and sets a bit). Could really switch the screen.
3. speech: Windows' own speech synthesizer object; the image lists voices, makes a handle; could really speak.
4. package: Windows' own answers for an unpackaged process (not measured what they are).
5. permanent storage: stays the weave's object (pair routed before Windows).

## Questions for the second reader (read only; our record + weave/xgameruntime.cpp + docs/console-libs/xgameruntime.md)
A. Is the third argument really the flag word in the weave's function (argument order), and is there any other
   place where the weave wakes Windows' runtime (InitializeApiImpl, InitializeApiImplEx, a start of its own in
   windows_runtime()) that would need the same or would fight with it?
B. Does anything in the weave rely on the five being refused (e.g. network::object's refusal path, title::front,
   tests in weave/tests that pin a refusal)?
C. Which of the opened parts could do something on the user's PC or toward the outside that ExCorvus should
   decide first (HDR switched on her screen; speech really spoken; the package interface; anything reaching
   Xbox services with her signed-in account)? What does the record say about each?
D. What does the image do next on each strand once the answer is yes (from the record only: xgameruntime.md 3.x,
   WORK\colours\NOTES.md, WORK\access\NOTES.md, WORK\real_boot\FLOW-NETWORK.md / CHECK-NETWORK.md) - where is the
   next 'no' likely, and is there a known hard stop (breakpoint) behind any yes?
E. Which lines of docs/SEQUENCE.md, docs/INDEX.md, weave/README.md, docs/console-libs/xgameruntime.md must change in
   the same commits?
Answer: GO / GO WITH CHANGES / STOP, plain words first.
