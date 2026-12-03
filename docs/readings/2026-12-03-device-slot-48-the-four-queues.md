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

## Read on: which work goes to which queue number (ExCorvus: "Yes, read it")

- The table at 0x68929d0 holds all five queue objects, number 0 (the main queue's) first. fn 0x5eb2a00 goes through all five in turn (fn 0x50bb280 on each); it is called from three places.
- Work reaches a queue by number through fn 0x5335cc0 (its one caller: fn 0x133150) and fn 0x50bb250 (handed over by address; one place takes its address, in fn 0x349aa10).
- **The number is not fixed by the kind of work.** fn 0x133150 gets it from its callers (fn 0x10e170, fn 0x10e250, fn 0x4fe0070), and they take it like this: the thing to be done carries a state word; if that word already holds a number (its bits 40 to 47), that number is used again; if not, fn 0x4fdffd0 gives the next one from a list of numbers kept in the order of their last use (the one unused longest, which then goes to the back; a first number at the list's +8 is added).
- **So by this reading the queues are lanes taken in turn, and a thing stays on the lane it first got.** Nothing was found that sends one kind of work to the queue with flags 1 and another to the queue with flags 2 or 3.
- Not read: how many numbers the list holds and what its first number is (whether all of 1 to 4, or the main queue too), and what the things with a state word are (the callers of fn 0x10e250 and fn 0x4fe0070 lie in a general part of the program, not in the graphics part).

**What it says about the flags:** the program gives no meaning to 1, 2 and 3 by how it uses the queues. They may simply tell the console's driver the lanes apart. The file does not say more.

## Read on: who empties the rings (ExCorvus: "could it be the textureproof textures?"; "they probably create the lighting. and these 1-4 calls are calling them for the specific lighting in this moment. read it")

- Putting work on a queue object makes no graphics call. fn 0x607530 writes the entries into the object's ring; fn 0x50bb280, when the ring holds something, hands the stretch on through fn 0x1f6330: one record (the queue, the object's number, the ring's place, first entry and count) into a second ring of 96 records in the graphics part (from 0x75df298), and a signal.
- **One thread of the graphics part takes those records: fn 0x2481e90.** For each record it gathers the entries (up to 256) and makes the calls on the record's own queue:
  - **the queue's method +0x118 (slot 35): the gathered command lists are submitted to that queue**, with a last argument 3 (the port's log has both "last argument 0" and "last argument 3" on slot 35);
  - the queue's method +0x80 (slot 16): a fence is signalled, when the entry carries one;
  - the queue's method +0x100 (slot 32), with a number from the entry and two places; no line of the port's log names a queue slot 32;
  - and on the device, method +0x280 (slot 80), in two places.
- **So what travels on the lanes is command lists.** The four queues of slot 48 are of type 2, and device slot 73 makes four lists of type 2 beside two of type 0 (the log: {2, 2, 1, 0} four times). By the PC's numbering type 2 is the computing kind, not the drawing kind.
- It is not the texture files' pages: the page call (queue slot 31) is not among this thread's calls.
- What the type-2 lists compute is not read here. That they make the lighting of the moment (ExCorvus's thought) fits lists of the computing kind sent to four lanes; the file was not read that far, and it is not proven.
- Not checked: how the weave answers queue slot 32 and device slot 80 when this thread calls them, and which of the port's submissions arrive on which of the five queues (the log does not name the queue).
