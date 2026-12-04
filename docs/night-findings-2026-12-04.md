# Night findings, 2026-12-04

ExCorvus, 2026-12-04 about 04:00: "create a list of some night-findings for tonight, you can do while i am sleeping".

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

(nothing yet)

## For ExCorvus in the morning

(nothing yet)
