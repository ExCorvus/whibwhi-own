# TIME as one strand - every border where the weave says WHEN or IN WHAT ORDER

Written 2026-11-29 ~17:40 from our own record (FINDINGS, docs/INDEX.md, comments in weave/), no run, no new exe
reading. Agent notes; the plain-words page for ExCorvus comes after the helper's page (VKD3D-TIME.md) is in.

Her words this rests on:
- "the frampacer draws the window..."
- "it's almost like part of the runtime are inside the frampacer- like it's own little runtime. it is basically in
  the name RUN TIME is very related to pacing"
- "...the entire runtime is woven into the frabric"
- "due to us using vkd3d it would mean that the thing utilized DX and vulkan at the same time, not as seperate
  settings ... that is really our discovery"
- earlier (2026-11-26): heaps, watchdog, timings, frame pacing all interact as a single thing; and (2026-11-27)
  "it clocked 900 times because it was missing important parts of the web".

THE MEANING: 'the runtime' is not one library that has a twin. It is everything that happens IN TIME between the
program and the system. Each place below is a border where the program expects the SYSTEM to decide when something
happens, and where today the weave decides by a rule of its own. Each rule was made alone, for its own border.
Nobody has looked at them as one thing before.

Marks: [M] measured, [OWN] the weave's own choice (says so in its comment), [?] not known.

## 1. The frame clock (device slots 78-81)
- What the program expects [M, exe + public sample]: it tells the system a frame length and a number (3 = frames
  of latency), asks for two events per frame, and each round waits for the event of the frame it was given three
  rounds earlier. Its pacer counts PICTURES in a pipeline three deep.
- What the weave does [OWN]: a clock on Windows' timer, frame k at origin + k x length; 'now, don't wait' answers
  the wall-clock frame; the number 3 is stored and never used.
- Seen [M]: three rounds fit into one frame (90 presents a second instead of 30).

## 2. The picture hand-over (queue slot 32, PresentX)
- Expects [M shape, ? meaning]: surface + frame token + rectangle + 16 more bytes + colour number + parameters.
- Does [OWN]: copies the surface into vkd3d's swap chain and presents AT ONCE (sync interval 0); token,
  rectangle, colour number, parameters not used. Never waits.
- Seen [M]: 'shown' time known for few frames (a consequence of three presents per token).
- Two languages meet here: Direct3D calls from the program, Vulkan presentation inside vkd3d, Windows' own
  presentation runtime not in the path. [helper's page says what vkd3d does about time by itself]

## 3. Frame statistics (device slot 81)
- Expects [M]: for the frame four rounds back: present time, display time, and a third kind (0x100) [?].
- Does [OWN]: present time always, display time only when the swap chain named that present as shown, 0x100 never.

## 4. Storage (xcrdapi queue)
- Expects [M, helper 11-29]: requests are queued, then Submit, then work happens in the background; the program
  polls (not blocking) or waits (Sleep 1).
- Does [OWN]: every request is finished inside the call that asks for it; Submit has nothing to do.
- Seen [M]: nothing changes for the shader batches (they wait anyway). [?] for the streaming workers that poll:
  the ORDER in which separately asked files become ready can differ from a system that works in the background.

## 5. The system's task queue (XTaskQueue / XAsync, Windows' base object)
- Expects [M]: asynchronous jobs complete on a queue the program pumps itself (XTaskQueueDispatch).
- Does: Windows' own base object keeps the queue [Windows answers]; the weave's user and save objects begin and
  complete their jobs through it AT ONCE [OWN] (a real system would take time: sign-in, reading a save).
- Seen [M]: add-user completes, the player questions come ~20 s later right before the UI fault.

## 6. Fences (GPU work finished?)
- Expects [M]: a fence value the program can read directly at an address (and waits on with MONITORX/MWAITX).
- Does [OWN]: a thread-pool wait copies the PC fence's completed value to that address when a queue signals it;
  its own comment names the gap: values written another way (by the GPU from a command list) are not followed.

## 7. Work the weave does on a program thread, on the program's clock
- Shader translation and pipeline making on the asking thread [OWN, stated]; shader store + vkd3d cache exist
  because this time falls on the program's clock.
- Texture fills (file textures, 11-29): the weave's own queue, waited for inside the program's call [OWN].
- Seen [M]: with real draws the program runs below its frame clock (~75 of 90 presents); 13 s below the frame
  clock after the window comes while the first pipeline wave is answered.

## 8. Things that never start, so their time never runs
- Sound: chip and stream channel answer, no voice / stream / page was ever started by the program [M].
- Video: decoder set up, its thread waits for a command nobody queues [M].
- Input: readings are given whenever asked [Windows answers]; few are asked (23 in 30 s) [M].

## 9. The watcher of all of it
- The watchdog [M]: counts seconds without a progress report; reports come from the frame loop and the GPU-side
  reporter; the frame loop arms and disarms its stop signal each frame. Liveness, not cadence. The weave never
  touches it. It has never fired; it measures the sum of everything above.

## What this page does NOT say
- It does not say which of these is the cause of anything. It is a list of where time is decided by us.
- [?] What the Windows console answers at 1 for 'event 0, now, don't wait' (not public).
- [?] Whether vkd3d's swap chain keeps time as Windows' own does (helper).
- [?] Whether the user-interface movie's missing script object depends on any of these (the helper of the
  afternoon found no timer and no frame count on that road).

## One thing that stands out when they lie side by side
In 1, 2, 4, 5 and 7 the weave's rule is the same rule each time: 'done the moment it is asked'. The program was
written for a system where these things take time and come back later, in an order the system decides. So the
program on the weave lives in a world where everything outside it is instant and only its own work takes time.
That is one statement about the whole strand, not five separate gaps. Whether it matters, and where: not measured.

## Added 2026-11-29 ~19:10 - ExCorvus: the frame pacer and the 'video player' are two parts of one
- Her words: "the framepacer wasn't the only solution to this, i think... it is both the framepacer and this player.
  2 parts of one again" (before: "there still is a "video player" in the files... another liar").
- MEANING: the strand of TIME has (at least) two keepers of the picture's time that belong together: the frame pacer
  (WHEN a picture is due) and the library the files call a video player, which is a filler of textures with its OWN
  sense of time (WHEN the next filled texture is due).
- What the record holds for it [M]: of that library the program imports, beside open / close: Wait, ShouldSkip,
  NextFrame, DoFrame, DoFrameAsyncMulti, DoFrameAsyncWait, Goto, Pause, SetWillLoop, SetVolume, SetSoundSystem,
  StartAsyncThread, RequestStop / WaitStop of the threads, RegisterFrameBuffers, GetFrameBuffersInfo. It gets four
  work threads and a hook into the sound at start-up; it has its own thread in the program with a queue of commands
  (fn 0x442fa80). By their public names [public, from memory, not looked up now] Wait and ShouldSkip are questions
  about time: 'is the next frame due yet' and 'am I late, shall I drop one'.
- Fits place 8 of this page: the three things that never start in our runs - sound, the video command, steady looks
  at the controller - all sit on this side. [?] whether they wait for each other: not measured.
- ExCorvus: "that is where the time also comes from. the "videoplayer" tracks it. we have already found it's timelog once"
- LAID TOGETHER from two separate readings in our record (each [M] by callers; never put side by side before):
  the road to the LOOKS AT THE CONTROLLER (binder fn 0x6aeb00 <- fn 0x539470 <- fn 0x5389e0 <- fn 0x22347d0 <- ... fn
  0x2257700) and the road to OPENING A VIDEO AS A TEXTURE (fn 0x442efe0 <- fn 0x199ef20 <- fn 0x18aa500 <- fn 0x3a18620
  <- fn 0x3a1ac50 <- fn 0x3a1aeb0 <- fn 0x2257700) both pass through the SAME small function fn 0x2257700 (<- fn
  0x11f740 <- fn 0x4fd1ad0). Of fn 0x2257700 the helper read: it runs only while bit 0 of the byte image+0x7453ed4 is
  set, and it waits (Sleep 1 in a loop) until the program's own tick (fn 0x4e4ba80) has moved past the value at
  image+0x7453ecc: ONE PASS PER TICK. So the looks at the controller and the video are driven from one loop with its
  own beat = her sentence. [?] what that tick is, how fast it goes in our runs, whether this road is the one that
  runs (the binder has two other roads): not measured. Candidates in the record for 'its time log': the frame
  function's own timing table (image+0x75de4b0, 16 entries, FINDINGS 2026-11-27) and the file T:\telemetrycache.dat
  the program writes each run (2 MiB, all zeros in our runs) - which she means: asked.
- To measure with the next run (read only, added to the players look): the on/off bit image+0x7453ed4 and how often
  the mark image+0x7453ecc moves.
- ExCorvus: "the A button is really pressing the A button. but by software it is a play button"
  MEANING: for the person it is the A button; for the software the press is PLAY: the thing that sets the 'player'
  going. Fits what was laid together (one loop both looks at the controller and leads to opening a video as a
  texture; a held button ties the controller to the player). NOT measured: that the tie leads to the video being
  asked for. The next run can show it without anything new: the decoder's border already counts 'the image asked it
  to open a video' (measuring runs), beside the looks at the controller and the players' table.
  So one run answers, in order: is her press in the readings -> is the tie made -> is a video asked for -> does the
  wall still come.
- ExCorvus: "i don't think it's necessarily the exe but it's just that we have to allow the "player" to overtake the
  fullscreening which then works like youtube player fullscreen button sorta. just very cuddly with the screen"
  MEANING: the picture should get onto the whole screen the way the program itself says, snug to the screen like a
  video player's own full-screen button - not by the weave deciding it from outside. What the record holds [M]: the
  program cannot make its window full screen itself (it only creates and shows a window; no call to move or size
  one); the place where it says how its picture goes onto the screen is the hand-over of each picture: with the
  picture it gives a rectangle, 16 more bytes behind a pointer, a number, and a block of present parameters - and the
  weave uses NONE of them [OWN]: it makes the window without a frame over the main screen itself and stretches the
  picture into it. Public sample (Microsoft Xbox-GDK-Samples) names token, resources, source rectangles and colour
  space in that record; what the other fields are is not taken from memory here.
  BUILT for the next run (measuring only, read only; weave/d3d12_xs.cpp note_present_fields): '[present fields]' lines
  with those values as given, at the first pictures and whenever one is new.
- The start file for a run by her hand now starts its own text window minimised
  (Temp\opencode\start_measuring_run_myself.cmd). Whether the program's window is then in front: her eyes.
- Uncommitted now: weave/input_border.cpp, weave/d3d12_xs.cpp, weave/xgameruntime.cpp (player_may). Build 27/27.
