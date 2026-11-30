# CHECK-14 - second reading of FLOW-14-THE-CLOCK.md (2026-11-30, read only)

**VERDICT: GO WITH CHANGES.** The one code line is right, sits in the only place, and cannot deadlock or run away. The
plan's description of the program's round is in the wrong order, its "three rounds earlier" is now MEASURED in a
sharper form, and three sentences in D need correcting before the run, so the run is read against the right picture.

## The code (weave/d3d12_xs.cpp)
1. CODE. Today the flags-2 branch is `frame = current` (9546-9547); flags 2 never sleeps and never takes the timeout
   path (9568, 9572). `handed_out[t]` = frame + 1 of the newest frame handed out, raised only at 9585-9586 and read
   only at 9557 (else branch). Nothing else in weave/ touches it (grep). So `max(current, handed_out[0])` = the next
   frame not handed out yet, or the current one if the program fell behind. Correct as written.
2. CODE. That formula is the else branch's existing rule (9557, with event 0's offset 0: passed = current) minus the
   sleep. Say so in the comment: not a new rule, except that flags 2 now hands out a frame whose start has NOT come
   yet. That part is the weave's own choice (what flag 2 answers is not public, TOGETHER.md 25-29) - name it as OWN
   in the rewritten comment 9262-9270.
3. CODE. The frame is chosen under the lock (9534-9560), handed_out raised under a second lock (9584-9588). Two
   threads calling flags 2 together could still get the same frame. MEASURED: one thread makes every wait (thread
   37168 in run 132556; FINDINGS 3100). No change needed; optionally raise handed_out inside the first lock for flags 2.

## What the program does - MEASURED from the frame ledger
4. Runs 000513, 050320, 081048, 132556 (%LOCALAPPDATA%\whiwhi\game-tests\run-20261130-*\run.err, the first 1,500
   ledger lines): 497 of 497 event-2 waits name exactly the token of the k-th event-0 answer, and each comes right
   after the (k+2)-th event-0 answer, before the (k+3)-th. One return place each (E0 ...244E, E2 ...240B, statistics
   ...2716). Port log 01:35 (L504, 591, 631, 639, 681) shows the same: E2 0x74 after the third E0, E2 0x7a after the fourth.
5. The round's ORDER (run 132556 run.err L2061-2074, L2294-2313, L2856-2877): event 0 (flags 2) -> statistics of the
   token four rounds back -> lists to the queue (slot 35) with the round's own token -> event-2 wait for the token
   of TWO rounds back -> PresentX with the round's own token. Plan A ("E0 -> table -> E2 -> statistics -> lists ->
   present") and B 1-4 have it in the wrong order. Counted from the next round's event 0, the gate is three answers
   back: that is where "three" comes from. Write it as: "before asking a new frame, the program waits until the
   frame of the token it presented two rounds ago has come". The INFERENCE line in A can become MEASURED in this form.
6. Rate check (CODE + simulation). Let d = how many rounds back the round's E2 wait names (measured d = 2).
   - Today: d + 1 rounds per clock frame (d = 1: 60/s, d = 2: 90/s, d = 3: 120/s). The measured 90/s (FINDINGS
     2664-2666) and the ledger triples (0x168 x3 with one 16-29 ms hold, 0x169 x3 ...) both say d = 2. Consistent.
   - Plan: for d = 0, 1, 2 or 3 alike, ONE round per frame (30/s); each round waits about one interval minus its
     work. The token handed out = clock frame + d + 1 (today + 1); with d = 2 it is frame + 3, so "about three frames
     ahead" in token numbers holds.
   - Note: one round per frame follows for EVERY d, so the run cannot confirm the reading (D, 50-51); the ledger
     sequence of point 4 is the proof, the run tests only the clock.
7. Falling behind (MEASURED stalls today, e.g. 12.036 -> 12.611 s in run 132556, 17 frames skipped): with max() the
   next event 0 gets the current frame, the next two E2 waits pass at once, then one per frame - the same short
   catch-up as today. TOGETHER's plain "next frame" would have run 17 unpaced rounds there: the max() is needed.
8. The +64 guard (9548): with the plan tokens stay at most about current + 3. Only event-0 calls without an E2 between
   could push them further: MEASURED, only the three set-up calls (E0 count - E2 count = 3 in each of the 4 runs,
   including the last-10-s rings), seconds apart, so they get the current frame. No run-away, no endless wait.
9. SetFrameIntervalX again: MEASURED three calls per run, all 33,333 us, so the re-base branch (9433-9439) is never
   taken. If it were: frame numbers continue, handed_out stays valid, a sleeping E2 target can shift by at most one
   interval. No deadlock.

## Statistics and present (slot 81, PresentX)
10. CODE. Each present notes its own round's token (13457-13460, 13628; ledger: present 1-4 = tokens of E0 1-4).
    Today three presents share one token and frame_time_of (9341-9351) takes whichever matching slot is last in the
    ring - unique tokens make the answer exact. kFrameTimes 64 vs a lookup 4 rounds back: fine. Queue slot 35 and
    the picture logs only print the token (5169, 12961). Nothing relies on a token repeating.
11. Plan D line 49 "the statistics find a present time for most frames" is already true today: 823 of 886 present
    time only, 63 with display time (FINDINGS 3102-3104). Meant is the DISPLAY time - and that stays a prediction.
    TOGETHER.md 9: that "display time" is the GPU copy finishing, not the screen.
12. INFERENCE, to watch: with the plan a picture is handed over at clock frame (token - 2), i.e. before the frame its
    token names begins (today during or just after it). The weave does not use the token at the present, but the
    program reads these times back in its statistics. If its pacer reacts, new "interval" lines appear in the
    ledger - check for more than the three.

## Risks the plan should name
13. Watchdog wording: plan D 53 "stops itself when a loading watch scope stays open 300 s". measure/watchdog.py 76
    checks only the number 300.0 (and 2.0 at 75); SEQUENCE.md 293-295 reads it as "three hundred seconds without a
    progress report inside a watch scope", FINDINGS 3934 as the scope's length. The record disagrees; say "not
    measured which" and watch both: scope length and the longest stretch without a report.
14. Loading per round: longest loading 85 s (FINDINGS 4698-4701). If loading moved strictly per round, a third of the
    rounds could stretch it to about 255 s. But during loading the program already runs below its clock (FINDINGS
    3935: 1 to 77 pictures a second; the 575 ms stalls of point 7), and the plan slows only clock-bound stretches.
    Watch the loading length; a plain 300 s run is the safe way to see a long loading.
15. Rhythm lines (271-341) are counts only: expect 30 presents, 60 frame waits (event-0 calls are counted too),
    about 30 submissions a second. The ledger's first 1,500 lines will cover about three times as many seconds.
16. Right and only place: yes. Event 0 is asked from one call site, always with flags 2; this branch is the only
    source of repeated tokens. Nothing stacked on another fix; the event-2 rule of 2026-11-27 (9267-9269) stays and
    is what makes the brake work.
17. Docs for the commit: SEQUENCE.md 298-299 ("three times in each frame"), FINDINGS 75-76 (Current state); and
    FINDINGS 2667's "token advanced 171 per 512 presents" measure means something else afterwards (one token per
    present) - mention it in the new entry.
