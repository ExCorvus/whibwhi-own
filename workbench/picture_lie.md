# The way the picture is shown (opened 2026-11-29 ~16:20, real clock)

## ExCorvus's instinct, her words
"i am noticing something about the picture. we gave it a way to force it fullscreen and that. but what if the way the
picture draws is  lie too- that fits to the idea that the game itself checks the colors"

MEANING (as I understand it, to be checked with her): like the texture 'kinds' and some shaders, the program's
"show this picture" call may not be what it looks like. We took it at its word in ONE respect and never looked at
the rest.

## LOOKED UP (no new reading of the exe, no run)
- weave/d3d12_xs.cpp, comment above the presentation part (queue slot 32, PresentX, the image's call +0x24824c1):
  the program hands (queue, plane count, plane records, present parameters). A plane record is 0x48 bytes:
  +0x00 frame token, +0x08 number of surfaces (1), +0x10 pointer to the surface pointer, +0x18 pointer to a
  16-byte rectangle {0,0,width,height}, +0x20 pointer to 16 MORE BYTES (NEVER READ), +0x28 a 32-bit colour-space
  number.
- What the weave does: takes the surface, copies it whole into a swap chain on the window, presents. STATED LIMITS in
  its own comment: only the first plane; the rectangle, the colour space, the frame token and the present parameters
  are NOT USED.
- docs/exe-map says almost nothing about this call (MAP 4.7 / CHANNELS row 12 name it only for cadence).
- Already measured and never questioned: THREE presents per frame of the frame clock (90 presents a second for 30
  frames; FINDINGS 2026-11-28 'a steady 30-frame rhythm'). Whether the three name the same surface, the same
  rectangle, the same colour number: NOT KNOWN.
- Run 16:13 (measuring run of the game test): never more than one plane per call; every picture read back is one
  value in all pixels (0x00000000).
- Her earlier words on the same theme (2026-11-28): "there is a screenshot check the original game takes as a sorta
  handshake", "it answers the weave with specific colorcodes". Measured then: the program asks Windows for no
  screenshot feature. Whether the program reads its own picture back some other way: not measured.

## ONE MEASUREMENT THAT WOULD ANSWER IT (not built, needs her word)
Measuring run only, read only: for the first presents and then at powers of two, write down everything the program
says in the call - which surface (same or different across the three of one frame), the rectangle, the 16 unread
bytes, the colour number, the parameters block as words - and count how many different combinations there are.
## ExCorvus, a few minutes later (her words): "the frampacer draws the window..."
MEANING (mine, to check with her): the thing that puts the picture on the screen is not the "show this" call by
itself - it is the frame pacer (the frame clock: frame events, frame tokens, frame statistics; device slots 78-81
together with PresentX). The present call hands a picture over FOR a frame token; the pacer decides when (and
perhaps what of it) is on screen. The weave shows a picture the moment the call comes and does not use the token.

## COMMITTED first (her "let's start"): head 722e508, 1234 commits, release build-1230 (layout question = rows,
## the program's own textures as they lie, FINDINGS 'a shader is a rule and what completes it').

## LOOKED UP for "the frame pacer draws the window" - from the EXISTING record of run 16:13, NO new run
- The frame ring ('[frames]' lines, last 10 s before the fault) shows the program's frame thread doing ONE round
  = { wait for event type 2 with a token handed in, no timeout; wait for event type 0 with flag 2; frame
  statistics }, and it does this round THREE TIMES per 33 ms frame:
    round 1: token in N, out N+1, the wait really waits (~31 ms)
    round 2: token in N again, out N+1, comes back at once (0-1 us)
    round 3: the same, at once
  then the next frame: token in N+1. The three presents per frame (90 a second) are these three rounds.
  All four return places lie in ONE function of the image: wait +0x248240B, wait +0x248244E, statistics +0x2482716,
  present +0x24824c1 = the program's own pacer/present loop.
- The program sets its interval with SetFrameIntervalX(output, 33,333 us, PERIOD 3, flags 0). The weave stores the
  period and NEVER USES IT (d3d12_xs.cpp ~9295). Three rounds per frame and a period of three: noted side by side,
  NOT established as cause.
- The weave's frame clock is the weave's OWN (comment at d3d12_xs.cpp ~9107: "On a PC there is no console frame
  scheduler, so the weave keeps the clock itself ... Choices that are ours, not measured console behaviour"): it
  runs on QueryPerformanceCounter, not on the screen; a wait for a token that has already come answers at once.
- The picture is handed to the swap chain with Present(0, ...) = at once, not on the screen's beat (~12281).
- Frame statistics (device slot 81): the program asks kinds 0x11100 for 6 entries each round and gets 1 or 2 back;
  the weave answers kind 0x1000 always, 0x10000 only when the swap chain reported 'shown', 0x100 never (record of
  2026-11-28).
MEANING: her sentence holds in a measurable sense - pictures reach the window through the program's pacer loop,
and the weave's stand-in for the pacer is partly its own invention (its own clock, an unused period, statistics
with holes, presents not on the screen's beat). What the loop EXPECTS (why it goes round three times; what ends a
round) is not read: it is one function of the image around +0x2482400..+0x2482720.
NEXT (proposed to her): read that ONE function, read-only, then write the flow of the pacer for her to check.

## ExCorvus (her words): "the uncomfortable part are things we already measured over several places all through our project"
MEANING: I presented known things as a new discovery. They are in the record, scattered; her sentence 'the frame
pacer draws the window' is what ties them into ONE picture. Not to be re-read in the exe: to be laid together.

THE PLACES (all already in FINDINGS / the code):
 1. 2026-11-27 'the frame rhythm and the frame pacer, read in the executable': the program has its own frame pacer
    (interval fn 0x1e0fb30 kept at 0x98f84ac; 'how many frames back the program waits' 0xa94390c). Each frame
    (fn 0x2481e90) it asks the current frame start (event 0, no wait), keeps the token in its own timing table
    (0x75de4b0, 16 entries), waits without limit for event 2 of the frame it NAMES FROM THAT TABLE, and asks the
    frame statistics. ExCorvus then: "it clocked 900 times because it was missing important parts of the web".
    The entry's own last words: "Still missing: the frame statistics".
 2. Same day: the weave's own present pacer removed; the weave's clock runs on Windows' timer, not the screen
    (stated choice; 'tying it to the screen is a separate later step' - never taken).
 3. 2026-11-28 'a steady 30-frame rhythm': per frame 3 presents, 6 waits, 6 submissions, 9 lists.
 4. 2026-11-28 'last 10 s': statistics answered with a DISPLAY time for 63 of 886 frames only; kind 0x100 never.
 5. PresentX (code comment): rectangle, colour number, token, parameters not used; handed over with Present(0).
 6. The window: made at its source; not in front in runs I start; the Radeon sign in runs she starts.
 7. 2026-11-29: with real draws the program runs below its frame clock and hardly waits.
 8. The graphics device lost twice, both in the first handful of pictures ('same work, sometimes fatal').
 9. Today: SetFrameIntervalX carries a period of 3 that the weave stores and never uses.
LAID TOGETHER (stitching of measured pieces; the joins are inference): the pacer hands a picture over for a frame,
then asks 'was it shown, and when' and names the next frame to wait for from what it hears. The weave's answer to
that question is mostly 'not known'. So the pacer has nothing to pace by: it goes round three times a frame and
pushes a picture each time. The missing thread has been named in the record since 2026-11-27.
NEXT (no run, our own code): why the weave knows 'shown' for so few frames (where shown time comes from at the
swap chain, and what Present(0) three times a frame does to it); then the flow for her.

## READ IN OUR OWN CODE + THE EXISTING LEDGER (her "go ahead"; no run) - ~16:50 real clock
WHY 'SHOWN' IS KNOWN FOR SO FEW FRAMES (d3d12_xs.cpp ~9174-9206, ~12281-12302):
 - every present is noted as (token, the swap chain's present count, time handed over); the picture is handed over
   with Present(0, ...) = at once, not on the screen's beat;
 - the swap chain names only its NEWEST shown present; only the entry with that present count gets a shown time;
 - three presents share one token, and the answer for a token takes one matching entry -> mostly one without a
   shown time. So the hole is a consequence of three presents per token, not a cause of its own.
THE ROOT, READ FROM THE LEDGER OF RUN 16:13 (first 64 lines; measured):
 - one pass of the program's loop = wait for event 2 (no limit) with a token handed in; ask event 0 with flag 2 and
   timeout 0 for a token; ask the statistics.
 - the token handed to the event-2 wait is EXACTLY the token event 0 gave THREE PASSES EARLIER (checked on the
   start-up passes where every token differs: e4, 142, 15e, 171, 184 ... -> waits on e4, 142, 15e, 171, 184).
   The statistics are asked for the token of four passes earlier (already in the code comment, fn 0x24826a0).
 - the weave's clock gives event 0 / flag 2 'the current frame of the wall clock': every pass inside one frame
   length gets the SAME token; three passes later the first of them waits one frame, the other two find their
   frame already there. Hence three passes, three presents per frame.
THE NUMBER THREE IS THE PROGRAM'S OWN:
 - read in the exe (one function, fn 0x247ab10, Temp\opencode\pacer_public\fn_247ab10.txt): SetFrameIntervalX(
   device, output 0, length from its table, PERIOD = constant 3 (2, or a computed number >= 3, in one mode with an
   offset), flags 0), then ScheduleFrameEventX(event 0, offset, 0, 0).
 - PUBLIC SOURCE (Microsoft's Xbox-GDK-Samples on GitHub, Samples/Graphics/HDR10/DeviceResources.cpp, fetched to
   Temp\opencode\pacer_public): that third argument is written there as
   "m_backBufferCount - 1u /* Allow n-1 frames of latency */". The sample waits once per frame for the origin event
   (no token handed in, a new one comes out) and presents with that token; with HDR it presents TWO planes with two
   colour spaces (the second for the system's recording).
 MEANING: the program tells the frame scheduler 'let me be three frames ahead' and paces itself by waiting for the
 frame of three passes ago. Its pacer counts PICTURES (frames in a pipeline). The weave's clock counts TIME and
 knows no pipeline. That mismatch is the weave's, written in its own comment as 'choices that are ours'.
OPEN POINT (not public, not measurable on a PC): what the Windows console answers to 'event 0, flag 2, no wait'.
 Reading b: a new frame of the pipeline each call (then the event-2 wait is the brake). Reading c: the current
 frame, and the present is the brake (it waits when the allowance of three is used up). Both give ONE pass per
 frame. Windows has both notions at its swap chain: 'at most N frames waiting' (maximum frame latency) and
 presenting on the screen's beat.
FLOW TO GIVE HER (not built): the program's two numbers (frame length, three ahead) go to Windows' swap chain; a
 token names one picture of the pipeline; one pass = one picture = one answer 'shown at' from Windows.
 To look up before building: what vkd3d's swap chain offers (sync interval, frame latency, statistics per present).

## 2026-11-29 ~17:50 - ExCorvus: "i think the game itself contains fsr4 anyways. it smells like the real render is happening in 720"
- MEANING: the picture the program draws inside may be much smaller than the picture it shows; its own upscaler
  (FSR 4, shipped in the installation) would make the big one. Then 'how the picture is drawn' has one more fold.
- What the record already has that fits (measured, scattered): the installation ships an FSR 4 upscaler library; the
  program imports its create / destroy / dispatch / query functions and has called NONE of them before the fault;
  among the textures the program makes itself there is a 1280 x 720 one (the same address placed as a target,
  format 42, and viewed as format 67) and a 128 x 72 one with 7 levels; the depth texture asked for is 2560 x 1440;
  the picture handed to the screen is 3840 x 2160.
- NOT measured: which of these sizes the scene is drawn in; whether the upscaler is ever asked (the run ends before).
