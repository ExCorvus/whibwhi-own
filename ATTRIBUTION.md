# Attribution

This file records which insights were **ExCorvus's** and which implementation work was the **agent's**, so the credit
is honest. The project description is in [README.md](README.md); the required credit terms are in
[NOTICE.md](NOTICE.md).

**This file is a record of credit, not a list of rules.** The rules are in [AGENTS.md](AGENTS.md). Several items
below come from the earlier attempt ([docs/EARLY-HISTORY.md](docs/EARLY-HISTORY.md)), whose code is not in this
repository; they are kept because the ideas were ExCorvus's, not because they describe what the shell does today.

## ExCorvus's ideas (the direction)

0. **Where the idea came from.** ExCorvus got the idea for the shell by inspecting the game itself, the Xbox
   Series build of GTA VI: its code is ordinary 64-bit code a PC processor runs as is, and what it lacks on a PC
   is what surrounds it on the console. Everything below grew from that.
1. **The watchdog ground truth.** The watchdog is a small parallel execution folded into the game executable,
   running alongside the game and checking against it (framerate, and the post-boot user environment variable).
   It stays armed; it is ground truth, not a thing to disable or probe.
   (Updated 2026-11-27: measured, it checks once a second whether the program has reported progress, and stops the
   program after about 30 checks without a report. It is not the whole secret, as first thought, but keeping it
   as ground truth held: it tells when the program really stopped moving. The "post-boot user environment
   variable" may have been a misreading.)
2. **The AI trap — outward, not from within.** The trap is looking at the code from within instead of outward:
   "fixing" the game's allocation/refusal/error paths into success rather than observing what the game does from
   outside and hosting the environment it expects. The project is a shell that hosts the game, not an emulator.
   "When you guys inspect code you fix it instead of keeping the scope." (Corrected by item 14: outward is not
   the answer either.)
3. **The memory insight (corrected by ExCorvus, 2026-11-30).** "what i realized was not that they share a memory
   pool, but that it doesn't matter that they don't share one, due to the cpu doing all the job anyways"
   (ExCorvus, 2026-11-30). The processor does all the work: "a pc graphics card can't draw anything. the cpu
   pushes it into it" (ExCorvus, the same day). So whether the processor and the graphics chip share one memory or
   not is not what counts. Until 2026-11-30 this item was called "the Xbox APU / unified-memory insight" and said:
   "The Xbox shares RAM and VRAM; some addresses the game uses belong to system RAM, which a discrete PC GPU cannot
   see unless they are shared." That was the agents' reading of her point, not what she had realized.
4. **The game's own code adjusts the heaps.** The cleaner path is to host the game's own heap-adjusting code rather
   than paper over it: provide the environment, let the game's own logic run.
5. **Rendering + pipeline timing + the fps cap are one system.** The frame-event cadence is the fps cap, and the
   GPU-driven mesh rendering runs inside that frame.
6. **The fps cap is baked into pipeline timing, not physics** (unlike Bloodborne), so framerate adjustment is
   feasible later — after the world renders; pacing stays intact for now.
7. **Build our mod from scratch.** Do not use the upstream mesh replay; it is faulty.
8. **A full installation on D: (NVMe)** for closest-to-real conditions; remove the scattered test exes.
9. **Software-reset the graphics driver after every boot** so a broken driver state does not force a PC restart.
10. **The remaining odd addresses might be CPU-cache aliases** of the same physical memory.
11. **Commit our findings to our own git and relay the attribution** (this file).
12. **The sources are the original game files; the port is completely new and independent.** A fresh port of the
    original executable; a shell, not an emulator.
13. **One singular piece of software — a shell that wires the game into it.** The game is mapped into the shell,
    its imports resolved to the shell's shims, its memory hosted by the shell; the whole is one program.
14. **A weave, not a wrapper (the latest find, 2026-11-26).** By its code the web is the same as a shell, but it
    is not wrapped around the executable: it is woven all through it. Its entry point is neither outside the code
    nor inside it, but in the middle, like a crochet: every loop holds the loops beside it, and pulling the wrong
    thread makes the whole system collapse. This corrects item 2: looking from outside was not the answer either.
    The layers are inside each other, not next to each other: the program, the console libraries it imports, the
    libraries shipped beside it, the shaders and the memory the CPU and the GPU both use are one fabric, and only
    the shell reaches out of it (to Windows, the graphics card, the sound device). So no piece can be read or
    changed on its own: a change to one loop is a change to the fabric. ExCorvus proposes to call the project a
    shell-based weave.
    An example from the same day: the program starts the installation's own ray-tracing builder; the builder's
    shaders call console functions (named `xbox.`) that are in none of the shipped files, because the console's
    graphics library supplies them at the moment it builds those shaders - and the result runs on the GPU in
    memory the CPU side uses too. One thread runs through the program, a shipped library, the graphics library
    and the GPU.
15. **Do not port the game code (2026-11-27).** The executable needs no change to its code: it is already PC code.
    What it asks for is Windows - the console's libraries are mostly Windows and D3D12 under console names - plus
    a few pieces only the console has (the sound chip, the frame clock, memory attributes). This is still a way of
    porting, and in ExCorvus's view the correct one: not a rewrite of the program, and not a rewrite of its
    surroundings either, but untangling the web first and mapping which call belongs to which part of Windows;
    attaching each call to its Windows counterpart, so that nothing is answered twice, because Windows answers
    back into the fabric as well; and building only what Windows does not have, folded into the pieces that
    already exist. ExCorvus's reading is that this is how the program was designed: the trap
    is to replace what the program expects with one's own version of it, library by library. What is measured is
    that the executable needs no change; that this was the designers' intent cannot be measured in the executable.
    ExCorvus expects the method to reach beyond this one program; it has been measured in this one only.

## The agent's work (the implementation)

In this repository:

- **Mapped the original executable** (read-only, our own tooling): memory start-up, the streaming page pool, the
  page mapper (queue slot 31), the watchdog and its callees, the fatal-stop routine, the buddy allocator, the
  graphics calls and the console libraries. See `docs/console-libs/`.
- **Wrote the shell** in `shell/`: the image reader and loader, thread-local storage for the game, the console
  libraries, the tools and the tests. Helper agents mapped and wrote the first versions of the audio, file-read
  and graphics-call pieces and the shader translator groundwork; the coordinating agent reviewed and merged them.

In the earlier attempt (code not in this repository):

- **Built the fault-trace diagnostic** (`FAULT_TRACE`): at a GPU fault it reports what the faulting address is
  (host state, GPU/CPU view, pool, alias, shadow tracker), which descriptor slots name it, and where the address is
  stored in process memory.
- **Memory-exposure attempts (superseded).** Linear-pool host import, contiguous GPU-view, all-channel chunks,
  committed-RAM import and the region-anchor fix. These cleared the world-start write fault and brightened frames
  but never reached the world; they are heap patches, superseded by the flat hosting model written from the exe map.
- **Mesh-indirect replay** (built from scratch per ExCorvus's directive; reviewed, folded, validated):
  `ExecuteIndirect(DISPATCH_MESH)` records a mesh draw instead of dropping it.
- **Install mode fix** (apply the runtime defaults `--run` skips), **BCPack/BVH calibration copy**,
  **driver-reset automation + preflight** in the boot runner.
- **Corrections of its own errors:** the "0 descriptors rebased" claim was a misread of a resetting counter
  (~100k actually rebased); boot 23's crash was a broken driver state, not the committed import (the untouched
  plain build failed the same way).
- Ran and analysed the boot series, the standalone GPU capability probes, and the test suites.

## Other people's work that helped

- **OptiScaler** (the OptiScaler project and its contributors, https://github.com/optiscaler/OptiScaler), an
  upscaler swapper for PC games. ExCorvus pointed to it on 2026-12-03 ("optiscaler in my download folder it is
  someone else's upscaler swapper"; "not use optiscaler itself, but use it as help and credit ppl"). It is not used
  in the port and nothing of it is in this repository. What helped was its own public description: that FSR 4 is
  reached from a Vulkan program on a Direct3D 12 device beside it, where the native Vulkan choices are the older
  FSR. That is why the port asks the FSR beside the program which one it is (FINDINGS 2026-12-03).
  Its public source (GNU GPL 3) also describes AMD's driver interfaces by name; read on 2026-12-03 for what
  the interface is that FSR asks the card's ML ability through. Read, not copied.

- **The stand-in for AMD's driver library in Valve's Wine for Proton** (`dlls/amdxc64`, by Etaash Mathamsetty,
  LGPL 2.1 or later; https://github.com/ValveSoftware/wine) and **vkd3d-proton** (Hans-Kristian Arntzen and
  contributors; https://github.com/HansKristian-Work/vkd3d-proton), whose own comment names the problem. Read on
  2026-12-03 for what AMD's Direct3D FSR asks of the driver library; nothing of either is copied here
  (docs/readings/2026-12-03-what-fsr-asks-of-the-driver-library.md).

## Shared / verified facts

- The game keeps one linear pool of 64 KiB pages, shown in a CPU view and a GPU-only view; there is no
  address-conversion table — the page mapping is the whole mechanism.
- In the earlier attempt, the crash at the start of the game world was a write through an address the GPU could
  not reach; the mesh draws were also dropped.
- Sparse `DEVICE_ADDRESS_CAPTURE_REPLAY` buffers destabilised the AMD driver; they are banned. Ordinary
  (non-sparse) host imports are safe.
- Pipelines built on the threads that ask for them, side by side, are allowed (ExCorvus, 2026-11-26). The earlier
  ban on that came from an instruction in the earlier attempt to build them one at a time, not from a measured
  crash; the shell has built tens of thousands of pipelines this way without a fault (boots b163 and later).
