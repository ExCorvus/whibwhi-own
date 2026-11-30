# Device lost in the first frames (2026-11-28 20:44, 2026-11-29 00:51) - notes, read-only, no run

## 2026-11-29 ~01:05 ExCorvus's two theories, checked against the record and the logs
ExCorvus: "this is almost like th error we encountered when we put copysign into dxil-spirv. and then it just sits in
the gpu without leaving. almost like it gets copysinged in and but not out again. and the other theory i have is
that you applied it to all the textures instead of the ones it specifically asks for"
- STATE: Windows' last boot time is 2026-11-28 20:54 and the stuck boot_image (process 41588, ~10 GiB, 1 thread,
  HasExited True) is STILL there at 01:01 -> Windows was not restarted. No run while it is there.
- Theory 2 (applied to all textures): not what happened. Run 00:51: 0 texture-proof lines (variable removed, plain
  run); the proof only reads, never changes a texture or an answer; slot 70 texture views still 'not answered yet';
  the first loss (20:44) was before the proof existed; the loss comes in the first frames, the archive textures
  come at the very end. Her point stays as a RULE for the real answer: only the textures asked for, when asked.
- Theory 1 (copysign-shaped): the record (FINDINGS 2026-11-27 ~01:15): dxil-spirv skipped llvm.copysign, a value
  was never written, the driver read whatever lay in memory -> driver fault. Found by the Vulkan SDK's validator.
  That fault came every time at the same shader. THIS one: 2 of 92 runs since 11-28.
- Compared in the logs: the two lost runs and four good plain runs (11-28 23:04, 23:17, 11-29 00:15, 00:18) do the
  SAME steps in the same order in the first frames (swap chain made, made again twice, rectangle pipeline made,
  draws 1, 2, 4, presents 1, 2, 4, 8 on consecutive frame tokens). Nothing in the weave's log tells them apart.
  So the same work mostly goes through and sometimes kills the device = the shape of 'something left unwritten /
  read as it happens to lie' (or of an order between threads), not of a wrong step. Inference, not measured.
- What is drawn in those frames: only the rectangle draws (weave-written 932-byte geometry shader + the program's
  translated vertex/pixel shader), a clear, the copy to the window's picture, swap chain made again in between.
- Correction: 'both in a plain run' - 20:44 was before runs were split in two; it ran at plain speed.
- Tools on the PC: Vulkan SDK 1.4.363.0 with spirv-val and the validation layer (used 11-27 for copysign;
  measure/builder_pipelines.cpp --validate sets VKD3D_CONFIG=vk_debug + VK_INSTANCE_LAYERS).
- 'sits in the GPU without leaving': after the loss the process cannot end (1 thread, memory held) until restart.
  Not read: what that last thread waits in.

## 2026-11-29 ~17:50 - a driver profile for the program (made by ExCorvus herself in AMD's software)
- She added two program profiles in AMD's software (Gaming > Games): the boot tool in the test work folder
  (game-tests\work\boot_image.exe) and C:\whiwhi-alpha\game\game_scarlett_master.exe, with the driver's extras
  switched off for them (Anti-Lag, Chill, Boost, Enhanced Sync, Fluid Motion Frames, Super Resolution, frame rate
  limit; names as in her driver version). Global overlay / recording settings not changed.
- Why: the driver does more in the process than drawing (its recording library twice, both cards' drivers, one more
  library). Not measured: whether any of it has to do with the two device losses. Runs from now on are WITH this
  profile: read them with that in mind. Nothing of ours was changed.
