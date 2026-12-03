# Ways back: places where the weave or the scripts correct something after it happened, instead of at its source
(ExCorvus 2026-11-28 21:50: "when we find a problem, you don't fix it at the source, but build a way back into it being corrected")

From the record (FINDINGS, summaries), not yet re-measured:

1. Window (scripts/fullscreen_window.ps1, run_program.ps1, install_port start.ps1): the program makes its own window
   (CreateWindowExA, overlapped, its own size); Windows gives exactly that; the script then changes its style and
   place from outside, and keeps setting it back every half second while the program runs. Source: the window is
   made at the one call that makes it. NOTE: the user-interface fault is older than the script (fault since
   2026-11-27 19:37; the script from 2026-11-27 ~23:56) - measured in the records.
2. Heaps held twice (d3d12_xs.cpp speak_slots): after each write into a heap the shaders do not see, the weave copies
   vkd3d's bytes back into the program's memory. Source: one memory, as already done for the heaps shaders see.
3. Desktop made empty before the start (MinimizeAll) - preparing the room, not correcting the program.
4. Pipeline sampler table added to the program's root signatures (piece 2b) - a weave-own addition because DXBC
   cannot say "sampler from the heap by number"; the source way is the newer shader language.
5. Rectangles drawn as triangles with a geometry stage - another language for the same work (ANSWERS rule), not a
   correction afterwards.
6. Program's own compute and finished GPU code (slots 57/67/62) translated by the weave instead of handed on.

## 2026-11-29 01:35 scripts/run_program.ps1 read again after ExCorvus: "is it your script, are you applying fixes backwards instead of the root again? you know that we basically have to rewrite the script every time"
Backwards items found in the script as it is (and the same in install_port's start.ps1 where noted):
- $env:DISABLE_RTSS_LAYER='1' and $env:DISABLE_VULKAN_OBS_CAPTURE='1' (also install_port.ps1 107-108): switch two
  overlay/capture add-ons off for the run. In every run script since 2026-11-26 16:57 (first 'alpha folder' script),
  carried along, never measured, no reason written. I told ExCorvus 'nothing is switched off' on 11-29 without re-reading.
- MinimizeAll before the start (asked by ExCorvus 11-28; still a correction from outside).
- deleting the weave's XboxBvhBuilder.dll from the work folder each run (the build makes a file the installation
  ships itself) - root: not building / not copying it.
- the leftover-helper refusal added 11-29 - root: the proof helper should not outlive its run or hold the work folder.
- log window started minimised and killed after; priority set to Normal after start.
Radeon sign: seen once, 11-28 12:58 (old outside window script, ultrawide on the RX card). Since then changed:
monitors replugged (4K primary on the RX card), window made at its source, DPI manifest. Run 11-29 01:25 by ExCorvus,
window in front: no sign. Which change removed it: not measured.
