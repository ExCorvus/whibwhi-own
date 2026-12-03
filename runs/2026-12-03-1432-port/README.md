# Port start 14:32:15, 2026-12-03 (the named screens and the colour event)

ExCorvus started the port, A at the prompt. Whiwhi 774afbf: the video look also writes the named screens' state machine and the number at 0x98f828c.

**How it ended, written first:** a fault at 161.837 s on thread 3112, a read at 0xffffffff00000008 inside AMD's Vulkan driver library (the stack words point into amdvlk64.dll). The log ends at 162.9 s. Whether the machine or the driver as a whole failed beyond the process is not in the log. Not read further here (rule B).

**What the look shows, in order:**

- Mode 0, mode 1 at 12.3 s, on-switch at 13.3 s, mode 2 at 35.3 s.
- The named screens' machine is there from 13.3 s, states 3 3 7 7, no name; at 86.4 s it holds the name 0x5b5eeffe (also at +0x48), states 3 2 7 0; then 3 2 0 0 (93.4 s), 3 2 0 1 (95.4 s), 3 2 1 3 (109.4 s), 3 2 4 7 (110.4 s), 2 3 4 7 (113.5 s).
- The number at 0x98f828c: 0, 1 at 34.3 s, 3 at 72.4 s, 13 at 76.4 s, 0 at 93.4 s. Never 12. The byte 0x9df77c0 stays 0.
- **At 160.5 s the mode is 0: mode 2 has been left for the first time in a start.** The colour event's end has asked (0x7bd5688 is 1); the two words that must be 0 to enter a record's mode are now 0. Mode 5 is not seen before the log ends 2.4 s later.
- FSR made at 34.6 s and asked once; no frame asked of it before the end.

**The start from line 1:** the first answer not full is device slot 67, as in every start. From about 96 s the flood of "Cannot deduce pipeline type from shader" lines (not read line by line).

Files: weave-log.txt (the PC account's name replaced by <user>).
