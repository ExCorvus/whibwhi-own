# What decides whether the game calls FSR's per-frame work (read in the program file, 2026-12-03)

ExCorvus: "okok, i started an dthe video is still gone. i swear take your job seriously."; "fsr errors are not instructions for you follow, only bugs for you to fix."; while this was read: "watchdog".

Read with measure/pe_image.py on the port's copy of the program file, read only. It goes on from docs/readings/2026-12-02-fsr-per-frame-call.md, whose open points it answers in part. Nothing inside FSR was opened. Nothing was built.

## What was read

- fn 0x17bd7f0 fills the frame's settings and calls fn 0x290b0a0, which calls FSR's per-frame work only when the settings' byte +0x3c is 0 (the reading of 2026-12-02).
- **That byte is a copy of one flag.** fn 0x17bd7f0 takes it at 0x17bda90 from the place fn 0x5245a00 gives for the record whose address is kept at 0x74f8ab8: the record's byte +0x10 or +0x11, whichever belongs to the thread that asks (the record keeps the flag twice, one for each of two threads).
- **With the flag set, FSR's per-frame work is not called.** Instead the game calls its FSR object's method +0x78, which is one instruction: it puts the object's value +0x150 into the result (+0x88). FSR's per-frame work begins with the same instruction. So the result of a skipped frame is the picture FSR would have written into, with nothing written into it by FSR.
- **Who sets the flag:** fn 0x27e5980 (record, value, 0). Two small functions call it, one with 1 (fn 0x27e5960) and one with 0 (fn 0x27e5920). Neither has a caller in the code: they are handed over by address, the way the program's script commands are. Twenty-three functions read the record.

## What it says

- In today's starts the game makes FSR and then does not call its per-frame work while the intro runs. By this reading that is the game's own choice each frame, taken from one flag that something else sets.
- While the flag is set the game shows FSR's output picture as it is.

## Not established

- What sets the flag in a start, when, and what it stands for. ExCorvus's word while this was read: "watchdog". The record has that a watch scope of the watchdog is open during the loading (SEQUENCE, strand T); whether the flag and that scope are the same thing or follow from each other was not read.
- Whether the flag is set at all in the port's starts; no log shows it.

## Read further: the record the flag lies in

- fn 0x27e5980 (the setter) works on the record's own fields: a byte +0x8 that must be 1, a word of bits +0xc of which it tests bits 2 and 4, and with them the flag. fn 0x27f7e50 copies the flag into the record's byte +0x19, and when the flag is 1 it clears +0x14, calls the setter again with the bits of +0xc, and sets +0x18.
- The game's per-frame function fn 0x162ddb0 reads the same flag (0x162e6a7) together with three bytes of its own (0x765a1c3, 0xabbe2e0, 0xabbe2e1).
- So the flag is one state of the game that many parts of it read each frame, kept with a small set of reasons (the bits at +0xc) for why it is set. By its shape it is a "the game stands still" state with several reasons. That is a reading of its shape, not a name found in the file.

Not read: which reason bits are set in a start, by whom, and whether the watchdog's watch scope is one of them.
