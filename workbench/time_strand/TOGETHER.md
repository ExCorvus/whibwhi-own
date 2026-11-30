# The two pages laid together (2026-11-29 ~18:00) - TIME-STRAND.md (ours) + VKD3D-TIME.md (helper, read only)

## What the helper's page adds (its MEASURED marks; two spot checks of mine in our code agree: 3 buffers, STRETCH,
## FLIP_DISCARD, Present(0, 0, ..) at d3d12_xs.cpp ~11886 / ~12281)
- vkd3d's Present returns at once; the job goes onto the program's OWN queue's worker thread (copy into a Vulkan
  picture, hand to the driver). If the driver blocks there, the program's later GPU work on that queue waits too.
- vkd3d never lets more than about three PRESENTS be in flight (counts presents, not the program's frames).
- With 'do not wait' (sync interval 0 = what the weave uses) a present counts as finished when the GPU copy is done.
  The screen is not asked. So the 'display time' the weave hands the program is NOT a display time.
- Sync interval 1 = one per screen beat. 2 = one per two beats ONLY with a newer driver feature
  (VK_EXT_present_timing); else 2 behaves like 1.
  LOOKED UP in our vulkaninfo of 2026-11-28 (RX 9070 XT, driver 26.11.2): present modes IMMEDIATE, FIFO,
  FIFO_RELAXED, FIFO_LATEST_READY; VK_KHR_present_wait2, VK_KHR_present_id2; NO VK_EXT_present_timing.
  So on this PC 'one picture per two beats' cannot come from the sync interval. Screen: 3840 x 2160 at 60 Hz.
- vkd3d has its own frame-rate limiter (off by default; SetTargetFrameRate, which the weave does not declare, or an
  environment setting).
- The weave already waits for its previous copy before each copy (one in flight).
- When vkd3d makes the swap chain it sets the process's Windows timer to its finest step; the weave's frame clock
  starts before that and sleeps with plain Sleep -> coarser before the first picture.
- The rectangle is answered ONCE, in the weave (pipeline type 19 rewritten before vkd3d sees it); the fork's commit
  952b5e5e is not reached for it; type 17 never seen as a pipeline type in 462 run logs.
- Not established by it: what driver + Windows do with IMMEDIATE on a frameless full-screen window not in front;
  whether acquire/present block inside the driver.

## Public source looked up now (Microsoft Xbox-GDK-Samples, 30 files): every sample waits for the frame origin with
## FLAG_NONE and INFINITE. None uses flag 2. FramePacing sample's page: 'Each frame carries a
## D3D12XBOX_FRAME_PIPELINE_TOKEN through update, graphics, compute, and PresentX.'; 'SetFrameIntervalX sets the
## target frame interval and period'; PresentX's ImmediateThresholdPercent = when a late frame may be shown at once.
## So what 'event 0, flag 2, no wait' answers stays NOT PUBLIC.
(Search results also showed pages of the earlier attempt and its copies: rule 9, not used.)

## The meaning, both together
1. Nothing in vkd3d holds the program back, and nothing in vkd3d is wrong here. vkd3d was not a mistake.
2. The three rounds per frame come from ONE own choice in the weave's clock: 'event 0, don't wait' is answered with
   the frame the wall clock is in - the same token three times in one frame.
3. The program's own behaviour says what it expects (INFERENCE from measured things): it sets 'three' (frames of
   latency), keeps each round's token in its own table, and waits for the frame it got THREE ROUNDS EARLIER. That
   only makes sense when every round gets a NEW frame (each frame carries its own token through the pipeline, as the
   public page says). Then the program's own wait is the brake: one round per frame, three frames ahead.
4. Consequences that would follow by themselves (not built, not measured): one present per token -> 30 pictures a
   second; the statistics table gets one entry per frame -> the 'shown' hole closes.
5. Separate, later: WHEN a picture is shown (today: at once; the program hands it about three frames early), and
   what 'display time' is told to the program (today: GPU copy done). The driver here has no 'every second beat'.

## Proposal for ExCorvus to check (nothing built)
ONE change at the source, in the weave's own clock only: 'event 0, don't wait' gives the NEXT frame each time
(never the same twice). Nothing in vkd3d, nothing at the present. One measuring run answers: rounds per frame
(3 -> 1?), pictures a second (90 -> 30?), tokens all different, 'shown' per frame, watchdog reports as before.
If the program does not settle at one round per frame, the reading is wrong and the change is taken out again.