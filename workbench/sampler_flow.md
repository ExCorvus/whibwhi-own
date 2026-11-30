# The sampler a finished shader brings with it - flow (2026-11-29 ~05:35; nothing built, no run)

ExCorvus: "yes" to writing this flow first, with no run. FLOW FIRST: she checks before anything is built.

## What is known (looked up, with sources)
- Pipeline 2 (the second of the two the program draws its frames with): pixel program, one image sample; the look
  (run 04:24, Temp first_way_look_0424.txt) says "1 x sampler through other", 12 one-word scalar moves in the program,
  one scalar load (the texture's 8 words from the table at root parameter 0). So the sampler's four registers are not
  loaded from any table: the program writes them itself.
- Its note (pair 3): one record of class 1 (sampler) arriving in way 4 (fixed sampler): shader register 14, number 2.
- Run 05:22: both programs of pipeline 2 are written by the pass; the weave's own check refuses: the root signature
  (one parameter) has no fixed sampler number 2. My rule "a shader with exactly one fixed sampler means fixed sampler
  n of the root signature" was a guess and is wrong here.
- FINDINGS 2026-11-27 (line ~948, ~978): kind-4 entries name a fixed sampler, not a parameter; "fixed samplers (14 + 5:
  number and register)" held in that check. FINDINGS 2026-11-28 (line ~2614): "1,716 fixed-sampler entries name no
  fixed sampler of the named signature" - separate, not read. shader_program.hpp: the root signature object the image
  names gives the order and kind of parameters; "its table ranges and static samplers are mostly another shader's".
- shader_pc.cpp image_sample: "A fixed sampler is part of the program's root signature object; how the console program
  receives one (in registers it builds itself) is not read yet." -> refused on the container road too. So this gap is
  the same on both roads (slot 86 containers and slot 57 finished code).
- The weave's PC root signature (program_layout_signature, d3d12_xs.cpp ~6013): the program's fixed samplers are handed
  on as they are, renamed to register s (their number) of space = number of parameters.
- AMD's public register definitions (E:\third_party\amd-pal, gfx9 chip headers, MIT; the same source as the fixed
  state) have the four sampler words field by field: clamp x / y / z, filter mode, maximum anisotropy, depth compare
  function, minimum / maximum level of detail, level-of-detail bias, magnify / minify / z / mip filter, border colour
  type and pointer.
- Public D3D12: a sampler known when the shader is compiled is a STATIC SAMPLER of the root signature; a root signature
  cannot be changed after it is made; a list has one sampler heap at a time (the program's own).

## Reading (inference, to be measured)
On the Windows console the shader compiler knows the root signature the shader is compiled against, and writes that
root signature's fixed sampler INTO THE CODE as four constant words. At run time the program does not need the root
signature to carry it, and the root signature it names for the pipeline is "mostly another shader's". So for such a
shader the truth about the sampler is in its own code, not in the root signature object.

## Flow
P1  The program hands over the pixel program (slot 57 finished code; the same program inside a container at slot 86).
    Its code puts four constant words into four registers and samples a texture with them.
W1  [weave, new] At the sample: the four registers were last written by moves of constants on every way -> the four
    words are known when the shader is written. Read them with AMD's public field definitions into the public sampler
    description (address modes, filters, anisotropy, compare, level-of-detail range and bias, border colour).
    Anything not carried (a border colour by pointer, a field with no public twin) -> refused with its reason.
W2  [weave, new] The PC shader names that sampler as "code sampler k" (a sampler register in a space of the weave's
    own, after the program's fixed samplers).
W3  [weave, new] WHERE THE SAMPLER LIVES ON THE PC - two ways, see below.
P2  Draw: the program sets its root signature, its table, the pipeline, and draws.

### Way A - in the PC root signature (Windows' own place for such a sampler)
The pipeline gets a PC root signature of its own: the program's (as the weave already makes it) plus its code samplers
as static samplers. Made once per (program root signature, set of code samplers).
Honest cost: D3D12 wants the pipeline's own root signature set on the list. The program set ITS root signature and
root arguments; when it sets such a pipeline, the weave has to set the pipeline's root signature on the PC list and
hand it the same root arguments again. That means the weave remembers each list's root arguments (it sees every one
of those calls already). It is bookkeeping inside the weave's list answers, not a correction afterwards - but it is
new machinery.

### Way B - only if the measurement allows it: the root signature made with them from the start
If the measurement shows that the program's code samplers are a small fixed set, or always equal one of the fixed
samplers some root signature of the program carries, a simpler way may exist (to be seen after the measurement; not
designed now).

Not a way: putting weave samplers into the program's sampler heap (the heap is the program's memory, its own numbers).

## To measure first (ONE single measuring run, first way on, draws held; needs ExCorvus's word)
1. For each drawn pipeline whose pixel or vertex program has a way-4 sampler record: how many fixed samplers its root
   signature object has, and their registers.
2. At each sample with a sampler from no table: which instructions last wrote the four registers (one-word moves of
   constants? two-word moves?), and the four words. (Local log only; FINDINGS gets prose and counts.)
3. Over all programs written in the run: how many different four-word samplers there are, and how many programs use
   each.
4. The same run with the pass in "list everything" mode for the drawn pipelines, so that one run names every step not
   carried instead of one per run. (Offered to ExCorvus, not yet answered.)

## Open, to establish from a public source (not guessed)
- How the chip fills the upper half when a 64-bit move takes the one constant word after the instruction (zeros or the
  sign). Matters only if the sampler's words are written by 64-bit moves (measurement 2 shows). The public texts could
  not be fetched tonight (bot wall / 404); try again another way.

## MEASURED (run 05:31, run-20261129-053158, single measuring run, first way on, draws held; raw: Temp sampler_run_0531.txt)
ExCorvus: "yes it seems right" (the flow), "go ahead" (the run).
- Pipeline 2 (drawn with): pixel program, one sample with a sampler from no table. Its four words: word 0 and word 1
  each written by a one-word move of a constant, words 2 and 3 by ONE two-word move of a constant (lower half = the
  constant, upper half = its filling). The constant's top bit is 0, so zeros and sign filling give the same: word 3 = 0.
  (So for a constant with a clear top bit the upper half IS known; only a set top bit leaves it open.)
- The words read with AMD's public sampler-word fields (gfx10_sq_ko_reg.h, SqImgSamp..., Temp fixed_state\samp.py):
  clamp x / y / z = 0 (wrap), maximum anisotropy code 2 (4 times), anisotropy threshold 1, compare function 0 (never =
  no comparison), minimum level 0, maximum level 3072 (/256 = 12.0), bias 0, magnify and minify filter 3 (anisotropic
  bilinear), mip filter 2 (linear), mip-point-preclamp 1, performance-mip 8, border type 0, word 3 all 0.
- The same shader's note: fixed sampler "number 2 at register 14".
- Four pipelines in this run have this program with this sampler. THREE name a root signature object with 0 fixed
  samplers; ONE names a root signature object with 22 fixed samplers, whose #2 is: register s14, space 1, filter 0x55
  (anisotropic), address wrap / wrap / wrap, anisotropy 4, compare 1 (never), border 0, levels 0..12, bias 0.
  = FIELD FOR FIELD the four words in the code, and the note's "number 2, register 14" is that object's fixed sampler
  #2 at s14.
- So, measured for this sampler: the shader was compiled against a root signature with fixed samplers, the compiler
  wrote fixed sampler #2 into the code as the chip's four sampler words, and at run time the program names root
  signature objects that mostly do not carry it. The truth about the sampler is in the code (and equals what the
  note names in the one root signature that has it).
- Overall count in this run: 1 different self-made sampler (4 programs, 4 pipelines). LIMIT: only pipelines that got
  as far as having their programs written are counted (most are refused earlier on fixed state).
- Decoder note: samp.py prints MipFilter=6 for word 2 (its field widths for the last fields overlap); by hand: bits
  26-27 = 2 (linear), bit 28 = 1.

## What follows for the flow
- W1 holds as written: read the four words by AMD's public fields into a public sampler description. Checked once
  against a real public description (the 22-sampler object's #2): they agree.
- W3: Way A stays the way (the pipeline's own PC root signature = the program's + its code samplers as static
  samplers; at the draw the weave puts that root signature on the PC list and hands on the arguments the program set).
  In the measured frame the program sets the pipeline (list slot 25) BEFORE the root signature (34) and the table (36),
  so the moment to settle it is the draw, where everything is known.
- Way B (a simpler way) did not show: the root signature objects the pipelines name differ (0 or 22 fixed samplers),
  and a PC root signature cannot be changed after it is made.
- Small, certain: in the pass, the upper half of a two-word constant move is 0 when the constant's top bit is clear.

## BUILT (ExCorvus: "build it this way"; ~05:50; 27/27; UNCOMMITTED; no run yet - ask first)
- shader_pc: PcShaderInput::code_sampler_space (replaces the wrong fixed_sampler_space guess); a sample whose sampler
  comes from no table and whose four words are all constants of the code is written against sampler register k of
  that space (PcCodeSampler::constant / pc_register; equal words share a register); otherwise refused as before.
  Two-word constant move: upper half 0 when the constant's top bit is clear, else 'not known'.
- d3d12_xs first_way: read_code_sampler (four words -> D3D12_STATIC_SAMPLER_DESC by AMD's public fields; tuning
  fields left out, others refused), root_with_samplers (the program's PC root signature blob, kept in
  Wrap::layout_pc_blob, read again + the samplers added -> a PC root signature of the pipeline's own; cached per
  (PC root, samplers); told to the Windows check), try_make: vertex samplers in space parameters+1, pixel in
  parameters+2; Kept::pc_root holds the own root signature for the drawing step. bindings_against_signature lets
  such a sampler pass (space past the program's).
- NOT built: the draw (set the pipeline's own root signature on the PC list and hand on the program's arguments);
  draws with kept pipelines are still held.
