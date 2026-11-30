# Does the program's send-out walk with the sound? (reading, 2026-11-30, read only, no run, nothing changed)

> Written in the agent's working folder on 2026-11-30 and committed as it was written (ExCorvus, 2026-11-30: "you
> can commit every file we create, just not the illegal ones"). A reading, not checked by a second reader. The raw
> listings it names stay on the PC: listings of the program's code are not committed (AGENTS.md, safety rule 2).
> Line numbers of FINDINGS.md in it are those of that afternoon; the Current state block at its top has grown since.

ExCorvus: "is the sound what the frames walk alone?" - frames meaning "only the part that sends the picture out".
Scripts and raw readings: WORK\sound\behaviour\sendout\. Marks: MEASURED / CODE / RECORD / INFERENCE. See BEHAVIOUR.md.

## FOR EXCORVUS, in plain words
- The send-out has a small road of its own. The thread that draws hands three kinds of notes, in order, to one
  separate send-out thread: "a frame begins", "here are the drawn lists", "send this picture". The send-out thread
  carries them out one by one: it asks the frame clock "which frame is now", hands the lists over, waits for the
  clock, then sends the picture out. The drawing thread may be at most one picture ahead: before it hands over the
  next "send this picture" note, it waits until the last one has gone out.
- What the send-out waits for is the frame clock alone (on the PC, the weave's frame clock). Nothing on this road
  reads the sound's clock or its beat count, and nothing waits on anything the sound side releases. As far as I could
  follow it, the send-out does not walk with the sound. It walks with the frame clock.
- The sound walks with Windows' own sound output, and the send-out walks with the frame clock. These are two
  separate clocks, and in the program they do not hold hands.
- Where they come near each other:
  - the video: its picture timing (Bink's "wait or show the next picture") sits in the video's own step, which is
    off the send-out road; the video's sound goes to the heart (BEHAVIOUR.md);
  - the program's shared job workers, which also run the heart's beats;
  - a frame counter that the send-out moves on once per picture: the video and a few other parts read it as a stamp.
- Unknown: the callbacks the drawing code adds to its notes; what the Windows console's own frame clock answers.

## 1. Who calls what, on which thread, in what order (MEASURED unless marked)
- The weave's side of the calls (CODE; offsets are of device / queue tables): device slot 78 SetFrameIntervalX,
  79 ScheduleFrameEventX, 80 WaitFrameEventX, 81 statistics (d3d12_xs.cpp 9384-9441, 9556, 9592, 9621, 9659); queue
  32 PresentX (13590), 35 the submission of lists (5276-5330), 16 Signal, 18 the timestamp frequency.
- All call sites in the program (scan of the 48 functions that load the device pointer 0x8759d00):
  slot 78: 0x247abd8 only; slot 79: 0x247abfc (event 0), 0x2478de4 and 0x24900e3 (event 2, offset 0); slot 80:
  0x2482405 (event 2), 0x2482448 (event 0, flags 2), 0x2484637 (event 0, flags 0, no time limit, only in a mode
  where the timing-table entry's +0x20 == 2; the ledger never shows it - RECORD CHECK-14 16); slot 81: 0x2482710
  (fn 0x24826a0); PresentX 0x24824c1; slot 35: 0x2482689 (frame lists, last argument 0) and 0x24821dd (list
  batches, argument 3). Every call of the frame round (event 0 with flags 2, the statistics through fn 0x24826a0, slot
  35, event 2, PresentX) is made from one function, fn 0x2481e90; slots 78/79 belong to set-up and re-schedule.
- The send-out thread: fn 0x2481e90 is a thread start (its address is used once, in fn 0x5caba60, which hands it to
  the program's thread maker fn 0x1ad0ef0, stack 0x8000). fn 0x5caba60 is called by the graphics set-up fn 0x2478440. It
  waits on a counting semaphore of its own (0x75e0dd0) for the next note in a 0x60-place ring at 0x75df2a8, 0x48 bytes
  per note (each note holds up to 256 records of 0x50 bytes). That is the "one thread makes every frame call" of the
  record.
- Who writes the notes (fn 0x1f6330 copies them in, under the lock 0x75e0da8; it waits on 0x75df2a0 when the ring
  is full):
  1. "begin" (record kind 3): fn 0x2483f40 -> fn 0x2484180 (timing mark 7, queue slot 18) -> fn 0x24844d0, which
     stamps the frame number 0x6cee308.
  2. list batches (kind 0; kind 1 = a callback): fn 0x50bb280 from many drawing places (fn 0x1f6130, fn 0x607530,
     fn 0x5eb2a00 after the frame, fn 0x2a42d0 in the frame end).
  3. "present" (kind 2, record 0x75e0dd8): fn 0xc9e5e0 -> fn 0x24846d0 (pumps Windows' messages with PeekMessageA,
     TranslateMessage, DispatchMessageA; timing mark 8; picks the back-buffer surfaces from tables 0xa9439a8 /
     0xa9439b8 by index 0xa9437b0) -> fn 0xcd72b0 -> fn 0xcd7320. fn 0xcd7320 WAITS on 0x75e0e78 (released once at
     thread start, then by the send-out thread after each present), fills the record, hands it in. Then fn 0x2474740
     moves the frame counter 0xa9437ac and the back-buffer index on by one.
  Both 1 and 3 run in the drawing round fn 0x23cefe0 (begin/end pairs at 0x23cf106-0x23cf115). Its thread starts at
  fn 0x23cefb0 (thread maker 0x1ad0ef0 in fn 0x23ceed0, stack 0x57800), and the round has its own hand-shake (release
  [0xa210ce8], wait [0xa210ce0], made in fn 0x5ca7b50).
- What the send-out thread does with them, in this order:
  - "begin": WaitFrameEventX(event 0, time limit 0, flags 2) with a token out (0x75e0e88); a failure stops the program
    (int3 at 0x2482452). Then the statistics of the token from four begins back (a ring of 4 at 0x75df270/0x68919e0).
    Then the token goes into the timing table 0x75de4b0[frame & 15] + 8, and the frame lists go to slot 35 with the token.
  - list batches: up to 256 lists per slot-35 call (argument 3), then each record's callback.
  - "present": if the record's mode changed, SetFrameIntervalX/ScheduleFrameEventX again (fn 0x247ab10); timing mark
    5; WaitFrameEventX(event 2, no time limit, flags 0) for the token in the table at frame - [0xa94390c]; PresentX
    with the plane records (token, surface, rectangle); timing mark 6; then 0x75e0e78 released by 1 (the drawing
    thread may hand in the next present). Then the fence is signalled (slot 16).
- So the record's round (RECORD CHECK-14 5) is the order of the notes. The "two rounds back" is the program's own number: [0xa94390c] = byte [settings + 0x20c] | 2,
  written in fn 0x22434a0 at 0x22435fc next to 1,000,000 / fps (clamped to 1,000 at most). It is at least 2 (MEASURED);
  the ledger's 2 means that byte was 0 or 2 (INFERENCE).
- The pace comes only from the event-2 wait (on the PC the weave's clock, QPC + Sleep, CODE 9423-9441) and the single
  present in flight (0x75e0e78). Timing marks (fn 0xa1c290): QPC times into the frame's entry of 0x75de4b0 (+0x28 +
  mark x 8); 5/6 around the present, 7 begin, 8 end. The table's 10 users name no sound global (shared.txt).

## 2. Does anything on that road read the sound clock or wait on the sound? (MEASURED; how far followed)
- Followed: 26 road functions (send-out thread, note writers, begin/end, drawing round, timing marks, interval set-up,
  the event-2 re-schedule fn 0x2490080, the 'presented' waiter fn 0x248b3f0, the video step). For each: direct calls
  and tail jumps 6 levels deep (up to 607 functions), against the sound globals (engine pointer 0xa924088, 0xaa31c34 /
  38 / 3c, bus table 0x9ae9950, sound semaphores 0x9aea320 / 328, the timer's 0xaa414f8 / 0xaa41500, sound area and
  client slots, the video sound ring 0x9ae9948) and against the sound's functions (beat, sound thread,
  audioFrameTimer, fn 0x43a6b40, fn 0x1d1b800 / 0x5e13840 / 0x4e52b30 and the three bus users).
- Result: no road function names a sound global, and none reaches a sound function. The few hits were checked by
  hand and are not links:
  - paths through .pdata ranges that are wider than their function (fn 0x4d9c130 -> 0x3a10 ... -> fn 0x4da4590,
    which returns sound engine + 0x1660; fn 0x4b40 -> ... -> fn 0x4f208e0; fn 0x2484a70 -> 0x2218900): the "call"
    lies in a different stub after the int3 padding;
  - the generic waits (fn 0x2a1be0) and releases (fn 0x4daa220) on the road use the drawing hand-shakes 0x71b9070 /
    0x71b9088 (fn 0x2218220 / 0x22185a0) and 0xa210cf8 / 0xa210ce8, not a sound handle.
  - the program's light semaphores (fn 0x6180 wait, fn 0x62d0 release) are generic.
- Calls through objects, followed where they can be pinned: the device 0x8759d00 and the queue 0x8759ff8 are the
  weave's (CODE); in fn 0x24846d0 the only calls through registers are Windows' message calls; fn 0x2484180 calls
  queue slot 18. Not pinned: the callbacks of kind-1 records and the objects called after each list batch
  (0x2482201, 0x2482242). They come from the drawing code's submit chains (fn 0x1f6130 / 0x607530 copy them in).
- The bus table's three-beat hand-back: fn 0x5e13840 only allocates a half and hands it to fn 0x4e52b30. The halves'
  users (via fn 0x1d1b800: fn 0x59c2710, 0x5a9fc40, 0x5ccabb0) are not reached from the road.

## 3. The video's picture timing against the send-out
- The video step fn 0x2ef0e0 (BinkWait / BinkShouldSkip / NextFrame / DoFrameAsync + DoFrameAsyncWait with no time
  limit, BinkDoFrame) runs from the movie objects' update (fn 0x2349d80 <- fn 0x23495a0, in a table at .rdata
  0x61bb288; fn 0x51b45b0 <- fn 0x2349780 / 0x3a1a180 / 0x3a1a500). It is not reached by direct calls from the
  drawing round, begin, end or the send-out thread, and it reaches none of them. No Bink, xapu, AcpHal or chad import
  is reached from the road (bink_reach.txt).
- A presented frame carries the program's own back-buffer surfaces (one, or a second when 0xa9438f4 == 1), never
  a Bink buffer. The send-out waits for no video picture; the video waits for its own decode inside its own step.
- The video's picture reaches the frame as a texture the drawing uses: Bink's buffers are registered in fn 0x442f760
  (BinkRegisterFrameBuffers), and the drawing that uses them was not read (INFERENCE).
- One tie: the video step writes the send-out's frame counter 0xa9437ac into the movie (+0x1a8 + index x 4, at
  0x2ef316), so the video knows in which picture its frame was made. Its "every n-th call" divider (+0x1c0 / +0x1f4)
  counts its own calls, not presents.

## 4. Anything else that ties the send-out to the sound
- The frame counter 0xa9437ac (91 readers). Four functions between 0x4da8bd0 and 0x4f24280 stamp or compare it
  ("used in frame n"). None of them loads the sound engine pointer; whether they are sound code: not read.
- The job system: the beat is offered through fn 0x50f6bb0 (RECORD BEHAVIOUR 3), the same job push about 30 other
  parts use, one graphics function among them (fn 0x2480100). The road functions above do not reach it directly.
  INFERENCE: the beat and the drawing can compete for the same workers; no data passes between them that way.
- No shared lock: the sound's locks (output object +0x20, bus table) and the road's (0x75e0da8, the light semaphores)
  are different objects. The weave (CODE): d3d12_xs.cpp has no sound reference; its clock stands apart from xapu/acp.

## What stays unknown, and what would settle it
1. The kind-1 callbacks and the after-batch objects on the send-out thread: read the drawing code's submit chains
   (who fills the records that fn 0x1f6130 / 0x607530 copy, +0x18 / +0x10) and pin their tables.
2. Calls through objects deeper on the road (up to 143 per root, unfollowed): pin each table from its constructor.
3. Whether the four frame-counter readers in 0x4da8bd0-0x4f24280 are sound code: read their callers up to an owner.
4. Whether the heart and the drawing compete for job workers in a run: one log line per beat taken by a worker vs. run
   by the sound thread itself, next to the present times (a run, ExCorvus's start).
5. Who writes the mode in which event 0 is waited with no time limit (fn 0x24845b0, entry +0x20 == 2); and what the
   Windows console's frame clock answers for flag 2 and event 2 (not public; RECORD FLOW-14 C).
