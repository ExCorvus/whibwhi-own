# Weave-like hints in the Ocarina of Time port projects (read 2026-11-28 night, public sources only)

Reading of the question: "OoT remake porting projects" taken as the public PC port projects of Ocarina of Time
(the decompilation zeldaret/oot, the port Ship of Harkinian with its library libultraship, and the recompilation
projects N64Recomp / N64ModernRuntime / Zelda 64: Recompiled). Not asked back yet whether the 3DS remake was meant.

Files fetched (public, raw from GitHub) lie beside this note. Nothing of this is in the whiwhi repository.

## What the sources show (each line: where it is)

1. The system is part of the program. On that machine there is no separate operating system: the system library
   (libultra) is compiled into the game. Both port families describe their work as answering it:
   - libultraship README line 3: "a library meant to provide reimplementations of libultra (n64 sdk) functions that
     run on modern hardware".
   - N64ModernRuntime README line 8: "ultramodern is a reimplementation of much of the core functionality of
     libultra", its list includes Threads and VI timing (lines 10, 16).
2. The game has its own hang watch on the graphics chip. zeldaret/oot src/code/graph.c lines 233-258: when the
   graphics thread hands a frame's work to the chip it sets a timer of 3 seconds; if the timer's message comes
   before the chip's "done", it prints "RCP did not return" and stops the game on purpose with
   "RCP is HUNG UP!!" / "Oh! MY GOD!!". Same shape as the watch loop in our program: CPU hands work to the GPU and
   something else counts the time.
   - In Ship of Harkinian (soh/src/code/graph.c lines 183-190) the timer is still set, and the reaction to it is
     switched off in the source ("#if 0", with the note "OTRTODO - Proper GFX crash handler"). Stated as a fact, no
     verdict.
3. The CPU reads what the GPU drew, out of the same memory.
   - zeldaret/oot src/code/z_lights.c line 351 and z_kankyo.c line 278: the glow of a light and the sun's flare are
     shown or hidden by reading the depth buffer directly as an array (gZBuffer[y][x]).
   - Ship of Harkinian z_lights.c lines 361 / 403: that direct read became a question to the renderer
     (OTRGetPixelDepthPrepare / OTRGetPixelDepth): the PC's GPU has to hand the value back.
   - zeldaret/oot src/code/PreRender.c (header lines 4-5): "routines important to framebuffer effects ... color and
     depth buffer copies and coverage drawing. Also contains software implementations of the Video Interface
     anti-aliasing": saving the picture and the depth buffer, reading the coverage out of the picture's memory.
4. The frame clock is the heartbeat. zeldaret/oot src/code/sched.c: one scheduler thread hands the chip its tasks
   on the screen's retrace, swaps the pictures (osViSwapBuffer, line 89), and asks a running graphics task to give
   way to sound ("yield", lines 30-35, 245-253): cooperative, one chip shared by picture and sound.
5. Its own threads with their own stacks: main.c lines 62-75 (graphics, scheduler, audio, controller manager,
   interrupt manager), with stack checks; the interrupt manager also handles the reset warning.
6. Zelda 64: Recompiled README: the game's code is "statically recompiled", not rewritten (line 2); "No workarounds
   or 'hacks' were made to replicate these effects" (line 54).

## What this is and is not

- It is another game on another machine. None of it is evidence about our program.
- As a pattern it agrees with the codeweb theory: system woven into the program, a hang watch across CPU and GPU,
  CPU reading GPU results because the memory is one, a frame clock that paces everything.
- One hint that could be checked in our program, if ExCorvus wants: does our program read back on the CPU something
  the GPU wrote (the way item 3 does)? Not followed.
