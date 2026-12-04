# What the original executable asks of `chad.dll` (measured)

Every statement below was read from the image's own code. RVAs are image-relative (image base 0x140000000) and
name functions, never bytes. No game data is reproduced here.

Tooling: the private map (`exe_map.py func`, `callers`, `jmpref`, `ptrref`, `dataref`) for the call sites and the
thunk chains. Nothing here comes from a boot: the module has not been run in the weave.

**Correction (2026-11-27): 0 is success, not failure.** Sections 2, 3, 4 and 6 below called an answer of 0 "failure"
and the skeleton that answered 0 everywhere "honest". In the image 0 is success at every call site (the connect
wrapper turns 0 into "channel open", the activate wrapper counts 0 as a started stream, submit reads its answer only
after 0). So the skeleton told the image that the channel was open, streams were started and pages were taken
while nothing answered. The weave's chad answers the channel, the streams and the round trip now
(weave/chad.cpp). Read since (in the image): XDspActivate is called as (channel handle, a 0x1c-byte description,
where the stream's status block pointer goes = stream +0x68, where the stream handle goes = stream +0x70); the
wrapper turns 0 into a running number kept at stream +0x60. A submitted stream waits (state 5, fn 0x4e5acc0 at
0x4e5ad47) until the status block's dword +0xc is 0 and its dword +4 equals the completion number of its submit;
then the image takes the answer page in four 0x400-byte quarters. What chad computes on a page is not read.

**Correction (2026-12-04): chad is the XDSP of Microsoft's public documentation.** The five functions are documented
on docs.xbox.com (the XDSP overview, its pages on single-stream convolution and impulse response reduction, and the
XDspAudio reference; read 2026-12-03, public, no sign-in): the Xbox Series X|S hardware's convolution reverb, with
forward and inverse Fourier transforms besides. In the documentation's words, what the image passes:

- **Connect** (section 4): argument 1 is the client's memory for every input and output page (the ring), 2 its size,
  3 the seconds of impulse response of all streams together (24, or 30 in the other choice; the "sample pool" of
  10 or 30 MiB is the room for them), 4 the maximum number of streams (0x80 = 128), 5 the maximum number of channels
  (1). Sections 4 and 6 below called argument 3 "maximum streams" and 4 and 5 unknown constants.
- **Activate** (section 2): the 0x1c-byte description is the activation parameters: process type (1, convolution),
  options (0), frames per block (0x400), channels (1), the impulse response's length in floats (0x23800, 0x28800,
  0x30000 in the starts of 2026-12-01: 71, 81 and 96 blocks of 2,048 floats), and the impulse response itself, given
  as frequency values (real and imaginary in pairs). The documentation does not say how a block's values are packed.
- **Submit** (section 5): the two floats are the begin and end of a ramp the output block is multiplied by; then the
  input page, the output page, and a multiplier used only by forward Fourier streams (0 here). The out dword is the
  command's sequence number. Submitting only queues; the hardware works beside the program.
- **The status block:** +0 the last command taken, +4 the last finished, +8 the first failed (0: none), +0xc the
  result. The image waits for +4 and +0xc (as read on 2026-11-27).

- **Nobody reads an answer page right after the call** (read 2026-12-04 in the program, read-only; section 5 said fn 0x43b2a40 and fn 0x43b3980 copy out at once, which is wrong): fn 0x43b2a40 sets its stream's state +0xa8 to 5 and keeps the sequence number at +0x78; on a later pass, in state 5, it goes on only when the status block's +0xc is 0 and its +4 equals +0x78. fn 0x43b3980 (one to four blocks of 0x400 frames, only when its object's +0x20 is 2) copies each block into an input page, submits it with the handle at +0x38 and keeps the sequence number at +0x40; it reads no output page. So the program waits for the hardware, as the documentation says it must.

**Correction (2026-12-04, later): the program asks a forward Fourier stream, and its reverbs' impulse responses are
made of its answers** (read in the program, read-only, with `measure/pe_image.py`; section 2 had left the description
of fn 0x43b3920 unread, and the weave's chad said the program never asks a Fourier stream, which is wrong). *Corrected
in the block after this one: the object can be filled through that stream, but the program fills it from its own
files, and no caller of the forward road was found.*

- **fn 0x43b3920** activates a stream with the description {forward Fourier transform (2), no options, 0x400 frames,
  1 channel, no impulse response} (16 bytes from the constant at 0x617ceb0, then 0 and a null pointer), the status
  block going to +0x30 and the handle to +0x38 of its object, the result kept at +0x28.
- **Its object** is an impulse response of 0x60 bytes. Its table is at 0x6682400; fn 0x13afa60 makes it for an owner
  of 0x2048 bytes, which keeps it at +0x2018 (fn 0x13af6e0 lists the owners by a 64-bit key). Slot 1 adds a
  reference (+8) and slot 2 drops one. Slot 3, fn 0x12cc750, starts it from state 0 or 5. It takes a number of
  floats per channel (+0x14) and the channels (+0x18), and sizes the buffer as those floats rounded up to 4 KiB,
  times the channels (+0x5c). Through fn 0x12cc7b0 it allocates the buffer from chad's sample pool (fn 0x12cc840,
  the allocator at 0x9aea4d8), zeroes it (+0x50) and sets state 1 (+0x20). Slot 5, fn 0x43b3980, copies one to
  four blocks of 0x400 frames from its caller into input pages and submits each one (both scales 1.0, no
  multiplier). Slot 6, fn 0x43b3cc0, steps the state:
  - in state 1, it activates the stream (fn 0x43b3920), reserves its pages and sets state 2;
  - in state 2, once the status block's result is 0 and its last finished equals the last submitted, it copies each
    new answer page, 0x1000 bytes (1024 floats), into the buffer, one after the other (+0x58 counts the floats), and
    hands the pages back;
  - a failure sets state 4.
- **fn 0x3b770**, the reverb's activation (section 2), takes such an object only in state 5 with a buffer, and only
  for a reverb that has none yet. It keeps a reference to the object (+0x88) and activates a convolution:
  {type 1, options 2 when the stream has 2 channels (deinterleaved) and 8 more when the object has 2 channels (a
  stereo impulse response), 0x400 frames, 1 or 2 channels, the impulse response's length = the buffer's size / 4,
  the impulse response = the buffer}. It is reached from fn 0x20cfaa0, which fn 0x7cf90 calls for a message 0x578
  carrying the object; the object's channels must match the reverb's. The client is connected for 1 channel
  (section 4), and the starts of 2026-12-01 asked 1.
- **So the impulse response the program hands to a reverb is a buffer of chad's own forward answers**, 1024 values
  for every 1024 frames given, joined end to end. Nothing read here reads the values themselves. The documentation's
  Fourier page agrees on the size: its sample fills each input with exactly the block's frames and steps its output
  buffers by the block's frames, and only mono is supported.
- **The starts of 2026-12-01** started three reverbs and no forward stream: the chad of that day logged every stream
  start up to the eighth. Those three impulse responses came in finished, not through chad's forward transform.
- **Not read yet:** what the program puts into each block it hands to slot 5 (that code is reached only through the
  table), and where an object is set to state 5.
- The reference page of XDspActivate names its library: **Chad.lib**.

**Correction (2026-12-04, later still): the impulse responses come from the program's own files; no caller of the
forward road was found** (read in the program, read-only, with `measure/pe_image.py`). The block above was read from
what the object can do, not from who calls it.

- **The rest of the object's table** (0x6682400): slot 7 (0x1046920) sets state 5, finished; slot 8 (0x294db10)
  answers whether there is a buffer; slot 9 (fn 0x1046930) copies a number of floats from its caller into the buffer,
  after those already there (+0x58), within its size (+0x5c); slot 10 (0x3425500) answers 0x400. The table ends there
  (0x6682458 begins another one).
- **Who makes the objects:** only fn 0x13afa60, each for an owner of 0x2048 bytes that stands for one impulse-response
  file, by the file's 64-bit key (+0x2028). The owners are made on demand (fn 0x13af6e0) and, at start-up, for a list
  of files (fn 0x5c18450, which marks them to be kept, +0x2041).
- **How an object is filled:** the owner's update (fn 0x5509970) moves the owner from its state 2 to 3, asks the
  program's loader for the file by its key (fn 0xf29110, the request kept at +0x2020), attaches the object to the
  request (fn 0x12a9660, at the request's +0x1c8; it is reached only from here) and moves the owner to its state 4.
  When the request says loaded (+0x1ec = 3), the owner goes to its state 5. The request's start (fn 0x12cc4f0, reached from fn 0x43d0a30) reads the header of
  each chunk (fn 0x4f13090) and starts the object (slot 3): the first chunk header's first dword as the count of
  floats per channel, the request's chunk count (+0x1d4) as the channels. The request's update (fn 0x1046810, in the
  request's table at 0x65f8360, calling fn 0x1046840) takes the chunks one after another: fn 0x1046980 copies up to
  0x4000 floats of the chunk into a staging buffer of 64 KiB, unchanged, and slot 9 copies them into the object. After
  the last chunk, slot 7 marks the object finished. The reverb (fn 0x3b770) takes it from there.
- **The forward road** (slots 5 and 6, with the stream of fn 0x43b3920) is reached only through the table. No call of
  it was found: none of the code that holds the object (the owners at +0x2018, the requests at +0x1c8, the reverbs at
  +0x88) calls slot 5 or 6, and among the program's calls through a table's slot 5 none passes a block count, a block
  size and a fifth argument the way fn 0x43b3980 takes them. The starts of 2026-12-01 agree: three reverbs started,
  and no forward stream.
- **So the frequency values reach chad as they are in the files.** They were made before the program runs; the
  documentation's page on impulse response reduction speaks of the IR transform tool that turns impulse responses
  from time into frequency values, with the reduction table. How a block of them is laid out, and how many values a
  block holds, is in the values themselves; no code in the program builds a block.

What the weave answers is in weave/chad.cpp and FINDINGS.md, 2026-12-04, "chad is the convolution reverb", "the
program builds its reverbs' impulse responses with chad's forward transform" (corrected), "the reverbs' impulse
responses come from the program's own files" and "chad tells the two readings of an impulse response apart".

## 1. What chad is, as far as the image shows

The executable imports **five** functions from `chad.dll`:

| import | import thunk (image RVA) |
|---|---|
| `XDspActivate` | 0x5f3fef0 |
| `XDspConnectWithMaximumStreamLimit` | 0x5f3ff00 |
| `XDspDeactivate` | 0x5f3ff10 |
| `XDspDisconnect` | 0x5f3ff20 |
| `XDspSubmitCommand` | 0x5f3ff30 |

They are the **audio co-processor's command channel**. The evidence is the order of the game's own audio bring-up
in fn 0x43ad8b0: it calls `CoInitializeEx`, then `AcpHal.dll!ApuCreateHeap`, then fn 0x43aec40 (which calls
`AcpHal.dll!AcpHalAllocateShapeContexts` and `AcpHal.dll!AcpHalCreate`), then fn 0x43aee50 (which calls
`xapu.dll!XApuConnect`), and only then fn 0x5b52510, which allocates the ring, allocates the sample pool, and calls
`XDspConnectWithMaximumStreamLimit`. Teardown runs the same order backwards in fn 0x43ada70 (fn 0x43ae950 →
`XDspDisconnect`).

What the game uses it for follows from the commands themselves (§5): 4096-byte blocks in, 4096-byte blocks out,
one handle per audio stream. In other words, block processing of audio on the co-processor, not synthesis of the
mix by the CPU.

What the letters "chad" stand for is **not established**: no string in the image explains the name, so this
document does not guess.

## 2. XDspActivate — live, through fn 0x11d4720 (call site 0x11d475d; first read as dead, corrected below)

The only call is inside fn 0x11d4750..0x11d4781, a 49-byte wrapper.

**Corrected 2026-11-27 (measure/console_libs.py):** this section first said the wrapper has no referrer at all and
is dead code. That is wrong. The wrapper is reached by one jump, at 0x11d4740, which ends a small function at
0x11d4720 that has no `.pdata` entry (so a search over the `.pdata` functions does not see it). That function picks
a record of 0x4c8 bytes at +0x488 of its first argument by the index in its second, rearranges the other arguments
and jumps into the wrapper. It is called twice: at 0x3b97e in fn 0x3b770 (which hands the address of the stream's
+0x70, uses the index at +0xac and keeps the result at +0x60) and at 0x43b3966 in fn 0x43b3920 (which hands the
address of +0x38 and keeps the result at +0x28). Those are fields that section 3 (+0x60, +0x70, +0xac) and section 5
(+0x38) read, so XDspActivate is live; whether a run reaches those two functions is not measured, and what the
arguments mean is still not read. The wrapper's shape, which holds:

- four register arguments; the wrapper passes the first two through and swaps its third and fourth before the
  call;
- result 0 = success: the wrapper increments a dword counter at 0x9aea514 and returns 0;
- any non-zero result is turned into -1 (0xffffffff) for its caller.

The counter at 0x9aea514 is read nowhere else in the image.

**Proposed PC behaviour:** a stream could not be started, because the meaning of all four arguments is unknown.
Keep answering 0 (failure) until a live call site exists to read the arguments from. The skeleton logs the four
values, which is what a future live site would need. (2026-11-27: the live sites exist, see the correction above.
Whether this proposal changes is ExCorvus's decision; nothing was changed in the weave.)

**Unknown:** everything except the register shape: what the four arguments are, and what a started stream is.

## 3. XDspDeactivate — fn 0x1165f80, call at 0x1165fd7

Chain: 0x1165fd7 → stub jmp at 0x1166010 → jmp at 0x1166020 → import thunk 0x5f3ff10 → `chad.dll!XDspDeactivate`
(the hop through 0x5f3ff10 added 2026-11-27; measure/console_libs.py).

Caller fn 0x1165f80..0x1166004 ("stop one stream"), itself called from fn 0x46030 and fn 0x161cc50. In order it:

1. cleans the sub-object at +0x98 (fn 0x1166050 → fn 0x1166110, which also touches the global at 0x9aea4d8);
2. resolves the DSP context through fn 0x4e5b020 and, if it exists, calls fn 0x1166030 with an index (dword at
   +0xac; fn 0x1166030 forms an address from it), the selector 1, and the dwords at +0x60 and +0x80 — that path
   lands in fn 0x1166090 and fn 0x1166150 and is the game's own bookkeeping, not a chad call;
3. calls `XDspDeactivate` with the qword at **+0x70** — but only if that qword is non-null and the dword at +0x60
   is **not negative**;
4. ignores the result, then clears +0x68..+0x78, sets +0x60 = -1 and +0x80 = 0.

So the argument is one opaque stream handle (pointer-sized), and the game neither checks nor stores the result.

**Proposed PC behaviour:** release the per-stream state behind that handle. On a PC there is nothing to release
yet, so 0 (failure) is honest; the game does not read it, so it costs nothing. When a channel exists (§4), this
must retire the stream and wake the channel worker.

**Unknown:** where +0x70 is first filled. The function that would plausibly produce it (XDspActivate or a command
answer) is not reachable in this build, so the handle's origin is not established. (2026-11-27: XDspActivate is
reachable after all, and fn 0x3b770 hands it the address of +0x70 and keeps its result at +0x60 (section 2). That
XDspActivate writes the handle there is inferred from this, not read.)

## 4. XDspConnectWithMaximumStreamLimit — fn 0x5b52600, call at 0x5b5262e

Chain: fn 0x5b52510 → fn 0x5b525d0 → tail call into fn 0x5b52600 → import. Fn 0x5b52510 is called by the audio
engine start (fn 0x43ad8b0), once.

Before the call, fn 0x5b52510:

- clears the engine's byte at +0x4c8 (channel not open);
- picks two numbers with fn 0x75140: **24 maximum streams with a 10 MiB sample pool**, or **30 maximum streams with
  a 30 MiB pool**, and stores them in the globals at 0x9aea50c and 0x9aea510;
- calls fn 0x5b525b0 → fn 0x5b525c0 (clears the dword at +0x4c0) → fn 0x1d6bdf0, which builds the command ring
  (§5.1);
- allocates the sample pool of that size through `XMemAlloc` (global at 0x9aea500);
- builds a 0x12a8-byte object through fn 0x1d6bda0 (stored at global 0x9aea4d8; fn 0x43aef10 fills it);
- then calls fn 0x5b525d0, which asks fn 0x5b525f0 for the maximum-stream number and tail-calls fn 0x5b52600.

The call itself, argument by argument (fn 0x5b52600 is 61 bytes and does nothing else):

| # | value | where it comes from |
|---|---|---|
| 1 | the command ring pointer | qword at engine +0x490 |
| 2 | the ring size, 0x60000 | dword at engine +0x498 |
| 3 | the maximum stream count (24 or 30) | dword at 0x9aea50c, passed in through edx |
| 4 | 0x80 | immediate |
| 5 | 1 | immediate on the stack |
| 6 | a pointer to engine +0x488 | `lea` of the field |

The function returns `eax == 0` as a boolean. Fn 0x5b52510 stores that boolean at engine +0x4c8 and returns it.

**What a failure costs the game:** fn 0x43ad8b0 tests the boolean and, on false, jumps to an `int3` at 0x43ad94e
and returns 0. A failing channel is therefore a visible stop in audio bring-up, not a silent downgrade. Our
skeleton produces exactly that, which is the honest outcome while the channel does not exist.

**Proposed PC behaviour:** a PC has no co-processor, so the channel is the weave's own audio worker:

- validate the arguments (ring non-null, ring size at least one page, stream limit in range, out pointer non-null);
- create a channel object that owns its own lock, queue and worker thread, and remember the ring's address, size
  and page count;
- publish the channel handle through argument 6 and return 0 — success must mean a worker is really there,
  because the game turns success into "audio is up" and later submits every block to it;
- on any refusal, return non-zero and leave argument 6 untouched (our skeleton does not touch it, and the test
  pins that).

**Unknown:** the meaning of argument 4 (0x80) and argument 5 (1). They are constants in this build; they could be
a priority, a sync mode, or flags. Also unknown: whether the ring is written by the game only or also by the
library (see §5.1: the game writes into it, and the library is given the same memory).

## 5. XDspSubmitCommand — wrapper fn 0x4e5b200, call at 0x4e5b20d

Chain: call sites → stub jmp at 0x4e5b010 → wrapper fn 0x4e5b200..0x4e5b21c → import.

The wrapper is 28 bytes and only changes the argument order: it takes the block first and the handle second, and
calls chad with **(handle, block, out)**. It returns `eax == 0` as a boolean without touching the out dword.

Six call sites, in three functions:

| function | call sites | handle passed | state it drives |
|---|---|---|---|
| fn 0x43b2a40 | 0x43b2d45 | qword at stream +0x70 | dword at +0xa8: 3 → 4 → 5, completion id kept at +0x78 |
| fn 0x43b3980 | 0x43b3a63, 0x43b3b02, 0x43b3ba2, 0x43b3c49 | qword at +0x38 | four blocks in a row, its submission slot stepping by one per call |
| fn 0x4e5acc0 | 0x4e5af74 | qword at +0x70 | completion id at +0x78 |

Each site builds the same 32-byte block on its own stack and zeroes a 32-bit out slot next to it:

| offset | content |
|---|---|
| +0x00 | float 1.0 |
| +0x04 | float 1.0 |
| +0x08 | pointer to 4096 bytes of input the game has copied into a ring page |
| +0x10 | pointer to 4096 bytes for the answer |
| +0x18 | 0 |

Both floats come from one `.rdata` constant the code broadcasts (1.0 at 0x5fc6ed8), so every submit in this build
carries 1.0 and 1.0. The out slot is read back **only on success**, and then stored at stream +0x78 — a completion
id, which the next call compares against the value it submitted with (fn 0x4e5acc0, fn 0x43b2a40).

**Proposed PC behaviour:** the block is the unit of work. On success, the 4096 input bytes have been taken, the
4096 output bytes have been written, and the out slot carries the id the game will wait for. A PC answer is a
software stage behind the weave's audio worker, but a successful return has to mean the answer page is already
complete: fn 0x43b2a40 and fn 0x43b3980 copy out of it immediately after the call returns. Whatever holds the work
(the worker or the call itself) must therefore finish before the call answers 0, or the design needs a different
answer than "success".

**Unknown:** what the two floats mean (both 1.0 here; gains, a mix ratio and a format marker are all possible),
what the answer in the output page is (decoded PCM, a processed page, or a status page), and what the completion
id means beyond "matched on the next submit".

### 5.1 The command ring

Fn 0x1d6bdf0 builds it, once, when the engine starts:

- refuses if engine +0x490 is already set;
- asks `XMemAlloc` for 0x60000 bytes (attributes 0xf0814000, or 0 when the global at 0x9aea508 is clear), stores
  the pointer at +0x490 and the size at +0x498;
- splits it into 96 pages of 0x1000 bytes and stores 16 page pointers at engine +0x00, +0x08, +0x18, +0x20 …
  +0xb0, then 40 more steps of 0x18 stride up to +0x478 that store two pointers each (80 pages, 96 in all);
  the dword at +0x480 is bumped 8 times and the dword at +0x484 once per loop step (40);
- the game's ring helpers (fn 0x4e5b290, fn 0x4e5b3c0 and the small functions around them) hand out a page per
  submit; fn 0x1166150 retires one later by matching a stored id and then zeroes its two pages.

So the ring is the game's own memory, filled by the game, and the library is given the same memory as arguments 1
and 2 of the connect call. Nothing in the image shows the library writing to it, but a command channel that is
handed the buffer would normally answer into it, which is why §4 records this as an unknown rather than a fact.

## 6. Our skeleton (what exists today)

`weave/chad.h`, `weave/chad.cpp`, `weave/tests/test_chad.cpp` build `chad.dll` with the five exports. Each export
logs its name and arguments **once** to stderr with the `[chad]` prefix and returns 0. Nothing allocates, nothing
writes the caller's memory, and no result is faked: the failure is the truth while there is no channel.

Verification: `weave\build.cmd` builds it and runs the `chad` test, which loads the built DLL, checks that all five
names resolve, and checks that each one answers 0 and that the out parameters stay untouched (twice, so the
"once" logging is exercised too).

The host-library resolver loads a library by the file name the image imports, so no table change is needed: the
built `chad.dll` beside the weave is what the image will bind to.

## 7. What is left

1. XDspActivate has no live call site; nothing can be answered beyond failure until one appears. (Corrected
   2026-11-27: it has two, through fn 0x11d4720 - section 2.)
2. The connect the game actually makes fails today, and the game answers that with `int3` at 0x43ad94e. Building
   the channel (§4) is the first real step; it needs the audio worker that xapu and AcpHal already imply.
3. The submit block's floats, the meaning of the output page and the completion id are open; the three callers
   in §5 are the places to read them from.
4. Where the per-stream handle at +0x70 comes from is open (§3).