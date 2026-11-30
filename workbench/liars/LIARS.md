# What the "liars" are: the program's own small textures (read in the executable, 2026-11-29)

Read-only reading of `game_scarlett_master.exe` (addresses relative to the image base). Nothing was run, nothing in
the repository or the game folder was changed. Scripts and raw disassembly are in this folder (`fn_*.txt`,
`descsites.txt`, `refs.py`, `reach.py`, ...).

Marks: **MEASURED** = read in the executable at the address given. **INFERRED** = my conclusion, with the reason.

---

## (a) Summary in plain words

At start-up the program makes its own set of "stand-in" textures, in one place (one function). Each is one single
pixel, filled with a fixed colour the code writes itself: white, white but fully see-through, black, see-through
black, middle grey, a "flat surface" colour (the neutral value for surface-detail textures), and for single-number
textures a plain zero, a plain one and an "all bits set" pattern. It makes the same stand-ins again in every shape a
shader can ask for: flat, as a volume, as a cube, as a stack of six, as a stack of twelve cube faces, as a stack of
two. It also makes one 256-pixel-wide line that is completely white, a one-pixel drawing target and a one-pixel depth
target.

These are not pictures and not tables. They are what the program hands to a shader when a material has no real
texture in a slot. The code shows it directly: "if this material has no texture here, use the flat-surface one".
The program keeps them by number in a list of globals, and for the most used ones it also keeps the position of
their view in the big table of views, because shaders look textures up by that position. White and black are used
by more than a hundred places in the program each.

So the descriptions do not lie about the memory: a one-pixel volume really is a volume of one pixel. What they do
not say is the ROLE. The shape is there only because a shader that expects a volume must be given a volume, even
when there is nothing to show. The "lie" is in reading the shape as the purpose.

The second finding is about the layout number. The program does not ask the layout library because it does not
know a format (that is how our notes describe it today, and that is wrong). It asks on purpose: almost every
texture the program makes itself is marked "let the library choose the arrangement". When the library gives no
answer, the program writes no number of its own: the field keeps whatever happened to be in that piece of memory
before. The "0" seen in the runs is very likely such a left-over, not a value of the program. Only for volumes does
the program step in: if the field is still empty when it asks for the size, it puts in the archive textures' number
(0x105) itself.

The other small ones: the 128-wide one-line textures are curves the program computes itself (26 of them, 128
points each). The 33 x 33 x 33 volumes are made empty, as drawing targets, to be filled later on the graphics
side. The 128 x 72 one with seven levels is the program's own "no arrangement" kind (0x100). Where the 17 x 17 x 17
volume, the 256 x 128 and the 1280 x 720 ones are made was not found.

---

## (b) The answers

### 1. Who makes the one-pixel textures, what is in them, and what they are for

**The maker.** fn 0x5bfe430 (called once, from fn 0x374f390 at 0x3750bb2) — **MEASURED**. Its counterpart that lets
them all go again is fn 0x24937f0 (it reads and clears the same globals in a row) — **MEASURED**.

**How it describes them.** fn 0x501f4a0 fills the program's 16-byte texture record (the part the description is
later built from, record +0x38): width +0, height +2, depth/slices +4, shape byte +6, format +7, **layout byte +8**,
class +9, levels +0xa — **MEASURED** (stores at 0x501f4ba..0x501f4d9). fn 0x5bfe430 calls it with width 1, height 1,
one level, class 0 and **layout byte 0xff** every time (e.g. `mov bpl, 0xff` at 0x5bfe4ab, stored to the argument at
0x5bfe4d1) — **MEASURED**.

**How it creates them.** Each one through fn 0x34beb0 (entered by the jump at 0x5204e60): first argument a 64-bit
constant (handed on to fn 0x501f330 with the new record; **INFERRED**: a name hash), then the record, then a
pointer to the pixel data, flags 8 — **MEASURED**. With flag 8, fn 0x34beb0 makes the view at once through
fn 0x501f530 (0x34c009 / 0x34c0b4), and if that returns 0 it hits a breakpoint at 0x34c0bd — **MEASURED**. Inside,
fn 0x193de10 takes the path "data given": builds the description (0x193df0d, asking allowed), asks for the size
(fn 0x51fbdd0 = jump to fn 0x343e80), takes memory from the program's allocator (fn 0x2474690) and has the layout
library's "computer" copy the pixels in (fn 0x16f7100) — **MEASURED**. So these textures are memory plus a
description, with no resource object; their only view is the one made from an address at device slot 70
(**INFERRED** from the path, agrees with FINDINGS "How the game makes a texture").

**What is in them (pixel words written by the code, 0x5bfe5c9..0x5bfe612, 0x5bfeca9, 0x5bfecdb, 0x5bff077)** —
**MEASURED** values; the colour names are **INFERRED** from the public byte order of the formats (red, green, blue,
alpha):

| made at | shape | format | pixel | kept at global |
|---|---|---|---|---|
| 0x5bfe70d | flat | 28 | white | 0x9f361d0 |
| 0x5bfe74f | flat | 28 | white, alpha 0 | 0x90c7260 |
| 0x5bfe799 | flat | 28 | black | 0xa958670 |
| 0x5bfe7e0 | flat | 30 (whole numbers) | black (0,0,0,255) | 0x90a2e70 |
| 0x5bfe82a | flat | 28 | all zero | 0xa92da38 |
| 0x5bfe86c | flat | 28 | middle grey | 0x87703c8 |
| 0x5bfe8b6 | flat | 41 (one float) | 0.0 | 0x876a850 |
| 0x5bfe8f8 | flat | 41 | 1.0 | 0x8fcfa08 |
| 0x5bfe94a | volume 1x1x1 | 28 | white | 0x9dd6f30 |
| 0x5bfe994 | volume 1x1x1 | 28 | black | 0x8fcfc38 |
| 0x5bfe9de | volume 1x1x1 | 28 | all zero | 0x8406210 |
| 0x5bfea28 | flat | 28 | flat surface (0x80,0x80,0xff,0xff) | 0xa958678 |
| 0x5bfea72 | flat | 41 | all bits set (as a float: not a number) | 0x8fcfc40 |
| 0x5bfeb8b | flat, no data, flags 0x28 | 28 | (drawing target; clear value 1.0) | 0x75eac68 |
| 0x5bfebc9 | flat, no data, flags 0x48 | 20 (depth) | (depth target) | 0x75eac70 |
| 0x5bfed84 | cube (shape byte 2, 6) | 28 | all zero | 0x8618328 |
| 0x5bfee03 | stack of 6 (shape 1, 6) | 28 | all zero | 0x8f02a70 |
| 0x5bfee4b | cube | 28 | white | 0x8769d40 |
| 0x5bfeecb | stack of 6 | 28 | white | 0x75eac58 |
| 0x5bfef5a | cube stack (shape 2, 12) | 28 | white | 0x75eac60 |
| 0x5bfefd7 | cube stack (shape 2, 12) | 28 | all zero | 0x855a518 |
| 0x5bff059 | stack of 2 | 28 | flat surface, twice | 0x87703a8 |
| 0x5bff243 | one line, 256 x 1 (shape 0) | 29 (sRGB) | 256 x white | 0x75eac78 |

The 256-wide line: the code fills its 1 KiB with all bits set unless fn 0x4df8950(-1) is true; fn 0x4df8950 is
`ecx == 0`, so with -1 it is false and the line is white; the other branch would be all zero (fn 0x24937d0 = clear)
— **MEASURED** (0x5bff05e..0x5bff071, 0x5bff330). So it is not a ramp.

The two one-pixel targets are handed on at once to fn 0xcc2840 and fn 0x14a6630, results kept at 0x75eac80 and
0x75eac88 — **MEASURED**; what those objects are was not read.

These match, kind for kind, the start-up views listed in the brief (flat 1x1 in 28/30/41, volume 1x1x1 in 28,
1x1x6 in two view kinds, 1x1x12, 1x1x2, 256 x 1 in 29) — **INFERRED** (same descriptions, same moment).

**What they are for.**
- After making them, the program turns six of them into **view positions**: `(view address − [0xa943aa8]) >> 5`,
  kept at 0x8770140 (white), 0x8d7ab78 (white alpha 0), 0x876e0f0 (black), 0x8420ab0 (all zero), 0x8d7aa58 (stack
  of 6, zero), 0x8770144 (flat surface) — **MEASURED** (0x5bff24f..0x5bff303). The shift by 5 is the 32-byte view
  size (DESCRIPTORS C.1); **INFERRED**: these are the numbers shaders use to find a view in the table.
- fn 0x39c50 at 0x39ff0..0x3a015: "if the material's texture pointer is empty, write the flat-surface view
  position (0x8770144), else the texture's own view position" into the record it builds — **MEASURED**. The same
  function writes the white position (0x8770140) at 0x39fe7. fn 0x1da080 at 0x1da1b0 takes the white texture when a
  flag is set — **MEASURED**. fn 0x35e2060 at 0x35e2196 and fn 0x50ec650 broadcast the black position into four
  lanes of a constant block — **MEASURED**.
- Readers: white (0x9f361d0) 134 references in 93 functions, black (0xa958670) 192 in 116, all-zero (0xa92da38) 66
  in 31, flat surface (0xa958678) 40 in 31; the rarer ones (cubes, stacks, the line) 1 to 4 readers each —
  **MEASURED** (`refs.py` output).
- So: what a shader gets when nothing real is bound is one of these, chosen by the colour that does "nothing" for
  that slot (white for a multiplier, black/zero for an addition, flat surface for surface detail) — **INFERRED**
  from the colours and the fallback code above.

### 2. The answer of XGSuggestSwizzleMode: where it goes, who reads it, and what the program would have written

**Correction of the premise.** The call is not made because the format is unknown. In fn 0x4ecc940 the byte tested
against 0xff at 0x4eccb28 is `r11b`, loaded at 0x4eccad7 (or 0x4ecccf8) from `[rdx+8]` = the record's **layout byte**
(record +0x40), which overwrites the format held in r11 before — **MEASURED**. The rule in fn 0x4ecc940 is
(**MEASURED**, 0x4eccad7..0x4eccc9d):
- layout byte 0 → +0x2c = 0x100 (written even when asking is not allowed);
- layout byte 0xff, flags & 0xe0 = 0x80 and shape byte 1 → 0x102, no question;
- asking allowed (4th argument) and record byte +0xc has 0x10 → 0x10a;
- asking allowed, record byte +0xc has 8 → nothing written;
- layout byte 0xff otherwise → `XGSuggestSwizzleMode(description, 0, &description+0x2c)` at 0x4eccca2, then a jump
  to fn 0x4e9b660;
- any other layout byte → `0x100 | layout byte` (0x4eccb32..0x4eccb3c). This is where the archive textures' 0x105
  comes from: their record carries layout byte 5 (**INFERRED**, consistent with FINDINGS 2026-11-29).

fn 0x4e9b660 stops the program only for the four device-lost codes (MAP.md 2.1); a "not implemented" goes back
unnoticed — **MEASURED** by MAP.md, consistent with the runs going on.

**When nothing is written.** The description sits on the caller's stack and is not cleared first:
fn 0x193de10 (block at rsp+0x90, built at 0x193df0d), fn 0x501f530 (block at rsp+0x48; the stack clears in the
function are rsp+0x20..0x47 and the block at rsp+0x80; no direct store to rsp+0x74, the +0x2c field, was found),
fn 0x4ecc510 (block at rsp+0x98; only the view block rsp+0x50..0x8f is cleared) — **MEASURED**. So after an
unanswered question +0x2c holds whatever was in that stack slot. **INFERRED**: the "0x0" seen at slot 70 for the
stand-ins is such a left-over (a fresh stack at start-up is mostly zero), and an asked texture can also show a stale
number such as 0x105 left by an earlier description at the same stack place.

**Who reads +0x2c in the program.** Two twin size functions, fn 0x343e80 at 0x3440f1 and fn 0xabfae0 at 0xabfd51:
`if type == 4 and +0x2c == 0 then +0x2c = 0x105`, right before asking the device for the size (device slot 25) —
**MEASURED**. In all the texture functions read (0x193de10, 0x4ecc510, 0x501f530, 0x4ecc940, 0xc4b030, 0x16f7100,
0x343e80, 0xabfae0) there is no other read of +0x2c — **MEASURED** for those functions; not an exhaustive scan of
the whole image. Otherwise the number only travels on, to the layout library and to the device (slots 25, 70, 133).

**What differs for 0, 0x100, 0x105 in the program's later steps.** In its own code: only "volume and 0 → becomes
0x105" before the size question. The rest is decided by the libraries and the device, which on the Windows console
read the number — **MEASURED** absence in the functions above; meaning **INFERRED**.

**Which number the program itself would have written.** For the stand-ins: none. Their makers set 0xff on purpose
for ordinary formats (28, 30, 41, 29, 20, 10), so the program means "the library decides". Had the byte been 0, it
would have been 0x100, as for the 128 x 72 texture, whose maker passes 0 (fn 0x5b1b510: `xor edi, edi` at 0x5b1b5b2,
layout argument `dil` at 0x5b1b683) and which the runs show with 0x100 — **MEASURED**. Its own fallbacks when it
does not ask: 0x102, 0x10a, and 0x105 for volumes still empty at the size question — **MEASURED**.

**How common the question is.** Of 540 calls of the record filler fn 0x501f4a0, 338 pass a fixed 0xff as layout
byte, 200 pass a register (value not followed), 2 not determined — **MEASURED** (`descsites.txt`). So nearly every
texture the program makes itself is marked "let the library choose", not only the small ones — **INFERRED**.

### 3. One-pixel textures described as volumes, cubes, stacks: any special treatment?

- No size-1 test in fn 0x4ecc940, fn 0x343e80, fn 0x34beb0, fn 0x501f4a0, fn 0x193de10 (start), fn 0x4ecc510 —
  **MEASURED** for those functions. Small textures (estimate ≤ 0x80007 bytes, no "tiled" bits) ask for the size
  with 4 KiB alignment (fn 0x343e80 at 0x34410a), but that is any small texture — **MEASURED**.
- A cube is not a kind of description: block A says type 3 (flat) with 6 or 12 slices for both cubes and stacks
  (fn 0x4ecc940: shape byte 1 and 2 both give type 3) — **MEASURED**. The cube exists only in the view. In
  fn 0x34beb0 the view kind is picked from the shape byte and the slice count: shape 1 → 0x40, or 0x60 with
  slices > 1; shape 2 → 0x80, or 0x90 with slices > 6; shape 0 → 0x20 / 0x30; shape 3 → 0xa0 (0x34c06b..0x34c13f)
  — **MEASURED**; that 0x80/0x90/0x60 become the public view kinds cube / cube stack / flat stack is **INFERRED**
  from the runs (9 / 10 / 5).
- The same memory is viewed in two kinds by the program: fn 0x4ecc510 (per-level views, reached from fn 0x555eb70)
  views a cube with 7 or more slices as a flat stack (view kind 5, 0x4ecc572..0x4ecc586 → 0x4ecc758) and a cube of
  6 as a cube (kind 9) — **MEASURED**.
- **INFERRED**: the shapes are there because the public D3D12 rules require the view kind to match what the shader
  declares and the resource kind to match the view. A one-pixel volume is a real volume, just of one pixel; nothing
  in the program treats it as anything else.

### 4. The 17³ / 33³ format-10 volumes and the 256 x 1 / 128 x 1 lines

- **256 x 1, format 29**: one of the stand-ins (fn 0x5bfe430 at 0x5bff20b / 0x5bff243), all white — see 1.
  **MEASURED**.
- **128 x 1, format 65**: fn 0x1dda8b0 (no direct caller; reached from a piece at 0x5bddba1) computes 26 of them
  (loop to 0x1a at 0x1ddaa04). Each: 128 points of fn 0x528ef00(object, curve number, x), x stepping by 1/127 from 0,
  times 256, at most 255, as one byte (0x1dda933..0x1dda964), created through fn 0x34beb0 with flags 8 and the old
  texture passed in, kept at object +0x208 + 8 x number — **MEASURED**. **INFERRED**: curves baked into one-line
  textures so a shader can read a curve by position.
- **33 x 33 x 33, format 10**: fn 0x1ca1d60 describes it (volume, one level, layout 0xff) and creates it without
  data, flags 0xa8, through fn 0xcc2520 → fn 0xcc2780 → fn 0x34beb0, then fn 0x1647200 — **MEASURED**. fn 0x59abda0
  calls fn 0x1ca1d60 thirteen times — **MEASURED**. **INFERRED**: thirteen empty volumes the program fills itself on
  the graphics side (no file, no CPU pixels); what fills them was not read.
- **17 x 17 x 17, format 10**: no maker found among the fixed-number calls of fn 0x501f4a0. Not found.
- **256 x 128 format 61, 1280 x 720 format 67**: not found either (fn 0x33a78b0 makes a 256 x 128, but in format 28,
  layout 0xff).

### 5. What the program expects back for these

- fn 0x501f530 must return non-zero for a flag-8 texture, else breakpoint at 0x34c0bd — **MEASURED**. What makes
  fn 0x501f530 return 0 was not read. (DESCRIPTORS B.1: the slot-70 wrapper fn 0x4ecc800 returns nothing from the
  device; the view is only flushed from the cache.)
- XGSuggestSwizzleMode must write +0x2c; the program writes no number of its own for flat ones, and for volumes
  only fills 0 with 0x105 at the size question — **MEASURED**.
- The six view positions (1) are computed once from the view address the program picked; every fallback that names
  them later reads that table slot. So whatever slot 70 writes at those six addresses (or does not write) is what
  every "nothing bound" read finds — **INFERRED** from 0x5bff24f..0x5bff303 and fn 0x39c50.
- The validity check fn 0x2478140 before creation is the program's own (width and height not 0, flag bits) and
  asks nothing of the system — **MEASURED**.

---

## (c) What the repository's docs say, and whether it agrees

- **docs/console-libs/xg-xs.md §1 and §2.1** say XGSuggestSwizzleMode is called "only for format codes the game's
  own format table does not know (the format byte is 0xff)". **Disagrees**: the 0xff test is on the record's layout
  byte (record +0x40), not the format (+0x3f); 0x4eccad7 reloads r11 from `[rdx+8]` before the test at 0x4eccb28.
  Its own table in §3 (row +0x40, "0xff is the fallback sentinel") and DESCRIPTORS.md B.2 ("when byte src[+8] is
  0xff") have the right byte.
- **xg-xs.md §2.2** "otherwise `format | 0x100`": **disagrees**, it is `layout byte | 0x100` (0x4eccb32).
- **xg-xs.md §2.1** "a failure answer stops the game by its own check": **disagrees** with MAP.md 2.1 (fn 0x4e9b660
  stops only for four device-lost codes), and the runs went on.
- **xg-xs.md §2.1** "the only reader ... is fn 0xabfae0 at 0xabfd51": **agrees, add** its twin fn 0x343e80 at
  0x3440f1 (the size function fn 0x193de10 uses through fn 0x51fbdd0).
- **texture_flow.md, last section** ("almost all one stand-in", "all with layout number 0x0 = asked and not
  answered"): **agrees**, with the refinement that 0 is a left-over, not a value. "256 x 1 and 128 x 1 (ramps /
  tables by shape)": the 256 x 1 is plain white; the 128 x 1 are computed curves. "17 x 17 x 17 = a table of
  colours by shape" is a label, not checked (maker not found).
- **FINDINGS 2026-11-28** ("the program asks the layout library to suggest the number, the library refuses, and the
  number stays 0"): agrees except "stays 0" — it stays whatever was there.
- **DESCRIPTORS.md C.2** null descriptors (fn 0x2478440, public slot 18, format R32_UINT) are a different thing
  from these stand-ins: those are empty views, these are real one-pixel textures with chosen colours.

## (d) One measurement to settle the most important open point

Open point: is the layout number seen at slot 70 for asked textures a left-over, and are the hundred-plus "one-pixel
volume" views the same three stand-ins viewed again and again?

One measuring run, answers unchanged:
1. In `weave/xg_xs.cpp`, `XGSuggestSwizzleMode`: before refusing, log the value already in `*mode` (the left-over),
   the description's type, width, height, depth, format and +0x30, and the image-relative return addresses of the
   first four frames (`RtlCaptureStackBackTrace`); frame 0 will be 0x4eccca7 or 0xc4b3d3, the next ones name the
   caller (fn 0x193de10, fn 0x501f530, fn 0x4ecc510 ...).
2. In `weave/d3d12_xs.cpp`, device slot 70, texture branch: for every view whose block A has width 1 and height 1,
   log the address at block B +0x28, block A +0x2c and the destination descriptor address minus the value of the
   program's global at image+0xa943aa8, shifted right by 5 (the view position); count distinct addresses.
Expected if the reading is right: the values in (1) vary or are 0 and match the +0x2c later seen for the same
texture in (2); the one-pixel volume views name three addresses (white, black, zero), and the view positions of
the flat ones equal the numbers the program stores at 0x8770140 / 0x876e0f0 / 0x8420ab0 / 0x8770144 (readable from
the program's memory after fn 0x5bfe430 has run).

## (e) Where I stopped, and why

- The view-kind table of fn 0x501f530 (0x674e26c) was not decoded; the match 0x80→cube etc. rests on the runs.
- fn 0xcc2840 / fn 0x14a6630 (what the one-pixel targets become) not read; 0x14a6630 is near the address of the
  runs' breakpoint (0x14a6390) but nothing ties them.
- The makers of the 17³ volume, 256 x 128 format 61 and 1280 x 720 format 67 were not found; the 200 call sites
  that pass the layout byte in a register were not followed.
- The 93 / 116 readers of the white and black stand-ins: two samples read (fn 0x39c50, fn 0x1da080); the rest only
  counted.
- fn 0xc4b030 (the variant builder, flag 0x10 path) only checked for its +0x2c writes, not read in full.
- What fills the 33³ volumes, and what fn 0x528ef00's curves are: stopped there, both lead into unnamed program
  logic with no answer near.
