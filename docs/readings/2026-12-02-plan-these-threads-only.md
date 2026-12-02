# Plan: letting the road to the card say "these threads only" (2026-12-02 evening; a plan, nothing built)

ExCorvus, asked whether this should be written as a plan before anything is built: "Yes, both" (the plan, and the
sound decoder's line first).

## What it is for

The installation's ray-tracing library asks the card, with every one of its dispatches, for a number of **threads**
of a shader, not for thread groups (the chip's switch USE_THREAD_DIMENSIONS; FINDINGS 2026-12-02, "the two
switches"). In the port start of 20:56 it asked for 1, 3, 6, 7, 16 and 29 threads of shaders whose thread groups are
32 and 64 threads: never a whole group. The public road the port takes to the card (D3D12, then Vulkan) starts whole
thread groups only. Until this evening the weave ran a whole group each time (32 or 64 threads for 1 to 29 asked);
since this evening it holds those dispatches (nothing run). Both are wrong. The console and the PC are the same kind
of machine and the card has the switch; the road lacks the word.

## Which call, which answer, where the weave sits

- **Which call:** the dispatch in the Windows console's form (list slot 80) when its switch says "threads".
- **Which answer:** the same threads do the shader's work on the PC's card, and no others.
- **Where the weave sits:** it hands the dispatch on and says how many threads are meant. It does none of the
  shader's work and changes nothing in the shader's code.

## How, in four pieces

1. **The shader learns to ask "am I meant?"** In the fork, where the card's shader is written from a calculating
   shader (dxil-spirv), the written shader begins with one question: is this thread's place in the whole dispatch
   below the count that was asked, in each of the three directions? If not, the thread ends at once and does
   nothing. A dispatch that asks for whole groups sets the counts to "all", and every thread is meant.
2. **The counts reach the shader with each dispatch.** In the fork (vkd3d): three numbers handed to the shader
   together with the dispatch. vkd3d already hands small numbers to shaders at each call for other purposes; which
   of its ways fits here has to be read in the fork before building, and is the one open design point.
3. **The weave tells the fork the counts.** One more function offered by the fork's graphics library, next to the
   three it already offers the weave (for heaps and textures on the program's memory): "the next dispatch on this
   list means so many threads".
4. **List slot 80 uses it.** Instead of holding a part of a group, the weave names the counts and starts as many
   whole groups as cover them (one group for 7 threads of 64; two for 70).

## What is checked without the game, and what only a start shows

- Without the game: the fork builds; the door's own test still says "all as expected"; the shader written with
  the question in it is valid by Khronos' checker.
- Only a start by ExCorvus shows: that the library's dispatches run, what the library does after them, and whether
  the device stays.

## What is deliberately not in it

- **The second switch (32 lanes side by side).** The road has a word for that; it is a step of its own, after.
- **The program's own dispatches.** They come as thread groups already and stay as they are.
- **The drawing stages** of the fork's head. This is built on the port's state (the branch `port-notes`), plus
  this, so nothing else moves.

## To be read before building

- In AMD's published source and tables: which threads of a group the card starts when fewer than a group are
  asked. My reading is "the first ones in each direction", by the switch's name and the function's parameter
  ("thread groups (or threads) to launch"); I did not find it written out, and it decides the question in piece 1.
- In the fork: how vkd3d hands small numbers to a calculating shader with a call (piece 2).

## The two readings, done the same evening (ExCorvus: "Yes, read both"; nothing built)

**1. Which threads the card starts when fewer than a group are asked: the first ones in each direction.**
Read in the open source of AMD's Vulkan driver for Linux (Mesa, `src/amd/vulkan/radv_cmd_buffer.c`, the function
that prepares a dispatch; the tree's head of 2026-12-02, fetched by git into a scratch folder and deleted again).
That driver has a dispatch whose counts are threads ("unaligned") and prepares it in two ways that mean the same:

- with the switch USE_THREAD_DIMENSIONS and the counts in threads; or
- as whole groups, rounded up, with a second number for each direction, "NUM_THREAD_PARTIAL": how many threads
  of the last group in that direction are started, which it works out as the asked count less the whole groups
  before it. Its own comment: "If aligned, these should be an entire block size, not 0."

So a dispatch counted in threads starts the threads whose place in the whole dispatch is below the asked count,
in each direction, and no others. The question of piece 1 ("is this thread's place below the count?") is exactly
that. The same file confirms the second switch: it sets CS_W32_EN when the shader's "wave_size == 32".

Seen there too: that driver uses such dispatches for its own copying and clearing work, one thread per element
(`radv_unaligned_dispatch(cmd_buffer, count, 1, 1)`). The installation's ray-tracing library asks in the same shape.

**2. How the fork hands small numbers to a shader with a call: two ways, both already there.**
Read in the fork at the port's state (`libs/vkd3d/command.c`, where a list brings its root parameters up to date
before a draw or dispatch): the numbers a program sets as root constants reach the shader either as push
constants (written with the call) or, when the root signature is marked for it, as one small block of constants
written fresh for each call. And the fork's shader stage already takes switches for a single shader from vkd3d
(its "quirks"), which is how the question of piece 1 can be switched on for calculating shaders only.

So piece 2 needs no new kind of road: three more numbers behind the root parameters, in whichever of the two ways
the shader's root signature uses. **Still to be settled while building:** whether there is always room for three
more numbers in the first way (it has an upper size), and what is done where there is not.

## Piece 1, built and checked without the game (ExCorvus: "write carefully. we get there")

In the fork's shader stage, on a branch `port-threads` made from the port's state (dxil-spirv eb56768a; nothing of
it is in the port, and vkd3d does not ask for it yet). A calculating shader can be written with the question in
front of its work: the work becomes a function of its own, unchanged, and the entry compares the thread's place in
the whole dispatch with three counts that come as root constant words, and calls the work only below them. It is
off unless asked for, so every shader the port has today comes out as before.

Checked: the fork builds; the door's own test says "all as expected", with one more case - one of its shaders
written with the question, which has to hold the call of its work and the thread's place - and Khronos' checker
finds that shader valid. Not checked, and not checkable without the card: that the right threads then do the work.

Pieces 2, 3 and 4 are not begun.

## Piece 2, read and laid out before any of it is written (ExCorvus: "Yes, piece 2")

Read in the fork on the branch `port-threads` (`libs/vkd3d/state.c`, `libs/vkd3d/command.c`,
`libs/vkd3d-shader/dxil.c`). What a call brings to a shader is one block, laid out once for each root signature:
first the addresses of the root views, then the program's own root constants, then one number for each descriptor
table. The fork writes that block in one of three ways, by what the card and the root signature allow: with the
call as push constants, with the call as "push data", or as one small block of constants written fresh.

What piece 2 changes, and nothing else:

1. **Three more numbers at the end of that block**, for every root signature: "threads meant, across, down, deep".
   The block's size grows by 12 bytes. Where it then no longer fits the card's limit for the first way, the fork
   already switches that root signature to the third way by itself; that check stands right behind the place.
2. **The shader stage is told where they are**, for calculating shaders only, and the switch of piece 1 is turned
   on for them. Drawing shaders are told nothing and come out as before.
3. **A list writes the three numbers before a dispatch**, in whichever of the three ways the block is written.
   They are "all" unless something else was named for that dispatch, so a dispatch that asks for whole groups
   starts every thread as before.
4. **One array that holds the block grows by three places**, so a root signature that already fills it to the
   end still has room.

What can go wrong, and how it is caught: a calculating shader that is not told "all" before a dispatch would start
no thread at all. So the numbers are written wherever the block is brought up to date for the calculating side,
and marked as "to be written again" wherever the fork already marks the rest of the block that way. The fork's
own small calculating shaders (its clears and copies) are not written by this shader stage and are not touched.

Checked without the game after it: the fork builds, the door's test, Khronos' checker. The first real check is a
start by ExCorvus: every calculating shader of the port then carries the question, and if the numbers were
missing anywhere, calculating work would visibly stop.

## Piece 2, written as laid out and checked without the game (ExCorvus: "Yes, write piece 2")

In the fork on `port-threads` (vkd3d, local, not pushed; nothing of it is in the port): the block gets its three
numbers at the end, for every root signature; calculating shaders are told where they lie and get the question of
piece 1; a list writes the numbers in each of the three ways the block is written, marks them "write again"
together with the rest of the block, and sets them back to "all" after a dispatch that named fewer. One array is
three places longer. Nothing names fewer than "all" yet: that is piece 3.

One thing came up while writing and is in it: with one of the three ways (descriptor heaps) the block cannot move
to a uniform block when it grows too large, so there the numbers are added only while the block stays within the
size that is always available; a root signature without them gets shaders without the question, and a line says so.

Checked: the fork builds; the door's own test says "all as expected"; Khronos' checker. None of these can see
whether the numbers reach a shader. With this piece alone in the port, every calculating shader would carry the
question and be told "all", so a start should look exactly as before; if the numbers were missing anywhere,
calculating work would stop. That start is the first real check of this piece.

## What it costs

One comparison at the start of every thread of every calculating shader the fork writes. That is work in the
card's shader, not in the program's calls.
