# The first way, answered: keep the finished code unchanged (FLOW FIRST - for ExCorvus's check, nothing built)

2026-11-29 ~04:15. ExCorvus's words:
- "maybe we don't need to do anything with them, but literally just hand them on unchanged from the install files
  right into the gamecode"
- "if it is a shader something that our driver refuses, we need to make the weave accept it, but also not make it
  have a different shape when it gets handed back. but you are correct about how i meant it. write it down and
  let's check it"

## What the program does (all measured / read in the exe; sources in FINDINGS 2026-11-28 and GRAPHICS-CALLS.md)
P1. It loads its shaders from the installation's files. The finished code lies in a region of its own memory.
P2. Graphics, at load time, from a job (fn 0x24772f0 -> fn 0x24774c0): device slot 57, once per list entry:
    "root signature + up to three code pieces, each with a small piece beside it + two small pieces first ->
    a pipeline object (the public pipeline identifier)". On success it puts the result into its own table.
P3. Graphics, at draw time (fn 0x2479760 -> fn 0x2479f40): looks in that table.
    - found, same second key: takes it as it is (only AddRef).
    - found, other second key: device slot 55 "a variant of this stored pipeline" (stored pipeline, count, list of
      0x14c-byte records, identifier, out).
    - nothing found: builds a whole stream (fn 0x86f090) and asks device slot 86. <- today's road for everything
P4. Compute (fn 0x247fd30): writes the parcel into its scratch area, asks device slot 67 with the finished code
    first, and device slot 62 with the parcel only when 67 gave nothing.
P5. Use: the command list sets a pipeline, then draws or dispatches.

## What the weave does today
- Slots 57, 67, 55: not answered ("not implemented"). So the table of P2 stays empty, slot 55 is never asked, and
  every pipeline comes the second way: whole containers at slots 86 / 62, tens of thousands in a wave, each
  translated at that moment on the program's own threads (slot 86), or refused (the program's compute at slot 62).

## The flow with the first way answered
W1. Slot 57 and slot 67: the weave ACCEPTS. It makes its pipeline object - the same kind of object, of the same
    shape, the program gets from slot 86 today - and inside it KEEPS, unchanged: the root signature (held), every
    code piece and every small piece beside it, byte for byte (a copy in memory, because whether the program keeps
    its pieces alive after the call is not measured; nothing on disk). Nothing is translated. The driver is not
    asked. Answer: success, with the object.
W2. Slot 55: the weave ACCEPTS. The variant object keeps the base it was made from and the records, unchanged.
    Same shape.
W3. Use (P5): the border to the driver. The first time a kept pipeline is set and used, the weave has to give the
    driver that pipeline in the driver's language (measured 2026-11-28: the card's driver writes its own code
    words; it cannot run the kept code as it is). Only the ones used, only when used.
    NOT BUILT, and not fully measured: the small pieces beside the code and the 0x14c-byte records are not read;
    the weave's reader reads containers with their tables, not bare pieces; its walk stops on a word it does not
    know in part of the pieces. Until this exists: a draw or dispatch with a kept pipeline is HELD and LOGGED
    (which pipeline, which pieces, how often) - never hidden, never answered as drawn.
W4. ExCorvus's condition: whether or not the driver would take a shader, the weave accepts it, and what is handed back
    to the program has the same shape in both cases. A refusal by the driver stays at the border and in the log.

## What is honest to say about it
- Rule 4 (no success for work not done): what slot 57 / 67 ask for, on the Windows console, is keeping the code
  (the installation's FidelityFX library calls slot 67 "Deserialize..."). Keeping it is done. The work at the
  border (W3) is not done until built, and is shown as held draws. This needs ExCorvus's word.
- A loss on the way: today the second way gives about 48,000 pipelines the driver has really made (through the
  translator). When the first way is accepted the program stops asking the second way for those, so until W3
  exists those pipelines exist only as kept code. The pictures are black in both cases (measured: every picture
  one value), but 'draws recorded' may turn into 'draws held'.
- Not known: what the program does next when its first way works (how many variants, which pipelines are really
  used, whether the wave goes away, whether the fault in the user interface moves). The run shows it.

## Proposed order
1. W1 + W2 + the held-and-logged use, behind one switch, for ONE single measuring run (the plain way stays as it
   is). Read: is slot 55 asked, how many kept, how many used, what stops the run.
2. With that picture: ExCorvus decides whether it becomes the answer, and W3 gets its own flow (which pieces to read
   first: only those the program was seen using).

## RESULT of the trial: single measuring run 2026-11-29 03:52 (run-20261129-035243, WHIWHI_FIRST_WAY=1, boot-tool way)
- Built in weave/d3d12_xs.cpp `namespace first_way` (before w_list_set_pipeline): on(), Kept, keep() (equal pieces
  once), accept() for slots 57/67, slot55(), is_kept/note_set/note_held/forget; Wrap::kept_pipeline; pipeline_ready
  holds draws with a kept pipeline; device vt[55/57/67] set only when the switch is on. 27/27. UNCOMMITTED (needs a
  game test with the switch off before commit).
- Kept: slot 57 21,302; slot 67 2,689; slot 55 (variants) 41,545; none refused; the program let go of none. About
  315 MB handed over, 224 MB with equal pieces counted once.
- The program took its own road: slot 55 IS asked now (never before in any run): 41,545 variants in a burst around
  60 s (6,257 -> 22,498 -> 41,545 within about a second). The second way nearly vanished: slot 86 asked 11 times
  (all the built-in vertex containers inside the image, refused as before: "s9 holds an address..."), the program's
  own compute at slot 62: 0 (only the builder library's 53). Order on a thread: 57 then 57 10,209 ...
- Use: every draw was held (as designed): 4,459 draws, ALL with only TWO different kept pipelines - one variant
  (2 records, 664 bytes) and one base of slot 57 (1,856 bytes of pieces). No dispatch at all.
- Rhythm: frames from about 62 s to 106.5 s (about 45 s; 90 presents / 180 submissions a second for most of it) -
  before, the frames lasted about 14 s. Watchdog reports go on; loading scope closed at 50.8 s, short scopes
  around 60 s.
- End: the SAME two stops, later: the user-interface fault image+0x161b994 (flash.display.Sprite) between 105.5
  and 106.5 s, then in the same second the breakpoint image+0x14a6390 right after the refused shadow depth cube
  map (768 x 768 x 6, format 53, depth + unordered access). Between them ~2,650 lines of the graphics library
  (a burst of small textures "in rows" in the program's memory, e.g. 64 x 150 format 29, 64 x 128 format 28,
  64 x 320 format 41). So both stops again come together.
- ExCorvus on seeing it: "it's almost as if the first frame is being drawn completely by shaders". Measured side: each
  picture is ONE rectangle draw (FINDINGS 2026-11-28), and here all of them use two pipelines.

## THE LOOK at the two pipelines the program draws with (single measuring run 04:00, run-20261129-040046, switch on)
Raw: Temp\opencode\first_way_look_full.txt (152 lines; the small pieces and records as words - local only).
- Pipeline 1 = a slot 55 variant (2 records of 0x14c bytes) of a slot 57 base; pipeline 2 = a slot 57 base itself.
- Both bases: pair 0 = small piece 388 bytes, pair 1 = small piece 188 bytes (pipeline-wide descriptions);
  pair 2 = code (reads s8-s9, v0-v1, interpolations, 1 export to target 0 -> the PIXEL program),
  pair 3 = small piece after it (112 / 144 bytes); pair 4 = code (reads s0-s2, v0, buffer loads through [s0],
  exports to targets 0x1000.. + 0x100000000.. -> the VERTEX program: position + parameters),
  pair 5 = small piece after it (48 / 176 bytes); pairs 6-11 empty.
- The weave's walk reads every one of the four programs whole to its end (25 / 18 / 38 / 60 instructions, no
  branches); the instruction reader accepts all four; after the end ~50-58 words, 5 of them not filler (not read).
- Pipeline 1: pixel = 8 interpolations (attribute 0 only), one constant buffer through [s8+0x0], no image;
  vertex = 2 buffer reads through [s0+0x0], 2 exports. Pipeline 2: pixel = 12 interpolations (attributes 0-1), ONE
  image through [s8+0x20] with a sampler, vertex = 3 buffer reads through [s0], constant buffers through [s8+0x0]
  and [s8+0x40], 3 exports.
- The PC writer stops on all four at the same place: 'reads s9 / s0 before any write, and nothing is known to
  provide it' = it was given no tables: in a container the module's two tables say what the entry registers
  hold; here that knowledge is in the small pieces (pairs 3 and 5 per stage; 0 and 1 for the whole pipeline) -
  NOT READ YET. That is the whole gap for these two.
- Same run: usual end (UI fault, then the shadow cube map breakpoint). [attached]: for the first time
  C:\ProgramData\obs-studio-hook\graphics-hook64.dll is in the process (the bare run script no longer switches OBS
  capture off), and the installation's own MSVCP140 / VCRUNTIME140(_1) are in the process. Window not in front
  (terminal in front). ExCorvus during the run: "the driver saw it as a game" (what she saw: asked).

## THE NOTES READ AND COMPARED (2026-11-29 ~04:20, read-only, from first_way_look_full.txt; ExCorvus: "read tghe notes. compare them.")
Compared with: weave/shader_program.hpp (the module's two tables in a container), the container's signature /
PSV0 / HASH parts, the public D3D12 structures, AMD's public register definitions.

### The description itself (slot 57)
{ root signature object, then (pointer, length) pairs }: pair 0 388 bytes, pair 1 188 bytes, pair 2 pixel code,
pair 3 its note, pair 4 vertex code, pair 5 its note.

### Pairs 3 and 5 = the note beside each program  -> SAME KNOWLEDGE as the container's tables, smaller form
- 4 header words: { 2, the note's size minus 12, a word (0x46 + 0x10 x something, not read), a word whose third
  byte = the number of 0x41 records }.
- then records of 8 words, first word a tag:
  * 0x41 = one resource the program reaches: { tag, w0, w1, w2, w3, w4, 0xffffffff, 0 } where w0..w4 are laid
    out EXACTLY like an entry of the module's SECOND table: w0 low byte the class (0 read-only, 1 sampler,
    2 constant buffer), second byte how it arrives (3 = in a descriptor table, 4 = static sampler); w1 the offset
    in words inside the table; w2 the shader register; w4 low byte the descriptor's size in words (4 buffer, 8
    texture), second byte the scalar register (8), third byte the root parameter (0) or the static sampler's
    number (2). CHECK against what the program really does (the weave's own shape reading of the code):
      pixel 1: constant buffer, offset 0, s8        <-> the code reads a constant buffer through [s8+0x0]   ok
      pixel 2: texture, offset 8 words, s8          <-> the code reads an image through [s8+0x20]            ok
               sampler, static, number 2            <-> the code's sampler comes from no table ('other')     ok
      vertex 2: read-only buffer, offset 0, s8      <-> the code reads through [s8+0x0]                      ok
                constant buffer, offset 0x10 words  <-> the code reads through [s8+0x40]                     ok
      vertex 1: no 0x41 record                      <-> the code reaches nothing through s8                  ok
    w3 (not established in the module table either): 0x40 on the read-only buffer, 4 on the texture, 0 else.
  * 0x42 = one declared resource (not for the static sampler): { tag, 0, word, register, 1, 0, 0xffffffff, 0 },
    word = 1 | class << 8 | kind << 16 with kind 2 on the texture, 12 on the read-only buffer, 13 on constant
    buffers = the PUBLIC DXIL resource-kind numbers (Texture2D, StructuredBuffer, CBuffer) -> the role the
    container's PSV0 part has.
  * 0x43 = 16 bytes and three zero words: a hash (the container has a 16-byte HASH part; whether it is the same
    value: NOT measured - would link a finished program to its container).
- NOT in the note: the module's FIRST table (how each root parameter reaches the program). For these two
  pipelines everything comes through root parameter 0 as one table in s8, and the pixel programs read s9 = the
  register right after it = the interpolation value (the writer's existing rule). A pipeline with root
  constants or direct buffers would need more than the note says (not seen yet; root signature object is there).

### Vertex programs: A REAL DIFFERENCE to the container's programs
- A container's vertex program finds its inputs ready in vector registers (shader_pc.cpp start_vertex_inputs).
  The finished vertex program FETCHES them itself: it reads s0-s2 and v0 and loads through [s0+0x0] (2 or 3
  loads = the vertex buffers). The writer has no notion of that today. (So finished code is not the container's
  program plus nothing: it has the input layout built in. Fits 'none same' of FINDINGS 2026-11-28 03:47.)
- Pair 1 = the INPUT LAYOUT in the public form, packed: 3 elements, names POSITION / COLOR / TEXCOORD, formats
  6 / 28 / 16 (public DXGI numbers: three floats, four bytes, two floats), offsets 0 / 12 / 16. Same in both.

### Pair 0 = the pipeline's fixed state, in the GPU's own register values (NOT the public D3D12 structures)
- 388 bytes; the two pipelines differ in a handful of words. Eight equal words in a row twice (one per render
  target): 0xe5040504 vs 0xe5010501 - read with AMD's PUBLIC register definition of the blend control register
  these say: blending on, colour = source x SRC_ALPHA + dest x (1 - SRC_ALPHA) for pipeline 1, source x ONE +
  dest x (1 - SRC_ALPHA) for pipeline 2 (ordinary and premultiplied transparency). INFERENCE from that one
  register; the rest of pair 0 (depth, raster, formats, sample counts...) NOT read. AMD's public register
  headers are in the same public repository as the address library (E:\third_party\amd-pal, sparse - only
  addrlib fetched).
- In a container request (slot 86) the same state comes as public D3D12 structures in the stream.

### Slot 55 records (the variant) = PUBLIC D3D12 structures
- record = { kind word, 0x148 bytes }: kind 1 = D3D12_RASTERIZER_DESC (solid, cull back, front counter-clockwise,
  depth clip on - 11 fields exactly), rest of the record unused memory; kind 2 = D3D12_BLEND_DESC (two flags +
  8 render-target blend descriptions of 10 fields = 0x148 bytes exactly; here: blending off, write all).
  -> a variant = the stored pipeline with its raster / blend state replaced, said in the public form.

### What follows (for the flow; nothing built)
- Pixel programs of these two: the writer has everything once the note's 0x41 records are given to it as
  tables (same fields) - plus the signatures (which interpolated attribute is which output of the vertex
  program: in a container ISG1/OSG1 say it; here not found in the notes - the programs' own exports and
  interpolation numbers are all there is. OPEN.)
- Vertex programs: new work - the built-in vertex fetch through s0 must be understood (read which loads fill
  which registers, against pair 1's input layout) before the writer can treat them like a container's.
- Fixed state: pipeline 1 gets raster + blend in public form from its variant records; the rest (and all of
  pipeline 2's) sits in pair 0 in register form - to read with AMD's public register definitions.

## THE FLOW for carrying the two shaders across (2026-11-29 ~04:30; FLOW FIRST - for ExCorvus to check; NOTHING BUILT)
Rules it stands on: answer at the source, when the program asks (NO WAY BACK); the same correct answer in another
language (ANSWERS); what comes back to the program keeps its shape (her words 04:00: "make the weave accept it,
but also not make it have a different shape when it gets handed back"); only what the program asks for.

### The program's own road (measured), with the places the weave sits marked [W]
P1  Load time, on a job thread, inside the loading scope: the program asks device slot 57 with a root signature
    and six pieces (fixed state in the chip's register values, input layout, pixel code + note, vertex code +
    note).                                                                                            [W1]
P2  The program puts the object it got back into its own table. (Its business; the weave does nothing.)
P3  Draw time: the program takes a stored object as it is, or asks device slot 55 for a variant: the stored
    object + raster / blend settings in public Windows form.                                          [W2]
P4  The program sets the pipeline on a command list (with root signature, the table for parameter 0, vertex
    buffers, the rectangle topology) and draws.                                                       [W3][W4]
P5  The lists are submitted, the picture presented (answered today).

### What the weave does at each place
W1 (slot 57) - make the PC pipeline at the moment the program asks, on the thread that asks:
    a. the two notes -> the tables the writer already takes (same fields; compared 04:20);
    b. the pixel code -> reader -> writer -> a PC pixel shader (the same reader and writer as the other road);
    c. the vertex code -> the same, with ONE new piece of knowledge: the program fetches its own input through
       s0; the writer has to know those loads ARE the input elements of the layout (see decision 2);
    d. the input layout -> handed on as it is (already public form);
    e. the fixed state -> read with AMD's public register definitions into the public Windows descriptions
       (blend, depth, raster, target formats);
    f. PC pipeline made through vkd3d with the PC root signature the weave already makes for the program's root
       signature; the object handed back is the weave's own, as today - same shape for the program.
    If any of a-e cannot be read for a pipeline: it is kept as in the trial, said in the log once with the
    reason, and every draw with it is held and counted. Never shown as drawn.
W2 (slot 55) - the stored pipeline's PC shaders + the settings the record names (already public form) -> a second
    PC pipeline. Kept-only base -> kept-only variant.
W3 (set pipeline) - the PC pipeline goes onto the PC list.
W4 (draw) - goes out. The rectangle topology is answered as today (rectangle = two triangles, the geometry
    shader made from the vertex shader the writer wrote).

### Decisions that are ExCorvus's
1. WHEN the PC pipeline is made. (A, recommended) at P1, when the program asks - that is where the program
   expects the work, it is load time inside the loading scope, and the driver's work lands where the Windows
   console's lands. Cost: the program asks about twenty thousand at load; the other road made more than twice
   that in the same phase, so it fits - but only once the writer can make them; until then most stay kept.
   (B) keep at P1, make at the first draw - less work, but the work then falls into a frame, a moment the
   Windows console never has it.
2. THE VERTEX FETCH. (a, recommended) read the fetch at the start of the vertex code and hand the PC the input
   layout, so the PC's own input stage fetches - the same result in the PC's language. Needs measuring first:
   which load fills which register, checked against the layout note; what s1, s2 and v0 are is NOT known and
   must be read from how the code uses them, not assumed. (b) leave the fetch in the shader and give it the
   vertex buffers as readable buffers - keeps the code's shape but needs the program's vertex buffer table
   rebuilt on the PC (a new mechanism, more places to go wrong).

### Honest open points (not measured)
- Which value the vertex program passes on is which input of the pixel program: no list in the notes. Candidate:
  the chip's own mapping registers inside the fixed-state note (public definitions) - to read in step 1.
- The first shader draws plain colour from a constant buffer; the second samples ONE picture. Which picture is
  not measured. If it is one the weave already gives (a texture in rows, a render target) it will show; if it
  is an archive texture, it needs the texture answer at slot 70 first (flow in texture_flow.md).
  So the first real frame may be a plain colour.
- Only graphics, and only pipelines of exactly these shapes at first. Compute (slot 67) and everything the
  writer cannot yet make stays kept and held.
- The shader store: finished code is a different caller of the writer -> its own store file (AGENTS rule 5).
- The switch stays; with it off the weave is exactly as committed. Whether the first way becomes THE way is
  her decision after the proof.

### Order of work (each step said before it starts; single measuring runs only)
Step 1 - measure, no answer changed: (i) fetch AMD's public register definitions (same public repository as the
   address library) and read the whole fixed-state note of the two pipelines into words; (ii) in a measuring
   run, write for the two vertex programs each load's facts (which buffer place, which format, which register)
   beside the layout note; (iii) compare the notes' fingerprint with the containers' own HASH part.
   Result to a file, told to her.
Step 2 - W1 for these shapes behind the switch; one run: how many made, how many kept, each reason; Windows
   check on the same pipelines.
Step 3 - W2, W3, W4; one run; the picture read-back that exists says whether the pictures are still all zero.
Then: game test with the switch off, commit, FINDINGS.

## STEP 1 started (2026-11-29 ~04:45; ExCorvus: "your recommendations are granted. i am aware that the first frame might only be a coolor of an offwhite or so, but that is fine. let's start with step one then")
DECIDED by her: (1) the PC pipeline is made WHEN THE PROGRAM ASKS (slot 57, load time); (2) the vertex fetch is
handed to the PC's own input stage (way a).
- (i) AMD's public register definitions fetched: E:\third_party\amd-pal sparse path src/core/hw/gfxip/gfx9/chip
  (MIT, same repository and commit as the address library). Reader: Temp\opencode\fixed_state\regs.py
  (`python regs.py <REGISTER> <hex value> ...` decodes by the public shift/mask tables).
  Decoding with NO bits left over, and agreeing with each other: CB_BLEND0..7_CONTROL (blend on, separate alpha;
  pipeline 1 SRC_ALPHA / ONE_MINUS_SRC_ALPHA, pipeline 2 ONE / ONE_MINUS_SRC_ALPHA), SX_MRT0..7_BLEND_OPT (same
  factors, said a second time), CB_COLOR_CONTROL 0x00cc0010 (normal mode, copy), CB_TARGET_MASK 0xf (target 0,
  all four channels), DB_STENCILREFMASK x2 (mask 0xff), PA_SC_MODE_CNTL_1 0x060201bc.
  NOT identified by value alone (a search over all registers fits too many): the other words, among them the
  ones that differ between the two pipelines (+0x38, +0x4c, +0x5c, +0x84, +0x174). Guessing registers by the
  look of a value is the trap - so: a census.
- Built (measuring only, weave/d3d12_xs.cpp, 27/27, uncommitted): `first_way::census` (every slot 57 call: per
  word of the fixed-state piece which values it takes; input layouts; what the notes hold; which registers the
  programs start from; said at 2,048 and 16,384 calls, lines '[first way census]'); `look_at_steps` (for the
  first 4 drawn pipelines: each memory step, export, interpolation attribute, and where each starting register
  is first read); `fingerprints` (notes' 16 bytes -> %LOCALAPPDATA%\whiwhi\fingerprints\notes.txt; containers'
  HASH part in any measuring run -> containers.txt, for comparing after the next switch-off game test).
- Single measuring run with the switch on started ~04:47.

## STEP 1 RESULT (single measuring run 04:24, run-20261129-042437, switch on; the run ended at the usual two stops)
(Correction of the note above: the run started 04:24, not '~04:47' - my sense of time was ahead.)
Files: Temp\opencode\fixed_state\census_0424.txt (all), census_0424_last.txt (after 16,384 pipelines),
decode_388_396.txt (every value of each word decoded by AMD's public tables), regs.py / check.py / show.py /
sizes.py, blocks.pkl; Temp\opencode\first_way_look_0424.txt (the look with the memory steps).

### The notes beside the programs - hold for ALL of them (about 32,000 notes read)
- every note: header { 2, size minus 12, word, word }, then only records with tags 0x41, 0x42, 0x43, always in
  the order 0x41..., 0x42..., one 0x43. Never another tag, never words left over.
- 0x41 = the container's second-table entry: every (class, how it arrives) pair seen is one the container tables
  have: read-only resource / writable resource / constant buffer in a descriptor table (through s8, s9, s10);
  a buffer whose address arrives directly (two words, through s10 or s11); constants arriving directly (through
  s9, s12, s13); a static sampler with its number (0..21). Each record names its scalar register AND its root
  parameter number -> the first table (which parameter sits in which register) can be put together from them.
- 0x42 = one declared resource, class and kind in the PUBLIC DXIL numbering (kinds seen 1, 2, 4, 7, 10, 11, 12,
  13, 14; classes 0-3); its other words vary (not read: probably the range).
- my reading 'third byte of header word 3 = number of 0x41 records' holds in 4 of 5 notes, not in all: NOT that.
- pairs 2/3 = the PIXEL program and its note (exports colours / depth, interpolates); pairs 4/5 = the VERTEX
  program and its note (exports position + parameters); pairs 6/7 = a third program in about a quarter of the
  pipelines (exports position too, has branches, starts from other registers - NOT read; such pipelines stay
  kept). A few hundred pipelines have code where a note is expected in pairs 0/1/3/5 (other layouts; stay kept).

### The vertex fetch (the two drawn pipelines; 8,848 of the vertex programs start from the same registers)
- s0 (a 64-bit pair with s1) = the address of a table; the program loads 4 words from its start = the description
  of vertex buffer 0. Element number = v0 (the vertex number) + s2.
- pipeline 1: 3 components at byte 0 into v1.., 4 components at byte 12 (typed, format field 56) into v4..
  pipeline 2: the same two and 2 components at byte 16 into v8..
  = EXACTLY the layout note (pair 1): POSITION three floats at 0, COLOR four bytes at 12, TEXCOORD two floats at
  16. So each load IS one input element; way (a) can be built on: load at byte X of buffer slot k <-> the layout
  element with that slot and offset.
- pair 1 starts with a word that differs in nearly every pipeline (a hash), then the layout in public form.
- pixel side: s8 = the table of root parameter 0 (as the note says), s9 is only moved on (the interpolation
  value, the writer's existing rule).

### The fixed-state piece (pair 0) = a fixed block of the chip's register values + one word per attribute + 3 words
- 380 bytes + 4 bytes for each interpolated attribute (rounded up to a pair of words) - the last 3 words after
  them. All fixed places are the same in every size up to 420 bytes. (Pipelines with the third program have a
  larger block, 464..520 bytes, fixed places shifted - NOT read.)
- decoded with AMD's public tables, every value seen leaving no bit over, and checked by counts against each
  other (place: register):
  +0x58 SPI_PS_INPUT_ENA, +0x5c SPI_PS_IN_CONTROL (number of attributes: 1 and 2 for our two = what their pixel
  code interpolates), +0x68 DB_SHADER_CONTROL (depth export / discard, matches the programs that export depth),
  +0x70 SPI_SHADER_COL_FORMAT, +0x74 PA_SC_MODE_CNTL_1, +0x78 CB_TARGET_MASK (write mask per target),
  +0x7c CB_COLOR_CONTROL, +0x84 SPI_VS_OUT_CONFIG (parameters the vertex program passes on, minus one; 'none'
  bit when 0), +0x90 SPI_SHADER_POS_FORMAT, +0x98 PA_CL_VS_OUT_CNTL (clip / cull distances),
  +0x9c PA_SU_SC_MODE_CNTL (always only 'provoking vertex last': NO cull / fill mode here - that fits the
  variants bringing the raster state in public form), +0xac..+0xb4 three floats (depth bias; rare),
  +0xb8 DB_DEPTH_CONTROL (depth test / write / function, stencil on and its functions),
  +0xbc DB_STENCIL_CONTROL, +0xc0 / +0xc4 DB_STENCILREFMASK front / back, +0xcc CB_SHADER_MASK,
  +0xd0..+0xec CB_BLEND0..7_CONTROL, +0xf4 SX_PS_DOWNCONVERT, +0xf8 SX_BLEND_OPT_EPSILON,
  +0xfc SX_BLEND_OPT_CONTROL, +0x100..+0x11c SX_MRT0..7_BLEND_OPT, +0x128 DB_RENDER_OVERRIDE,
  from +0x170 SPI_PS_INPUT_CNTL_n: attribute n takes vertex parameter n (the offset field equals n in every
  pipeline seen) + a 'flat' bit -> THE OPEN POINT IS ANSWERED: which passed-on value is which pixel input is
  said here, and it is simply the same number.
- the last 3 words (after the attribute words): word B = number of render targets in its top 4 bits, then a
  5-bit code per target from bit 8 (continued in word C): 10 most often, then 9, 7, 0, 12, 2, 3, 1...; the
  counts equal those of the down-convert register one for one (code 10 <-> 8-8-8-8: 2,358; code 9 <->
  2-10-10-10: 1,024; code 7 <-> 10-11-11: 588) = the render targets' colour formats in the chip's numbering.
  word A: 0 / 7 / 6 / 0x27 / 0x1000000...: fits one 3-bit number type per target (7 float with the float
  formats, 6 sRGB) - INFERENCE from counts, to check; bit 24 not read. Depth format: NOT found yet.
- NOT read: +0x00..+0x54 (a head: two values of word 0, a size-like 0x4c011c, masks), +0x60, +0x64, +0x6c,
  +0xa0 (three values, no public register fits cleanly), +0xa4, +0xa8, +0x120..+0x16c.

### What step 1 says for the build
- Everything a PC pipeline needs for the two drawn pipelines is in the notes: shaders' resources (0x41), input
  layout (pair 1), attribute mapping, blend, depth / stencil, write masks, target count and colour formats.
- Raster state: not in the fixed block; the variant brings it in public form. A stored pipeline drawn as it is
  (pipeline 2) has none of its own in the notes -> what the PC is given then (the public default?) is OPEN.
- Colour format: the chip's code says the channel layout (8-8-8-8), number type by inference; the exact public
  format (also the channel order) must be checked against the target really bound at the draw - in step 2 as a
  logged comparison, not an assumption.
- (iii) fingerprints: about 8,000+ different ones in the notes written to %LOCALAPPDATA%\whiwhi\fingerprints\
  notes.txt; the containers' side comes from the measuring run of the next switch-off game test.

## COMMITTED (2026-11-29 ~04:40): head 3798a03, 1193 commits, release build-1190, nothing uncommitted
- Game test 04:33 / 04:34 with the switch off: both runs PASS, usual fault image+0x161b994.
- Commits: weave/d3d12_xs.cpp (first way behind WHIWHI_FIRST_WAY=1, census, look, fingerprints), weave/README.md,
  docs/exe-map/GRAPHICS-CALLS.md (row 55: records), docs/INDEX.md, FINDINGS.md ("the first way").
- (iii) FINGERPRINTS: of the first 1,024 container fingerprints (measuring run 04:34, HASH part) 939 are among the
  first 8,192 of the notes -> the note's 0x43 record IS the container's fingerprint of the same shader. The two
  roads carry the same shaders in two forms. (Lists cut at a power of two; rest not compared.)
  Consequence to keep in mind (not used yet): for a finished program whose container has been seen, the
  container's signatures (ISG1 / OSG1) could be found by fingerprint - but with the first way accepted the
  containers are not handed over, so the build must not depend on it.
NEXT = STEP 2 (her go needed, FLOW accepted, decisions 1A and 2a): make the PC pipelines for pipelines of exactly
the two shapes behind the switch: notes -> tables for the writer; vertex fetch -> input elements; fixed state ->
public descriptions; logged comparison of the colour format with the target bound at the draw; raster state of
a base drawn without a variant = OPEN (ask her / measure). One single measuring run; draws still held in step 2.

## STEP 2a - "measure first" (her word, ~04:40): the trail (built, UNCOMMITTED, run started 04:44)
- weave/d3d12_xs.cpp: namespace trail (after measuring(); on only with WHIWHI_MEASURE=1 AND WHIWHI_FIRST_WAY=1): per-thread
  ring of the last 160 list calls as text. Fed by forward_thunk (list slots passed on by the public order: slot, 4
  arguments, 6 words behind the first pointer argument), stub_thunk (not provided list slots, same), and the weave's
  own list methods (9, 12-15, 20, 25, 26, 32-40, 50, 51, 52, 61, 139).
- Render-target and depth views now remember what they show (format, width, height; measuring only): g_target_views is a
  map; view_shows(); list Wrap fields target_shows / depth_shows / targets_bound set at list slot 50.
- first_way::note_held(pipeline, dispatch, list): for the first 8 different kept pipelines, at their 1st and 256th draw:
  one '[trail] kept pipeline ...' line (fixed-state words +0x70, +0x78, +0x9c, +0xb8, +0xbc, +0xd0, +0x128, last three;
  bound targets; topology) and then the last 110 calls of the thread.
- To read in the result: which list slots come between 'slot 139 starts recording' and the draw; any not-provided slot
  with numbers that look like cull/fill/front-face; viewport and scissor words (slots 21/22 public order); the DXGI
  format of the bound target against the note's colour format code (trailer word B: 10 = 8-8-8-8).

## STEP 2a RESULT (single measuring run 04:44, run-20261129-044404, first way on; trail at run.err lines 1718, 1937, 3423, 3536)
- Run as before: frames with two kept pipelines only, UI fault image+0x161b994 at the end, no device loss.
- What the program asks of its list in one frame (one list, in this order): 139 start; 32 heaps; 71, 72, 74 (not provided);
  146 (not provided; 'emit batch'); 52 clear target to (0,0,0,0); 20 topology 4; 126 (np; state byte 0 + 16-byte block
  0,0,1,0); 34 root signature; 75 (np; one flag 0 - the map: from bit 6 of [pipeline+0x55]); 47 (np; map: index buffer
  shape, null); 24 stencil ref 0; 142 (np); 23 blend factor 1,1,1,1; 146; 50 render targets (1 target format 28 3840 x 2160
  + depth format 20 3840 x 2160); 70 (np); 22 scissor 0,0,3840,2160; 21 viewport 0,0,3840.0,2160.0,0..1; 44 (np; map: one
  root descriptor (index, 8-byte value) = public root shader-resource view shape: index 0, an address);
  20 topology 0x11; 25 pipeline 1 (the variant); 34 root signature; 48 (np; map: IASetVertexBuffers shape: 0, count 1,
  array of 16-byte records); 146; 50 targets (with depth); 70 (np); 36 graphics table parameter 0; 12 draw (3 vertices,
  1 instance); 25 pipeline 2 (stored, drawn with directly); 34 root signature; 48; 146; 50 targets (NO depth); 70;
  36 table parameter 0; 12 draw (3, 1); 9 close.
- ANSWER to 'measure first': NO list call between pipeline and draw carries a cull or fill setting. It is in the stored
  pipeline's own fixed state at a place I had mislabelled:
  +0xa0 = PA_SU_SC_MODE_CNTL (AMD's public table decodes every value with no bit left): 0x00201a40 = no culling,
  0x00201a41 = cull front, 0x00201a42 = cull back; both faces filled as triangles (solid); FACE = 0; polygon offset
  enable bits on. Census: 388-byte blocks 4,854 none / 54 back / 5 front; in the larger blocks (third program) the same
  register sits at +0xf4 and is mostly cull back. Our two pipelines: 0x00201a40 = no culling.
  +0x9c = PA_CL_CLIP_CNTL (0x00080000 = DX_CLIP_SPACE_DEF), NOT PA_SU_SC_MODE_CNTL as written at 04:24 and in FINDINGS
  ("always only PROVOKING_VTX_LAST: no cull/fill mode in the block") -> CORRECT IN FINDINGS with the next commit.
- Colour format: the note's code 10 (8-8-8-8) against the bound target: DXGI format 28 (R8G8B8A8_UNORM), 3840 x 2160: agree.
  +0x70 SPI_SHADER_COL_FORMAT 4 for both.
- NEW for step 3 (a real draw needs them; today 'not provided'): list slot 48 (vertex buffers: where the three corners
  come from), slot 47 (index buffer), slot 44 (a root view), plus what 70 / 126 / 75 / 142 / 146 / 71 / 72 / 74 stand for
  (docs/exe-map/COMMAND-LIST-ORDER.md 2.2 has their shapes from the exe: 'buffer full, emit this record' methods).
  The trail now also shows the words behind a third pointer argument (slot 48's records) - seen in the next run.

## STEP 2 BUILT (UNCOMMITTED; run started 05:05, single measuring run, first way on, 150 s)
- weave/shader_pc.hpp/.cpp: PcVertexFetch (table register pair, first-vertex register, elements {buffer, byte offset,
  components, words, input register}); DescKind::kVertexBuffer; vertex_buffer_load (scalar load of one 16-byte record
  through the table register), vertex_fetch (buffer load / typed buffer load by element number -> the layout element's
  input register; untyped only for elements made of 32-bit words), typed_buffer_load; PcShader::fetched for the caller's
  check; PcShaderInput::fixed_sampler_space: a shader with exactly ONE fixed sampler gets register n of that space
  (inference: a sample whose sampler comes from no table can only mean it).
- weave/d3d12_xs.cpp: Kept gained pc / pc_reason / pc_stream / pc_shaders; first_way block before
  w_device_stream_pipeline: read_layout (pair 1: count at +0x4c, packed records name length + name + six numbers,
  must end at the piece's end), read_note (0x41 records -> ModuleTables; class 1 arriving in a table -> first-table kind
  6, TAKEN from the container's pairing, not compared yet; root constants refused: count not read), decode_piece,
  read_fixed (sizes 380..420; attributes OFFSET = n, not flat; CB_COLOR_CONTROL 0x00cc0010; blend by AMD's BlendOp /
  CombFunc; +0xa0 cull / face; +0x9c clip; depth bias refused; depth test, stencil, depth bounds REFUSED; colour only
  code 10 with first closing word 0 -> format 28), Stream (root, VS, PS, blend, sample mask, rasteriser, depth, layout,
  topology TRIANGLE (taken), targets, samples 1), try_make, pc_picture (counts + reasons, said by whole_picture and at
  powers of two of asked), make_pc called from accept() for slot 57. bindings_against_signature accepts a fixed sampler
  (space = number of parameters, register < fixed samplers). Windows check hooked (windows_check::stream).
- Only shape 'nnCnCn' (pixel + vertex) is read. Vertex fetch registers fixed: table s0/s1, first vertex s2.
- To do after the run: the reasons list -> what to read next; typed read pairs; then step 3 (W2 variants, W3 set, W4 draw
  incl. list slot 48 vertex buffers, 47 index buffer, 44 root view; rectangles::remember with pc_stream).
- Check still owed: a note's 0x41 records against the same shader's container tables (fingerprints match the two).
- FINDINGS correction owed: +0x9c is PA_CL_CLIP_CNTL, +0xa0 is PA_SU_SC_MODE_CNTL (cull IS in the block).

## STEP 2 RUN 1 (05:05, run-20261129-050518): asked 24,656, made 0, 59 reasons (whole list in run.err, last 'PC pipelines from finished code')
- Biggest: pieces nnCn--Cn 9,640 (pixel at pair 2/3, pairs 4/5 EMPTY, a program at pair 6/7 = for most pipelines the vertex
  stage's program is the one at pair 6, not 4; what differs between a pair-4 and a pair-6 vertex program is NOT read);
  flat-shaded attribute 3,311 (now carried); stencil on 1,460; depth test on 811; depth bias 17; more than four targets 722;
  input layout 'does not end where its elements end' 1,114 (first three now logged as words); colour formats not measured:
  (code 9, first word 0) 1,369; (10, 0x1000000) 1,280; (0, 0) 1,157; (7, 7) 333; (2, 7) 140; (12, 7) 128; (3, 0) 128;
  (10, 6) 93; (1, 0) 7; (24, 7) 7; (14, 7) 4. Programs: vertex 'EXP 0 an output of a kind the pass does not carry' 112;
  pixel 'SOP2 36' 95, 'SOP2 6' 4; vertex 's0 holds an address ... read as a number' 52 (s_mov_b64 of the table pair: now
  carried like the 32-bit move).
- Colour codes against AMD's public ColorFormat / SurfaceNumber names: 9 = 2_10_10_10, 10 = 8_8_8_8, 7 = 11_11_10,
  2 = 16, 12 = 16_16_16_16, 3 = 8_8, 1 = 8, 14 = 32_32_32_32, 24 = 5_9_9_9 (this chip generation), 0 = invalid (no
  target in that place); first word 7 = float, 6 = sRGB, 0 = unorm: every float-only format comes with 7 and every
  unorm one with 0 -> the reading 'first closing word = kind of number' holds on all pairs seen. Bit 24 of the first
  word (0x1000000 with code 10): not read. Which public format an 8_8_8_8 means (RGBA or BGRA order) is not in these
  words; measured 28 for the pipelines drawn.
- Run 2 started 05:1x with: 64-bit address move, flat attributes (PcShaderInput::flat_attributes -> constant input),
  the per-drawn-pipeline line '[first way] kept pipeline X, the N. different one drawn with: ...'.

## STEP 2 RUNS 2-6 (05:09 .. 05:2x; all single measuring runs, first way on, draws held; UNCOMMITTED)
- Run 05:09: both drawn pipelines stopped in the VERTEX program at 's9 / s11 holds an address ... read as a number':
  after the 64-bit copy of the table pair (s0:s1 -> s8:s9 or s10:s11) the program cuts the pair's upper half down.
- Run 05:13 (reason now names the reader): by SOP2 39 = s_bfe_u32 (bit-field extract from bit 0), not an AND.
  shader_pc.cpp sop2: opcode 14 (AND with a constant) or 39 (extract from bit 0 with a constant) of the upper half of an
  address pair back into itself writes nothing (the PC binding carries no bits beside the address). Taken to be so: the
  condition it leaves is not read before it is set again.
- Run 05:16: next stop 'not written: MTBUF 3' = the typed read was not in the pass's covered list -> MTBUF 0..3 added
  to kCovered (carried only as a vertex fetch).
- Run 05:18 (run-20261129-051837): **pipeline 1's stored base: 'a PC pipeline was made from the stored pieces'** - the
  first PC pipeline from finished code; asked 17,750, made 4. Pipeline 2: pixel program 'SOP1 4 s_mov_b64, a 64-bit
  operand of a form the pass does not carry' (the sampler the program puts together in registers from constants;
  shape: '1 x sampler through other').
- Fix for the next run: s_mov_b64 of the literal word: lower half = the word; upper half marked unsure_s_ (written,
  value not established: zero or sign filling NOT looked up - public Mesa/LLVM text could not be fetched tonight);
  a read of it as a number refuses.
- Reasons list of 05:18 (top): pieces nnCn--Cn 4,350; colour (9, 0) 1,803; stencil on 1,787; colour (10, 0x1000000)
  1,691; colour (0, 0) 1,570; input layout does not end where its elements end 1,500; more than four targets 970; depth
  test on 900; pieces nn----Cn 661; attribute settings not read 414; colour (7, 7) 355 ...
- Counts differ run to run (asked 17,750 .. 24,656) because the runs were 100 or 150 s and end at the UI fault.

## STEP 2 RUN 7 (05:22, run-20261129-052208) - and STOP (ExCorvus 05:2x: "you now started 2 runs in a row saying the same thing")
- Pipeline 1's stored base: PC pipeline made (again). Pipeline 2: BOTH programs now written; refused at the weave's own
  check 'against the root signature: a sampler named as root parameter 1, which the root signature does not have' =
  the fixed sampler: the note names fixed sampler number 2, the root signature (one parameter) does not have a fixed
  sampler of that number. Already measured 2026-11-28 (shader table check): 1,716 kind-4 fixed-sampler entries name no
  fixed sampler of the root signature (not read). So what the number means is NOT established, and my 'exactly one
  fixed sampler -> the root signature's sampler n' was a guess that the weave's own check caught. The pixel program
  puts the sampler's four words together in registers from constants (s_mov with literal words): the sampler's state
  is IN THE CODE. PC form to think through with ExCorvus (FLOW FIRST): a sampler made from those four words (the chip's
  sampler words, AMD's public definitions) - not built, not decided.
- Seven runs in ~20 minutes, one stop found per run = the try-look-change-try loop. Promise to ExCorvus: no further run
  without her word. Offered: a mode in which the pass lists EVERY step it cannot carry for the drawn pipelines in one
  run (instead of stopping at the first).
- All of this is UNCOMMITTED (weave/shader_pc.hpp, weave/shader_pc.cpp, weave/d3d12_xs.cpp); no game test yet on it.

## RUN 8 (05:43, run-20261129-054303, single measuring run, first way on, draws held)
- BOTH frame pipelines: 'a PC pipeline was made from the stored pieces'. Pipeline 2 with its own sampler read from the code
  (words 00010400 08c00000 18f00000 00000000) on its own PC root signature (program's + that sampler): accepted by the PC device.
- Count at 16,384 asked: made 8, kept without one 16,376 (59 reasons, as in run 05:05).
- Draws still held. Next = step 3 (the draw): slot 55 variant, set pipeline, own root signature + the program's arguments at the draw,
  list slot 48 vertex buffers.

## STEP 3 FLOW - THE DRAW (written 2026-11-29 ~05:55 for ExCorvus to check; nothing built)

Looked up first (run 05:43 trail, COMMAND-LIST-ORDER.md, d3d12_xs.cpp):
- The frame's two draws, in the program's order: 20 topology 0x11 (rectangles) once; then per draw: 25 pipeline,
  34 root signature, 48 vertex buffers, 146, 50 render targets, 70, 36 table (parameter 0), 12 draw (3 vertices, 1 instance).
  Both draws are RECTANGLE draws (3 corners given, the chip adds the fourth).
- List slot 48 = the public IASetVertexBuffers (first slot 0, count 1, records). Each record is the public 16-byte
  vertex buffer view: address in the program's memory, size 0xff0, stride 0x18 (24 bytes = position 12 + colour 4 +
  texcoord 8 = the stored input layout). The address changes from frame to frame among a few (a ring).
- Slot 47 (index buffer) is given null in this frame; slot 44 (a root view, parameter 0) belongs to the root signature set
  BEFORE the rectangle part and is replaced by the next root signature before the two draws -> neither is needed for
  these two draws. They stay unanswered and logged.
- The weave already has: view_buffer() (the memory at an address opened on the PC device as it is, a PC buffer over it,
  nothing copied - used for buffer views at device slot 70); rectangles (the same pipeline + a geometry shader that adds
  the fourth corner, made from a copy of the pipeline's stream); root arguments passed on as they come (35..40).
- INFERENCE (not measured): in the second-way runs the draws were passed on and every picture stayed all zero. Slot 48
  was unanswered there too: the PC list never had corners. That alone may be why nothing showed.

THE FLOW (P = the program, W = where the weave sits)
P1 load time: slot 57 -> [W, built] PC pipeline from the stored pieces, kept with its stream, its PC shaders and, when
   the code brings its own sampler, its own PC root signature.
P2 draw time: slot 55, a variant of a stored pipeline (records: kind 1 rasteriser, kind 2 blend, both public structures)
   -> [W1] the stored pipeline's stream with those two settings replaced -> a second PC pipeline, made when the program
   asks, once per (base, records). Base without a PC pipeline, or a record of another kind: variant kept without one,
   reason said.
P3 list slot 25 set pipeline -> [W2] its PC pipeline set on the PC list; the list remembers which kept pipeline is current.
P4 list slot 34 root signature, 36 table, 37..40 constants -> passed on as today; [W3] the list also remembers them
   (root signature object + each argument since it).
P5 list slot 48 vertex buffers -> [W4] each record's memory opened on the PC device as it is (view_buffer), the PC
   list told the PC address, same size and stride. Memory that cannot be opened: said, and draws held until set again.
P6 list slot 12 draw -> [W5] checks, in this order, and HOLDS the draw with the reason (counted, never shown as drawn)
   if one fails:
   a. the current pipeline has a PC pipeline;
   b. vertex buffers were answered for this list since its start;
   c. the root signature the program set has the same layout as the one the pipeline was stored with (slot 57);
   d. if the pipeline has its own PC root signature (own sampler): that one is set on the PC list and the remembered
      arguments handed on again (setting a root signature empties them);
   e. rectangles: the rectangle form of the PC pipeline (fourth corner added), made once from the kept stream.
   Then the PC draw with the program's numbers.

HONEST POINTS
1. Device loss. A real draw reads through descriptors in the program's heap (constants for pipeline 1; constants and ONE
   picture for pipeline 2). If a place the table points at never got a view (texture views at device slot 70 are still
   unanswered), the driver reads whatever lies there. The weave cannot tell from the outside (the program copies
   descriptors itself, byte for byte; reading their bits is the heaps trap). The second way drew through the same tables
   for days, with two device losses in ~95 runs, cause not found. So: this run CAN lose the device and need a restart.
2. Which picture pipeline 2 samples is not measured. If its view was never made, the right outcome is 'nothing from
   that draw', not a fault - not guaranteed (point 1).
3. Unanswered list calls stay unanswered in this step: 70, 71, 72, 74, 75, 126, 142, 146 (the recorder's own 'emit'
   calls; what 126 (a state byte + 16 bytes) and 75 (a flag from the pipeline) stand for is not read), 44, 47.
   One of them may carry something a correct picture needs.
4. Pipeline 1 is drawn with a depth target bound while its fixed state has depth off; the PC pipeline names no depth
   format. Taken to be fine; the run shows.
5. Only these shapes: the eight stored pipelines that have a PC pipeline today and their variants. Everything else is
   kept and held as now. Compute (slot 67) untouched.
6. Variants are asked in a burst (tens of thousands). Only those whose base has a PC pipeline cost anything.
7. What is handed back to the program stays the weave's own object, as now. Behind the switch, not committed.

HOW IT IS JUDGED: one single measuring run, first way on. The picture read-back says whether the presented pictures
are still one value 0 in every pixel; counts of draws made / held with each reason; she sees the window.
A first real frame may be a plain colour.

## STEP 3 BUILT (2026-11-29 ~06:10; ExCorvus: "yes it is ok. and ofc the driver is ok"; UNCOMMITTED, 27/27)
weave/d3d12_xs.cpp, all behind WHIWHI_FIRST_WAY=1:
- Wrap (list): RootArgument, graphics_root_wrap, graphics_root_pc, vertex_buffers, graphics_arguments (reset at slot 139).
- remember_graphics_argument / hand_on_graphics_arguments; slots 34, 36, 38, 40 remember what they hand to the PC list.
- first_way: Kept.stored_root / pc_vertices / drawn; Drawn + pc_of(); make_variant / try_variant (slot 55: the stored
  pipeline's Stream with kind 1 = D3D12_RASTERIZER_DESC, kind 2 = D3D12_BLEND_DESC replaced, values checked to be the
  public structure's; other kinds refused); rectangles::remember for every PC pipeline made from finished code;
  note_held(..., why_held) counts drawn / held with reasons; whole_picture prints them.
- w_list_set_pipeline: a kept pipeline's PC pipeline is set on the PC list.
- pipeline_ready: the checks of the flow (PC pipeline; vertex buffers answered; root signature same object or same
  PC description as the stored one; own PC root signature set + arguments handed on again), else held with reason.
- w_list_vertex_buffers at list vt[48] (only with the switch on): the public 16-byte views, memory opened by view_buffer.
- Known gap: rectangles' tables are keyed by PC pipeline address; a pipeline let go and its address used again would
  find the old entry (so far the program lets go none).

## STEP 3 RUN (05:58, run-20261129-055827, single measuring run, first way on; 124 s)
- 4,290 draws with kept pipelines PASSED ON to the PC list, none held. No device loss, no vkd3d submit failure.
- Variants: 1 with a PC pipeline (the frame's pipeline 1), 41,544 without (their stored pipeline has none).
- List slot 48 answered every time (4,080 bytes, stride 24, program memory opened as it is; a ring of addresses).
- Two rectangle pipelines made (700- and 940-byte geometry shaders), accepted by the PC device.
- Pipeline 2: its own PC root signature set in place of the program's, 1 remembered argument handed on again.
- PICTURE: every read-back picture (1, 2, 3, 8 ... 2048) is still ONE value 0x00000000 in all pixels.
  The two textures in rows in the program's memory (2048x2048, 1024x1024 format 65) still all zero.
- End: the usual UI fault image+0x161b994, then breakpoint image+0x14a6390. Window not in front (terminal in front).
- NOT KNOWN: whether the draws cover pixels and write zeros (a black loading frame would look the same), or cover nothing.
  The frame: clear to (0,0,0,0); draw 1 (blend off by its variant record); draw 2 (ONE / ONE_MINUS_SRC_ALPHA, samples a picture).
- Next measurement proposed (no behaviour change): (a) the three corners the program hands over (positions, colour,
  texcoord) read from its vertex memory at the first draws - plain vertex data in the public layout, not descriptors;
  (b) the PC's own pipeline statistics around the first draws (vertices in, primitives out of the geometry shader,
  primitives after clipping, pixel shader runs) - how the draw ACTS, measured by the graphics card.

## DRAW MEASURE (06:06, run-20261129-060635, single measuring run, first way on; code UNCOMMITTED: namespace draw_measure)
Sampled draws 1-8, 65-72, 257-264, 1025-1032, 3001-3008 - the same picture in all of them:
- Draw with pipeline 1 (the slot 55 variant; no picture sampled; blend off by its record):
  corners (-1, 1, 0) (-1, -1, 0) (1, -1, 0) = the whole screen in clip coordinates; colour bytes 255 255 255 255.
  Graphics card: 3 vertices in, 1 primitive in, geometry shader 1 run -> 2 primitives, 2 into clipping, 8 after
  clipping (as the card counts), pixel shader runs 8,294,400 = every pixel of 3840 x 2160.
  -> it COVERS the screen; what its pixel shader writes is 0 in all four channels (picture read back = 0x00000000).
- Draw with pipeline 2 (slot 57 base, samples one picture):
  corners (0, 0, 0) (0, 2160, 0) (3840, 2160, 0) = PIXEL coordinates; colour 255 x 4; texture coordinates (0,0) (0,1) (1,1).
  Graphics card: 3 in, geometry shader -> 2 primitives, 2 into clipping, 0 after clipping, pixel shader runs 0.
  -> its vertex shader has to turn pixel coordinates into screen positions with numbers it reads from constants
  (two scalar-buffer loads of 16 words = matrices, through [s8+0] and [s8+0x40]); what it produced is clipped away whole.
- INFERENCE (fits both, not proven): the constants the shaders read through table parameter 0 arrive as zero on the PC.
  White corners x constants = 0; pixel coordinates x a zero matrix = nothing on screen.
- LOOKED UP: FINDINGS 2026-11-28 'listen': the program itself rewrites 3-5 places of the shader-visible resource heap
  every frame by its own writes (no call). ExCorvus 2026-11-28: "she shell needs to convert listen to these heaps and
  speak them out in cpu code". speak_slots was built only for the heaps held twice (PC bytes -> program memory).
  Places the PROGRAM writes itself in the one-memory heap are read by the PC driver as they lie.
- Next measurement proposed (how it acts, no bits read): for the heap places a sampled draw's table names, who wrote
  them last - a view call the weave answered, or the program's own writes.

## WHO WROTE THE PLACES (12:25, run-20261129-122500, single measuring run, first way on; code UNCOMMITTED: namespace writers)
Same in all 40 sampled draws. At the moment the draw is recorded, the table at root parameter 0:
- Draw 1 (pipeline 1; its pixel shader reads ONE thing: a constant buffer at place 0):
  place 0 EMPTY, no call ever wrote there. (places 1-3: bytes no call wrote - probably neighbours, not this table's.)
- Draw 2 (pipeline 2; reads a buffer at place 0, a picture at place 1, a constant buffer at place 2):
  place 0: bytes device slot 70 (buffer view) wrote elsewhere, brought here by the program without a call  -> fine
  place 1: bytes device slot 18 (shader-resource view) wrote elsewhere, brought here without a call       -> fine
  place 2 EMPTY, no call ever wrote there. (places 3-5: bytes no call wrote.)
=> the program's own copying of descriptors WORKS (buffer and picture arrive). In both draws exactly the
   CONSTANT BUFFER place is empty. Empty constants = white x 0 = black; pixel positions x 0 matrix = clipped away.
- Wants ledger of the run: device slot 17 (CreateConstantBufferView) 6,519 calls, all into a type-0 heap shaders do NOT
  see (staging; about 3 per frame), from return site image+0x4da8f63; 2 at start-up into the visible heap.
- READ IN CODE (not run): weave cpu_handle_thunk<17> hands the description to vkd3d unchanged. Its BufferLocation is the
  address as the program has it (the weave tells the program a placed resource's GPU address is its own address, as on
  the Windows console; w_resource_gpu_address). vkd3d (d3d12_desc_create_cbv_heap) writes NOTHING and returns when
  SizeInBytes is not a multiple of 256 ('Size is not 256 bytes aligned'), else writes the address as given as a
  Vulkan device address. Either way the PC gets no usable constant buffer from this call. The vertex-buffer answer
  built this morning translates the address (view_buffer); the constant-buffer call does not.
- NOT measured: what slot 17 leaves at its staging place (empty or not); the description's shape (address inside
  which resource of the weave's, size a multiple of 256 or not); whether the place is filled between recording and
  submission. Caveat: an all-zero 'null' descriptor copied by the program looks the same as empty.
- LESSON: a grouped grep over vkd3d lines with Substring on replaced text flooded the context - never again; count only.

## THE CONSTANTS CALL MEASURED (12:36, run-20261129-123610, single measuring run; code UNCOMMITTED: constants_measure, address_kind, draw_measure::look_again)
- Device slot 17 (CreateConstantBufferView), 4,096 calls counted: 4,094 x "the constants lie in the program's memory, a part
  already open on the PC device; size NOT a multiple of 256; the place (staging type-0 heap) is EMPTY after the call".
  (1 start-up call with address 0 / size 0; 1 start-up call of 128 bytes into the visible heap, place not empty after.)
- The sampled tables looked at again at list close and at submission: the constants place (draw 1 place 0, draw 2 place 2)
  is STILL EMPTY both times, in all 40 draws. Buffer and picture places unchanged (program's own copies of slot 70 / 18 bytes).
- CONFIRMED: the call leaves nothing; vkd3d returns without writing when the size is not a multiple of 256 (public D3D12
  rule; the Windows console evidently has no such rule: the program asks 128 bytes). And the address is the program's own,
  never translated to the PC's address of the same bytes.
- THE ANSWER AT THE SOURCE (flow for ExCorvus, not built): device slot 17 ->
  W1 the address the program names -> the PC's address of the same bytes (memory already open on the PC device: one PC
     buffer per opened span, PC address = buffer address + distance; no copy);
  W2 the size -> asked of the PC as the next multiple of 256 (the form Windows' D3D12 takes), only if that range still
     lies in the opened memory; else refused with the reason, place left untouched, counted;
  W3 the PC library writes the view at the place; the shell speaks it into the program's memory as for every view;
     the program then carries it to the table itself, as it already does for buffers and pictures.
  Stated choice: the view covers up to 255 bytes more than the program named. Alternative: teach vkd3d-xbox to take the
  size as given (fork change, public push).

## THE CONSTANTS ANSWER BUILT (2026-11-29 ~12:45; ExCorvus: "we need to trach it our fork." = the size goes into vkd3d-xbox)
- E:\vkd3d-fork libs/vkd3d/resource.c d3d12_desc_create_cbv_heap: the 256-byte size rule is kept for every caller except one
  that handed over its memory library (device->xbox_heap_memory.allocate): for it the view is written with the size as given.
  Built (ninja), d3d12core.dll copied to E:\whiwhi\weave\build. NOT committed / pushed in the fork yet.
- weave/d3d12_xs.cpp (UNCOMMITTED): OpenedSpan.whole / whole_address; pc_address_of() (one PC buffer per opened span;
  pool -> view_buffer); w_device_slot17 at device table 17 (was cpu_handle_thunk<17,2,0>): address in the program's
  committed memory -> the PC's address of the same bytes; address in the graphics-only view -> refused, said; any other
  address -> handed on as given; size as given. Not behind the first-way switch (the call was wrong in both ways).
- Limits: a PC address that happens to equal an address of committed process memory would be translated wrongly (not seen);
  whether the driver wants the address on some alignment is not measured.

## RUN 12:43 HUNG (run-20261129-124344) - ExCorvus: "bad crash". Written to FINDINGS first (committed).
Log ends 35 s after start during loading (554 lines); Windows closed the process as not responding at 63 s; no device-lost,
no exception, no vkd3d line; no process left; PC not restarted. Start-up slot 17 calls returned (one translated, 128 bytes,
into the VISIBLE heap). Where it stood: unknown. New vs run 12:36: slot 17 answer + whole-span PC buffers, fork size rule
(d3d12core.dll rebuilt), first real constants. NOTHING changed back (her word needed). Asked her what she saw.
Idea for knowing where a hang stands (not built): the boot tool writes each thread's top frames when a run ends without a fault.
- ExCorvus after run 12:43: "oh no... no it crashed right away.. let's try the second way" (she SAW it crash right away; the log
  shows loading lines up to 35 s - the two do not fit yet). "the second way" is AMBIGUOUS (the weave-rounding way for the size
  instead of the fork? / the program's second shader road = switch off? / something else) -> asked, nothing done.
- ExCorvus: "ok A and if not then B". A = size change taken out of the fork again (git checkout of resource.c, fork clean,
  d3d12core.dll rebuilt 12:48 and copied), the weave asks the PC for the next multiple of 256 (w_device_slot17; whole rounded
  range must lie in opened memory, else refused). B (if A fails too) = a run with the first-way switch off.

## WAY A RUN (12:49, run-20261129-124923, single measuring run, first way on; 113 s to the time limit; no hang, no device loss, no fault line)
- Slot 17: 4,096+ views "made on the PC's address of the same bytes", asked as 256 bytes; the staging place is FILLED after the call.
- Tables of the sampled draws: the constants place now holds "bytes device slot 17 wrote at another place, brought here"
  (draw 1 place 0, draw 2 place 2), at record, close and submission.
- Graphics card's count: BOTH draws now: 2 primitives into clipping, 8 after, pixel shader runs 8,294,400 = every pixel.
  (Before: draw 2 had 0 after clipping.) So the vertex shader of pipeline 2 now gets its matrix: the constants ARRIVE.
- PICTURE: still one value 0x00000000 in every pixel at every read-back (1 ... 2048).
- Reading (inference): clear to (0,0,0,0); draw 1 (blend off) writes its constant colour over everything; draw 2 adds
  picture x colour with ONE / ONE_MINUS_SRC_ALPHA. Result alpha 0 everywhere -> draw 1 wrote (0,0,0,0) and draw 2 added nothing
  (a picture that is all zero adds nothing). Could be TRUE black at this stage (the video is not opened, the UI faults) or an
  error of ours. Not known.
- Next measurement proposed (one run): (1) the constants the program wrote for draw 1 and 2 (plain numbers from its own buffer,
  as the corners were: the colour draw 1 exports, the matrix of draw 2); (2) which texture draw 2 samples: the resource the
  slot 18 call named (size, format, whether it is one of the two video layers in rows, which are still all zero).
- The size inside vkd3d-xbox (run 12:43) hung; the same address answer with the size rounded in the weave does not. Why the
  fork way hung: not measured (fork is back to its pushed state).
- ExCorvus on the result: "they made the hidden shader frames black... not bad.. let's continue" -> game test (switch off) started ~12:55.

## THE VIDEO FROM THE OTHER DIRECTION (ExCorvus 2026-11-29 ~13:00)
- Her words: "isn't it just that the program needs to draw the actual videofiles?"; "maybe it asks for the video from the other direction";
  "yes, that is what i meant. it doesn't want to read this video files, it expects them to be given from somewhere".
- Measured (run 12:49, first way on, 110 s): Bink calls through the exe's import table: SetMemory 1, SetOSFileCallbacks 1, SetSoundSystem 1,
  GetPlatformInfo 4, StartAsyncThread 4; BinkOpenWithOptions 0 (the exe imports no other opener). movies.rpf opened once, no storage-library read.
- BLIND SPOTS of that: (1) Bink2Scarlett.dll imports CreateFile2 / ReadFile / SetFilePointerEx / GetFileSizeEx from Windows itself (the weave's G:
  answers are attached to the exe only, CreateFileW only: for the decoder there is no G:); (2) the program hands the decoder its own file
  functions (BinkSetOSFileCallbacks) - calls decoder -> program are not counted; (3) plain Windows ReadFile is not counted, only xcrdapi reads.
  Also Bink imports XAudio2_9.dll #1, CoCreateInstance, CreateThread, xmem XMemAlloc/XMemFree.
- Side note (not followed): storage queue method +0x30 'not recognised' comes right after each +0x20 status entry, args (queue, leftover, 0);
  +0x40 = Close at teardown fits the PUBLIC queue order, in which +0x30 is Submit (inference).
- NEXT (her yes): a listener at the decoder's border, counting only: the decoder's file opens (path, result), its reads, and calls into the
  program's file functions; who gives the video is NOT assumed.
- Read in the exe (Temp bink_border.txt; sites from Temp remap\r1_import_sites.tsv): set-up fn 0x15e3c10 hands the decoder FOUR of the
  program's own functions through BinkSetOSFileCallbacks (fn 0x1946220, fn 0x92ebc0, fn 0x442e890, fn 0x1a400f0; which is open / read /
  seek / close: not read) and TWO through BinkSetMemory (fn 0x3a1a170, fn 0x169c4d0); then BinkStartAsyncThread per thread (1..4).
  So the decoder is GIVEN its bytes by the program's functions; its own Windows door (CreateFile2/ReadFile) is the fallback.
  Openers: BinkOpenWithOptions at 0x442ebe6 (fn 0x442ea70; rcx = a text on the stack or r12) and 0x442f056 (fn 0x442efe0; rcx = caller's 3rd arg).
- LISTENER DESIGN (measuring only, not built; no weave edit before the game-test commit): (a) BinkSetOSFileCallbacks answered by a listener
  that hands the decoder four counting pass-through thunks (count, then jump to the program's function; nothing of the program patched);
  (b) the decoder library's own import entries CreateFile2 / ReadFile -> counting pass-throughs (path + result logged);
  (c) BinkOpenWithOptions listener logging its first argument as text when printable; (d) plain ReadFile of the exe counted per file.

## COMMITTED 13:10 (head c6d038a, 1199 commits, release build-1195): shader_pc.hpp/.cpp, d3d12_xs.cpp, docs/INDEX.md, FINDINGS
"the first way, step by step". Game test 13:02 / 13:03 (switch off) PASS, usual fault, no device loss.

## BUILT AFTER THE COMMIT (uncommitted, 27/27; needs a game test before commit)
- weave/decoder_border.hpp/.cpp (new; in xmem and whiwhi_weave in CMakeLists) + weave/console.cpp (own_answer: when WHIWHI_MEASURE=1
  the image's imports BinkSetOSFileCallbacks / BinkSetMemory / BinkOpenWithOptions get listeners; the image's ReadFile gets a counting
  pass-through; shim_CreateFileW notes each opened handle's file name). Lines: '[decoder] ...' (hand-over, each decoder CreateFile2 with
  name + result (first 24), the image's open call with its name + result, once a second when a count changed: calls into the image's four
  file functions / two memory functions, decoder's own opens/reads, open calls) and '[plain reads] ...' (per file when its count doubled).
  Thunks: one RWX page, 'mov rax,&count; lock inc [rax]; mov rax,target; jmp rax'. The decoder library's import entries CreateFile2 and
  ReadFile are pointed at pass-throughs (its import table, in memory, measuring runs only) - SAY THIS TO HER.
- weave/d3d12_xs.cpp: writers::Told / g_told / tell() / told_of(): what the call that wrote a place was told. Slot 17: 'constants of N bytes
  at the program's 0x..' + at the draw up to 32 floats read from there now. Slot 18 (tell_shown_resource): the resource (dimension, size,
  levels, format, flags; view format/kind), whether its bytes lie in the program's memory, and then how many are not zero now.
  Shown inside the '[draw measure] ... the table at root parameter' lines (record, close, submission).
- THE RUN TO ASK FOR: one single measuring run, first way on, ~110 s. Reads: [decoder], [plain reads], [draw measure] tables with {the call was told: ...}.
  Draw 1's colour = floats 9-12 of its constants (byte 0x20). Draw 2: place 1 = its picture, place 2 = its constants.

## RUN 13:14 (run-20261129-131421; single measuring run, first way on, 110 s; listener at the decoder + the two looks) - RESULT
Raw: Temp\opencode\told_1314.txt (the 120 table lines).
- Ended by its time limit; no fault line, no device lost; game folder unchanged.
- DECODER: at 64.6 s the image hands the decoder its four file functions and two memory functions (once). Until the end:
  the decoder called the file functions 0 / 0 / 0 / 0 times, the memory functions 4 / 0 times; the decoder itself opened
  0 files through Windows and read 0 times; the image asked it to open a video 0 times. -> Nobody asked for a video from
  either direction in this run. ExCorvus's idea (the video is GIVEN to the decoder) is neither shown nor refuted: the
  door exists (the four functions are handed over), nothing has gone through it yet.
- PLAIN WINDOWS READS by the image (new: never counted before): every archive and every .ttpf gets a few plain reads
  (headers: mostly 2-6 reads), incl. movies.rpf 5 reads / 36,864 bytes, appdata0.rpf 5, navmeshes.rpf 3 (the three the
  storage library never reads from); audio.rpf 547, data.rpf 296, shaders.rpf 66, anim 46, common 40, packs 34. So
  movies.rpf IS read, but only its beginning (its directory, by size), no video's bytes.
- DRAW 1 (pipeline 1): its constants = 96 bytes at one fixed place of the program's memory; the first 80 bytes are ZERO
  at every look (60 looks: record, close, submission, draws 1..3008). The colour its pixel program exports is the four
  words at byte 0x20 = 0 0 0 0. -> the program itself gives draw 1 the colour (0,0,0,0). Measured, not an error of ours.
- DRAW 2 (pipeline 2): constants 480 bytes: an identity matrix, then a matrix that turns pixel coordinates into the
  screen's own (2/3840, -2/2160, -1, translation -1 / 1) = fits its corners given in pixels; same at every look. Its
  picture (place 1, device slot 18): a resource of dimension 3, 3840 x 2160, 1 level, format 28, flags 0x1 (a render
  target) in the PC library's memory = one of the program's own full-screen targets, not a file texture, not a video layer.
- Targets: draw 1 is drawn with 1 target format 28 3840 x 2160 + depth format 20; draw 2 with 1 target format 28
  3840 x 2160 and no depth. Whether draw 2's picture IS draw 1's target: not identified (targets are told apart only by
  format and size so far). INFERENCE: yes - draw 1 fills an off-screen target, draw 2 lays that target onto the picture.
- Picture read-back: still 0x00000000 in every pixel (presents 1024, 2048).
- So the black is what the program asks for at this stage: an empty layer laid onto the picture. What would put
  content into the layer (the user interface, the video) has not started.
- PACE (new, to watch): from ~78 s on about 75 presents a second with almost no waiting for the frame event (0-27 ms a
  second); in the runs with draws held it was 90 presents and ~945 ms waited. So with the draws really done the program
  is slower than its own frame clock (about 25 of 30 frames). Cause not measured (the measuring itself? the two
  full-screen draws through the geometry shader at 3840 x 2160? vkd3d?). Compare in a plain run before reading it.

## WHO ASKS FOR THE VIDEO - read backwards in the exe (2026-11-29 ~13:25, read-only; raw Temp\opencode\video_wait.txt, video_wait2.txt, video_wait3.txt, older video_start.txt)
- The video has its OWN THREAD: set-up fn 0x15e3c10 (after BinkSetOSFileCallbacks, BinkSetMemory, BinkStartAsyncThread per
  decoder thread) makes a thread through the thread factory wrapper fn 0x1ad0ef0 with start function fn 0x442fa80 (stack
  0x10000), then fn 0x442fce0 (BinkSetSoundSystem).
- fn 0x442fa80 = that thread's loop: it takes commands off a queue (globals near 0x9dd6e88, lock cmpxchg) and switches on
  six command kinds; one calls fn 0x442ea70 (BinkOpenWithOptions), one fn 0x442ef20 (-> fn 0x442e970, the name builder
  with '%s.bk2'), one fn 0x199ef10, one fn 0x92eca0 + fn 0x442e8b0. So a video is opened only when someone QUEUES a command.
- The first file function handed to the decoder (fn 0x1946220) calls fn 0x1946480, which builds '%s.bk2' / '%s.bik'
  names: the program's own 'open' for the decoder.
- The second opener fn 0x442efe0 is called from fn 0x199ef20 (text 'TXT_', also BinkGetFrameBuffersInfo): a video shown
  as a TEXTURE by name. fn 0x199ef20 <- fn 0x18aa500 <- fn 0x3a18620 (5.5 KB; also calls the name builder fn 0x442e970)
  <- fn 0x3a1ac50 <- fn 0x3a1aeb0 <- fn 0x2257700 (<- fn 0x11f740 <- fn 0x4fd1ad0) and fn 0x2611090 (19.7 KB, <- fn
  0x3d95e20, 16 B, no static caller = reached through a table). No texts in any of them. READING STOPPED HERE (game logic).
- 'bink_script_utils' (fn 0x577fad0 in set-up fn 0x577f500): the name says scripts can start videos (not read).
- INFERENCE (not measured): the video is asked for by a later part of the start-up (the user interface, which shows it as
  a texture, or a script); neither has got that far. The user-interface fault image+0x161b994 lies before it.
