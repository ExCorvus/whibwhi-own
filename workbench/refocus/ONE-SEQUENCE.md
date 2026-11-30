# ONE START-UP SEQUENCE, laid sideways (2026-11-29, from our own record; no run, nothing built)

ExCorvus: "the entire process is one single startup sequence, it just doesn't happen with 1 double click"
ExCorvus: "you were weaveing a tower instead of a web."  ->  "exactly. let's go ahead. slowly"

Source: the order of the log of the plain run of the last game test (run-20261129-191158; collapsed order in
order_1911.txt beside this page), the measuring run beside it (run-20261129-191221) for what only measuring shows,
and the record (REFOCUS.md). Times are rough; the ORDER is what counts. [M] measured, [?] not known.

## The strands (side by side, not on top of each other)
R  the system's runtime (Windows' own, inside the program's process)
S  storage / loading
G  graphics (device, heaps, shaders, textures, pictures)
T  time (frame clock, 'yes, I am running', watchdog)
A  sound
P  the player (controller, user, saves)
N  network (refused by the weave)
U  the user interface
V  the video decoder
O  pushes from OUTSIDE the program (call-backs, answers only the system can give)

## The sequence, beat by beat - what each strand does in the same moment

BEAT 0 - before the program's first instruction
  weave: libraries connected, shader store loaded.                                                         [M]
  O: the one push we give: the start.

BEAT 1 - the first tenth of a second
  R: Windows' runtime starts inside the process (its own six service parts report 'created'), hands out its base
     object.                                                                                                [M]
  S: the storage factory; the archives are opened (G: drive).                                              [M]
  R: THE PROGRAM ASKS THE PACKAGE QUESTION FOUR TIMES while it opens its archives - refused each time.     [M]
  G: window (no frame, whole screen), device, queues, the two heaps on one memory, root signatures, the builder
     library's compute pipelines, the page pool; the program makes its stand-in textures.                  [M]
  T: watchdog thread alive, crash callback empty.                                                          [M]

BEAT 2 - 'I am loading', first time (about 3 to 6 s)
  S: the shader database: 4,199 pieces in five batches, then 'submit', 'done?' -> yes.                     [M]
  R: THE DISPLAY-MODE QUESTION is asked - refused - right before the program places its full-screen surfaces
     and hands over its first picture.                                                                     [M]
  G: surfaces placed (3840 x 2160; the two one-channel row textures), swap chain on the window.            [M]

BEAT 3 - 'I am loading', second time (about 6 to 8 s)
  G: the wave of pipeline requests; first clear; first constants; samplers; first pictures.                [M]
  T: THE FIRST 'yes, I am running' comes here; from now on many times a second. Frame clock set to 30 a second,
     depth three.                                                                                          [M]
  R: THE ACCESSIBILITY QUESTION - refused. The display-mode question a second time - refused - together with the
     list of screen modes.                                                                                 [M]
  A: sound chip made, stream channel connected. Nothing is played after this.                              [M]
  S: page mappings begin; streaming requests begin.                                                        [M]
  N: name look-up and the http library's start - refused by the weave.                                     [M]
  P: (measuring runs) Windows has already reported the controller, to nobody's list.                       [M]

BEAT 4 - 'I am loading', third time (about 8 to 10 s)
  S: streaming in full flow (hundreds of requests on several queues).                                      [M]
  G: texture views: 136 answered; volumes and stacks from the archives refused by name.                    [M]
  T: frames run, reports flow.                                                                             [M]

BEAT 5 - the moment the program goes from loading to its running front end (about 10 to 13 s)
  P: the user is added silently; id; the title's number; the save provider; the name; the fifteen rights.  [M]
     (measuring runs: the ONE look at the controller falls here; with A held the tie is made.)             [M]
  G: at the very same moment the LATE KINDS of shaders arrive and are refused (a stage the pass does not write,
     several instructions, programs with words after their end).                                          [M]
  U: the host movie was made and stepped once, is asked for its root ONCE, answers 'nothing';
     the first piece built into it falls: THE WALL.                                                        [M]
  P: after the wall (other thread): the 'Player' box - there; its description.                            [M]
  T: frames and reports still running normally.                                                            [M]

NEVER, in any run
  V: the decoder is given its file functions (beat 3-4) and is never asked to open anything.              [M]
  A: no voice, no stream, no page.                                                                         [M]
  G: the upscaler: imported, never called.                                                                 [M]
  O: 'held / woken', 'made small / made full', 'a user changed': registered, never called back.            [M]
  R: package, display mode with game events, accessibility: asked at the moments above, refused, never asked
     again.                                                                                                [M]

## What the sideways view shows that the tower hid

1. THE THREE REFUSED RUNTIME QUESTIONS ARE NOT AT THE END. They sit in beats 1, 2 and 3 - at the mounting of the
   archives, right before the first picture, and at the first frames. Everything after them runs on the road the
   program takes when the system says 'no'. (Record 11-27: after the runtime went to Windows the program "takes
   another path".) What the 'yes' road looks like: [?] - never seen.
2. NOTHING FROM OUTSIDE EVER ARRIVES AFTER BEAT 0. Every later line is the program asking and somebody answering.
   No strand is pushed from the system's side: no call-back, no event, no notification. One push, then only
   answers. That is the 'one double click'.
3. BEAT 5 IS A MEETING POINT, not one failure: the player, the late shaders and the user interface arrive in the
   same second on different threads. Which of them waits on which: [?] - the record has only their order, and the
   order changes from run to run (run 19:05).
4. THREE STRANDS ARE READY AND IDLE: sound, video, upscaler. Each was set up in beats 3-4 and waits for someone
   to ask. Nobody does.
5. TIME is the one strand that is whole on the program's side and home-made on the weave's side (REFOCUS.md).

## Not known (said plainly)
- What the refusal 0x8924010d means and why Windows' runtime gives it inside the program's process but not to a
  small test program.
- Whether any of the never-arriving pushes is what the user interface's first step needs.
- Whether the late shaders, the player and the wall depend on each other or only happen together.

## ExCorvus on this page (2026-11-29)
"it's more layers of the sequence.  the archives just never where there. how is it supposed to say yes. the
displaymode check isn't really about the display, they are the colors-"

MEANING (written down at once):
- The three 'no's are not three faults of the runtime. They are EARLIER LAYERS OF THE SAME SEQUENCE that never
  happened with us. The sequence does not begin at the program's first instruction.
- THE PACKAGE: for Windows' runtime the archives were never there - nobody ever put a package in front of it. The
  weave answers the archives itself (the G: drive), beside Windows, so Windows' runtime has nothing to say yes about.
  The 'no' is the honest answer of a part that was never given its layer.
- THE DISPLAY MODE: the question is not about the screen, it is about the COLOURS (the colour mode the picture is
  made and shown in). This joins her earlier sentence that the program itself checks the colours, and the colour
  number the program hands with every picture, which the weave does not use.
