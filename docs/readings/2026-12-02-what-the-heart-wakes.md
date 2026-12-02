# What the heart wakes each beat (read 2026-12-02 evening, in the program file, read only)

Read on the port's copy of the program with measure/pe_image.py; nothing run. This is the point HEART.md left open
on 2026-11-30 ("which thread the heart wakes each beat"). ExCorvus, asked which thread it is: "the framepacer."
A reading by one reader, not checked by a second.

## What was read

- The beat's step 3 is fn 0x43a6b40. It does not release one fixed semaphore. It goes through **a list of queues**
  the program keeps at 0x9ae9950 (their count is the 16-bit number at 0x9ae9958).
- For a queue it looks at two things: the queue's "someone waits" mark (bit 0 of the byte at +0x28 of the queue's
  inner record), and whether the heart's own beat count (+0x1548 of the sound object, the number HEART.md step 11
  counts up) is at least **3 beats** past the number the queue holds at +0x2c. Only then it takes the queue's
  entries (fn 0x43aa610, fn 0x55cbe40, fn 0x4eed290 per entry), clears the mark, and releases the queue's semaphore
  by one (fn 0x4daa220, the jump to ReleaseSemaphore). The function does this at two places, for two sides of a
  queue.
- So the beat wakes **whoever put itself to wait on one of these queues**, and it does so by the beat count: a
  waiter is let go three beats later, not at once.
- Queues are made by fn 0x1d1b800 (a name number and a size): it looks the name up (fn 0x4e52b80) and, when there
  is none, makes an object of 0xd8 bytes with two rings of that size and puts it at the end of the list. Three
  places call it:
  - fn 0x59c2710: name 0xc0520aea, size 0x48000; the number it gets is kept in the calling thread's own block
    (thread storage, +0x10dc). It is reached only through a jump piece (0x59c2700), so through a table.
  - fn 0x5a9fc40: name 0xf0a244ef, size 0x18000, made once (kept at 0xaa31c44), only when a byte at 0xaa31c54 is 1;
    called from fn 0x21b8960 and fn 0x25a4c60. fn 0x25a4c60 lies beside the "audioFrameTimer" thread
    (SOUND-BEHAVIOUR.md section 5: fn 0x25a56f0 / fn 0x25a57b0).
  - fn 0x5ccabb0: the name taken from an object (+0x1128), size 0x10000; called from fn 0x27252a0.
- The thread's own queue number (+0x10dc) is named in 20 functions of the program (among them fn 0x1d39c00,
  fn 0x29714f0, fn 0x5198890, fn 0x519b420, fn 0x5207980). They were not read.

## What it says about the frame pacer

- Not shown. The functions the record knows as the frame pacer's (fn 0x1e0fb30, which sets the frame length, and
  the per-frame function fn 0x2481e90 with its four frame calls) are not among the three that make a queue, and not
  among the 20 that name a thread's own queue.
- Not ruled out either. Which threads run those 20 functions, and which of them put themselves to wait on a queue,
  was not read. A thread of the picture side that sends something to the sound and waits for it to be taken would
  be held by the heart for three beats each time.
- What is new for the start: the beat decides when such a waiter goes on. If the heart beats at another pace in
  the port than on the console (the weave answers the sound chip at once; the pace in the port is not measured,
  HEART.md section 5), every thread that waits on one of these queues goes on at another time than it should.

## Open

- Which of the 20 functions wait (set the mark and wait on the semaphore), and on which thread each runs.
- Whether fn 0x59c2710 runs once for every thread (its table was not looked up).
- The heart's pace in a port start.
