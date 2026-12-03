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

## The watchdog, read (ExCorvus: "read into it, the watchdog is important, but consider that the new information changes things")

- The watchdog's state (from the record, FINDINGS 2026-11-28): pause 0x71b6330, kick 0x71b6331, open watch scopes 0x71b6334, stop 0x71b6340. Its scope is opened by fn 0xb5b6b0 and closed by fn 0xb5b6f0.
- **No function that touches the watchdog's state touches the flag's record, and none that opens or closes a scope calls a setter of the flag.** In the code the two are not joined directly. Whether they move together in a start cannot be read from the file.
- Eleven functions open a scope, nine close one. Two open one and do not close it themselves:
  - fn 0x2474500, in the graphics part, called from fn 0x4e9b660: it sets a byte (0x75e7620), opens a scope, and then, when another byte (0xa943999) is 1, asks the device (its slot 50) for something with two functions of its own to call back, calls a list's slot 132, and after that stops the program at a breakpoint of its own (0x2474606). By its shape it is the graphics part's own way out when something has gone wrong with the card, under the watchdog's long allowance.
  - fn 0x50070f0, handed over by address: it opens a scope, calls a function kept at 0x71b8da0, and closes the scope.
- **What the new information changes:** since today FSR is made as the ML upscaler, and the first wave of pipelines stands in the program's line for a long time on a new graphics library. Both happen while the loading scope is open. What the frames' flag and the scope count do during that time is not known; no start has read them.

Built for that, off unless its switch is set: the video look (from beside the program, once a second, a line when something changes) also reads the flag's record, the active upscaler's object and the watchdog's four values.

## Read on: what else has to be true before the game calls FSR for a frame (ExCorvus: "shaders... does FSR ADD the colors?"; "Yes, read it")

Asked after the start of 12:05 showed the flag off for the whole start and still no dispatch. Nothing inside FSR was opened.

- **From the frame function down there is no further condition.**
  - fn 0x17bd7f0 chooses its path with the upscaler's number (fn 0x5400190, then fn 0x5400180: "2 or more"). That number is 6 or 7 in every case (fn 0x7e93f0 gives nothing else; it is kept at 0x7b98470), so the path with the FSR call is always taken.
  - fn 0x290b0a0 has only the flag: set, the object's method +0x78; not set, its method +0x60.
  - The FSR object's method +0x60 is fn 0x28ef700 (method table at 0x6300b50). Once it is called it reaches FSR's dispatch (its one call of it, 0x28f03db, through the stub at 0x5f3ffb0). The object's byte +0x98 only switches an extra stretch of preparation on (0x28ef78c to 0x28efda1) and does not skip the dispatch. **Corrected:** the look reads that byte, and it was taken for a condition; it is not one.
- **So when FSR is not dispatched and the flag is off, the frame function itself is not called.** It has three callers, each a part of drawing a view of the scene:
  - fn 0xfdaae0: only when two bits of its object's +0x15e4 are set (bit 0, then bit 1);
  - fn 0x4adb70: only when the byte at 0x9fd62ed is not 0;
  - fn 0x4fd1b20 (called from fn 0x4fd1ad0): behind several conditions of its own, among them a kind number that must not be 5 and the two-plane byte 0xa9438f4.
- **What it says:** in the program FSR's per-frame work belongs to drawing a view of the scene. Where no view is drawn, FSR is not called, whatever else is true. In the long measuring start of today the one dispatch came at 268.8 s.
- **Not read:** which of the three callers runs when, what switches a view on, and whether the intro draws a view on the console. That FSR is not called during the port's intro can therefore be the program's own order or a view that should be drawn and is not; the file has not said which.
