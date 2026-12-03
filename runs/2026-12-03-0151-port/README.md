# Port start 01:51:11, 2026-12-03

ExCorvus started the port by her own hand (whiwhi b5faad6 in the port: slot 67's pipelines carry the door's fingerprint; the lens's eye set by its switch). The lens opened. ExCorvus on what it showed: "all 0". The log ends at about 120 s; no fault, no lost device.

**What it shows**

- The eye took 26 rounds, the first at 66.5 s, then one about every two seconds until 120.4 s. In each, 6 of 6 pictures were copied back from the card after one of the program's calculating jobs ran.
- The helper's numbers (lens-numbers.txt, 132 pictures shown): 125 are all zero. The 7 that are not are all the same picture, the colour cube (a volume 33 x 33 x 33, format 10, about 60% of its bytes not zero), at 66.5 s and again from 106.5 s on as it changed.
- Everything else the program's shaders write into or draw into in those seconds is zero when copied back: flat pictures (64 x 2, 64 x 64, 80 x 45) and volumes (8 x 8 x 40 up to 80 x 46 x 68 and 64 x 64 x 64).
- The rectangle look says what the record of 2026-12-01 already holds: the surface shown is not the picture the rectangle draws into, and the rectangle's table holds the program's own buffer description followed by its corners.
- The same as on 2026-12-01 (about 70 pictures, the cube among the few with content), now with device slot 67 answered through the door.

**What it does not show:** what the jobs read. The eye copies what is written, not what a job is given.

Files: weave-log.txt, lens-numbers.txt (the PC account's name replaced by <user>).
