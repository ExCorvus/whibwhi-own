# Device slot 48: the four queues and their description numbers (read 2026-12-03)

Read on the port's copy of the program, read-only (measure/pe_image.py). ExCorvus: "Yes, read it". Asked because, in the start's own order, these are the next calls not answered in full after device slot 49: the weave makes a PC queue of the type and priority asked and does not apply the third and fourth numbers.

## The calls

- All five queues are made in fn 0x2478440, right after the device and the hint of slot 49.
- **The main queue** is made the ordinary PC way (the device's method +0x40) from the description {0, 0, 0, 1}. That is the PC's own queue description in its public order: type 0 (drawing), priority 0, flags 0, card mask 1. It is kept at 0x8759ff8.
- **The four more** are made through the console's own method +0x180 (slot 48), each with a 16-byte description, the public identifier of a command queue and a place: {2, 0, 1, 0}, {2, 0, 2, 0}, {2, 0, 3, 0}, {2, 0, 0, 1}, kept at 0x75e7038, 0x75e7040, 0x75e7048, 0x75e7050. After each the program stops at a breakpoint of its own if the answer is a failure.
- The fourth of them, {2, 0, 0, 1}, is the main queue's description with type 2 in place of type 0. So the four numbers stand where the PC's stand: **the third is the flags, the fourth the card mask.**

## What the program does with them

- Each queue is handed to an object of 0x6050 bytes (made by fn 0x2472560, set up by fn 0x5a86180 with the queue and a number): the main queue's object has number 0 and lies in the image at 0x75e0e98; the four others have numbers 1 to 4, their addresses kept at 0x68929d8 to 0x68929f0. The table of all five begins at 0x68929d0.
- The object keeps the queue at +0, its number at +8, and a ring of its own (counters at +0x5038, +0x503c, +0x5040). Work is put on a queue by its number: fn 0x50bb250 and fn 0x5335cc0 take the number, pick the object from the table and go into fn 0x50bb280, which ten functions call.
- The four queues themselves are named again only where the program shuts down (fn 0x248b570, their release).

## What it says about the two numbers

- **The fourth number is an ordinary one.** Card mask 0 and card mask 1 both mean "the one card" on a machine with one card. Not applying it changes nothing on this PC.
- **The third number is the flags: 1, 2 and 3 on three of the queues, 0 on the fourth.** The PC's public flags have only the value 1 (no time-out for the queue); 2 and 3 are not PC values. The program never reads the number back and does nothing different by it: the same object and the same code serve all five queues. What the console's driver does with flags 1, 2 and 3 is not in the program file.
- Not read: which work goes to which number (the ten callers of fn 0x50bb280). That would say what each of the four queues is for, and by that perhaps what its flag asks.
