# Step 14 - the frame clock: each "now" hands out the next frame (the change ExCorvus put on hold on 2026-11-29)

Written 2026-11-30 ~13:40. ExCorvus: "we need to apply the clock" (after: "our frameclock is the framepacer derivative
we wrote, right?"). The change is the proposal of WORK\time_strand\TOGETHER.md 45-49 (2026-11-29 ~18:00, "nothing
built"), put on hold then by her; its reading is TOGETHER.md 32-43 and TIME-STRAND.md section 1.

## A. What is measured (with sources)
- The program's own frame pacer (fn 0x1e0fb30) turns its target rate into 1,000,000 / fps microseconds; the graphics
  set-up hands it to the clock: SetFrameIntervalX(output 0, 33,333 microseconds, 3, flags 0), three times in every run
  (FINDINGS 2026-11-27 "the frame rhythm and the frame pacer", 1941-1953; FRAME.md section 2).
- One thread makes all frame calls (FINDINGS 3100-3101, run 18:48). Each round of its frame function (fn 0x2481e90):
  WaitFrameEventX(event 0, time limit 0, flags 2) -> the token goes into its own timing table (0x75de4b0, 16 entries)
  -> WaitFrameEventX(event 2, no time limit, flags 0, the token it names from that table) -> frame statistics (device
  slot 81) of the frame four rounds back (comment above w_device_slot81) -> its lists to the queue (slot 35) and
  PresentX with a token.
- On the weave's clock today (weave/d3d12_xs.cpp w_wait_frame_event ~9521-9592): flags 2 answers the frame the wall
  clock is in (`frame = current`), so three rounds in one frame get the same token; the event-2 wait for token t lasts
  until frame t has come on the clock (rule of 2026-11-27). Measured result: per frame of the clock 3 presents, 6
  frame waits, 6 submissions, 9 command lists - 90 presents a second where the program asks for 30 (FINDINGS
  2026-11-28 "a steady 30-frame rhythm", 2664-2667); the statistics: 63 of 886 frames with a display time (3102-3104).
- INFERENCE (TOGETHER.md 36-39, not measured): the event-2 wait names the token of three rounds earlier (the number 3,
  the 16-entry table). Port start 01:35 L504 / L639: event 0 gave frame 115 (token 0x74), a later event-2 wait named
  token 0x74. Public sample page (FramePacing): "Each frame carries a D3D12XBOX_FRAME_PIPELINE_TOKEN through update,
  graphics, compute, and PresentX" - every round its own token.

## B. The flow as pushes, and where the weave sits
1. The program's frame thread asks "which frame is now" (event 0, flags 2, no waiting). The weave's clock answers a
   token. [the weave: device slot 80]
2. The thread writes the token into its own table, then asks to wait for event 2 of a token from that table. The weave
   sleeps on Windows' timer (QueryPerformanceCounter, Sleep) until that frame has come, then returns. [the weave]
3. The thread records its work, hands its lists to the queue (slot 35) and hands the picture over (PresentX) with a
   token. The weave copies the program's surface into the swap chain and presents at once (sync interval 0); vkd3d
   gives it to the driver, the driver to the screen. [the weave at the hand-over; vkd3d; driver]
4. The thread asks the statistics of an older frame (slot 81). The weave answers from the times Windows measured.

## C. The change (one place)
- weave/d3d12_xs.cpp w_wait_frame_event, the flags-2 branch: today `frame = current`; new
  `frame = (std::max)(current, g_clock.handed_out[type])` = the next frame not handed out yet, never one already past.
  So no token is handed out twice; when the program falls behind the clock, the frames it missed are skipped, not
  handed out one by one (TOGETHER.md said "the NEXT frame each time"; the "never one already past" is my addition,
  to be checked).
- handed_out is updated as today (frame + 1). The event-2 rule, the present, vkd3d, the swap chain: unchanged. The
  number 3 stays unused (the program's own wait is the brake if the reading holds).
- The comment block above the clock (~9262-9270, rule 2 "flag bit 2 ... answers at once with the current frame's
  token") rewritten; the first six wait lines already print token in / frame out.

## D. What should follow if the reading is right (said before, not measured)
- One round per frame: the tokens run about three frames ahead of the clock; about 30 pictures a second instead of 90;
  the statistics find a present time for most frames; the watchdog's progress reports as before.
- If the program does not settle at one round per frame, the reading is wrong: written down, and the change is taken
  out again (TOGETHER.md 49).
- Risk said before: if part of the loading is done once per round, loading takes longer in wall time (not measured).
  The program stops itself when a loading watch scope stays open 300 s (measure/watchdog.py); the longest loading seen
  in a boot run was about 85 s (run 2026-11-30 05:00). Watch the loading length.
- The overlay ExCorvus plans to show would then count the program's own rate, not three times it.

## E. Test
- weave\build.cmd (27 tests); game test with -Show, started by me, one run, on screen; the measuring run's rhythm
  lines (presents, frame waits a second) and frame ledger (tokens in and out) show the result. PASS -> commit
  d3d12_xs.cpp, docs/SEQUENCE.md ("T, the weave's side": "three times in each frame"), FINDINGS (entry + Current state
  "lets the program show three pictures in each frame"). Into the port only with her word.

## G. Taken from the reader (CHECK-14.md, GO WITH CHANGES)
- MEASURED (frame ledger of runs 00:05, 05:03, 08:10, 13:25; 497 of 497 in each): a round goes event 0 (flags 2) ->
  statistics of the token four rounds back -> its lists to the queue with its own token -> event-2 wait for the token
  of TWO rounds back -> PresentX with its own token. So: before asking a new frame, the program waits until the frame
  of the token it got two rounds ago has come (counted from the next event 0: three answers back - where "three"
  comes from). Sections A and B had the order wrong; this replaces them.
- Today the clock lets three rounds through per frame (two back + one): the measured 90 a second. With the change one
  round per frame whatever the distance; tokens run about three frames ahead. The run cannot confirm the reading (one
  per frame for every distance); the ledger above is the evidence, the run tests the clock.
- The new rule is the else branch's existing one (9557) without the sleep; new is only that flags 2 now hands out a
  frame that has not begun yet: the weave's own choice, said so in the comment. handed_out is raised inside the same
  lock for flags 2 (one thread makes every call, measured; this keeps it right if two ever did).
- Falling behind (a 575 ms stall at 12.0-12.6 s in run 13:25): the max() hands out the current frame, two rounds pass
  at once, then one per frame - without it 17 unpaced rounds. The +64 guard is never reached; the interval is set three
  times, always 33,333 us (no re-base).
- Statistics: unique tokens make the answer exact; the present time is already there today, the DISPLAY time is the
  prediction. A picture is now handed over before its token's frame begins: if the program reacts, more than three
  "interval" lines appear in the ledger - watch.
- Risks reworded: what the 300 s of the watchdog measures is not measured (SEQUENCE: without a report inside a scope;
  FINDINGS 3934: the scope's length) - watch both. Loading: below the clock already while loading; watch its length.
- Docs: SEQUENCE.md 298-299, FINDINGS Current state 75-76; the new entry says that FINDINGS 2667's "token advanced 171
  per 512 presents" measure means something else afterwards.