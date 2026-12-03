# Port start 13:47:44, 2026-12-03 (the intro after the A prompt)

ExCorvus started the port to press A at the prompt and let the intro play (whiwhi f6e1dcd, unchanged since 13:19). "remember thr fault is in the start"

**How it ended, written first:** no fault line, no lost device; the graphics driver did not fail. The log ends at 85.4 s.

**The same as 13:19, line for line where it counts:**

- The module of the third view-drawer: mode 0, mode 1 at 12.3 s, on-switch at 13.3 s, mode 2 at 35.4 s, and 2 to the end. **Mode 5 is never seen.**
- FSR is made at 35.0 s (the same three descriptions) and asked once; it is never asked for a frame.
- The first answers not full: device slot 67 at 11.8 s (the door's reading stops, the PC device answers 0x80004005), then shaders of slot 62, and from 12.3 s drawing pipelines of slot 86 not on the card (17 lines).

**The video and the screen:** RSG_STINGER.bk2 known at 15.3 s, prepared at 35.4 s, playing from 72.4 s; its layers hold bytes to the end. The large screen surface has colour from 73.4 s (brightest 44, then 249 from 74.4 s, 44 at 79.4 s, 17 from 80.4 s); the 1920 x 1080 surfaces stay empty. Whether A was pressed is not in the log (the weave writes no input).

Files: weave-log.txt (the PC account's name replaced by <user>).
