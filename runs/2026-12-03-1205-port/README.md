# Port start 12:05:56, 2026-12-03

ExCorvus started the port by her own hand, the ordinary way, with the video look's switch set (her word: "set the switch"): the first start in which the frames' flag, the active upscaler and the watchdog's state are read from beside the program (whiwhi 7fbaddf, the graphics library of 9431d902). "i started, let the intro ply a bit. remmeber the fault is in the start"

**How it ended, written first:** the log's last time is about 90 s; no fault line, no lost device; the graphics driver did not fail.

**What she saw:** not said yet.

**The start, from the log's first line forward - the calls not answered in full, in the order the program asks:**

1. About 2 s, the first call after the device is made: device slot 49, the hint to the console's driver (0x11f, 1) - taken and kept; the function behind it is not known and not built (FINDINGS 2026-12-02).
2. Device slot 48 (four queues) and slot 73 (the lists): the third and fourth numbers of each description are not understood and not applied. List slots 131 and 132: the list's own memory the program names is kept, nothing handed on.
3. Device slot 133 and 127: flag bits 0x20000, 0xc00000 (the two 3840 x 2160 screen surfaces) and 0x300000 (the two 1920 x 1080 ones) are not understood and not applied.
4. Eleven resource heaps that shaders do not see (the first of 3,128 places) are not on the memory library's memory: "held twice".
5. Device slot 41: a command signature with argument type 105 is kept as a description only.
6. About 12 s: the door stops at the program's first shaders (device slot 67 answered E_PENDING, 16 times by 12 s); device slot 57 answered "not implemented"; on the first list of the first frame, list slots 71, 72, 146 and 74 answered "not implemented", then 126, 75, 142, 70 (later 62).
7. From there: 50,205 drawing pipelines on the card, 4,096 held; 2,930 with type 24 in the vertex place turned down by the graphics library; draws with a held pipeline draw nothing.

**The frames' flag, the upscaler and the watchdog (the look):**

- The flag's record is not there until 34.4 s; from then it is there with its byte +0x8 at 1, **the flag 0 and 0, reason bits 0, for the rest of the start**.
- The active upscaler is there from 35.4 s (FSR's make at 34.7 s came back with success, "4.1.2"), its picture there, its byte +0x98 at 0.
- The watchdog: one scope open at 4.3 s, none from 32.4 s on; pause 0, kick 0, stop 0 at every look.
- No dispatch of FSR's in this start.

**The driver's list of matrix kinds:** 15 kinds, all 16 x 16 x 16; FSR had room for 14. Kinds 12 to 15 are the four pairs of the two 8-bit float types (numbered 11 and 12 by the graphics library, its own numbers); the fifteenth (types 12 12 -> 1) found no room.

**The intro video, as the look read it:** its record is asked for at 34.4 s, prepared at 35.4 s, playing at 72.4 s. Its first picture layer (3840 x 2160, on the pool's own pages) is all zero until 78.4 s and holds changing bytes at every look from 79.4 s. The two 3840 x 2160 screen surfaces have a colour in all pixels looked at from 73.4 s (brightest value 249, then 44, then 17 from 79.4 s, the same from look to look after that). What was on the screen is hers to say.

Files: weave-log.txt (the PC account's name replaced by <user>).
