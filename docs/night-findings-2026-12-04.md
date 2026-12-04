# Night findings, 2026-12-04

ExCorvus, 2026-12-04 about 03:52: "create a list of some night-findings for tonight, you can do while i am sleeping".

**In short (written at about 04:12, taken further after 04:13; the work of the list ran from 03:54 to 04:19):** all six calls were read; nothing
in the port changed, the port was not started. Windows' form found: device slot 70's two buffer views (tight
alignment of placed buffers), list slot 70 by its shape (OMSetDepthBounds; both devices give the depth-bounds test),
and the textures' flag bits by what Windows' own device does with the same textures (the driver chooses from the
public usage bits, which the weave passes on). Device slot 57 is the drawing counterpart of slot 67. The root
signature bits: the one Windows pair they could have been is ruled out, nothing reads them, and the PC pipelines
work without them. Type 105: an indirect dispatch whose numbers are most likely threads; the card writes its
records. On the way, nine more log lines that said the PC lacks something were reworded in the code (rule D); that
library waits to go into the port.

The calls of the start that are not answered in full, taken in the program's order from where the work stood
(AGENTS.md rules A to D; the start of 01:33 in [readings/2026-12-04-the-start-in-the-programs-order.md](readings/2026-12-04-the-start-in-the-programs-order.md),
the table "Where the sequence stands" in [SEQUENCE.md](SEQUENCE.md)). Each one is a reading: what the program asks,
what it gets today, and where Windows has the same thing (rule D). Nothing else.

**How the night is done:**

- Readings only: the program's own file, read-only (measure/pe_image.py); the record; the PC's own Windows SDK
  headers; Microsoft's public pages for Windows (never the Xbox NDA pages, never E:\gdk-ref); AMD's public pages and
  code, read only, nothing of it copied into the repository.
- No build into the port, no port start, no Windows setting changed. Nothing in the port changes tonight.
- Each finding is a dated entry in FINDINGS.md and one commit (the account to GitHub), worded by rules D and 14. A
  reading ends with what it says; whatever would need building, a start or a decision waits here for ExCorvus.
- No subagent starts the game, uses the graphics card or pushes.

## The list, in the start's order

| # | when in the start | the call | what it gets today | what the night reads |
|---|---|---|---|---|
| 1 | before 4.7 s | the textures' flag bits: 0xc00000 on the large screen surfaces, 0x300000 on the small ones; 0x800000, 0x80300000, 0x4800000 on others | taken off; "not handed to the PC device yet" | which format and use make the program's texture builder pick each bit; where Windows has the same |
| 2 | before 4.7 s | root signatures with the flags 0x3000000 | made; the graphics library ignores the two bits | where the bits come from, which root signatures carry them; where Windows has the same |
| 3 | before 4.7 s | device slot 41: a command signature with argument type 105 | kept as a description only; executing it draws nothing | what the program puts in it and what it executes with it; where Windows has the same |
| 4 | 4.7 to 5.3 s | device slot 57, six calls | "not provided yet", answered not implemented | what it asks; where Windows has the same |
| 5 | 4.7 to 5.3 s | device slot 70: two buffer views (elements of 2,048 and of 320 bytes, not starting on a whole element) | no view made, nothing written where the program named | what the two views are for and how Windows makes such a view |
| 6 | 4.7 to 8.0 s | list slots 71, 72, 146, 74, 126, 75, 142 and 70 | "not provided yet", answered not implemented | what each asks; where Windows has the same |

## What was found (filled in through the night)

1. **The textures' flag bits** (FINDINGS, "night finding 1"). The program's texture builder (fn 0x4ecc940) adds them
   to the public usage bits, picked from three flag bytes of each texture's own record and from its format. In the
   start of 03:18: 0xc00000 only on render targets (the 4K screen surfaces among them), 0x300000 on textures read by
   shaders and on some render targets (the 1080p screen surfaces among them), 0x80300000 on one depth texture also
   written by compute. **Windows' form: not found yet**; neither Windows' public resource flags nor the flags Windows
   hands the driver reach these values. What the bits follow (use and format) is what a driver goes by to lay out
   and compress a texture; that is a reading of the pattern, not established.
2. **The root signature bits 0x3000000** (FINDINGS, "night finding 2"). All 17 root signatures with them in the start
   of 03:18 belong to the installation's ray-tracing library: its compiled shaders carry the two bits, and nothing
   reads them back. The graphics library makes the root signatures and leaves the two bits out. **Windows' form: not
   found yet**; every public list of root signature flags (the SDK, Microsoft's newest headers, the driver
   interface, LLVM) ends at 0x800, and Microsoft's public shader compiler knows only 0x80000000 beyond that.
3. **The command signature of argument type 105** (FINDINGS, "night finding 3"). Made with the other four at the
   start; run from five places in the program through two functions that bring the compute state up to date first,
   as before a dispatch; 12-byte records like a dispatch's. So it is an indirect execution of the dispatch kind. The
   weave keeps the signature and does not carry out its executions. **Windows' form: not found yet**: Windows'
   indirect dispatch (type 2) takes thread-group counts in the same 12 bytes; whether type 105's numbers are thread
   groups or threads (as the direct dispatch of list slot 80 takes them) is not established.
   - Found on the way: nine more log lines of the graphics library said the PC lacks something (one of them type
     105's, in every start). Reworded, built and tested (FINDINGS, "rule D, second pass"); not put into the port.
4. **Device slot 57** (FINDINGS, "night finding 4"), from the record: the drawing counterpart of slot 67, a pipeline
   made from the program's own compiled code, one piece per stage, kept as a base pipeline and completed later
   through device slot 55 with a small description of the rest of the state. Answered "not implemented", so slot 55
   is never asked and every drawing pipeline comes whole through slot 86. **Windows' form:** Direct3D 12 makes a
   drawing pipeline only whole; the whole pipeline would be made when slot 55 gives the rest, with the door writing
   each stage from the compiled code as it does for slot 67. A reading, not a step taken.
5. **Device slot 70's two buffer views** (FINDINGS, "night finding 5"). Both start off a 64 KiB boundary by an amount
   that is not a whole number of their elements (2,048 and 320 bytes), and the weave places its PC buffer on the
   boundary below, so no view is made. **Windows' form: tight alignment** (Agility SDK 1.716,
   D3D12_RESOURCE_FLAG_USE_TIGHT_ALIGNMENT): a placed buffer at its own address, in steps as small as 8 bytes. The
   port's graphics library knows it (tier 1 on this card) in steps of 256 bytes: enough for the first view
   (0x6200), not for the second (0x1c80, 128 past a step).
6. **The eight list slots answered "not implemented"** (FINDINGS, "night finding 6"), from the record. The console
   list's order above slot 61 is not the public one, so they can be named only by their shapes. **List slot 70**:
   two floats, by default 0.0 and 1.0, is the shape of Windows' OMSetDepthBounds(min, max); both the port's device
   and Windows' own give the depth-bounds test (checked tonight). **List slot 75**, one flag from the program's
   pipeline record beside it, fits the depth-bounds test's on and off, which Windows keeps in the pipeline; not
   established. **List slots 71, 72, 74, 126, 142 and 146**: Windows' forms not found yet.

**Taken further after ExCorvus's word at about 04:13** ("don't leave things unanswered, you need to extend your
scope"; FINDINGS, "the night's open points taken further"):

- 1, the textures' flag bits: Windows' own device asked for the same textures (measure/texture_sizes.py). It gives
  color render targets exactly the size the weave answers, with or without the render-target bit, and adds room of
  its own only for depth targets. So on Windows the driver makes the choice the console's bits make, from the public
  usage bits, which the weave passes on; render and depth targets are PC textures of their own in the port, so the
  driver's room is there. Their NDA names aside, this is the answer that fits everything measured.
- 2, the root signature bits: the one Windows pair they could have been (heaps indexed directly, 0x400 and 0x800) is
  ruled out by the shaders' own requirement flags; everything the shaders require, both PC devices give. Nothing
  reads the bits; Windows' own D3D12 refuses them, and the PC pipelines are made without them.
- 3, type 105: the program first dispatches a pass sized in thread groups by itself, then executes type 105 with a
  record the card writes. Most likely threads, like list slot 80; the record values would settle it.

## For ExCorvus in the morning

1. The textures' flag bits: still open is which part of the program sets the record's bits for render targets
   (record +0x0d bits 1 and 2), which would name the use behind 0x400000 and 0x800000 exactly.
2. Rule D, second pass: the graphics library with nine more log lines reworded (sha256 541f68f9dea48f96...) waits
   in weave/build. Putting it into the port and checking one start's log is yours to say.
3. Type 105: the next reading is the program's code that writes its records, to tell threads from thread groups.
4. Slot 57: whether the drawing pipelines' first road (slot 57, then slot 55) is to be answered like slot 67's is
   yours to say; today every drawing pipeline takes the second road, slot 86.
5. Slot 70's two views: building their answer would be the weave placing view buffers with tight alignment at the
   view's own address, and the graphics library placing tight buffers in the card's own steps instead of 256 bytes.
   Yours to say.
6. List slot 70 as the depth bounds (and slot 75 as its on and off): answering them as Windows' OMSetDepthBounds
   and the pipeline's depth-bounds flag would be a step of its own. Yours to say.
