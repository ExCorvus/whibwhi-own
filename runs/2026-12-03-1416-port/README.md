# Port start 14:16:54, 2026-12-03 (the event that should end mode 2)

ExCorvus started the port, A at the prompt ("we need to find what it reacts to"). Whiwhi b8428c4: the video look also writes the two bytes of the event whose end asks to leave mode 2.

**How it ended, written first:** no fault line, no lost device; the graphics driver did not fail. The log ends at 195.6 s.

**The module of the third view-drawer:** mode 0, mode 1 at 12.3 s, on-switch at 56.4 s, mode 2 at 93.4 s, 2 to the end; mode 5 never seen. This start was slower than the earlier ones of the day (on-switch 56.4 s instead of about 13.8 s, mode 2 at 93.4 s instead of about 36 s); not looked into.

- **The event's end:** the byte at 0x98f84aa is 0 for the whole start (the end would be free to ask), and "it has asked" (0x7bd5688) stays 0. **The end of the event is never played.**
- The flags that ask to leave the mode stay 0; the words that must be 0 to leave are 0.
- FSR made at 95.7 s (the same descriptions) and asked once; never asked for a frame.

**The start from line 1:** the first answer not full is device slot 67 at 11.9 s, as before; drawing pipelines not on the card, 17 lines. The intro video plays from 119.4 s. 2,930 lines "Cannot deduce pipeline type from shader" (not read line by line).

Files: weave-log.txt (the PC account's name replaced by <user>).
