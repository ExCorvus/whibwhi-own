# THE FLOW OF THE FRAME PACER (written 2026-11-29 ~17:00 real clock, for ExCorvus to check; NOTHING BUILT)
Her words that opened it: "what if the way the picture draws is lie too", "the frampacer draws the window...",
"the uncomfortable part are things we already measured over several places all through our project", "write it".
Sources: picture_lie.md (same folder) - the record laid together, the ledger of run 16:13, our own code, one
function of the exe (fn 0x247ab10), Microsoft's public sample (Xbox-GDK-Samples, HDR10/DeviceResources.cpp).

P = what the program does (measured).  W = where the weave sits.  WIN = what Windows has for it.

## SET-UP (once, and again when the program changes its frame rate)
P1  The program tells the frame scheduler two numbers: how long a frame is (33,333 us) and THREE - in Microsoft's
    public sample that third number is "allow n-1 frames of latency". It names no screen (output 0).
    W today: starts a clock of its own on a Windows timer; writes the three down and never uses it.
    WIN: the swap chain (vkd3d's, D3D12-shaped) has 'at most N frames waiting' (SetFrameLatency), 'this many
         pictures a second' (SetTargetFrameRate) and presenting on the screen's beat (Present with a sync interval).
P2  It schedules two events in every frame: event 0 and event 2, both at the frame's start.
    W today: remembered on its own clock.

## EVERY ROUND OF THE PROGRAM'S LOOP (one function of the image; fn 0x2481e90 by the record of 2026-11-27)
P3  It waits, with no time limit, for event 2 of the frame it was given THREE ROUNDS EARLIER.
    W today: 'has that frame come on my clock?' - for two rounds of three the answer is 'yes, long ago'.
P4  It asks event 0 'which frame is it now - do not wait' and keeps the answer in its own table of 16.
    W today: the frame of the wall clock: the SAME answer for every round inside one frame length.
P5  It asks 'how did the frame of four rounds ago go?' (frame statistics; it reads 'handed over at' and 'shown at').
    W today: 'handed over at' always; 'shown at' for few, because three pictures carry one frame number and Windows
    names only the newest shown one.
P6  It records its lists, submits them, and
P7  shows the picture: 'this picture, for this frame number' + a rectangle, 16 bytes never read, a colour number,
    a block of settings.
    W today: copies the picture into the swap chain and presents AT ONCE (sync interval 0); the frame number, the
    rectangle, the colour number and the settings are not used.

## WHAT GOES WRONG (measured; the join between the pieces is my reading)
The program's pacer counts PICTURES - a pipeline three deep. Nothing in the weave ties a round to a frame: the
clock counts time and the present never waits. So three rounds fit into one frame, three pictures are pushed per
frame, the 'shown at' answers cannot match, and the pacer has nothing to pace by.

## THE SAME FLOW, WOVEN TO WINDOWS (proposal)
P1  -> the two numbers go to Windows' swap chain: 'at most three frames waiting' and 'one picture per frame
       length, on the screen's beat'.                                              [new: W hands them on]
P7  -> the picture is handed to the swap chain ON THE SCREEN'S BEAT. When three are waiting, Windows makes the
       hand-over wait - that is Windows' own brake, the twin of 'allow three frames of latency'.   [new]
P3/P4 -> with the brake in place a round lasts one frame, so each round gets its own frame number and the
       'three rounds earlier' wait finds what it expects.                          [the clock itself NOT changed yet]
P5  -> one picture per frame number: Windows' 'shown at' belongs to exactly one frame.   [follows by itself]
What the program says with the picture (rectangle, colour number, 16 bytes, settings): WRITTEN DOWN in the same
run, not acted on yet - Windows has a twin for the colour number (the swap chain's colour space) if it is needed.

## WHAT IS TAKEN, NOT MEASURED
- What the Windows console answers to P4 ('now, do not wait') is not public. Two readings (a new frame of the
  pipeline each call / the current frame, with the hand-over as the brake). Both end at one round per frame. The
  proposal follows the second because Windows' swap chain behaves that way by itself.
- That vkd3d's swap chain really makes the hand-over wait when its frames are used up: its code has the pieces
  (frame latency, an inner wait); to be read before building.

## ORDER
Step 0 (read only, our fork): how vkd3d's swap chain treats sync interval, frame latency and target frame rate.
Step 1 (behind a switch, like the first way): P1 and P7 as above. Nothing else changes.
        ONE measuring run answers: rounds per frame (three -> one?), pictures a second (90 -> 30?), 'shown at' known
        for how many frames, and what the program says with each picture (the fields never read).
Step 2 only after that, and only if the run asks for it: the clock itself (its beat taken from the screen instead
        of a timer of the weave's own) - the 'later step' written down on 2026-11-27 and never taken.
Then the game test with the switch off, commit, FINDINGS (with the correction: the three presents per frame were
the weave's own doing).
## ExCorvus (her words, before the go): "before we go ahead. does the information help that the lock of the game is 30fps"
YES, in three ways:
 - it is the same thing the program itself says (frame length 33,333 us = 30 a second; record of 2026-11-27), so her
   knowledge of the real game and our measurement agree;
 - it gives the run a known right answer: 30 pictures a second, one per frame (today 90); on her 60-beat screen
   each picture stays for two beats;
 - it keeps the two numbers apart: 30 is the RATE, the three is the DEPTH (how far ahead the program works).

## ExCorvus (her words, ~17:10): "we need to tread carefully now. we have woven something into vkd3d that applies to
## the fullyscreen. i think the frampacer's code somehow get's "directX'd" without actually containing the runtime.
## it's almost like part of the runtime are inside the frampacer- like it's own little runtime. it is basically in
## the name RUN TIME is very related to pacing"
MEANING (mine, to check): (1) before touching how pictures are handed over, look up what we already wove into the
vkd3d fork around the window / the whole screen - do not build on top of it blindly. (2) The frame pacer is itself a
small RUNTIME: the part of the system's Direct3D runtime that owns TIME (when a frame starts, when a picture is
shown). In the weave that part is answered in a Direct3D shape, but the runtime that owns it on Windows is not in
the path. My slip in the flow: I wrote 'Windows' picture chain' - the swap chain the weave uses is vkd3d's own.
LOOKED UP (fork E:\vkd3d-fork, our 21 commits; files touched: state.c, resource.c, memory.c, device.c, command.c,
vkd3d_private.h, d3d12core main.c/.def, README, the dxil-spirv pointer): NONE touches the swap chain (swapchain.c).
What we wove into vkd3d that applies to the whole screen = commit 952b5e5e (2026-11-27, state.c): the rectangle-list
and quad-list topology TYPES (0x11, 0x13) are taken as triangle pipelines. And each picture of the program IS one
full-screen rectangle draw (measured 2026-11-28/29). Since 2026-11-28 the WEAVE also knows rectangles (it rewrites
the rectangle type to 'triangle' in the pipeline description before vkd3d sees it and makes its own pipeline with a
geometry shader for the fourth corner). So two layers know about the rectangle; whether the fork's piece is still
reached at all: not checked.
WHO OWNS TIME TODAY (from the code read at ~16:50): the weave's own clock (in its Direct3D library) + vkd3d's swap
chain, which goes straight to Vulkan's and has machinery of its own for time (frame latency, a frame-rate
limiter, its own waits). Windows' own presentation runtime (DXGI and the compositor) is NOT in the path; the weave
asks Windows' DXGI only for the adapter, the screen and its modes. That is her 'little runtime' in our terms: the
pacer's time is made up by two parties, neither of which is the runtime that owns it on Windows.
STEP 0 WIDENED (read only, results to a file, no build): (1) the weave's presenter and clock as they are, (2) what
vkd3d's swap chain does about time by itself, (3) what Windows' own runtime offers for a frame's time, (4) whether
the rectangle is answered once or twice. Only then: who should be the pacer's twin.

## ExCorvus (her words, ~17:20): "...the entire runtime is woven into the frabric"
THE INSIGHT, IN PLAIN WORDS (hers; my wording to be checked with her): 'the runtime' is not one library and not one
layer that could be swapped for a twin. It is everything in the program-and-system that happens IN TIME - run time -
and it runs through the whole fabric: the frame pacer is one strand of it, not the whole of it. So the question
'who is the pacer's twin' was put wrongly by me: there is no single owner of time to attach to.
WHAT FOLLOWS FOR THE WORK (mine): do not rebuild the pacer as a thing by itself. First see TIME as one strand through
everything we already answer: every border where the weave says WHEN or IN WHAT ORDER something happens by a rule
of its own. Known from the record, to be collected and not re-measured: the frame clock; the picture pushed at
once; storage requests all finished the moment they are asked (the program's design expects them to finish in the
background); the system's task queue the program pumps itself; fences; work the weave does on a program thread
and waits for (texture fills, pipelines); sound that never starts; the watchdog that watches all of it.

## ExCorvus (~17:25): "was it a mistake to use vkd3d...?"
ANSWERED FROM THE RECORD (no new measurement): no. (1) The three rounds per frame come from the WEAVE's clock (the
same frame number for every round); that would be the same on Windows' own Direct3D. (2) vkd3d gave what Windows'
public Direct3D cannot: descriptor heaps and row textures ON the program's own memory (one memory), because its
source is open and could be woven into. (3) The 'Windows accepts' check (2026-11-28/29) shows what the weave hands
over is ordinary Direct3D 12 - a part could go to Windows later without redoing the rest. NOT KNOWN: whether
vkd3d's swap chain keeps time the way Windows' does (step 0 reads it).

## ExCorvus (~17:30, her words): "that is why we need to tread carefully. read it slowly and so on. because this will
## be a tough nut. due to us using vkd3d it would mean that the thing utilized DX and vulkan at the same time, not as
## seperate settings. and that is because of the way we went, with using vkd3d, instead of DX. that is really our
## discovery"
THE INSIGHT, IN PLAIN WORDS: because we went through vkd3d, the one running program uses Direct3D and Vulkan AT THE
SAME TIME - not as two settings one picks between, but both alive in the same fabric: the program speaks Direct3D
at every call, the card is driven through Vulkan, and TIME (the pacer, the pictures shown) has to hold across both
at once. That this can be so at all is a find of this project's way, not something we were told.
It joins the open hypothesis already in docs/CODEWEB-THEORY.md ("Two solutions, two languages, one fabric",
2026-11-28: "vulkan and dx inside the same software without issue"). The frame pacer is the place where it has to
be shown: time must be one across both languages.
HOW TO WORK FROM HERE (her rule for this part): slowly, read only, each part to a file, nothing built until she has
checked the page.
