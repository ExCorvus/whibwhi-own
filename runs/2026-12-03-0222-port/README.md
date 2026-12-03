# Port start 02:22:20, 2026-12-03

ExCorvus started the port by her own hand (whiwhi dd3a502 in the port: the look at the program's video manager, its switch set; the lens's switch off): "i started it and let it run for the duration the video should play in". The log ends at about 97 s; no fault, no lost device.

**What the look shows** (65 lines, "[video look]" in weave-log.txt)

- 2.4 s: the manager's switch is 0, no table of known videos.
- 14.5 s: the set-up has run: the switch is 1.
- 16.5 s: the table knows one video, `common:/movies/Stinger/RSG_STINGER.bk2`.
- 35.5 s (the first second it is seen): that video has been asked for. Record 0 exists, its object is in state 3 (prepared), the opener's answer is 1. It waits for one thing asked of the streaming that is not loaded (the handle at record+0x578).
- 35.5 s to 71.5 s: nothing changes. The video waits 36 seconds for that one thing.
- 71.5 s: it is loaded (and a second one, at record+0x580); the object is in state 7. A sound stream opens at the same time (log line 1579).
- **72.5 s to about 88 s: the object is in state 9, playing.** For about sixteen seconds the program's video manager holds the intro as playing.
- 89.5 s: record 0 is empty again: the video has ended and was let go.
- 73.5 s to 90.5 s: the table of known videos fills (12, then 548, then 825). At 83.5 s 57 more videos are asked for (`common:/movies/FFX/...`), all in state 6 (ready for their pictures).
- The worker's ring was empty at every look.

**What it says:** every link of the chain the reading named holds in a port start. The video library is set up, the intro is known, asked for, opened and played to its end. What does not come is its picture.

**What it does not show:** whether the video library was asked for single frames while the video played, and where their pictures went. When ExCorvus pressed A is not in the log.

Files: weave-log.txt (the PC account's name replaced by <user>).
