# The one start-up sequence: the web, laid sideways

ExCorvus, 2026-11-29: "the entire process is one single startup sequence, it just doesn't happen with 1 double
click". And, on how the work had been going: "you were weaving a tower instead of a web."

**Why this page exists.** [FINDINGS.md](../FINDINGS.md) is a diary: one entry on top of the last. Whoever reads it
again rebuilds a tower, in which every finding looks like a new floor that has to be built. The same knowledge is
written here once more in the shape it really has: strands that run side by side through one sequence, and hold
each other.

**How to use it.** Read it before every task. Before building anything, find the strand and the beat it belongs
to, and read what is already there. Change the entry in the same commit that changes the thing.
[INDEX.md](INDEX.md) lists the same knowledge by topic, with the names of the FINDINGS entries. Where this page and
a dated entry disagree, the newer entry wins and this page is corrected.

**The marks.** Each line says who answers, and how:

| mark | meaning |
|---|---|
| WHOLE | answered the way the program expects; measured |
| OWN | answered by a rule the weave made up itself (a stated choice, not measured on the Windows console) |
| NO | asked and refused, or not answered |
| IDLE | set up and ready; nobody has asked for it in any run |
| NEVER | something that should come from outside the program and does not come |

## The strands

| | strand | whose it is |
|---|---|---|
| R | the system's runtime | Windows' own, inside the program's process, with the weave in front of single questions |
| S | storage and loading | the weave's storage library, the program's own streaming |
| G | graphics | the weave's graphics library on vkd3d-xbox, the PC's driver |
| T | time | the program's own pacer, run loop and watchdog; the weave's frame clock |
| A | sound | the weave's sound chip answers; Windows' sound output, which the program opens itself |
| P | the player | Windows' GameInput; the weave's user and saves |
| N | network | refused by the weave (rule 3) |
| U | the user interface | the program's own |
| V | the video decoder | the installation's own library |
| O | pushes from outside | the system, the player's hands |

## Layers of the sequence that lie before the program's first instruction

The sequence does not begin in the program file. On the Windows console the system does these things before, or
around, the program. Each is a layer of the same sequence.

- **The start itself (O).** On the Windows console the player starts the title from the system's shell, with the
  controller. With us it is one start from a script or by hand, and after it nothing else is pushed. NEVER, beyond
  that one start. FINDINGS 2026-11-29 evening "the real boot", "what the program asks about its own start".
- **The title's own operating system (O).** The installation names one, in a sealed file. Not opened (rule 3).
  What it would hand the program is attached to the weave, piece by piece. Same entry.
- **The package (R, S).** The program's archives. The weave gives them as drive G: from the installation, for every
  file call: WHOLE. Windows' runtime was never given a package, so to "am I a package?" it says: NO (see beat 1).
  FINDINGS 2026-11-26 "runtime version, the package drive".
- **Who the title is (R).** The title's number, read from the installation's identity file, given by the weave:
  WHOLE. FINDINGS 2026-11-29 afternoon "the title's own number".
- **The places to keep things (S, P).** Temporary storage T: is a real partition: WHOLE. Permanent local storage is
  a folder in the user's local application data, given by the weave; the program makes its own folders in it:
  WHOLE. FINDINGS 2026-11-27 "the T: drive"; 2026-11-29 evening "permanent local storage".
- **The colour mode (R, G).** Asked by the program in beats 2 and 3: NO (see there).
- **The weave's own preparation.** Libraries connected; its answers in place of single Windows functions put in;
  the shader store loaded, so that this time is not on the program's clock. Two ways of starting exist: the boot
  tool (tests and measuring) and the program file itself from an installation that holds the weave's libraries.
  FINDINGS 2026-11-28 "the shader store"; 2026-11-29 "the exe started by Windows itself".

## The sequence, beat by beat

Times are from the game test of 2026-11-29 19:11 and are rough. The order is what counts.

### Beat 1: the first tenth of a second

- **R** The runtime starts and hands out its base object, which most runtime calls touch first. Windows' own:
  WHOLE. FINDINGS 2026-11-27 "the runtime's start and base object".
- **G, S** Memory start-up: the two large views and the fixed pools, through the weave's memory library. WHOLE as
  far as measured; the program's own stops there are not reached. [exe-map/MAP.md](exe-map/MAP.md) section 1.
- **S** The storage factory and the archives on G:. WHOLE.
- **R** "Am I a package?" and "which package?": asked four times while the archives open. NO, each time. The
  program then skips checking its own parts one by one and takes its plain-files road.
- **G** The window, made at that one call without a frame over the whole main screen: OWN (the Windows console has
  no windows to choose from). The device, queues, lists. The two heaps shaders see, on one memory with the
  program: WHOLE. FINDINGS 2026-11-28 "the program's window made at its source", "one memory for the heaps".
- **G** The builder library's compute pipelines, made by vkd3d-xbox unchanged: WHOLE. None has run yet: IDLE.
- **G** The program's stand-in textures and small tables; the layout question answered "rows": WHOLE.
  FINDINGS 2026-11-29 "a shader is a rule and what completes it".
- **T** The watchdog thread is alive from the first tenth.

### Beat 2: "I am loading", first time (about 3 to 6 s)

- **S** The shader database: about 4,200 pieces in five batches, then submit, then "done?". Every request is
  finished inside the call that asks for it: OWN (the program's design expects the work to go on behind it).
  [console-libs/xcrdapi-dstorage.md](console-libs/xcrdapi-dstorage.md) section 9.
- **R** The display-mode question ("switch on the wide colour mode; is it on?"): NO. It comes right before the
  program places its full-screen surfaces. The program only compares the answer with "on".
- **G** The surfaces, the swap chain on the window, the two one-channel row textures on the program's memory:
  WHOLE. FINDINGS 2026-11-28 "the video's layers lie in the program's memory, through the fork".

### Beat 3: "I am loading", second time (about 6 to 8 s)

- **G** The first wave of pipeline requests. The program asks its first way first (device slots 57 and 67:
  finished code): NO, unless the first-way switch is on. So it falls back to its second way (slots 86 and 62:
  containers), which the weave translates: about 49,500 made; the rest refused, each with its reason.
  FINDINGS 2026-11-29 "the first way, step by step".
- **G** Constants (device slot 17), samplers (slot 61), the first clears and pictures: WHOLE, with one stated
  choice in the constants' size.
- **T** The first "yes, I am running" comes here, then many times a second. The frame clock is set: 30 a second,
  depth three. The clock is the weave's: OWN (see "Across the whole sequence").
- **R** The accessibility question: NO. The display-mode question a second time: NO.
- **A** The sound chip and the stream channel are set up: WHOLE. After that nothing is played: IDLE.
- **V** The decoder is handed the program's own file and memory functions: WHOLE. Never asked to open: IDLE.
- **S** Page mappings and streaming requests begin. The page record is kept exactly; the PC's graphics side does
  not follow it by itself, the weave reads it when a texture is asked for.
- **N** Name look-up and the http library's start: refused by the weave.
- **P** Windows has reported the controller to the program. It lies in nobody's list.

### Beat 4: "I am loading", third time (about 8 to 10 s)

- **S** Streaming in full flow, on several queues.
- **G** Texture views (device slot 70): flat archive textures and the program's own are answered: WHOLE. Volumes
  and stacks from the archives: NO, by name. FINDINGS 2026-11-29 "file textures answered on the PC's card".
- **T** Frames run, reports flow.

### Beat 5: from loading to the running front end (about 10 to 13 s)

Several strands arrive here in the same second, on different threads. Their order changes from run to run.

- **P** The user is added silently and is the local Windows user; the save provider; the name; the rights; the
  save box 'Player'. The weave's own answers, the same on every question: OWN in what the player may do.
  FINDINGS 2026-11-28 "the user is there"; 2026-11-29 evening.
- **P** The program looks at the controller once. With a button held at that look, the controller is tied to the
  player; without, it is not. WHOLE (Windows' GameInput; the program's own table).
- **G** The late kinds of shaders arrive and are refused: NO.
- **U** The host movie of the user interface was made and stepped once. It is asked for its root once and answers
  "nothing". The first piece built under it falls: **the fault at image+0x161b994, where every run ends.**
  FINDINGS 2026-11-29 afternoon "the user-interface fault read to its root".
- **T** Frames and reports are still running normally when it falls.

## Across the whole sequence

- **T, the program's side.** The pacer sets the frame length and the depth. The run loop sleeps a frame and says
  "yes, I am running". The watchdog only listens for that. All three are the program's own and run normally up to
  the fault. The weave does nothing to them (rule 6). [exe-map/MAP.md](exe-map/MAP.md) section 4;
  FINDINGS 2026-11-27 "the frame rhythm and the frame pacer"; 2026-11-28 "the watchdog's and the frame pacer's
  last 10 s".
- **T, the weave's side.** The frame clock is the weave's own, on Windows' timer, not on the screen: OWN. The
  program's depth is stored and not used; the program gets round its frame loop three times in each frame. The
  picture is handed over at once; its frame token, rectangle and colour number are not used: OWN. The frame
  statistics: a shown time only for some frames, and that time is not a time on the screen; one kind never
  answered: NO. "Still missing: the frame statistics" (FINDINGS 2026-11-27) still holds.
- **The same rule in many places.** Storage requests, the system's tasks for user and saves, the picture, work the
  weave does on a program thread: each is done the moment it is asked. The program was written for a system in
  which these take time and come back later. Whether that matters, and where, is not measured.
- **O, what never comes.** Three call-backs the program registered for: "held / woken", "made small / made full",
  "a user changed". NEVER. Two fields its watchdog reads have no writer in the program file.
- **R, the three questions refused early.** Package (beat 1), colour mode (beats 2 and 3), accessibility (beat 3).
  Everything after them runs on the road the program takes on a "no". The "yes" road has not been seen. Why
  Windows' runtime refuses them inside the program's process and not for a small test program is not known.
  FINDINGS 2026-11-27 "every runtime interface the program asks for"; 2026-11-28 "which runtime interfaces the
  program asks for, by name".

## Ready and idle

Sound (no voice, no stream), the video decoder (never asked to open), the upscaler (imported, never called), the
builder library's pipelines (made, never run).

## Not known

- Whether the late shaders, the player and the fault in beat 5 depend on each other or only happen together.
- Whether one of the things that never come is what the user interface's first step needs.
- What the "yes" road after the three early questions looks like.
