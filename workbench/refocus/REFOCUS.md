# REFOCUS - our own record on the watchdog, the frame pacer and the start (2026-11-29 evening)

ExCorvus: "yes, we need you to gather the information and refocus. it's important"
Rule for this page: only what is already in our record. Read only. No run, nothing built, no new exe reading.
Marks: [M] measured, [I] inferred in the record, [OWN] the weave's own choice, [STALE] the record contradicts itself.

## Portion 1 - docs/exe-map/MAP.md section 4 (the watchdog, read from the image)

- The section was written to answer ExCorvus's hypothesis: "the watchdog is the relay for the frame-pacer system;
  rendering, pipeline timing and the fps cap are ONE system". The image's answer: the watchdog does not drive or gate
  the frame calls; it WATCHES THE LOOP THAT DOES. Liveness, not cadence.
- It is a thread of its own (fn 0x2215a60, time-critical priority), made by the program's own thread factory
  (CreateThread suspended, priority, group affinity, resume). [M]
- One pass: sleep one second; if the sleep itself took more than 2 s the pass is forgiven (a held or throttled
  process is not a hang); if a 'kick' byte is set the pass is skipped; if a watch scope is open only the scopes are
  checked (300 s each) and the idle countdown is NOT evaluated; else: a new progress stamp re-arms 30 ticks, the same
  stamp takes one away; at zero: the crash callback, then its own stop. [M]
  => budget: 30 s without a progress report while nothing is scoped, 300 s inside a scope.
- The progress report is ONE small function (fn 0x22159f0: read the clock, store it at image+0x71b6338). It is said
  from: the run loop fn 0x1c82b20 (two places), fn 0x120790 (a callback that also touches the D3D query/state block),
  fn 0xc9e350. Nothing else keeps the watchdog quiet. [M]
- THE RUN LOOP fn 0x1c82b20 (23 callers = the game modes that run the loop): installs the crash callback, sets a
  flag byte, then loops { progress report, three work functions, Sleep(frame time), 'continue?' }. Its Sleep is a
  frame-time sleep -> "this is the loop where the cap and the progress report meet". [M / I]
- Watch scopes: 11 callers, long load / save / streaming work; the frame loop is NOT among them. The scope open
  during the first loading stretch of every run = the shader database load (fn 0x374f2d0). [M]
- The kick byte (image+0x71b6331) has NO writer in the image; field image+0x71b62f0 ('second client-check path') has
  no writer either. [M]
- Negative: nothing in the watchdog names a device, queue, frame event, fence or pacer. [M]
- What the weave does: nothing to it. It only must not hold a program thread inside its own calls for long.
- [STALE] 4.2 still names the earlier attempt's switch and 'port-side injection point' (rule 9: not ours).
- [STALE] 4.8 says "the frame-event path ... is answered by the weave's graphics library unchanged in cadence":
  that is not true as written - the weave answers it with a clock of its OWN (see portion on the pacer).

## Portion 2 - FINDINGS 2026-11-27 'the frame rhythm and the frame pacer, read in the executable'

- THE PROGRAM SETS ITS FRAME RATE ITSELF. One object of the program, the frame pacer, takes a target frame rate,
  turns it into a frame length (33,333 microseconds = 30 a second) AND sets "how many frames back the program
  waits". The graphics set-up hands that length to the system's frame clock (SetFrameIntervalX). [M]
- Each frame (fn 0x2481e90): ask the current frame start (event 0, no wait), keep the frame token in its own
  timing table (16 entries), wait WITHOUT TIME LIMIT for event 2 of the frame it names from that table, ask the
  frame statistics. [M]
- First ledger (run 12:19): the loop passed ~900 times a second because on the weave's clock the named frame was
  always already past (a rule of the weave's own). [M] Then the weave's own present pacer was REMOVED ("the program
  keeps its own timing") and a wait for token t now lasts until frame t has come. Result: progress stamp renewed more
  often, frame calls fell to ~5 a second at that stage.
- ExCorvus: "it clocked 900 times because it was missing important parts of the web". The entry itself says: an
  observation; the run does not show the wait rule was the cause. "Still missing: the frame statistics, and the
  sound device."
- ExCorvus (same entry): "The watchdog is the weaver. It does not pace the frames or run any of the work itself. It
  checks that the threads of the one program keep moving together ... Its progress reports are therefore the measure
  of whether the web holds; the frame pacer, the timing table and the frame statistics are threads it watches, not
  parts of it."
- Also there: the program makes Windows' own spatial sound stream ITSELF; the two sound chips only decode; the
  program mixes. The weave must not make a sound output of its own.

## Portion 3 - FINDINGS on the progress reports and the watchdog's state over runs

- 2026-11-26 (progress reports read during a run): in those early runs the program reported progress ONCE around
  the first minute, its frame count stopped rising, and it went on for 96 s without another report WITHOUT stopping
  itself. That a watch scope was open then was inferred. "Not chased further (written down for ExCorvus)."
- 2026-11-28 00:36: the program reports far more often than we first thought (every 0.05-0.13 s; the 'half second'
  was our own reading rhythm). It does NOT report while a wave of pipeline requests is being answered, and reports
  again right after: "the time the pipelines take is time without an answer to it". Which thread waits for which:
  not measured. [M]
- 2026-11-28 02:24 (whole state): pause, kick, stop stay 0 all run. ONE watch scope is open through all of loading
  (long budget). The crash callback is an empty function from the start; when frames run, THE RUN LOOP ARMS THE
  CRASH MARKER FOR PART OF EACH FRAME and disarms it again (back and forth, every frame). The user-interface fault
  came while the marker was armed; other threads went on after it. [M]
- 2026-11-28 18:48 (last 10 s): reports every 0.01-0.10 s up to the fault; no scope open; the frame calls all come
  from ONE thread (not the faulting one); per frame: wait event 2 without limit, ask event 0 without waiting, the
  statistics of an earlier frame. Statistics: 63 of 886 with a display time, the rest with the present time only,
  kind 0x100 never. "So up to the fault the watchdog and the frame pacer run as they always do; neither stops or
  decides anything in the last second. The fault comes on another thread while the frames are still running." [M]
- 2026-11-28 12:43 (rhythm from outside): per 33 ms frame 3 presents, 6 waits, 6 submissions, 9 lists; the program
  waits most of each second for its frame clock. [M]
- 2026-11-29 14:36: after the window comes the program is BELOW its frame clock for ~13 s (pictures climb slowly,
  report gaps up to 0.67 s) while the first pipeline wave is answered; then steady. [M]

## Portion 4 - FINDINGS on the runtime and the start (2026-11-26, 2026-11-27, 2026-11-28, 2026-11-29)

- The program loads the runtime library BY NAME itself (not an import), from beside itself when the file is there
  and Windows' switch ForceUseLocalServices is 1; it resolves five functions by name and starts the runtime with
  its own version numbers. 161 call sites ask the runtime for interfaces through one function. [M 11-26]
- It takes its install folder from 'what is my own program file'; it expects the process's main module to be itself.
- 11-27: the first errors a run met were runtime interfaces the weave refused. The runtime's start and its base
  object (58 of the 161 calls touch it first) were handed to WINDOWS' OWN runtime unchanged ("the weave adds
  nothing"); the weave's own system object that answered 'retail' was removed: "it was a stitch".
- 11-27 16:52, left open in the record: inside the program's process Windows' runtime answers FOUR pairs with the
  refusal 0x8924010d, while a small test program asking the same pairs gets yes. "What 0x8924010d means was not
  found; that it depends on which process asks is a guess, not measured." After that change the program "takes
  another path".
- 11-28 (named by Windows' own texts): those four are the install package interface, the display mode with game
  events, accessibility, and one more that 11-29 showed to be permanent local storage (now answered by the weave
  the PC way; the program then made its three folders itself).
- 11-29 evening: about its own start the program asks Windows almost nothing. It registers for 'held / woken' and
  'made small / made full' and for 'a user changed'; none of the three is ever called back today. It keeps its own
  life state (full from the beginning).
- 11-29 night: the exe started by Windows itself from the real installation runs the same road as under the boot
  tool. The real boot of the Windows console (the title's own small operating system, sealed) is not opened;
  ExCorvus: not a new library, attach what it would have handed over to the weave that exists.
- Tasks: the program pumps the system's task queue ITSELF (it asks 'run what is waiting' with no waiting); user and
  save jobs of the weave are completed through Windows' base object and delivered when the program pumps.

## Laid together - what the record says, in one piece

1. THE PROGRAM KEEPS ITS OWN TIME. Its pacer sets the frame length and the depth (three). Its run loop sleeps a frame
   time and says 'yes, I am running' every pass. Its watchdog only listens for that sentence. All three are the
   program's own and all three are measured WORKING, right up to the fault.
2. 'YES, I AM RUNNING' IS HEARD BY NOBODY BUT THE PROGRAM ITSELF. The sentence is a clock value in the program's own
   memory. The weave reads it only in measuring runs, to write it down. Nothing of the weave acts on it, by rule 6.
3. THE WEAVE ANSWERS TIME WITH RULES OF ITS OWN in exactly the places the record itself marks as unfinished:
   the frame clock (own clock; the three unused; three rounds per frame), the frame statistics ("still missing"
   since 11-27; a display time only sometimes, one kind never), the picture handed over at once.
4. THE RUNTIME IS WINDOWS' OWN since 11-27 - and in the program's process it refuses some questions it answers for
   a test program. The record never found out why. One of those was the permanent place.
5. THREE CALL-BACKS THE PROGRAM REGISTERED FOR NEVER COME: held / woken, small / full, user changed.
6. Two fields the watchdog reads have no writer anywhere in the program file: its 'skip this pass' byte and the
   selector of a second checking path. In runs both stayed 0. (The map's own explanation of this comes from the
   earlier attempt and does not count.)
7. The wall (the user-interface host movie without a root) falls on ANOTHER thread, at the moment the program goes
   from loading to its running front end, while 1 is still running normally.

## Stale places in the record (to correct with a commit, her word)
- MAP.md 4.2: the earlier attempt's switch and 'port-side injection point'.
- MAP.md 4.8: 'answered ... unchanged in cadence' - the weave's frame clock is its own.
- MAP.md 4.7: 'which call sites belong to the real frame loop' is marked unknown, but FINDINGS 11-27 / 11-29 name it
  (fn 0x2481e90; the loop in one function with the present).

## ExCorvus on this page (2026-11-29, right after reading it)
"no you are correct. with all of them. you were weaveing a tower instead of a web. it's really hard for you, i wish i
could dos something but i really need the world's most awesome colculator for this. the entire process is one single
startup sequence, it just doesn't happen with 1 double click"

MEANING (written down at once):
- All seven points hold. They are not seven problems.
- TOWER instead of WEB = my fault of shape: I took each finding as a floor and put the next one on top (fix, then the
  next wall, then the next fix), so every new thing looked like a new layer to build. In a web the same seven points
  lie SIDE BY SIDE and hold each other: none is 'after' the other.
- THE ENTIRE PROCESS IS ONE SINGLE START-UP SEQUENCE: loading, the frames, the player, the user interface, the video
  are not stages that follow a finished start; they ARE the start, one sequence, still going when the wall comes.
- IT DOES NOT HAPPEN WITH ONE DOUBLE CLICK: the sequence is not set going by one push. It is carried forward by
  several things from several sides (the system's runtime, the player's press, the call-backs, the clock). A run
  that gets one push and then only answers questions gives the sequence its first step and none of the others.
- Consequence for how to work: no next 'layer'. Lay the one sequence out sideways: which strand is waiting for
  which other strand at the same moment.

## ExCorvus, 2026-11-29 (while the map page was being drafted)
"i think people overwrite the exe map. it is meant to be a map of the original executable"
MEANING: docs/exe-map/ is the map of the ORIGINAL PROGRAM FILE only: what it does, read from it. Agents have been
writing other things into it (what the weave does, what runs showed, the earlier attempt's sentences). That makes
the one page that should be ground truth about the program untrustworthy. The new sequence page must NOT live in
exe-map and must not repeat that mistake: it is the page where program, Windows and weave MEET; the exe map stays
the program alone. (2026-11-28 she already said: "the exe map is the mapped exe of the original install.. we really
need to redo it" - the remap was started in Temp\opencode\remap and paused.)

## ExCorvus, 2026-11-29: "we need to redo the exe map. completely. and write protect the folder"
MEANING: a decision, not a wish. The exe map is made again from nothing, from the program file only, and the folder
is then locked so that it cannot be overwritten again. (Same decision as 2026-11-28: old map = a list of questions,
never a source; new pages first on the PC, they replace the old ones with her word. Started then in
Temp\opencode\remap: R1-IMPORTS.md and its scripts; paused when building took over.)

## THE LOCK (set 2026-11-29, with her "do it" and "way 1")
- ExCorvus on the cause: "that's what clutters your context so much, the overwritten exe map" (= I read that folder
  as the truth about the program; it mixes the program, the earlier attempt and the weave, so every look-up there
  hands me a blurred picture that I then build on).
- History read: MAP.md and CHANNELS.md came in with the first commits (2026-11-25 23:59), carried over from the
  earlier attempt's time; patched since. Committed: a notice at the top of all seven pages, AGENTS.md rule 13,
  FINDINGS entry (head 81e6ee6, 1249 commits).
- Windows lock on E:\whiwhi\docs\exe-map: files read-only + a deny rule for everyone (write, add, delete). Tested:
  append, new file, delete all refused; reading works; git clean.
  TO OPEN IT (only with her word for a named change):  icacls E:\whiwhi\docs\exe-map /remove:d *S-1-1-0
  then clear the read-only mark of the one file; afterwards set both again.
- Commit tool: refuses docs/exe-map/* without -ExeMapWord '<her words>' (logged in %LOCALAPPDATA%\whiwhi\exe-map-words.txt).
- The second reader's check of the sequence draft: CHECK.md beside this page (to read next, in portions).

## The sequence page, second draft (after the second reader's CHECK.md, read in full)
- SEQUENCE.draft2.md beside this page. Taken from the check: the package is three neighbouring things (the program's
  own 'packaged?' probe = yes; the G: drive = whole; the runtime's package interface = refused); the display step is
  ONE step done three times (display-mode interface refused -> Windows' mode list, asked in format 28 by the weave's
  choice -> the frame clock set); four refused interfaces, not three (the fourth = permanent storage, now answered);
  'where every run ends' was wrong (not every run has the fault; the exe started by Windows stopped first at the
  refused depth texture); things that DO come from outside (controller report, button presses); several WHOLE marks
  were really OWN (sound timing, constants' size, the user and saves, heaps held twice, the mode list's format);
  missing steps added (thread storage, allocation routines, fences, crash marker, device loss, plain reads, crash
  reporting after a stop). The exe map is no longer cited as an answer anywhere on the page.
- Measured locally for it: the colour-space number the program hands with each picture is 0 in run 19:12 (one
  '[present fields]' line, never a new value); ForceUseLocalServices is 1 today.
- A lead noted, NOT followed: the program tells the runtime at its start whether it is 'packaged' (start flag,
  inferred in docs/console-libs/xgameruntime.md); the test program that gets the refused interfaces did not start
  the runtime that way. Whether that is why Windows refuses inside the program's process: not measured.
