# FRAME - the frame clock is the weave's own; the program's third number (period) is stored and not used

Beat 1 (set three times in a run), then every frame. ORDER.md entry 14.

## 1. The log lines (verbatim)
Port of 01:35:
- L121 `[d3d12_xs] SetFrameIntervalX: output 0x0, interval 33333 microseconds, period 3, flags 0x0 - the weave's frame clock runs at this interval`
- L122 `[d3d12_xs] ScheduleFrameEventX: event type 0 at 0 microseconds into the interval, fence 0x0, flags 0x0`
- L123 `[d3d12_xs] ScheduleFrameEventX: event type 2 at 0 microseconds into the interval, fence 0x0, flags 0x0`
- L504 `[d3d12_xs] WaitFrameEventX: event type 0, timeout 0 ms, fence 0x0, flags 0x2, token in 0x0 -> frame 115, -12480 microseconds from now`
- L639 `[d3d12_xs] WaitFrameEventX: event type 2, timeout 4294967295 ms, fence 0x0, flags 0x0, token in 0x74 -> frame 116, -189872 microseconds from now`

## 2. How often, which runs (MEASURED)
SetFrameIntervalX three times in every run (port L121, 523, 625), always 33,333 microseconds, period 3. The waits:
the first six are printed; in the port the event-2 waits named frames already 70 to 190 ms in the past, so they were
answered at once.

## 3. What the program asks (MEASURED; RECORD for the names)
Device slots 78 (SetFrameIntervalX: output, interval in microseconds, period, flags), 79 (ScheduleFrameEventX: event
type, offset into the interval, fence, flags), 80 (WaitFrameEventX: event type, time limit, fence, flags, place for a
frame token) and 81 (frame statistics, see FSTATS). Names and argument order from Microsoft's public samples
(Xbox-GDK-Samples, FramePacing, Simple120Hz); the numbers of the event types and flags are not public (FINDINGS
1931-1935).

## 4. Where it asks from (RECORD, FINDINGS 1925-1935; GRAPHICS-CALLS.md 193, locked)
fn 0x247ab10 sets the interval (call at 0x247abd8; three more places call it when the clock changes), with the length
from the program's table 0x61ece60. Each frame, fn 0x2481e90 asks for the current frame start (event 0, no wait,
flag 2), keeps the token in its timing table (0x75de4b0, 16 entries), then waits without a time limit for event 2 of
the frame it names from that table, then asks the frame statistics.

## 5. What the program does with the answer (RECORD)
The token goes into its timing table; the event-2 wait decides when its frame goes on. With flag 2 and no time limit a
failure is fatal (comment 9163-9164). The program's own pacer, run loop and watchdog run normally up to the fault
(SEQUENCE.md 236-240); "the program gets round its frame loop three times in each frame" (SEQUENCE.md 241-242).

## 6. The Windows twin
There is no SetFrameIntervalX on the PC. What Windows has for the same purpose (public): the screen's own rhythm
(IDXGIOutput::WaitForVBlank, the output the weave already holds for MODES), and the swap chain's frame-latency
waitable object with SetMaximumFrameLatency (IDXGISwapChain2), which wakes a thread when the swap chain can take the
next picture. INFERENCE: one of these is the twin of "wake me at the start of the display's next interval"; the
period (3) may be the twin of the latency depth. Not measured.

## 7. What the weave answers, and where (CODE)
weave/d3d12_xs.cpp 9151-9168 (comment) and the three functions after it: a clock of the weave's own on
QueryPerformanceCounter from the first SetFrameIntervalX: frame k of event type t is at origin + k x interval +
offset[t], the token of frame k is k + 1. `period` is stored in `g_clock.period` (9339) and read nowhere. Four stated
choices (9160-9168): a wait hands out the newest passed event not handed out yet, else sleeps to the next one;
flag 2 answers at once with the current frame's token; a token passed with an event type other than 0 names the frame
to wait for (changed 2026-11-27); a wait that runs out answers "wait timed out".

## 8. Why
"On a PC there is no console frame scheduler, so the weave keeps the clock itself" (9157). "The clock is a timer, not
a display" (FINDINGS 499-501).

## 9. Is there a fix already, and why is it not used
No answer from the screen exists in the weave. The weave's own present pacer was removed on 2026-11-27 (FINDINGS
1941-1943). A frame-clock change is on hold by ExCorvus's decision (pending list).

## 10. The record
FINDINGS.md 496-501, 765-769, 1923-1952, 2329-2333, 3071-3090; SEQUENCE.md 141, 236-246 (marked OWN); the 11-29
Current state: "The weave's frame clock is its own and lets the program show three pictures in each frame."

## 11. Port only?
No.

## 12. Data points still missing
- What the period asks of the Windows console, and what event type 2 is (both at offset 0 here).
- Whether the Windows console's frame start is the screen's vertical blank (no public source beyond the samples'
  names).

## 13. At the source or stacked?
**AT THE SOURCE, but the weave's own answer where Windows has a partial twin.** The program's calls are answered where
they are made and nothing downstream corrects them; but the rhythm comes from a timer of the weave's, not from the
screen Windows drives, and the period is taken and dropped. Its history shows one rule of its own corrected by
another (token t - 1, then t): a sign of answers made up at this place rather than taken from Windows.
