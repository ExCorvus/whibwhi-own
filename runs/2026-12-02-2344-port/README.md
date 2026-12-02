# Port start 23:44:57, 2026-12-02 (a measuring start: the pair check, corrected)

ExCorvus started the port by her own hand with the switch folder for the pair check set and stopped it before the end of the loading: "i have started and stopped shortly before crash". Whiwhi bf17f34. No fault, no lost device. In this start device slot 67 made no pipeline, on purpose.

Of 2,048 requests looked at, 1,992 were read on both sides (what slot 67 was handed, laid out; and the container the program sent next on the same thread):

| | the same | different |
|---|---|---|
| the code | 0 | 1,992 (laid out longer in 1,419) |
| the thread group | 1,992 | 0 |
| the second table (what the shader uses) | 1,230 | 762 |
| the setup word | 643 | 1,349 |
| the first table | 50 | 1,942 |

The first differences written down: code of 376 bytes in 62 instructions against 380 in 66, 276 in 47 against 280 in 49, 472 in 79 against 476 in 81; the setup word 0x00000b8a against 0x0000138a (they differ in how many thread numbers the shader is given); first tables in which the container names more table places than the note, and one in which root constants count 4 laid out and 1 in the container; second tables in which the note has one line more ({300, a place, register 0, 0x40, 0x404}).

What it says is in FINDINGS 2026-12-02 23:44.

Files: weave-log.txt (the PC account's name replaced by <user>).
