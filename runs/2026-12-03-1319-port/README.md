# Port start 13:19:24, 2026-12-03 (the mode of the third view-drawer)

ExCorvus started the port and let the intro play (whiwhi f6e1dcd, the graphics library of 9431d902; the video look's switch set). "remember the issue is the start"

**How it ended, written first:** no fault line, no lost device; the graphics driver did not fail. The log ends at 95.4 s.

**The module of the third view-drawer** (it draws a view with FSR only in mode 5; docs/readings/2026-12-03-what-switches-a-view-on.md):

- 2.2 s: mode 0, on-switch 0, the byte at 0x7453ebd 0.
- 12.3 s: mode 1, the byte at 0x7453ebd 1.
- 13.3 s: the on-switch 1.
- 34.3 s: the byte at 0x7453ebd 0.
- 35.3 s: mode 2 (the same second the active upscaler's object is first there).
- **Mode 2 to the end. Mode 5 is never seen.**

**The start, from line 1 forward, up to the first answers that are not full:**

- 11.9 s, device slot 67: the first shader handed over as finished code stops in the door's reading; the PC device answers 0x80004005. Then shaders of slot 62 stop the same way.
- Then device method slot 57 and command list method slots 71, 72, 146 and 74 are answered "not provided yet".
- 12.3 s, device slot 86: drawing pipeline #2957 is not on the graphics card (the PC device answers 0x80004005), from then on asked again many times a second. 17 lines of pipelines not on the card, 36 of pipelines on it.

**The video:** RSG_STINGER.bk2 is known at 15.3 s, prepared at 35.3 s and playing at 72.4 s; its layers have bytes from 80.4 s.

Files: weave-log.txt (the PC account's name replaced by <user>).
