# Port start 14:04:56, 2026-12-03 (what leaving mode 2 waits for)

ExCorvus started the port and let the intro play (whiwhi 6c51ae6: the video look also writes the flags and words that leaving mode 2 and entering a record's mode wait for).

**How it ended, written first:** no fault line, no lost device; the graphics driver did not fail. The log ends at 107.0 s.

**The module of the third view-drawer:** mode 0, mode 1 at 12.8 s, on-switch at 13.8 s, mode 2 at 36.9 s, 2 to the end; mode 5 never seen.

- The two flags that ask to leave the mode (0x7453f08, 0x7453f09): **0 for the whole start.**
- The two words that must be 0 to leave it (0x7455640, 0x7455650): 0 for the whole start.
- The two words that must be 0 to enter a record's mode: 0xa210d70 is 0; 0xa210d60 holds image+0x4fd1ad0 from 13.8 s to the end, the address of the module's own part that calls the third view-drawer (handed over when the module starts, fn 0x22571e0).

**The start from line 1:** the first answer not full is device slot 67 at 12.4 s, as before; drawing pipelines not on the card, 19 lines. FSR made at 36.0 s, never asked for a frame. The intro video plays from 73.9 s.

**Later (not read line by line, rule 10):** from about 91 s, 22,547 lines of the graphics library "Cannot deduce pipeline type from shader"; the large screen surface is empty at 90.9 s and has colour again from 105.0 s.

Files: weave-log.txt (the PC account's name replaced by <user>).
