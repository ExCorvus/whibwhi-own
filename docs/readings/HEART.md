# The heart, read in the original program file (2026-11-30 ~17:30, read only, no run)

> Written in the agent's working folder on 2026-11-30 and committed as it was written (ExCorvus, 2026-11-30: "you
> can commit every file we create, just not the illegal ones"). A reading, not checked by a second reader. The raw
> listings it names stay on the PC: listings of the program's code are not committed (AGENTS.md, safety rule 2).
> Line numbers of FINDINGS.md in it are those of that afternoon; the Current state block at its top has grown since.
> Found wrong later ([SOUND-BEHAVIOUR.md](SOUND-BEHAVIOUR.md)): section 1, step 3. fn 0x43a6b40 reads no clock; the
> clock read came from fn 0x4daa230 next to it, and fn 0x4daa220 is only a jump to ReleaseSemaphore.

ExCorvus: "read into the original executable. not the liar, the real one, which we suspect to be the heart"
Raw readings beside this page: heart_listing.txt, heart_jobs.txt, heart_beat.txt, heart_pace.txt (scripts read_heart.py,
read_beat.py, read_pace.py). The reader's check of the sound area: WORK\sound\CHECK-SOUND-AREA.md.
Marks: MEASURED = read in the program file or a log; INFERENCE = my reading of it.

## 1. What the heart is (MEASURED)
- One function of the program, fn 0x6d8da0 (980 bytes), a method of the sound engine's big object (its `this` is that
  object; the same object the sound thread works on).
- One beat, in order:
  1. a begin mark (fn 0x55945b0) - and at the very end the matching end mark (fn 0x55945c0);
  2. each item of its first list (items of 0x820 bytes, count at +0x14) gets a small step (fn 0x4d9f630);
  3. fn 0x43a6b40: reads the processor's clock (QueryPerformanceCounter), does maths, and releases a semaphore
     (ReleaseSemaphore) = it wakes another waiting thread each beat (which one: not read yet);
  4. a special mode (bit 0 of +0x3cdf8): it only clears its output buffers (0x400 bytes each) and returns at once;
  5. a request flag of the program's (byte 0x764e858), set by the sound thread's loop: handled under a lock;
  6. each item of its second list (items of 0x600 bytes, count at +0x1540) that is not idle gets a step (fn 0x4da9500);
  7. it COLLECTS what the sound chip answered (fn 0x4eaa840, reached through two jump pieces);
  8. effect maths (fn 0x4da42e0, fn 0x43a71a0: sines, cosines, powers, logarithms);
  9. it sorts the second list's items into groups and works each group (fn 0x4dcc370, fn 0x4e59680; the latter uses
     Windows' locks, events and semaphores and adds up a number per group);
  10. one more step for every item of both lists (fn 0x4e4c8a0, fn 0x4e94fd0);
  11. it COUNTS its beats (+0x1548 goes up by one);
  12. fn 0x5148d00 (one call through an object), fn 0x4ecea30;
  13. it SENDS the new work to the sound chip (fn 0x4f20630: creates the sound chip the first time (AcpHalCreate,
      AcpHalAllocateShapeContexts), XApuEnqueueCommand, XApuGetResultCount);
  14. it keeps the summed number (+0x1550) and calls one more method of its own object.
- What it reaches, six levels down through direct calls: the sound chip, the processor's clock, Windows' locks,
  semaphores and events, maths, memory copies. NO graphics function, no file function, no network. About 70 calls go
  through objects and cannot be followed by reading alone.

## 2. Who makes it beat (MEASURED, with the reader's check)
- The sound engine's own thread (made by fn 0x43adb20 with CreateThread, per CHECK-SOUND-AREA.md) loops in
  fn 0x1e95040: it reads the processor's clock, asks "is there room?" (fn 0x5594650: every sound output must have room
  for at least 0x400 more - INFERENCE: 1,024 samples), runs a beat, reads the clock again and sleeps a computed number of
  milliseconds (Sleep). Several ways of pacing, chosen by switches in the sound object: by room in the outputs, or by a
  fixed period on the clock, and others. Which way the port takes: NOT measured.
- A beat runs either on that thread itself or is handed to the program's worker threads as a job (fn 0x43ae230 hands it
  to fn 0x537f810, which the job system's worker loop fn 0x221c1f0 runs; the sound thread waits until the beat is done).
  In ExCorvus's start of 16:50 it ran as a job on a worker (the crash's stack).

## 3. What "talks back" means here (INFERENCE from 1 and 2)
- Each beat the heart collects the sound chip's answers and the loop asks how much room the outputs have. So what the
  sound side answers sets how often and how fully the heart beats. In the port, the weave answers for the sound chip
  (weave/xapu.cpp: a submit is answered at once).
- The heart itself does not draw. Whether it starts the pictures: in the log of 16:50 the video's pictures were asked
  right when its sound stream opened (seen once). The video player is given a sound system (the program imports
  BinkSetSoundSystem) - INFERENCE: the video takes its timing from the sound.

## 4. What the port starts show (MEASURED, all 14 port logs)
- In every port start the sound chip was created and connected once (AcpHalCreate, XApuConnect: 14 of 14). INFERENCE: the
  heart beat in all of them (the sound chip is created in its send step; it may be created elsewhere too - not read).
- Only ExCorvus's start of 16:50 opened a sound stream (the first thing the program played). Then the heart fell in its
  own send step, at the copy into the sound area, because the area's address was missing: the weave's answer, not the
  program's fault (CHECK-SOUND-AREA.md: the slot is only read by the program; XApuConnect has to write it).
- Side reading of the reader: a number in the fault, 48000, is very likely the sample rate.

## 5. Open
- Which thread the heart wakes each beat (step 3's semaphore).
- Which pacing way the port takes, and what moves the "room" (who empties the outputs).
- Whether the heart beats in the port at its real pace (no per-beat count in the logs).
- Why only the start of 16:50 opened a stream (who was at the controller then: asked).
