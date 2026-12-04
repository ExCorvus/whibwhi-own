# The one start-up sequence: the web, laid sideways

ExCorvus, 2026-11-29: "the entire process is one single startup sequence, it just doesn't happen with 1 double
click". And, on how the work had been going: "you were weaving a tower instead of a web."

**Why this page exists.** [FINDINGS.md](../FINDINGS.md) is a diary: one entry on top of the last. Whoever reads it
again rebuilds a tower, in which every finding looks like a new floor that has to be built. The same knowledge is
written here once more in the shape it has: strands that run side by side through one sequence and hold each
other.

**How to use it.** Read it before every task. Before building anything, find the strand and the beat it belongs
to, and read what is already there. Change the entry in the same commit that changes the thing.
[INDEX.md](INDEX.md) lists the same knowledge by topic. Where this page and a dated entry disagree, the newer entry
wins and this page is corrected.

**What this page is not.** It is not a map of the executable: what the program file does is read from the program
file itself (AGENTS.md rules 10 and 13). This page is where the program,
Windows and the weave meet. It was checked against the record by a second reader before it was written here.

**The marks.** Each line says who answers, and how:

| mark | meaning |
|---|---|
| WHOLE | answered the way the program expects; measured |
| OWN | answered by a rule the weave made up itself: a stated choice, not measured on the Windows console |
| NO | asked and refused, or not answered |
| IDLE | set up and ready; nobody has asked for it in any run |
| NEVER | something that should come from outside the program and does not come |

"Read once" after a sentence means: read in the executable by one reader, not yet repeatable by a script.

## Where the sequence stands (2026-12-04, start of 01:33)

Read from the run's first line forward (AGENTS.md rules A to C;
[readings/2026-12-04-the-start-in-the-programs-order.md](readings/2026-12-04-the-start-in-the-programs-order.md)).
The same as the Current state block of [FINDINGS.md](../FINDINGS.md); the beats below keep the older detail. The
table of the start of 16:48 (2026-12-03 evening) is in the history of this file.

| when | strand | the call | mark |
|---|---|---|---|
| before the device | R, S, P | the weave's attachments, Windows' runtime (the user and the questions about a server the weave's), GameInput, Microsoft's DirectStorage and the twelve archives, the window | WHOLE, or settled (the virtual memory: the driver's) |
| the device, before 4.7 s | G | D3D12XboxCreateDevice: a PC device. The program's 80-byte creation block (its values the title's own and fixed; which member each is only in Microsoft's NDA reference) counts as the driver's business (ExCorvus, 2026-12-04); tested: the PC device gives what its members can switch on (ray tracing 1.1, mesh and amplification shaders, geometry and tessellation, shader model 6.8). Highest feature level 12_1: conservative rasterization tier 2, 12_2 needs 3 | WHOLE as the driver's |
| **before 4.7 s** | **G** | **five fences asked as shared ones (flag 0x1), one for each queue object, its count of submitted batches: ordinary fences, the flag ignored by the graphics library (AMD's Vulkan driver cannot export its fences as Direct3D 12 fences). Read 2026-12-04: signalled, read and watched inside the program, never shared (no shared handle asked); tied to the watchdog: a fence reading all ones (the device lost) sends the program to the graphics part's way out. The first call of the start not answered in full, as far as the flag goes.** | **NO, the sharing only** |
| before 4.7 s | G | the lists' own memory; the queues' flags and card masks and the lists' numbers (slots 48, 73; the queues' flag 1 is, in the PC's numbering, "disable the GPU timeout", asked by two of the four lanes and dropped; on the port's path it has no form for a single queue, and Windows' GPU timeout for the whole machine stands at 60 seconds since 2026-12-04 03:14: the start of 03:18 ended as before; slot 73 read 2026-12-04: the list type applied, the other three numbers (2 or 6, 1, 0) not named by Windows' public list creation, the frame lists' interface (its identifier not public) served by the weave's list; the three numbers the driver's business, ExCorvus: "Yes, move on"); the step of a heap of type 4 (read and tested 2026-12-04: Windows' own Direct3D 12 answers 0 for it as well, and the program keeps only type 0's: answered); the screen surfaces' bits; the root signature bits; the command signature of type 105 | NO |
| 4.7 s | G | device slot 67: its first calculating shaders written by the door and on the card | WHOLE |
| 4.7 to 8.0 s | G | device slot 57 and eight list slots "not implemented"; two buffer views of slot 70 not made | NO |
| 6.4 to 8.0 s | A | the audio heap, the shape contexts, the sound chip, the stream channel, chad's connect | WHOLE (the heap's second number taken without its meaning known) |
| 8.0 s | G | device slot 67's first shaders the door does not write: "not yet", then the second road (slot 62) | NO |
| from between 22.3 and 40.7 s | G | device slot 86: the drawing pipeline with subobject type 24 in the vertex shader's place, refused by the graphics library, asked again and again | NO |
| about 35 s in earlier starts | G | the program makes FSR; its five calls go by a plain redirect to AMD's Direct3D FSR with the PC objects (the redirect writes nothing down, so the log has no line of it) | WHOLE as a redirect; FSR's per-frame work not yet seen asked |
| to about 144 s | U | black, the intro's painted picture, the loading screen, a second loading picture; the end not read | |

Which effect asks slot 67 is not named by the call (one job worker asks). Its first shaders build pyramids of
smaller pictures (reading); ExCorvus's reading: GI, whose pyramids the tracing and the denoiser read. FINDINGS
2026-12-03 "which of the program's effects asks device slot 67", "ExCorvus's reading: slot 67 at 12 s is GI".

## The strands

| | strand | whose it is |
|---|---|---|
| R | the system's runtime | Windows' own, inside the program's process, with the weave in front of single questions |
| S | storage and loading | the weave's storage library, the program's own streaming |
| G | graphics | the weave's graphics library on vkd3d-xbox, the PC's driver |
| T | time | the program's own pacer, run loop and watchdog; the weave's frame clock |
| A | sound | the weave's sound parts; Windows' sound output, which the program opens itself |
| P | the player | Windows' GameInput; the weave's user and saves |
| N | network | Windows answers, and the installation's own web library (since 2026-11-30 evening; the weave's refusals are no longer connected); what the program sends is stopped by Windows' firewall rule on the installation that is started directly; the question "what is my connection" is Windows' to answer |
| U | the user interface | the program's own |
| V | the video decoder | the installation's own library |
| O | what comes from outside | the system, the player's hands |

## The layers, inside out (2026-12-01 evening)

ExCorvus, 2026-12-01: "you are inside the code and that means what is the first layer to me, needs to come at least
[read: last] during implementation. we found a lot of new things since the last time, i think we should check if these are still
the right layers." What she sees first is the outermost layer; inside the code the order is the other way round, and
a layer can only be right when the layers inside it are. A step starts by naming its layer and checking the layers
inside it. Agreed with her the same evening ("yes, good recommendation"); the open points as of then:

1. **Memory (R, G).** The installation's ray-tracing library takes only addresses below 1 TiB (40 bits); the
   program's memory lies above. Every start ends there, at about 90 s. NO. The memory below 1 TiB was built and
   undone after the driver timeout (FINDINGS 2026-12-01, "DRIVER TIMEOUT at the port start of 15:17"). Put back
   the same night: the timeout came from the graphics library, which gave the graphics card a second memory of its own
   each time the driver refused the program's memory; it now asks the driver first and makes no second memory (FINDINGS,
   "the second memory"): seen in the start of 21:59, no exception of the
   ray-tracing library and no refusal. The lowest 4 GiB kept for the audio heap (FINDINGS, "the audio heap's room") and the
   library's upload memory cut out of the program's frame memory (FINDINGS, "the ray-tracing library's upload memory"):
   built, not yet seen.
2. **Storage: the data coming in (S).** Reads turned down by the weave's storage library while loading: BCPack BC5 and
   BC7 textures (ttdb_graphics.ttpf), zlib pieces into pages whose page-table entry is still empty (the props, maps,
   interiors and graphics texture databases), and the queue's method +0x30 ("not implemented"). NO. FINDINGS
   2026-12-01, "the turned-down reads by file". Since 2026-12-01 evening the queue holds until the program's go
   (+0x30 is Submit), Windows' I/O ring reads, and the page-table entries are looked up at the go (FINDINGS, "the
   storage queue holds until the program's go"): built; zlib pieces into pages still find empty entries at the go
   (FINDINGS, "the storage tally without a cap"). BCPack unpacked by bcpack-rs since 2026-12-01 evening: seen in the start of 21:15 (about 800 pieces,
   none failed). Since 2026-12-01 night the go returns without waiting for Windows, and a read whose page-table entry is
   still empty waits for the program's page mapper to name its page (FINDINGS, "the reads wait for the program's page"):
   built, not yet seen.
3. **Views: the shaders' windows onto the data (G).** In every start the weave turns away thousands of texture views
   while loading, most of them "layout number 0x100 (not one of AMD's block modes)": a texture in rows behind the
   page record; besides them textures only part of whose pages are shown, a layout 0x105 on a texture in ordinary
   memory, and textures of type 2. NO. The weave's "[file textures] so far" lines. The rows behind the page record take the rows road with their bytes found through the page record since 2026-12-01 evening (FINDINGS, "views of rows behind the page record take the rows road"): seen at 20:17, the refusal gone, 50,089 of 65,536 views answered. A block arrangement in ordinary memory takes the archive road with its bytes from that memory since 20:22 (FINDINGS, "AMD's arrangement in ordinary memory takes the archive road"): built, not yet seen.
4. **Heaps: where the views lie for the shaders (G).** Taken by number in the card's own words: a sample, a write, and
   constants (the scalar buffer load) are answered; other plain reads of buffers and pictures say "not yet". FINDINGS
   2026-12-01, "the resource heap taken by number", "constants read through descriptions from the resource heap".
5. **The shaders (G).** The calculating shaders through the door (setup words, thread numbers, user registers,
   samplers, the ray test). The drawing shaders through the door too since 2026-12-03 (device slot 86 hands the
   stages over unchanged; a pipeline the door cannot read yet is held, its draws counted as held; FINDINGS, "the
   switch"): in the port, not yet seen in a start. Until then they went through the weave's translator.
6. **The frame (G, T).** The present's planes, HDR, the screen's beat. WHOLE as far as known.
7. **Her eyes.** The loading screen with the intro video laid over it (ExCorvus, 2026-12-01: "i think the 'intro
   video' is really just a loading screen with an intro video laid over"); no picture yet.

## Layers of the sequence that lie before the program's first instruction

The sequence does not begin in the program file. On the Windows console the system does these things before, or
around, the program. Each is a layer of the same sequence.

- **The start itself (O).** On the Windows console the player starts the title from the system's shell, with the
  controller. With us it is a start from a script or by hand. FINDINGS 2026-11-29 evening "the real boot", "what
  the program asks about its own start" (it asks Windows almost nothing about how it was started).
- **The title's own operating system (O).** The installation's plain files name one, in a sealed file. Not opened
  (rule 3). What it would hand the program is attached to the weave piece by piece. Same entry.
- **The package (R, S).** Three neighbouring things:
  1. The program asks ITSELF whether it is a packaged program: a Windows switch (ForceUseLocalServices, 1 on this
     PC, set with ExCorvus's approval) and the runtime file beside it. With both it loads the runtime from beside
     itself. WHOLE. FINDINGS 2026-11-26 "install path and the Game Runtime", "the install folder and xgameruntime".
  2. Its archives come from drive G:, given by the weave from the installation for every file call, read only;
     the program's own package check passes. WHOLE. FINDINGS 2026-11-26 "runtime version, the package drive".
  3. The package interface of Windows' runtime: given inside the program's process since 2026-11-30, once the
     weave keeps the start's packaged word (see beat 1).
- **Who the title is (R).** The title's number, read from the installation's identity file and given by the weave.
  WHOLE. Without the weave in front, Windows answers 1 when the file is not beside the program.
  FINDINGS 2026-11-29 afternoon "the title's own number".
- **The places to keep things (S, P).** Temporary storage T: is a real partition: WHOLE. Its drive name is
  'Player'. Permanent local storage is a folder in the user's local application data, given by the weave the PC's
  way; the program makes its own three folders in it: WHOLE. The developers' drive D: is not there, which is the
  true answer on a sold machine. FINDINGS 2026-11-27 "the T: drive"; 2026-11-28 "the places the program names on
  its drives"; 2026-11-29 evening "permanent local storage".
- **The weave's own preparation.** Its libraries are connected and carry their own C++ runtime, so the program
  keeps the one the installation ships. Thread storage index 0 belongs to the program. The program's exported
  allocation routines are connected to the memory library. The fault report is attached. The shader store is
  loaded, so that this time is not on the program's clock: by the graphics library itself when it starts, in both
  ways of starting. Until 2026-11-30 only the boot tool loaded it, and the program file started by Windows itself
  wrote every shader again on its own clock. The program's per-thread start and end (its two thread-storage
  callbacks: per-thread objects built when a thread starts, their destructors run when it ends): for the program
  file started by Windows, Windows' loader calls them (public documentation; not measured in a port run). In the
  boot tool nothing handed them on from 2026-11-26 04:10 until 2026-11-30 08:10; since then the tool's own
  thread-storage callback hands Windows' calls on, for the program's first thread only its end. The user-interface
  wall stayed.
  FINDINGS 2026-11-26 "TLS slot 0"; 2026-11-28 "the shader store"; 2026-11-29 02:29, 02:56; 2026-11-30 "the shader
  store in both ways of starting", "the test tool hands each thread's start and end on to the program".
- **Two ways of starting.** The boot tool, which places the program file in its own process (tests and
  measuring). And the program file itself, started by Windows from an installation that holds the weave's
  libraries beside it; there the weave writes its answers into the program's import table at its own start-up
  moment. FINDINGS 2026-11-29 02:40 "the first start of the executable itself", 03:09 "the executable runs as the
  process's own program".

## The sequence, beat by beat

Times are from the game test of 2026-11-29 19:11 (boot tool, first way off) and are rough. The order is what
counts, and inside a beat it can change from run to run.

### Beat 1: the first tenth of a second

- **R** The runtime is started with the program's own start values except one bit: the program's flag word 0xa
  says, with its bit 0x8, "this process is a packaged app". The weave keeps that bit and wakes Windows' runtime as
  an ordinary PC program (0x2), which is what the process is for Windows: OWN, the weave's choice
  (`WHIWHI_START_AS_PACKAGED=1` hands the word on as given). Windows' runtime then hands out its base object, which
  most runtime calls touch first: Windows' own. The system interface (the sandbox name the program compares) is
  Windows' own too. FINDINGS 2026-11-27 "the runtime's start and base object", "every runtime interface";
  2026-11-30 "the start's packaged word".
- **R** The package interface (Windows' own name for it: package and install monitor) is asked for while the
  archives open (three times in each run of the game test of 2026-11-30). Until 2026-11-30 Windows' runtime refused
  to hand it out in this process (0x8924010d). Since the weave keeps the start's packaged word, Windows gives it
  every time: Windows' own. What it answers inside is not logged. Read once: its first questions are "am I a
  packaged program" and "which package", and on a refusal the program leaves out a part-by-part check of what is
  installed.
- **R, N** The network part (the program's name: XNetworking) is asked for before the device, and then again for
  every single question, thousands of times in a run. Until 2026-11-29 the weave said "no such thing" itself. Now
  it asks Windows' runtime, to put one object of its own in front of Windows' (the connection and the local port
  from Windows, questions about a server kept by the weave: OWN). Until 2026-11-30 Windows' runtime refused to
  hand its object out in this process (0x8924010d), as with the package interface. Since the weave keeps the
  start's packaged word, Windows gives it and answers "what is my connection": internet, ready. Windows' own. No
  question about a server was asked in the game test of 2026-11-30.
- **S, G** Memory start-up: the two large views and the fixed pools, through the weave's memory library; the
  page pool is opened as a heap on the PC device, nothing copied. The program's own stops in this part are not
  reached. FINDINGS 2026-11-26 entries on the memory start-up and device slot 74.
- **S** The storage factory and the archives on G:. WHOLE.
- **G** The window: made at that one call without a frame, over the whole main screen, and the process counts in
  screen pixels: OWN (the Windows console has no windows to choose from).
  FINDINGS 2026-11-28 "the program's window made at its source".
- **G** The device, the queues (the main one and four through a Windows-console method), the lists.
- **G** Heaps: the two that shaders see lie on one memory with the program: WHOLE. Heaps the shaders do not see
  are held twice, and the weave copies the graphics library's bytes back into the program's memory: OWN.
  FINDINGS 2026-11-28 "one memory for the heaps shaders see", "the shell listens to the heaps", "the shell speaks".
- **G** Fences: the program reads a fence's completed value at an address; the weave keeps that value current:
  OWN in how. FINDINGS 2026-11-26 (boots b75-b79).
- **G** The builder library's compute pipelines, made by vkd3d-xbox unchanged (its root signature flags are ones
  Windows' own Direct3D refuses): WHOLE. None has run: IDLE.
- **G** The program's stand-in textures and small tables; the layout question answered "rows": WHOLE.
  FINDINGS 2026-11-29 "a shader is a rule and what completes it".
- **T** The watchdog thread is alive from the first tenth; its crash callback is an empty function.
- **G, R, T - one step, done three times in a run.** The program's display function asks the runtime's
  display-mode interface, then the screen's list of modes, then sets the frame clock.
  - The display-mode interface: given by Windows' runtime since 2026-11-30, once the weave keeps the start's
    packaged word (four times in each run); until then refused in this process. Windows' own. The program passes
    (0, 0) there and does not look at the result. Read once: by its shape it is the public "try to switch on HDR
    mode". ExCorvus saw nothing different on her screen in either run.
  - The list of modes: from Windows' adapter and screen. The program asks in format 0; the weave asks Windows in
    format 28, the picture's own format: OWN. FINDINGS 2026-11-27 "the display's refresh rate is asked through the
    device", "the device's IDXGIDevice".
  - The frame clock: 33,333 microseconds, depth three. See "Across the whole sequence".

### Beat 2: "I am loading", first time (about 3 to 6 s)

- **T** A watch scope opens: the program is under its watchdog's long allowance.
- **S** The shader database: about 4,200 pieces in five batches, then submit, then "done?". The weave unpacks the
  pieces itself, into its own memory, and hands each over in one copy. Every request is finished inside the call
  that asks for it: OWN (the program's design expects the work to go on behind it).
  [console-libs/xcrdapi-dstorage.md](console-libs/xcrdapi-dstorage.md) section 9;
  FINDINGS 2026-11-29 "the loading minute is gone at its source".
- **G** The display surfaces (3840 x 2160, format 28), the swap chain on the window in the same format with no
  colour space set, the two one-channel row textures on the program's memory. Each display surface lies on its own
  block of the memory library since 2026-12-01 (ExCorvus: not "pushed into the different memoryheaps"), made there
  in rows by the fork, drawn into and written there; until then the PC surface lay in the PC device's memory and the
  block stood empty beside it. FINDINGS 2026-12-01 "the screen surface on its own block".
  FINDINGS 2026-11-28 "the video's layers lie in the program's memory, through the fork". Since 2026-11-30 evening
  the program's Map of a texture on the pool's own pages is answered with the address of its bytes there (until then
  refused; the video library then wrote at 0 in the port start of 16:50).

### Beat 3: "I am loading", second time (about 6 to 8 s)

- **G** The first wave of pipeline requests. The program asks its first way first (device slots 57 and 67:
  finished code): NO, unless the first-way switch is on. So it falls back to its second way (slots 86 and 62:
  containers). Slot 86 (graphics): the weave translates the containers; most are made, the rest refused, each
  with its reason. That held only in the boot tool: in every port start up to 2026-11-30 01:35 none was made,
  because the weave knew the program's root signatures (device slot 16) only when the boot tool placed the image.
  Since 2026-11-30 the graphics library notes the program's own image when the program asks for its device, in
  both ways; the port start of 2026-11-30 03:59 made 49,568 of them (8,192 refused, each with its reason).
  FINDINGS 2026-11-30 "the program's own root signatures in the port", "the port start of 03:59 with both fixes". Slot 62 (compute) is two kinds: the builder library's own PC shaders are made (53 pipelines,
  through the dxil-spirv fork); the program's own compute containers hold the Windows console chip's machine
  code. Since 2026-11-30 night (ExCorvus: "go ahead", "let's go and enter moria") each one goes to the PC device
  unchanged, and the fork's dxil-spirv reads the machine code through its door and writes the PC shader: WHOLE
  where the door reads every instruction of it; a shader the door cannot read yet is handed back unchanged as
  before (an object with nothing behind it, its dispatches held), and the door's log line names what stopped it:
  NO for those, by name. In ExCorvus's start of 2026-12-01 00:02 the door was asked for more than 2,048 and made
  none yet: where a shader states its hardware settings is not known (FINDINGS 2026-12-01 "the door's first
  start"). Since 00:20 the door makes those that need none of the settings and writes readings on the PC to find
  them (FINDINGS 2026-12-01 "the door reads no settings where a shader does not keep them"); in ExCorvus's start of
  00:24 sixteen reached the graphics card. Since 00:34 the door reads the shader's setup words (COMPUTE_PGM_RSRC2 and
  the thread counts, kept before the code): WHOLE for the group number, the wave count and place, the thread numbers
  and the group memory; the lane count where the code does not show it: not known yet (FINDINGS 2026-12-01 "the
  shader's setup words"). Since 2026-12-01 (after ExCorvus's start of 00:57) the door also reads image accesses with
  16-bit addresses and data, at which it stopped the one calculating job the frames held in that start (FINDINGS
  2026-12-01 "what the frames run"); that job runs since. Since 2026-12-01 02:30 a register counts as given at the
  shader's start only where no way through the code has written it before the read (ExCorvus: "it needs to 'filter'
  it by 'layers'"), which turned away 1,214 of the 1,240 lighting-like shaders before (FINDINGS 2026-12-01 "the door's
  layers"). With that, the program's start of 02:22 fell inside dxil-spirv's structurizer, at a loop with two ways in;
  since 02:46 each loop the program can enter at more than one place gets one front door in the door (FINDINGS
  2026-12-01 "the tetromino"). Until that night every one was handed back (since the game test of 14:49, by ExCorvus's
  afternoon decision, withdrawn by her the same evening: AGENTS.md rule 9, every shader goes through to the
  graphics card): all 2,689 asked in each run, and in the port start of 2026-11-30 15:03 every dispatch that ran
  one was held (8,192 in about five minutes). The program's setter copies two 16-byte blocks of the object into the
  command list (measure/compute_objects.py); the weave's handed-back object holds zeros there: OWN. The boot runs
  end before the program runs one; only a port start reaches it.
  FINDINGS 2026-11-29 "the first way, step by step", 2026-11-28 "plan (not a finding): the program's own shaders
  unchanged to vkd3d-xbox", 2026-11-30 "the program's own compute shaders are handed back unchanged", 2026-11-30
  night "the door for the program's calculating shaders".
- **G** The first clears: WHOLE. Samplers, through Windows' sampler heap: WHOLE. Constants (device slot 17): the
  program's own memory: WHOLE; the size rounded up: OWN.
- **G** The buffers the program names by their address in its own memory (the list's slots 41 to 48: root buffers of
  calculating and drawing shaders, the index buffer, the vertex buffers): since 2026-12-01 answered by Windows' library
  with the PC's address of the same bytes, the memory opened as it is (ExCorvus: "the solution is to translate these
  adresses"); until then not answered (FINDINGS 2026-12-01 "the press-A screen and the addresses").
- **G** The draws: held while no PC pipeline stands behind them (first way off). NO. The rectangle list is drawn
  through a geometry shader that adds the fourth corner. Every picture handed over is empty: one value in all
  pixels. FINDINGS 2026-11-28 "the pictures the program shows".
- **T** The first "yes, I am running" comes here, then many times a second. It stops while a wave of pipeline
  requests is answered and comes again right after. For some seconds after the window comes the program is below
  its frame clock. FINDINGS 2026-11-28 "the progress reports stop while the pipelines are asked".
- **R** The speech interface (named accessibility here before): given by Windows' runtime since 2026-11-30, once
  the weave keeps the start's packaged word (twice in each run); until then refused in this process. Windows' own.
  What it answers inside is not logged.
- **A** The sound chip, the stream channel and the fourth sound part are set up. What they answer at set-up is
  what the program was read to expect; that results come at once, the rate and the test answer of the fourth part
  are the weave's: OWN. Windows' spatial sound is opened by the program itself. Sound data is loaded; no voice,
  stream or page is started: IDLE. FINDINGS 2026-11-27 entries from "the program's audio setup" on.
  Since 2026-11-30 (game test 18:26 / 18:28) the stream channel's connect also gives the sound area: the
  library's, memory from Windows, the size the program's descriptor names, its address written into the slot the
  program only reads: WHOLE. In ExCorvus's port start of 16:50 a stream opened for the first time and fell at its
  first packet, because that area was missing; a stream with the area is not seen yet (the boot tool's runs end
  before one opens). FINDINGS 2026-11-30 "the port start of 16:50" and "the sound area".
- **V** The decoder is handed the program's own file and memory functions. Never asked to open in the boot tool's
  runs: IDLE. FINDINGS 2026-11-29 "the black frame is the program's own, and nobody has asked for the video".
  ExCorvus, 2026-12-01: "the intro video isn't a file. it is the shader". Since then the storage library writes down
  every read the program asks of the video archive in the port (FINDINGS 2026-12-01 "what the frames run").
- **G** FidelityFX (FSR 4, the last lens on the program's frames): since 2026-12-01 (ExCorvus: "do not adapt the
  inside FSR, weave in the driver FSR") the program's four calls go to the AMD driver's own library, which Windows
  has, with the PC objects in place of the Windows console's ones; from 2026-11-30 the installation's own loader
  answered, whose FSR 4 brings its shaders as finished code for the first road (not built). Whether the program makes
  an upscaler in the port: not seen yet. FINDINGS 2026-11-28 "the installation's FidelityFX library names the first
  compute way", 2026-12-01 "what the frames run".
- **S** Page mappings and streaming requests begin. The page record is kept exactly; the PC's graphics side does
  not follow it by itself, the weave reads it when a texture is asked for, for a buffer named in the view for
  the graphics side only, and for a texture in rows placed at an address it maps onto the pool. The program also reads the beginning of every archive with plain Windows reads.
- **N** Name look-up and the http library's start: Windows' own and the installation's own web library's since
  2026-11-30 evening (until then refused by the weave).
- **P, O** Windows reports the controller to the program by its call-back, two to four seconds in. It lies in
  nobody's list. Keyboards and mice are registered later. FINDINGS 2026-11-29 afternoon "the controller border".

### Beat 4: "I am loading", third time (about 8 to 10 s)

- **S** Streaming in full flow, on several queues.
- **G** Texture views (device slot 70): flat archive textures (copied to the PC's card by AMD's rule) and the
  program's own row textures (handed on as they lie): WHOLE. What the program writes into those bytes after the
  view: until 2026-12-01 it never reached the card (the copy was taken once, when the view was asked); since then the
  bytes are read again once a second and copied onto the card again when they changed, before the program's next
  lists on a drawing queue (the follow; FINDINGS 2026-12-01 "the follow"). Volumes, stacks and cubes from the
  archives: NO, by name, until 2026-12-01; since then by the same rule, slice by slice and a volume's depth layer by
  layer (FINDINGS 2026-12-01 "the archive's volumes, stacks and cubes").
  A view by address of a texture the program placed itself: names that very texture, with the program's own view
  description, nothing copied: WHOLE for a texture not drawn into as a target (a PC texture of its own is read in
  any plain format of its size, as the PC library makes it; a texture in rows on the program's memory only in its
  own format, as the fork makes it, since 2026-11-30 07:48; before, any plain format of its size was let through
  there too, which the fork's texture does not allow; no such view was seen). A texture drawn into as a target is viewed in a format of another family
  (format 42 viewed as 67): the PC texture allows only its own family, so that view is refused by name: NO (six in
  the measuring run of the game test of 2026-11-30 04:38, six in ExCorvus's start of 2026-12-01 03:45). Since
  2026-12-01 every texture the PC device makes for the program, except a depth texture, is made with every plain
  format of its size the PC device has, and the view is answered (FINDINGS 2026-12-01 "the program's picture of the
  game read as light"). A view of no texture: Windows' null view since then (before refused, "no address"). Whether anything was pushed into those textures is
  another strand: since 2026-11-30 night the program's own calculating shaders go to the card through the door
  where it reads them; the rest are still handed back and nothing runs when the program runs one (beat 3). FINDINGS 2026-11-29 "file textures
  answered on the PC's card"; 2026-11-30 "a texture the program places lies in its memory" and "a view by address
  names the texture the program placed there".
- **T** Frames run, reports flow.

### Beat 5: from loading to the running front end (about 10 to 13 s)

Several strands arrive here in the same second, on different threads.

- **P** The user and the saves. That a user is there at all, who it is (the local Windows user, an ordinary adult
  who may) and where the saves lie (T:, the box 'Player' is the drive) are the weave's answers by ExCorvus's
  decision: OWN. Windows itself would answer "no user" here.
  FINDINGS 2026-11-28 "the user is there", "saves"; 2026-11-29 evening.
- **P, O** The program looks at the controller once. With a button held at that look the controller is tied to
  the player; without, it is not. The fault below comes either way. FINDINGS 2026-11-29 evening "the player table".
- **G** The late kinds of shaders arrive and are refused: NO. With the first way on they are never asked.
- **G** (since 2026-12-02) Device slot 67, the program's finished code for compute pipelines, asked from its one way
  to a compute pipeline (fn 0x247fd30, from the effect loader fn 0x1adcc20) by one job worker, at about 12 s. The
  door writes each shader it reads in full; where it stops, slot 67 gets "not yet" and the program takes its second
  road, slot 62. Start of 2026-12-03 16:48: the first 32 on the card, the first stop at 12.1 s at opcode 143: NO.
  FINDINGS 2026-12-03 entries from "the door writes samplers the program builds in its code" to "ExCorvus's reading".
- **G** A depth texture with six faces that the program also marks "writable by compute" (its shadow target).
  A PC has no such texture: Direct3D 12 refuses the pair, and the graphics driver lists no depth format that
  compute can write. The weave makes it as a depth target and remembers the other mark; a writable view of it
  would be made of no resource, said and counted: OWN. Until 2026-11-29 evening this was NO and the program
  stopped at its own breakpoint (image+0x14a6390) - in the game test after the fault below, in a start of the
  program file by itself before it. Since then the program goes on past that point, and it USES the mark: it asks
  writable views of these textures in a 16-bit number format (several hundred in the last seconds of a run), and
  the writes through them are not done: that part is NO. The same 8 MiB slot of memory is described three ways
  (six faces, one large face, three layers). After it a new group of shaders is asked for and mostly refused.
  Since 2026-12-02 late each such texture has a numbers face beside it, a writable view is a view of that face,
  and the card copies between the two where the program switches the texture's use: OWN, built, not yet seen.
  FINDINGS 2026-11-29 03:09 and "the port's first stop". FINDINGS 2026-12-02 "the shadow pictures get their second face".
- **G** A depth texture in format 118 (16-bit depth with 8-bit stencil; 119 and 120 are its two parts read as
  numbers). The PC's card makes that format; the Direct3D layer had no name for the three numbers, so the texture
  was refused and the program stopped at its own breakpoint (image+0x131a2ad): the stop of the port's start of
  2026-11-29 21:25, which the game test's runs do not reach. Since 2026-11-29 night the vkd3d fork knows the three
  numbers and hands the texture to the card as it is asked: WHOLE as far as a hand-made probe shows, NOT yet seen
  with the program. FINDINGS 2026-11-29 "format 118 gets its name in the fork".
- **G** A small texture the program places and then opens for writing (256 x 1, four 32-bit floats a pixel). In
  the port start of 2026-11-30 01:35 the weave had made it a PC texture of its own, Map was refused, and the
  program's window thread fell right after at image+0x13360a3 (the link is not shown); the game test's runs do not
  reach it. Since 2026-11-30 a placed texture lies in the program's memory whatever its plain format, and the
  placement says why when one does not; in the port start of 03:59 this one lay in the program's memory (rows of
  4,096 bytes), Map was not refused and the window thread did not fall. In that start the driver refused three
  3840 x 2160 one-channel textures in rows (0x8007000e): NO, not read; since 2026-11-30 05:02 that refusal says what
  the memory is (Windows' answer and the memory library's region), and since 05:54 the driver's own answer for each
  memory type and the memory types as numbers. A 1920 x 1080 one-channel texture next to them was
  refused by a rule of the weave's own (rows a multiple of 256 bytes) before the driver was asked; since 2026-11-30
  05:30 the driver answers how it lays out the rows: NOT yet seen with the program. In ExCorvus's port start of 10:14
  nine such textures (three times one 3840 x 2160 and two 1920 x 1080) were refused the same way; they lie in a 24 GiB
  range the program reserved with no memory behind it, whose pages its page record maps onto the pool. Since the game
  test of 2026-11-30 13:24 a texture in rows at such an address is made on the pool's own pages through the fork when
  the record names its pages in a row, and refused by name when it does not: NOT yet seen with the program. The boot
  runs do not reach those textures. FINDINGS 2026-11-30 "a texture the program places lies in its memory", "the port
  start of 03:59 with both fixes", "three night runs", "how long a row may be is the driver's answer", "the fork
  writes the driver's own answer", "the port start of 10:14", "a texture in rows at an address the page record maps
  onto the pool".
- **G** Two small pieces of the program's memory (64 and 128 KiB, side by side): buffer views the program asks at
  device slot 70 (the call returns to image+0x4ecc821), of 118,064 and 44,048 bytes, at addresses in its view for
  the graphics side only, whose pages its page record names in the pool. In the measuring runs of 2026-11-30 05:55,
  06:18 and 07:04 the weave's span_heap opened that range itself, which is only reserved there; the driver refused
  it ("invalid external handle") and vkd3d gave the graphics side memory of its own, so the program's memory and the
  graphics side's were two (silent until 05:55). Since the game test of 07:20 the weave reads the page record for a
  buffer named in that view. In that test's measuring run (after the user-interface stop; the plain run falls before
  it gets there) both lay on the pool's own pages (14348, and for the larger one's second page 14349 by the weave's
  rule that places only pages in a row; and 14350), a PC buffer placed there, one memory, nothing copied: WHOLE while
  the record keeps those pages under them (a later change of the record is said and counted, not followed). A buffer whose pages the record names only in part, or not in a row,
  is refused by name: NO for those, none seen. Constant views (device slot 17) take the same road; no run has shown
  one there yet. FINDINGS 2026-11-30 "the fork writes the driver's own answer", "what Windows says about memory the
  driver refused", "who asks for the two small pieces", "buffers named in the view for the graphics side only lie
  on the pool's own pages".
- **U** The host movie of the user interface was made and stepped once. It is asked for its root once and answers
  "nothing". The first piece built under it falls: **the fault at image+0x161b994, where the game test's runs
  end.** Not every run has it: with the first way on, one run of 110 s had none. In the boot runs looked at on
  2026-11-30 it came a few seconds after the loading ended (the loading took from 3 s to 85 s). It stands where the
  program asks for its save container 'Player': every boot-tool run that came that far (88 since 2026-11-28, among
  them runs ExCorvus started by her own hand) fell there, none read the save. All five port starts asked the same
  question, read the save, asked for 'SettingsProfileSettings' and went on without this fault. So it belongs to the
  boot tool's way of starting, not to who starts; which difference brings it is not known.
  FINDINGS 2026-11-29 afternoon "the user-interface fault read to its root", 2026-11-30 "three night runs", "the
  user-interface wall stands only in the test tool's way of starting".
- **T** Frames and reports are still running normally when it falls. The run loop arms the program's own crash
  marker for part of each frame; the fault came while it was armed.
- **N, R** After a stop the program's own crash reporting runs: it asks one more runtime interface and tries to
  go online, which is refused.
- **S, G** The textures the program streams in 64 KiB tiles (port starts of 2026-11-30 from 19:19 on, at about
  18 s). For each, it asks the texture layout library for its tiles (method +0x50, in the shape of the public
  GetResourceTiling; layout number 0x10a, which it writes itself), and then hands the storage library requests whose
  destination is named by its own page-table entries. Until 2026-11-30 evening the layout library answered "not
  implemented" and wrote nothing, and the storage library refused those requests: all six port starts from 19:19 to
  19:40 stopped at the program's own check in its request builder (image+0x4ffd879: a packed piece asked for less
  than its whole). Since the build of that evening: the tiles, sizes and places are the Windows console's own
  arrangement from AMD's address library, and the requests are carried out into the physical pages the entries name.
  In the port starts of 20:15 the tiles were answered and the first such request carried out; right after it the
  program asked the same range and stopped at the same check. That range is 4 KiB from the start of a packed piece
  of 16 KiB, for a texture that is not streamed in tiles: its length is the graphics device's answer to "how much
  memory does this texture need" (device slot 25), asked with the arrangement left to the device (layout 0). The
  weave answered that with the size of plain rows (inferred from the program file and its crash dumps; the
  texture's own description words not read). In that start ExCorvus heard the A button's sound and the intro's
  music. Since the build of the same evening (ExCorvus: "let's do the textures, yes") the weave answers it with
  the arrangement the Windows console's device chooses - AMD's public chooser, without the 256-byte and variable
  blocks as AMD's open driver asks it - and that arrangement's size: OWN, the device's place taken by AMD's chooser.
  Her start of 22:30 with it did not stop: more than 2,048 frames until she closed it, no picture. In that start 27
  storage requests by page-table entry were not carried out (packing kind 7, which the storage library does not
  decode): REFUSED, the next knot of this strand. FINDINGS 2026-11-30 "the textures streamed in tiles", "ExCorvus
  hears the program", "where the length of the range at the stop comes from", "the size of a texture whose
  arrangement the device chooses", "the first start that does not stop";
  [console-libs/xg-xs.md](console-libs/xg-xs.md), corrections of 2026-11-30;
  [console-libs/xcrdapi-dstorage.md](console-libs/xcrdapi-dstorage.md) section 10.

## Across the whole sequence

- **T, the program's side.** The pacer sets the frame length and the depth. The run loop sleeps a frame and says
  "yes, I am running". The watchdog only listens for that: thirty seconds without it, or three hundred inside a
  watch scope. All three are the program's own and run normally up to the fault. The weave does nothing to them
  (rule 6). FINDINGS 2026-11-27 "the frame rhythm and the frame pacer"; 2026-11-28 "the watchdog's whole state",
  "the watchdog's and the frame pacer's last 10 s".
- **T, the weave's side.** Since 2026-12-01 (ExCorvus: "attach it to windows framerate") the frames begin at the
  screen's refreshes as Windows gives them: the weave waits for each refresh of the main screen (Windows' output of
  the screen the program's window covers) and counts them, and the program's interval is a whole number of them (two
  at 60 Hz). The refreshes are Windows': WHOLE; how they are counted into frames is the weave's: OWN. Until then the
  frame clock was the weave's own, on Windows' timer and not on the screen (OWN). The program's depth is stored and
  not used. Until 2026-11-30 the program got round its frame loop three times in each frame (90 pictures a second);
  since the game test of 13:39 / 13:40 each "now" it asks hands out a frame not handed out yet, its own wait holds it
  to one round in each frame, and it shows 30 pictures a second, as its pacer asks (FINDINGS 2026-11-30 "the frame
  clock hands each 'now' a new frame"). The picture is shown at the screen's next refresh (since 2026-12-01; before,
  at once); its frame token, its rectangle and its colour-space number (0 in the runs looked at) are not used, and
  the swap chain is given no colour space: OWN. The frame statistics: since 2026-12-01 a shown time for each present
  the swap chain reports as shown, read at every refresh; one kind never answered: NO. FINDINGS 2026-12-01 "the
  frames on the screen's beat".
- **The same rule in many places.** Storage requests, the system's tasks for user and saves (delivered when the
  program pumps its queue), sound results, the picture, work the weave does on a program thread: each is done the
  moment it is asked. The program was written for a system in which these take time and come back later. Whether
  that matters, and where, is not measured.
- **O, what comes from outside and what does not.** After the start, two things come on their own: Windows'
  controller report and the player's button presses. Three call-backs the program registered for never come:
  "held / woken" and "made small / made full" (registered with Windows' runtime), and "a user changed" (registered
  with the weave's own user object, which never calls back: OWN). NEVER.
- **R, the five interfaces Windows' runtime refused in this process, and why.** Package, display mode, speech,
  permanent local storage, and the network part. Found 2026-11-30 with a test program on the PC: the start's flag
  word decides. Woken with the program's 0xa, whose bit 0x8 says "this process is a packaged app", Windows'
  runtime refuses every one of them (0x8924010d); woken with 0x2, as an ordinary PC program, it gives four and
  refuses permanent local storage (0x80004005). The program's runs log the flag word 0xa. Since 2026-11-30 the
  weave keeps the bit (OWN, beat 1), and the four come from Windows in the program's process too. Permanent local
  storage stays answered by the weave. ExCorvus's reading of these refusals: earlier layers of the same sequence
  that were never laid in front of Windows, so it has nothing to say yes about. The start's word fits it: the
  program said "packaged", and no package was laid in front of Windows.
- **G, what has happened twice and is not explained.** The PC's graphics device was lost in the first frames of
  two runs (2026-11-28 20:44, 2026-11-29 00:52); the program stopped itself as it should, the process stayed
  stuck. Not reproduced on a clean PC. Written down first each time (rule 7).

## Ready and idle

Sound (data loaded, nothing started), the video decoder (never asked to open), the upscaler (the installation's own
loader since 2026-11-30 evening; until then the driver's own library; never called), the builder library's
pipelines (made, never run). (As of 2026-11-30. Since then: the program's sound and the intro's music were heard
(2026-11-30 20:15); the video decoder was asked for the video's pictures (2026-11-30 16:50) and a video is reported
playing in the starts of 2026-12-03; FSR is made at about 35 s through the redirect to AMD's Direct3D FSR, its
per-frame work not yet asked.)

## Not known

- Whether the late shaders, the refused depth texture, the player and the fault in beat 5 depend on each other
  or only happen together.
- Whether one of the things that never come is what the user interface's first step needs.
- (Answered 2026-11-30: the port starts of 01:06 and 01:35 kept the start's packaged word, and Windows' runtime gave
  the four parts there too.)
