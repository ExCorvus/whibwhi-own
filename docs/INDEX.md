# What is already known, by topic

Not all of the project fits into one agent's memory (AGENTS.md, "Look it up first"). This page lists each topic
with its state in a sentence or two and where it is written down. [FINDINGS.md](../FINDINGS.md) entries are named by
their date and the start of their heading. Keep this page current with every FINDINGS entry that changes a
topic's state. Where this page and a dated entry disagree, the newer entry wins, and this page is corrected.

**Read [SEQUENCE.md](SEQUENCE.md) first.** It holds the same knowledge in the shape it has: one start-up sequence
with its strands side by side, and for each thing who answers it and how. This page is the list by topic.
`exe-map/` is the wrong place (AGENTS.md rule 13).

## Where a run ends

- **The fault in the user interface** at image+0x161b994, while the program creates a `flash.display.Sprite`
  with an empty script value. It happens in every run since 2026-11-27, at about 57 to 106 s. It is a cause of its
  own after loading, not a follow-on of refused pipelines.
  FINDINGS 2026-11-27 "the fault at about 70 s"; 2026-11-28 "second run with the sampler heap" (the correction).
  It comes the same with and without the weave's measuring notes and with and without anything touching the
  window. FINDINGS 2026-11-28 "two runs", "a run without the window script".
  **Read to its root (2026-11-29):** the user interface's host movie (`generic_movie`) is asked once for its
  `_root` and answers "nothing", because its main timeline has no script object at that moment; the first piece
  built under that root reads through the empty answer. Why the timeline has none is not known.
  FINDINGS 2026-11-29 afternoon "the user-interface fault read to its root".
- **The second stop** at image+0x344196 is the program's own stop on a "no size" answer for a texture.
  FINDINGS 2026-11-27 "the second stop at image+0x344196". Another breakpoint, image+0x14a6390, follows the fault
  in some runs and not in others (not followed). FINDINGS 2026-11-28 "the program's window made at its source".
- **The same ending hides progress:** compare counts (frames, pipelines made), not where the run ends.
  [MAPPING-PITFALLS.md](MAPPING-PITFALLS.md); FINDINGS 2026-11-28 "a steady 30-frame rhythm".

## How runs are made

- **Two runs every time:** one with the weave only answering, one with its measuring notes on
  (`WHIWHI_MEASURE=1`). The notes run on the program's own threads and clock and slow it; the answers are the same
  in both. Nothing else runs beside the program. FINDINGS 2026-11-28 "two runs"; [BUILD-AND-RUN.md](BUILD-AND-RUN.md).
- **The whole run on one page:** after every run a page is made from its log (key moments, who spoke in each
  stretch, pictures a second, long silences) and read before anything else. FINDINGS 2026-11-29 afternoon.
- **Fix at the source, not with a way back:** a correction made after the fact (the window script, bytes copied
  back) is looked for and replaced by the right answer where the thing is made. FINDINGS 2026-11-28 "a run without
  the window script".
- **The port: the program file started by itself.** The installation's second copy with the weave's libraries
  beside its program file; that start is the test that counts (ExCorvus, 2026-11-29). A process started that way
  has no place for the weave's words, so the weave opens a log file of its own
  (`%LOCALAPPDATA%\whiwhi\port-logs\`) before anything else speaks; the program leaves its own crash note and
  dump on T:. FINDINGS 2026-11-29 "the port's first stop".
- **The shadow textures (depth target and writable by compute at once):** made as depth targets, the program goes
  on and asks writable views of them in a 16-bit number format; those writes are not done yet. One 8 MiB slot is
  described three ways. FINDINGS 2026-11-29 "the port's first stop"; [SEQUENCE.md](SEQUENCE.md) beat 5. What they
  are, read from the program file: one memory per slot used three ways; "depth target" is honest; "writable" is
  the program's own compute copy from one block of a light into its other block. FINDINGS 2026-11-29 "the port
  runs twelve seconds".
- **The lens (the texture proof as a decoder):** in a measuring run with `WHIWHI_TEXTURE_PROOF` set, every
  texture the weave answers is also shown as a picture in the proof's window, with its numbers in a file: archive
  textures after rearranging, textures the program made itself, textures it writes in its own memory, and the
  bytes at the address of a texture the card holds. Whether a tile shows what it should is a question for eyes.
  docs/BUILD-AND-RUN.md "The texture proof"; FINDINGS 2026-11-29 "the port runs twelve seconds".
- **Format 118 (16-bit depth with 8-bit stencil, a number only the Windows console has):** the port's stop of
  2026-11-29 21:25 (the program's breakpoint image+0x131a2ad after the refusal). The PC's card makes that format;
  the Direct3D layer had no name for it. Answered in the vkd3d fork since 2026-11-29 night (118, 119, 120 known,
  made as the card's own 16-bit depth with stencil); not yet seen with the program. FINDINGS 2026-11-29 "the port
  runs twelve seconds" and "format 118 gets its name in the fork".
- **The program's own compute shaders (device slot 62, console containers):** not made; only the builder library's
  PC compute shaders are. The agreed plan of 2026-11-28 was never built. docs/SEQUENCE.md beat 3.
- **A run that is watched is started by the player's own hand:** only then does Windows let its window come to the
  front. That was never a line of code. FINDINGS 2026-11-29 "format 118 gets its name in the fork", last part.

## What is on screen

- **Every picture the program shows is empty:** one value in all pixels, read back from the graphics library's
  memory in the measuring run. One draw per picture, no compute work asked for. FINDINGS 2026-11-28 "the pictures
  the program shows", "nothing is written into the video's layers".
- **The intro video:** the program writes each frame itself into two one-channel layer textures that it places in
  its own memory. They lie there now (see Heaps), but the program writes nothing into them. What makes it write a
  frame is open. FINDINGS 2026-11-28 "the video's layers ..." (three entries).
- **The program does not ask for Windows' screenshot feature** (it is in Windows' runtime, but not among the
  interfaces the program asks for). FINDINGS 2026-11-28 "which runtime interfaces the program asks for, by name".

## The program's own clocks

- **Watchdog:** the program's own thread. Its state is read over the whole run (scopes, crash marker, the
  progress stamp, the last 10 s before a fault). It runs normally up to the fault. A second check path (field
  0x71b62f0) is never written. `measure/watchdog.py`; FINDINGS 2026-11-28 "the watchdog's
  whole state", "the watchdog's and the frame pacer's last 10 s".
- **Frame pacer and frame clock:** the program's own pacer sets 33,333 us. The weave keeps only the console frame
  clock (device slots 78-81) on Windows' timer. 30 frames a second, each frame empty while draws are held.
  FINDINGS 2026-11-27 "the frame rhythm and the frame pacer"; 2026-11-28 "a steady 30-frame rhythm". Display
  time is answered for only some frames (FINDINGS 2026-11-28 "last 10 s").

## Shaders and pipelines: the ways the program hands them over

Not all shaders come the same way. Do not treat them all the same.
- **Slot 57** (graphics base pipelines, asked first): bare code pieces plus descriptions, no container. Answered
  'not implemented' unless WHIWHI_FIRST_WAY=1 (then kept in memory, every draw with one held: no PC pipeline
  behind it yet). FINDINGS 2026-11-28 "what device slots 57, 61 and 67 are handed", "the code handed to device
  slots 57 and 67 is not the code inside the containers", "slot 57 makes base pipelines".
- **What the slot 57 pieces are** (read 2026-11-29, FINDINGS "the first way"): pair 0 the fixed state as the
  chip's register values (read with AMD's public register definitions: blend, depth, masks, attribute mapping,
  target count and colour format codes), pair 1 the input layout in public form, pairs 2/3 the pixel program and
  its note, 4/5 the vertex program and its note, 6/7 a third program (not read). A note's 0x41 records are laid
  out like the second table of a container's module. The vertex program fetches its own input through s0.
  With the first way accepted the program draws its frames with two pipelines and hardly asks slots 86 / 62.
- **PC pipelines from the stored pieces, and their draws** (behind WHIWHI_FIRST_WAY=1; FINDINGS 2026-11-29 "the
  first way, step by step"): what the weave reads of a stored pipeline and what it refuses with a reason; the
  cull setting is in the fixed state (+0xa0, "correction: where the cull setting is"); a sampler a shader's code
  writes itself is read from the code and put on the pipeline's own PC root signature; slot 55 variants; list
  slot 48 (vertex buffers); what the graphics card does with the two frame draws (pipeline statistics).
- **Constants (device slot 17):** the program names its own memory and a size of 128 bytes; the weave answers
  with the PC's address of the same bytes and the next multiple of 256. Before that the place stayed empty and a
  draw reached no pixel. The same size rule put into the vkd3d fork hung a run ("a run hung before its first
  frame"). FINDINGS 2026-11-29 "the first way, step by step".
- **The video decoder's border:** the program hands the decoder its own file and memory functions at set-up; the
  open call has not been made in any run. Counted in measuring runs (`weave/decoder_border.cpp`): the decoder never
  calls the file functions and opens nothing itself. The video has its own thread, which opens a video only on a
  queued command. FINDINGS 2026-11-29 "the black frame is the program's own, and nobody has asked for the video".
- **What the two frame draws are:** draw 1 fills with the colour the program's own constants give (0,0,0,0), draw 2
  lays one of the program's own full-screen targets onto the picture. Same entry.
- **Plain Windows reads:** besides the storage library the program reads the start of every archive with plain
  Windows reads (counted in measuring runs). Same entry.
- **Pace with real draws:** with the two draws done the program presents less often than its frame clock asks and
  hardly waits; cause not measured. Same entry.
- **Where the 57/67 pieces lie:** the code is in one region of the program's own memory, and the pieces around it
  are in another. The program names the place; it hands over no container. FINDINGS 2026-11-28 "where the pieces
  handed to slots 57 and 67 lie". The parcels of 62 and 86 lie elsewhere: on the stack of the thread that asks. For
  compute, the parcel is made in a scratch area on that stack before the first way is asked, and it is handed
  over only when the first way gives nothing ("correction: the compute parcel"). The builder library's lie in its own file. FINDINGS 2026-11-28
  "where the parcels lie", "the parcels are put together on the stack".
- **Slot 55:** a pipeline derived from a base that slot 57 made: the base plus records of a kind word and a
  public D3D12 structure (1 raster state, 2 blend state). Reached only when slot 57 is answered (first way).
  Not yet read again from the executable.
- **Slot 86** (graphics, the fallback when no base pipeline exists): a stream with one container per stage. The
  weave translates these into its own PC form today. FINDINGS 2026-11-28 "the sampler heap reached".
- **Slot 67** (compute, asked first): bare pieces, no container. Never answered. The installation's FidelityFX
  library names it in its own text: DeserializeComputePipelineStateX, a pipeline from code already compiled for the
  GPU. FINDINGS 2026-11-28 "the installation's FidelityFX library names the first compute way".
- **FidelityFX:** the installation holds FSR 4 (the AI upscaler) alone. The denoiser is the program's own.
  Requests come from job workers, so the pass that asks is not on the stack (same entry).
- **Slot 62** (compute, the fallback): a container. The installation's builder library's 52 shaders are PC DXIL
  and are made by vkd3d unchanged (53 pipelines). None of them has run yet. The program's own (2,041) are answered "not implemented"; vkd3d refuses
  them unchanged with "invalid shader bytecode" (step 0, 2026-11-28 19:04/19:07).
  FINDINGS 2026-11-26 "the builder's shaders call the console's own shader functions"; 2026-11-28 "the ray test
  is in the program's own compute shaders".
- **Who hands them over:** the program's passes load through one effect loader (fn 0x1adcc20 -> fn 0x247b6c0).
  Graphics programs go at load time to 57, compute programs to 67 then 62. Slot 86 comes at draw time when no base
  pipeline exists. The builder library calls 62 itself. FINDINGS 2026-11-28 "how the program's passes hand over
  their shaders".
- **Order on each thread:** 57 then 86, 67 then 62. FINDINGS 2026-11-28 "the order of the program's pipeline
  requests".
- **Plan:** the program's own shaders go unchanged to vkd3d-xbox, and dxil-spirv-xbox gets a door for them (not
  built). FINDINGS 2026-11-28 "plan (not a finding)".

## Ray tracing

- **XboxBvhBuilder.dll:** the installation's own library. Its compute shaders are PC DXIL carrying the console
  compiler's own functions (copysign and others), handed over as they should be. Its root signature has flags
  0x3000000, which Windows refuses and vkd3d takes. The weave builds no library of that name (its early
  placeholder was removed 2026-11-29). Source: the weave's comments in `weave/d3d12_xs.cpp`
  (D3D12SerializeVersionedRootSignature); FINDINGS 2026-11-26 "the builder's shaders", 2026-11-27 "the builder's
  52 shaders".
- **Ray tests:** none in the graphics pipelines. They are in the program's own compute shaders (14 at first
  count, then 55 once more of them could be read). FINDINGS 2026-11-27 "the refused pipelines hold no ray test";
  2026-11-28 "the ray test is in the program's own compute shaders", "the code reader knows the extension word".
- **The program's lighting passes:** set up in one function (fn 0xcba630; FINDINGS 2026-11-28 "the program's own
  compute shaders handed unchanged to vkd3d"), one pass after another by name: bvh_skinning, indirect_light_probes, indirect_diffuse_lighting,
  sr_tracing/sr_denoising and others.

## Shader translation (the weave's own translator)

- It writes DXBC and models a wave as one lane, so it cannot express cross-lane steps or ray tests.
  [SHADER-TRANSLATOR.md](SHADER-TRANSLATOR.md); FINDINGS 2026-11-28 "the code reader knows the extension word".
- **Samplers:** taken by number, through Windows' sampler heap; device slot 61 answered. FINDINGS 2026-11-28
  "samplers taken by number", "the second part of the sampler", "device slot 61 answered".
- **Shader store and vkd3d cache:** on the PC only. AGENTS.md rule 5; FINDINGS 2026-11-28 "the shader store",
  "vkd3d's pipeline cache". The graphics library loads its store itself when it starts, in both ways of starting:
  FINDINGS 2026-11-30 "the shader store in both ways of starting".
- **The rectangle list** (topology 0x11): drawn through a geometry shader that adds the fourth corner.
  FINDINGS 2026-11-28 "the console's rectangle list answered".
- **Windows' own D3D12 as a check:** FINDINGS 2026-11-28 "Windows' own Direct3D 12 accepts", "which root
  signatures Windows refuses". vkd3d stays the path.

## Heaps

- Look at how heaps act, not at what is in them (ExCorvus, 2026-11-28).
- **One memory for the heaps that shaders see:** vkd3d-xbox takes the program's memory. Heaps the shaders do not
  see are held twice, and the shell copies the library's bytes back into the program's memory.
  FINDINGS 2026-11-28 "every heap the shaders see is held twice", "one memory per heap, first run", "one memory
  for the heaps shaders see", "the shell listens to the heaps", "the shell speaks".
- **A texture the program lays out in rows lies in the program's memory:** Direct3D 12 has no way for it (memory
  opened from an address holds buffers only), so vkd3d-xbox offers its own call, a linear image on the program's
  memory with no copy. Used for the video's layers. How long a row may be is the driver's answer, asked by the fork.
  FINDINGS 2026-11-28 "the video's layers in the program's memory: the public way is refused", "the video's layers
  lie in the program's memory, through the fork"; 2026-11-30 "how long a row may be is the driver's answer".
- **Where a texture's bytes are, and how they are arranged:** the address the program names for a texture lies in
  the view only the graphics side sees; the bytes are in the page pool, at the pages the program's own page record
  (queue slot 31) names. They lie in the arrangement the program's layout number names: 0x105 is mode 5 of AMD's
  public address library, levels included (proven by the picture). FINDINGS 2026-11-29 "the first textures: found
  by the page record, whole by AMD's rule".
- **File textures are answered (device slot 70):** two-dimensional, one slice, layout number 0x105: bytes by the
  page record, rows by AMD's rule, a PC texture filled over the weave's own queue, the view written where the
  program named. Other kinds are refused by name and counted. `WHIWHI_FILE_TEXTURES=0` switches it off for
  comparing. FINDINGS 2026-11-29 "file textures answered on the PC's card".
- **What the "kinds" of textures really are:** a description names a shape, not a use. The thirteen kinds the
  program makes itself are one-pixel stand-ins in every shape, small tables and two canvases; all views are asked
  from one place in the image; their layout number is 0 because XGSuggestSwizzleMode is not answered. Same entry,
  second half.
- **The layout question is answered "rows" (XGSuggestSwizzleMode -> 0x100):** the program asks it when a record's
  layout byte says "let the library choose"; the weave's layout library lays rows, so it says so.
  [console-libs/xg-xs.md](console-libs/xg-xs.md) "Corrections of 2026-11-29"; FINDINGS 2026-11-29 "a shader is a
  rule and what completes it".
- **Views of textures the program made itself are answered as they lie:** the dividing line is who laid the bytes.
  An address the page record shows is an archive texture (AMD's rule); an address in ordinary memory was laid by
  the program through the weave's layout library, in rows, and is handed on without rearranging. Same entry.
- **A shader is a rule and what completes it when it is loaded** (stand-ins, baked curves, volumes other shaders
  fill, found by number at run time); the late wave of refused pipelines before the user-interface fault, looked
  up again and held. Same entry.
- **The GPU on this PC** writes its own instruction words; the driver takes memory someone else chose as a heap.
  FINDINGS 2026-11-28 "the GPU on this PC answers", "the driver takes memory someone else chose".

## Windows answers

- **The runtime and its interfaces** go to Windows' own runtime. FINDINGS 2026-11-27 "every runtime interface the
  program asks for". At the start the weave keeps the program's word "this process is a packaged app" (bit 0x8 of
  its flag word) and wakes Windows' runtime as an ordinary PC program; since then Windows gives the package,
  display mode, speech and network parts in the program's process too. FINDINGS 2026-11-30 "the start's packaged
  word".
- **The network part** (XNetworking): the weave asks Windows' runtime for it and puts one object of its own in
  front (connection and local port from Windows; questions about a server kept by the weave, ended as "could not
  connect"). Windows' runtime refused to hand it out in the program's process (0x8924010d) while the start's
  packaged word was handed on; since 2026-11-30 it gives it. FINDINGS 2026-11-29 night "the network part",
  2026-11-30.
- **The user** is the weave's own answer: the one signed in to Windows on this PC, locally, the same on every
  question. Nothing of it goes to Windows' Xbox side (on the account that runs the weave, Windows would answer with
  that account's Xbox user). What Windows itself answers without an Xbox user was measured on a second local
  account. FINDINGS 2026-11-28 "the user", "the user answered by Windows itself", "the user is there".
- **Saves** are the weave's own too (Windows' save service needs an Xbox user and the cloud): kept on the T:
  drive. The program opens a save provider and asks for its container 'Player'. FINDINGS 2026-11-28 "saves".
- **FidelityFX** goes to the installation's own loader since 2026-11-30 evening (FINDINGS 2026-11-30 "the rules
  rewritten; the weave attached instead of refusing"). Until then Windows' own AMD library (amd_fidelityfx_dx12.dll
  from the driver): FINDINGS 2026-11-28 "the FidelityFX import answered by Windows' own AMD library". The program
  does not call it before the fault (FINDINGS 2026-11-28 "the program does not call FidelityFX before the fault").
- **GameInput** goes to Windows' current GameInput (4.0). FINDINGS 2026-11-27 "the import GameInput.dll".
  Windows' in-box library hands on to the installed 4.0 by itself; Windows reports the controller to the program
  2.4 s after start and no input method is left unanswered (a listener, measuring runs).
  FINDINGS 2026-11-29 afternoon "the controller border".
- **The title's own number** is read from the installation's identity file and given by the weave (the save
  folder is named after it). FINDINGS 2026-11-29 afternoon "the title's own number".
- **Permanent local storage** (the place a title asks the system for; not the temporary drive T:) is answered by
  the weave the PC's way: a folder in the user's local application data, named after the title's number. The
  program makes its own folders in it. FINDINGS 2026-11-29 evening "permanent local storage".
- **The save box that is the drive**: the save container whose name is the save drive's own name is the drive
  itself. FINDINGS 2026-11-29 evening "the drive called Player".
- **How the program finds its player's controller** (its own table, bound at the first look with a button held;
  it never asks the system) and **what it asks about its own start** (almost nothing).
  FINDINGS 2026-11-29 evening "the player table" and "what the program asks about its own start".
- **The real boot** on the Windows console is not in the program file: the installation's plain files name the
  title's own operating system (a sealed file, never opened: rule 3). FINDINGS 2026-11-29 evening "the real boot".
- **IDXGIDevice** is answered from Windows' adapter and monitor. FINDINGS 2026-11-27 "the device's IDXGIDevice".
- **Window and screens:** the program handles no window messages and makes its one window itself. That request is
  handed to Windows in the console's shape at that one call: no frame, over the whole main screen. No script
  changes the window any more; the process manifest makes it aware of screen scaling. FINDINGS 2026-11-28 "the
  program's window made at its source"; earlier: "the window in front", "the screens plugged anew", "the shell's
  process tells Windows".

## Sound, storage, files

- **Sound:** the AcpHal chip answers, the stream channel answers, and the program passes the sound start. The
  stream channel gives the sound area the program copies its packets into and reads the decoded samples from
  (FINDINGS 2026-11-30 "the sound area").
  FINDINGS 2026-11-27 entries from "the program's audio setup" to "the silent answer".
- **The loading minute is the weave's own decoder:** of about 55 s between start and the window, reading the
  archive takes a tenth of a second and decoding its pieces (weave/inflate.cpp) all the rest; the program's own
  time between two requests is nothing. Not vkd3d, not the disk. FINDINGS 2026-11-29 afternoon "where the loading
  minute goes".
- **Why it was slow, and gone at its source:** the program asks its loading memory write-combined; a decoder that
  reads back what it wrote is about thirty times slower there. The weave now decodes into its own memory and
  hands the bytes over in one copy: the same 4,199 pieces take about 2 s, the window comes after about 3 s and
  the first pictures after about 11 s. FINDINGS 2026-11-29 "the loading minute is gone".
- **How the program asks for storage (requests, Submit, waiting):** docs/console-libs/xcrdapi-dstorage.md
  section 9 (corrections of 2026-11-29).
- **Which user-interface movies exist and what each depends on:** a user-interface movie is an entry of the
  program's own streaming module for them (store at image+0xab42f70); its one declared dependency is a texture
  set. At the fault five are placed, among them the host movie (number 49) and the input icons (number 47), each
  depending on its own texture set. FINDINGS 2026-11-29 "the loading minute is gone" (second half).
- **Files:** every archive and the texture database open fine. FINDINGS 2026-11-27 "which files the program asks
  Windows for", and the entry "the fault at about 70 s" (file trace).
- **The T: drive:** FINDINGS 2026-11-27 "the T: drive". The places the program names on its drives (its cache,
  telemetry file, crash log and dumps on T:; developer folders on D: that a sold console does not have):
  FINDINGS 2026-11-28 "the places the program names on its drives".

## The executable as a whole

- The exe contains four builds, a runtime loader, crash reporting, an AS3 machine for the user interface and
  three bytecode machines. A survey from 2026-11-28 is kept on the PC (not in the repository). The libraries are
  in [console-libs/](console-libs/).
- **The version gate:** device slot 49 is switched off by the program's own byte, not by the Windows version.
  FINDINGS 2026-11-28 "the watchdog's whole state, and the version gate's byte".

## Sources and rules

- No leaked development kits. AGENTS.md rule 12; FINDINGS 2026-11-28 "sources".
- Pitfalls of mapping a program: [MAPPING-PITFALLS.md](MAPPING-PITFALLS.md). The idea behind the project:
  [CODEWEB-THEORY.md](CODEWEB-THEORY.md).
