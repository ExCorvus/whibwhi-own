# What vkd3d's swap chain does about time, and how the weave uses it

Read-only reading of `E:\vkd3d-fork` (branch whibwhi-own, HEAD 0b0f8611) and `E:\whiwhi\weave\d3d12_xs.cpp`, 2026-11-29.
A few run logs in `%LOCALAPPDATA%\whiwhi\game-tests\` were searched for vkd3d's own messages (read only).
"swapchain.c" below always means `E:\vkd3d-fork\libs\vkd3d\swapchain.c`; "weave" means `E:\whiwhi\weave\d3d12_xs.cpp`.

---

## 1. In plain words

**What the swap chain is.** The weave gets its swap chain from vkd3d, through the program's own command queue. When
the weave calls Present, vkd3d does not show the picture right away. It writes a note, puts the job in the queue's
own worker thread, and returns. That worker thread copies the picture once more into a Vulkan picture and hands it to
the graphics driver. A second thread of vkd3d waits in the background and reports back when each picture is done.

**vkd3d keeps its own leash on the caller.** Whatever the weave asks for, vkd3d never lets more than about three
pictures be in flight. When a fourth picture comes while three are still out, the Present call waits until one of them
is finished. This leash is on by default and cannot be turned off from the outside. Only a setting in the environment
can make it shorter or longer.

**"Finished" means two different things, depending on the beat.** With "wait for the screen's beat" (sync
interval one or more), a picture counts as finished when the driver says it has actually gone out to the screen.
With "do not wait" (sync interval zero, which is what the weave uses), a picture counts as finished as soon as the
graphics card has copied it into the swap chain. The screen is not asked at all.

**What the weave asks for today.** One swap chain the size of the program's picture, three buffers, stretched to the
window, no extra flags. For every picture the program presents, the weave copies it into the swap chain and calls
Present with "do not wait". It never sets a frame latency, never sets a target frame rate, never sets a colour space.

**What follows with ninety pictures a second on a sixty-beat screen.** With "do not wait", vkd3d picks the driver's
"show at once" mode (or, if that is missing, "keep only the newest"). Pictures are not tied to the screen's beat. The
screen can show the line where one picture changes into the next (tearing), or simply drop pictures that came between
two beats. About one in three of the pictures cannot be seen at all, because the screen only has sixty beats a second.
The leash of three does not slow anything down here, because the graphics card finishes the small copies quickly.
So nothing in vkd3d holds the ninety back.

**"When was this picture shown" is not answered by the screen today.** vkd3d's frame statistics are filled from the
real screen only when the picture went out with "wait for the beat" and the driver can report times. With
"do not wait" the time it gives is simply the moment its background thread noticed that the graphics card had finished
the copy. The weave hands that time on to the program as if it were the moment of display. It is not.

**What the swap chain already offers that matches the three wishes.**
- *"At most three frames waiting"*: this is vkd3d's default leash. But it counts presents, not frames of the program.
  If the program presents three times per frame, three presents are only one frame.
- *"One picture per frame length, on the screen's beat"*: two ready ways. The first is the beat itself: sync interval
  one gives at most one picture per screen beat; sync interval two asks for one picture per two beats (thirty a second
  at sixty), but vkd3d honours the "two" only when the driver offers a newer timing feature; otherwise two behaves like
  one. The second way is vkd3d's own frame-rate limiter: it holds back the leash so that presents come no faster than
  a set rate (for example thirty a second). It is off by default; it is switched on by an environment setting or by one
  call, `SetTargetFrameRate`, which the weave does not declare yet.
- *"When was this picture shown"*: `GetFrameStatistics` gives a count and a time. Close to the screen only with the
  beat ("wait for the beat"), and closest when the driver offers the timing feature.

**One more link in the time strand.** When vkd3d makes the swap chain, it sets the whole process's Windows timer to
its finest step (half a millisecond, seen in the logs). The weave's own frame clock sleeps with plain Windows sleeps.
So the weave's clock may sleep coarser before the first picture than after it.

---

## 2. Answers

### A1. Present: sync intervals, which thread presents, does the caller wait

- MEASURED swapchain.c 1121-1241 (`dxgi_vk_swap_chain_Present`): the caller's Present
  1. returns `DXGI_STATUS_OCCLUDED` if the chain counts as occluded (1132-1133), returns S_OK at once for
     `DXGI_PRESENT_TEST` (1134-1135);
  2. writes a request into a ring (`request_ring`, size `DXGI_MAX_SWAP_CHAIN_BUFFERS`) with the sync interval, the
     format, the user buffer index, colour space and HDR data (1139-1150); `pPresentParameters` is ignored (1130);
  3. enqueues `dxgi_vk_swap_chain_present_callback` on the command queue (1215-1216) and advances the user index
     (1218);
  4. waits on the internal latency semaphore (1226-1228, see A2);
  5. always returns S_OK (1240). Vulkan errors are never returned to the caller.
- MEASURED command.c 26449-26456 and 26544, 26670-26674: the callback runs on the queue's submission thread
  (named "vkd3d_queue"), the same thread that submits that queue's command lists. Before the callback it flushes the
  queue's pending waits (26673).
- MEASURED swapchain.c 3195-3242 and 2970-3157: on that thread the present task (re)creates the Vulkan swapchain if
  needed, acquires an image with `vkAcquireNextImageKHR(..., UINT64_MAX, ...)` (2817), records and submits a blit
  of the user buffer into it (2619-2740), calls `vkQueuePresentKHR` (3115), then signals a timeline semaphore
  (3226, 2354-2401) and pushes an entry to the wait thread (3229, 3159-3165, 512-526).
- MEASURED: the sync interval is used only in these places: present mode choice (2200, 3051-3052), swapchain
  recreation when it switches between zero and non-zero (2349), and the present-timing target (73, 2863, 2902).
  - Interval 0: IMMEDIATE (or MAILBOX if IMMEDIATE is missing, else FIFO) - see A6.
  - Interval 1: FIFO.
  - Interval 2 and more: FIFO, and only if `VK_EXT_present_timing` is in use, a target time of
    `refresh interval x sync interval` (2902) with "present at nearest refresh cycle" (2928). Without present
    timing, interval 2 or more behaves exactly like 1 (INFERRED from the list of uses above: nothing else reads it).
- Does the caller wait, and for what (MEASURED + INFERRED):
  - on the internal latency semaphore in `Present` (1053-1119): yes, when three presents are out (A2);
  - not directly on vsync or on the GPU. Any blocking inside `vkAcquireNextImageKHR` / `vkQueuePresentKHR` happens
    on the "vkd3d_queue" thread, so it holds back the later submissions on that same queue, not the Present call
    itself (INFERRED from the thread placement). The comment at 2225 says "We don't block directly on Present()".

### A2. Frame latency

- MEASURED swapchain.c 1572-1625 (`init_sync_objects`):
  - with `DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT`: `frame_latency = 1` and an application-visible
    semaphore `frame_latency_event` is created with count 1 (1572-1583);
  - without it: `frame_latency = DEFAULT_FRAME_LATENCY = 3` (1586-1588), no application event.
  - In both cases an internal semaphore `frame_latency_event_internal` is created with count
    `frame_latency_internal - 1` where `frame_latency_internal = 3` by default (1604, 1620-1621), or the value of
    environment `VKD3D_SWAPCHAIN_LATENCY_FRAMES` (1 to `DXGI_MAX_SWAP_CHAIN_BUFFERS`, 1606-1611).
- MEASURED 710-715: `GetFrameLatency` returns `frame_latency` (3 without the flag).
- MEASURED 717-751: `GetFrameLatencyEvent` returns NULL without the flag; with it a duplicated handle with
  SYNCHRONIZE access only.
- MEASURED 921-948: `SetFrameLatency` fails with `DXGI_ERROR_INVALID_CALL` for 0, for more than
  `DXGI_MAX_SWAP_CHAIN_BUFFERS`, and always when the chain was made without the waitable flag (932-938). With the
  flag it only raises the application semaphore when latency grows (943-944). It does not touch the internal one.
- MEASURED 1053-1119 (`wait_internal_handle`, called from Present at 1227-1228): each Present takes one count of the
  internal semaphore, blocking. (With NV low latency or AMD anti-lag active, and the GPU more than two presents
  behind, it takes it without blocking, 1062-1110.) Starting at 3 - 1, the third Present after start returns at once,
  the next one blocks until the wait thread released one: at most about three presents in flight (INFERRED from the
  counts).
- MEASURED 3609-3723 (wait thread "vkd3d-swapchain-sync"): it releases one count of both semaphores
  (3686-3706) per present, after:
  - with a present ID (FIFO / FIFO_RELAXED and present wait supported, 3057-3088): `vkWaitForPresent2KHR` or
    `vkWaitForPresentKHR` with no timeout (3638-3655);
  - without a present ID (IMMEDIATE, MAILBOX, FIFO_LATEST_READY, or no present wait): waiting for the GPU to finish
    the blit and the signal after it (`drain_complete_semaphore`, 3661; 475-478; 2354-2378);
  - then, if present wait is supported and present timing was not used for this entry, the CPU frame-rate limiter
    sleep (3666-3667, see A3).
- Effect of the waitable flag (MEASURED + INFERRED): with it the application has its own semaphore, starting at 1,
  that it must wait on; it is released at the same moment as the internal one. The internal limit of three stays in
  force either way.

### A3. SetTargetFrameRate, the limiter, and every setting

- MEASURED 1320-1368: `SetTargetFrameRate(rate)` (only on `IDXGIVkSwapChain2`, idl 124-133, GUID
  aed91093-e02e-458c-bdef-a97da1a7e6d2): ignored if `VKD3D_FRAME_RATE` set it (1327-1328); a positive rate enables
  the limiter with interval `1e9 / rate` ns; a negative rate sets the interval but leaves the limiter off, so that a
  heuristic only switches it on when presents come faster than the rate plus buffering (1338-1344, 3519-3557); 0
  disables it (1358-1365).
- MEASURED 3867-3893: default is off (the chain is zero-allocated, 3959). `VKD3D_FRAME_RATE=n` (n > 0) enables it
  for the whole chain's life and blocks `SetTargetFrameRate`.
- MEASURED 3506-3607 (`delay_next_frame`, run in the wait thread before the semaphores are released): each present
  gets a window of one interval; if it finished inside its window the next deadline moves by one interval, else the
  sequence restarts from now (3563-3571). It sleeps with `NtDelayExecution` and busy-waits the last part
  (3588-3606). Threshold: 4 x timer step on Windows (1 x on Wine) + one sixth of the sleep (3592, 3858).
- MEASURED 3822-3865: at swap chain creation `NtSetTimerResolution(max, TRUE)` is called, i.e. the process's timer
  is set to its finest step. Logs of recent runs show "Timer interval is 0.5 ms" (run.err of run-20261129-161311 and
  others).
- MEASURED 2829-2968: with `VK_EXT_present_timing` in use and FIFO, the limiter interval is also folded into the
  driver's target time (`max(refresh x interval, limiter)`, 2902-2903); then the CPU sleep is skipped (3666).
- INFERRED: the limiter acts on presents, not on the program's frames; the caller feels it only through the leash
  (the fourth Present waits).
- MEASURED environment variables that change swap chain or timing behaviour (whole fork searched):
  | Variable | Where | What |
  |---|---|---|
  | `VKD3D_SWAPCHAIN_LATENCY_FRAMES` | 1606-1611 | internal leash, 1 to max buffers (default 3) |
  | `VKD3D_SWAPCHAIN_PRESENT_MODE` | 2159-2176, 27-54 | force IMMEDIATE / MAILBOX / FIFO / FIFO_RELAXED / FIFO_LATEST_READY if supported; then the sync interval no longer changes the mode |
  | `VKD3D_SWAPCHAIN_IMAGES` | 2229-2235 | Vulkan image count (at least the surface minimum) |
  | `VKD3D_FRAME_RATE` | 3875-3887 | CPU frame-rate limiter, overrides `SetTargetFrameRate` |
  | `VKD3D_SWAPCHAIN_DEBUG_LATENCY=1` | 3745-3746 | logs latency per present (log only) |
- MEASURED `include\private\config_flag_decl.h` lines 3-78: no `VKD3D_CONFIG` option is about the swap chain or
  timing. (`single_queue`, `no_staggered_submit`, `queue_profile_extra` touch queues or tracing, not pacing; not
  followed further.)
- MEASURED: the weave sets only `VKD3D_SHADER_CACHE_PATH` and `VKD3D_CONFIG=no_default_heap_robustness`
  (weave 12358-12378); none of the variables above.

### A4. Frame statistics

- MEASURED 1295-1303: `GetLastPresentCount` = `user.present_count` = number of Present calls that got past the
  occlusion and test checks (incremented at 1140, before any work is done). Not "shown".
- MEASURED 1305-1318: `GetFrameStatistics` returns `{PresentCount, PresentQPCTime}` (idl 34-38) = the newest
  present the wait thread finished and a QueryPerformanceCounter time.
- MEASURED 3438-3473 and 3244-3354: filled in the wait thread, once per present, after its wait (A2):
  - if `VK_EXT_present_timing` is in use and the present had an ID: `vkGetPastPresentationTimingEXT` (3390) for one
    stage - preferred "first pixel out", else "first pixel visible", else "request dequeued" (1500-1522) - converted
    to QPC through a calibration (3329-3339). This is a real screen-side time.
  - otherwise (no timing, or no present ID, i.e. sync interval 0): the QPC value read at that moment (3456-3471).
- INFERRED: with sync interval 0 the time is "the GPU finished the blit and the wait thread woke", not the screen.
  With FIFO but no present timing it is "the present wait returned" - close to the flip, how close depends on the
  driver (the Vulkan wording "has been presented" is from memory and does not say which stage).
- MEASURED from logs: none of the 60 newest run.err files contain vkd3d's "Implementation supports neither
  present_wait1 or present_wait2" message (1497-1498), although `fixme` lines are printed in them. So some present
  wait is available on this PC. Whether `VK_EXT_present_timing` is available is not in the logs I read.

### A5. Low latency

- MEASURED: two vendor paths only.
  - NVIDIA `VK_NV_low_latency2` (1154-1194, 1918-1962, 2246-2256, 3986-4155): Reflex sleep modes and markers.
    Used only if the device has that extension (NVIDIA-only - from memory) and the application uses the D3D12
    low-latency interface.
  - AMD `VK_AMD_anti_lag` (device.c 155, 1761-1764, 3776-3782; device_vkd3d_ext.c 1537-1617): reachable only through
    `IAmdExtAntiLagApi` from the device's QueryInterface; mode is off until `UpdateAntiLagState` sets it (only writers:
    device_vkd3d_ext.c 1389, 1588-1589). In Present it only changes the leash to non-blocking when the GPU is more
    than two presents behind (1195-1202, 1062-1100).
- MEASURED weave: no use of either (no match for `AmdExtAntiLag`, `amdxc` in weave/). INFERRED: off in our runs.
- Whether the AMD driver on this PC exposes `VK_AMD_anti_lag`: not established.

### A6. The Vulkan side

- MEASURED 2088-2340 (`recreate_swapchain_in_present_task`):
  - Present mode: env override first (2159-2176). Otherwise, if `VK_EXT_swapchain_maintenance1` is supported and the
    surface lists IMMEDIATE (preferred) or MAILBOX as compatible with FIFO (1847-1916), the swapchain is made in FIFO
    with both modes allowed, and each present switches: FIFO for interval > 0, the unlocked mode for 0 (2185-2197,
    3045-3054). Otherwise interval > 0 -> FIFO, interval 0 -> IMMEDIATE, else MAILBOX, else FIFO (2198-2211).
  - Images: `max(3, minImageCount)`, capped by `maxImageCount` (2225-2238). Logs show "Got 3 swapchain images" once
    per run (run-20261129-161311 line 1343; the second occurrence at 1699 is the tail of an interleaved line 1696).
  - Size: the surface's current extent, i.e. the window's client size (2240-2244), not the swap chain description.
  - Flags: present ID2 / wait2 and present timing when supported (2258-2261). Usage colour attachment + transfer dst,
    opaque alpha, clipped (2214-2223).
- MEASURED: presents faster than the refresh - vkd3d itself does nothing about it for IMMEDIATE / MAILBOX (no present
  ID, no pacing wait, 3057-3062); only the leash and the optional limiter.
  INFERRED / from memory: with IMMEDIATE the driver may tear when the window gets an independent flip; under desktop
  composition the compositor shows at most one picture per refresh and the rest are dropped. Which applies to the
  frameless whole-screen window was not established.
- MEASURED occlusion / minimised: "occluded" means only that the surface's maximum extent is zero (1013-1022,
  2133-2139), which the code calls the minimised-window case. Then no swapchain is made and Present returns
  `DXGI_STATUS_OCCLUDED` (1132-1133) while occluded (re-checked only when the present task is idle, 1035-1040).
  A window that is merely not in front is not occluded by this test (INFERRED).
- MEASURED: no exclusive full screen handling in swapchain.c (no full-screen code found; the surface comes from the
  caller's `IDXGIVkSurfaceFactory`, 1525-1560).
- MEASURED: on OUT_OF_DATE or SUBOPTIMAL the swapchain is recreated, up to three retries per present (2996-3014,
  3140-3156); a lost surface stops presenting silently (3007-3011).

### A7. Colour space and HDR

- MEASURED 1720-1734: three DXGI colour spaces are mapped: `RGB_FULL_G22_NONE_P709` -> sRGB nonlinear,
  `RGB_FULL_G2084_NONE_P2020` -> HDR10 ST2084, `RGB_FULL_G10_NONE_P709` -> extended sRGB linear. Any other falls back
  to sRGB with a warning.
- MEASURED 1246-1271: `CheckColorSpaceSupport` returns PRESENT if the surface lists a format in the mapped Vulkan
  colour space. INFERRED: because of the fallback, an unmapped DXGI colour space is reported as supported whenever
  sRGB is.
- MEASURED 1273-1284: `SetColorSpace` stores it for the next present (E_INVALIDARG if unsupported); a change of colour
  space or format recreates the Vulkan swapchain (2347-2348).
- MEASURED 1793-1815: format choice: exact match, else same bit depth; for sRGB fallback B8G8R8A8 or A2B10G10R10;
  for HDR spaces no fallback - nothing is presented ("Refuse to present unsupported HDR").
- MEASURED 1286-1293, 990-1004: `SetHDRMetaData` only HDR10 metadata, needs `VK_EXT_hdr_metadata`.
- MEASURED 915-919: gamma control not implemented (E_NOTIMPL); `SetPresentRegion` likewise (909-913).

### A8. Scaling

- MEASURED 2240-2244, 2403-2582: vkd3d scales. The Vulkan images take the window's size; the user buffer (the swap
  chain description's size) is copied into them on the GPU:
  - `DXGI_SCALING_NONE`: drawn at the top-left at its own size, rest cleared (2433-2434, 2450-2454), nearest filter
    (1840);
  - any other value (stretch; aspect-ratio stretch is not treated differently - INFERRED from the only test being
    `== DXGI_SCALING_NONE`): `vkCmdBlitImage` from the full user buffer to the full image with linear filter
    (2461-2464, 2528-2549).
- A picture presented before it was ever rendered to is replaced by a clear (2418-2424).

### B. What the weave does (weave, presentation part)

- MEASURED 11855-11922 (`presenter_start`, called at the first PresentX, 12173): window = the process's top-level
  window with the largest client area (11804-11833). Swap chain from `QueryInterface(kVkSwapChainFactoryId)` on the
  program's own queue (`queue->pc`, 11874) and `CreateSwapChain` (11891). Description (11880-11889): Width/Height/
  Format = the program's surface (log: 3840 x 2160, format 28), SampleDesc.Count 1, BufferUsage
  RENDER_TARGET_OUTPUT, BufferCount 3, Scaling STRETCH, SwapEffect FLIP_DISCARD, AlphaMode IGNORE, Stereo 0,
  **Flags 0** (no waitable object, no tearing flag). INFERRED from A2: so `GetFrameLatency` would say 3,
  `SetFrameLatency` would fail, there is no latency event.
- MEASURED 12128-12337 (`w_presentx`), per PresentX, under the presenter's mutex (12168-12169):
  1. waits up to two seconds for the weave's previous copy to finish on the GPU before reusing its allocator
     (12187-12199). INFERRED: this already limits the weave to one copy in flight - a tighter gate than vkd3d's three.
  2. `GetImage(GetImageIndex())` (12201), records barrier PRESENT->COPY_DEST, `CopyResource(back, source)`, barrier
     back (12217-12227), executes it on the program's queue and signals its fence (12276-12279).
  3. `Present(0, 0, &none)` with zero-filled `DXGI_PRESENT_PARAMETERS` (12280-12281).
  4. on hr == 0: QPC read (12284-12285); first time `QueryInterface(kVkSwapChain1Id)` (12286-12294); then
     `GetLastPresentCount` (12297) and `GetFrameStatistics` (12299) -> `note_frame_shown` (12300), and
     `note_frame_presented(token, present_count, qpc)` (12302).
  5. returns hr to the program. INFERRED: `DXGI_STATUS_OCCLUDED` is a non-zero success code, so a minimised window
     would be counted as "not shown" and that code handed to the program.
- MEASURED: methods the weave calls on the swap chain: `GetImage`, `GetImageIndex`, `Present`, `QueryInterface`,
  `GetLastPresentCount`, `GetFrameStatistics` (search `chain1?->` in weave/). Never `SetFrameLatency`,
  `GetFrameLatency(Event)`, `SetColorSpace`, `SetHDRMetaData`, `ChangeProperties`. `SetTargetFrameRate` is not even
  declared: the weave's interfaces stop at `IDXGIVkSwapChain1` (11724-11737). The declared method order matches the
  idl (idl 57-122) and vkd3d's table (swapchain.c 1370-1398).
- MEASURED: the colour-space number in the program's plane record (+0x28) and the rectangle are not used
  (11695-11698); vkd3d's default colour space is the zero value of the zero-allocated chain (3959), which is
  `DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709` (value 0 - from memory of the public DXGI header).
- MEASURED 9159-9206 frame statistics in the weave:
  - `note_frame_presented`: ring of 64 `{token, present_count, presented_qpc, shown_qpc = 0}`.
  - `note_frame_shown(count, qpc)`: writes `qpc` into every ring entry whose `present_count == count` and whose
    shown time is still 0. INFERRED: vkd3d reports only its newest finished present, read right after a Present, so
    most entries never get a shown time; and the one read now belongs to an earlier present (up to about two back).
  - `frame_time_of(token)`: the last ring entry with that token.
  - device slot 81 (9328-9373) hands the program a "present" record with `presented_qpc` and a "display" record with
    `shown_qpc` when there is one. INFERRED from A4: with sync interval 0 that "display" time is the GPU-copy-finished
    time, not the time of display.
- MEASURED 9107-9157, 9272-9446 the weave's frame clock: QueryPerformanceCounter origin + frame x interval + offset;
  waits with `Sleep((left - 1000) / 1000)` while more than two milliseconds are left, then `SwitchToThread`
  (9145-9157). No Windows timer object and no timer-resolution call in weave/ (searched for `timeBeginPeriod`,
  `NtSetTimerResolution`, `CreateWaitableTimer`). INFERRED: its sleep precision depends on the process timer step,
  which vkd3d raises to 0.5 ms only when the swap chain is made (A3); in run-20261129-161311 the first
  SetFrameIntervalX (line 277) comes before the swap chain (line 1233).
- MEASURED in that log (line 277): SetFrameIntervalX "interval 33333 microseconds, period 3".

### C. Fork commit 952b5e5e (topology types 0x11 / 0x13): answered once or twice?

- MEASURED `git show 952b5e5e`: in `d3d12_pipeline_state_init_graphics_create_info` (state.c 5421-5436 today) a
  pipeline's primitive topology TYPE of 0x11 or 0x13 is changed to TRIANGLE with a WARN. The commit is an ancestor
  of the branch head and the code is still there (state.c 5427-5432).
- MEASURED weave 8769-8778: at device slot 86 the weave rewrites topology type 19 (= 0x13) to TRIANGLE in its copy of
  the stream before `CreatePipelineState` (8837). Introduced in weave commit 108d8d6 (2026-11-28). Types other than 19
  above 4 are passed on unchanged and logged (8798-8815).
- MEASURED weave 4069-4098: `kConsoleRectangleList = 0x11` is a primitive TOPOLOGY for `IASetPrimitiveTopology`
  (list slot 20), not a pipeline topology type; vkd3d's piece never sees it.
- MEASURED weave 4311-4331, 8442: the weave's own rectangle pipelines are made from the already rewritten stream; the
  other pipelines it builds itself set TRIANGLE.
- MEASURED logs: in 462 run.out/run.err files the weave logged only "primitive topology type 19" at slot 86 (378
  lines), never 17 (0x11). vkd3d's "taken as a triangle pipeline" line appears in none, but WARN-level vkd3d output was
  on in only one of those runs, so that absence proves little.
- Answer (INFERRED from the above): today the work is done once, in the weave. The fork's 0x13 check is not reached
  (the weave turns 19 into TRIANGLE first). Its 0x11 check would only be reached if the program named pipeline type
  17, which no run has shown. Note a naming mismatch: the fork commit calls 0x13 a "quad list"; the weave measured
  type 19 as the type of the program's rectangle pipelines (the draws use topology 0x11).
- Caveat (MEASURED 8704): the slot 86 loop stops at the first refusal reason, so a stream refused before its topology
  subobject is not logged with its type.

---

## 3. What I could not establish, and where reading stopped

- Which Vulkan extensions this PC's AMD driver exposes for this surface: `VK_EXT_present_timing`, present ID2/wait2,
  `VK_EXT_swapchain_maintenance1`, `VK_AMD_anti_lag`, MAILBOX support. Only "some present wait exists" is backed
  by the logs (absence of the FIXME). So which branch of A6 is taken (FIFO + per-present switch, or IMMEDIATE directly)
  is open.
- What the AMD Windows driver and the compositor do with IMMEDIATE on a frameless whole-screen window that is often
  not in front (tearing or compositor-paced dropping). Not in any source here.
- Whether `vkQueuePresentKHR` or `vkAcquireNextImageKHR` block on this driver in FIFO, and for how long. That would
  stall the program's own queue thread (A1), but the blocking is the driver's.
- The exact meaning of "presented" for `vkWaitForPresentKHR` on this driver.
- Where the "90 pictures a second, three per frame" comes from: not read here (the PresentX caller side was not my
  question). I also did not read how the program's "3" reaches the frame clock beyond the logged "period 3".
- Reading stopped at: swapchain.c fully for the parts listed (lines 20-370, 455-530, 700-950, 988-1600,
  1720-2588, 2619-3728, 3728-4186); not read: 370-455 (acquire/fence helpers), 530-700 (cleanup, QueryInterface),
  753-850 (user buffer allocation), 1654-1720 (destroy), 1987-2087 (time domain / calibration polling details),
  2583-2618 (end of the blit recording). command.c only around the callback (26449-26468, 26535-26579, 26665-26679).
  device.c only the extension and anti-lag lines named above.
