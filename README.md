# whibwhi

*The web that threads us together.*

Original work by [ExCorvus](https://github.com/ExCorvus).

whibwhi runs a game that was made for the Xbox Series on an ordinary Windows PC. It uses the game's original
program file, unchanged.

You need your own copy of the game. This repository contains no game data, no keys and no executable, and nothing
here decrypts or bypasses any protection.

## In short

- **The Xbox Series is a Windows machine.** A game made for it is an ordinary Windows program. Most of what it
  asks of its system, a PC has as well.
- **whibwhi is the weave.** It does not replace the libraries the game asks for. Every call goes to whoever answers
  it on the Windows console, in its PC form: what Windows has, Windows answers; what the game's installation ships,
  the installation's own library answers. Only what neither has, the Windows console's own hardware and system, is
  answered by the weave: its memory pages, its graphics entry points, its file-reading queue, its sound chip and its
  reverb, its texture arrangement, the user and the saves. Two forks of open source graphics libraries carry the
  game's graphics calls and its shaders down to the graphics card. Nothing of the game is changed or replaced.
- **It is not an emulator.** No console hardware is imitated.
- **It is not a rewrite.** The game's code is not rewritten or rebuilt: the game itself is ported, with the weave
  applied.
- **It is tested with one game so far:** Grand Theft Auto VI (Xbox Series 1.0.2.1), chosen as the hardest case.
- **It is tested on Zen 5 and RDNA 4 only:** one PC, with an AMD Ryzen 9 9950X3D processor and an AMD Radeon
  RX 9070 XT graphics card. Other processors and graphics cards have not been tried.
- **It shows the intro.** It is not playable yet. See [Where it stands](#where-it-stands).

## The idea

whibwhi started as a shell: something wrapped around an unmodified program, answering what the program expects
from the console it was made for. Then came the find (ExCorvus, 2026-11-26):

> By its code it still is one. But measuring the program showed that it is not wrapped around the executable. It is
> woven all through it.

That is what this project is built on. In small pieces:

- **One fabric.** A game and its system are not two things side by side. They sit inside each other, like the
  loops of a crochet.
- **The start is the issue.** Whatever a run ends in, a crash or a black screen, that end is not what is wrong.
  What is wrong happened at the start: a run is read from its first call on, and the first call that did not get
  its full answer is the work.
- **Errors point away.** Pull the wrong thread, and the fabric comes apart somewhere else. So an error is never
  patched where it shows.
- **Every call gets its correct answer.** From whoever answers it on the console, in its PC form. A failure is
  never made to look like a success, and the weave never does the game's own work in its place.
- **Only the border is ours.** Inside the fabric nothing is changed. Code is written only where the fabric meets
  Windows, the graphics card and the sound device.
- **Every game is its own web.** The method carries over. The map does not.

Each of these is explained properly [further down](#in-more-depth).

## Where it stands

*State of 2026-12-04. The exact state is the "Current state" block at the top of [FINDINGS.md](FINDINGS.md), and
every port start has its own folder in [runs/](runs/README.md).*

**What works**

- The game starts from its original program file, unchanged. Windows starts it as a packaged app, with the weave
  beside it.
- It reads its archives through Microsoft's DirectStorage for Windows, creates its window and paces its frames by
  the screen's refreshes.
- **The intro runs.** On 2026-12-03 the entire intro ran (ExCorvus: "the entire intro ran"). The starts since then
  show the intro's painted picture and the game's loading screen.
- **The sound plays.** On 2026-11-30 ExCorvus heard the A button and the intro's music.
- Its shaders go to the graphics card in the card's own words, through the door (below). Its streaming page pool
  lies on the card, and textures from its archives are answered there.
- The player, the saves and the controller are answered on the PC. The game's network calls go to Windows, and a
  Windows firewall rule stops what it sends.

**What does not work yet**

- The starts end after about two minutes with a reset of the graphics driver. Its cause is looked for at the
  start, in the order the game asks, not where the run stops.
- The door does not write every one of the game's shaders yet.
- A few of the console's own calls are still answered "not yet", and the log says which.
- The game is not playable yet.

## What it is made of

- **The weave** ([`weave/`](weave/)): the system libraries of the console that a PC does not have: memory, graphics
  entry points, storage, sound, texture layout, the game runtime, and the weave in the game's own process.
- **Windows' own Direct3D 12** with the runtime of Microsoft's Agility SDK beside the program (since 2026-12-04;
  until then the PC device ran on Vulkan through the fork [vkd3d-xbox](https://github.com/ExCorvus/vkd3d-xbox)).
- **The door**: it writes the game's shaders in the graphics card's own words, on the road to DXIL for Windows' own
  Direct3D 12 (so far the ray-tracing builder's shaders). Its
  reading of the game's machine code is in the fork [dxil-spirv-xbox](https://github.com/ExCorvus/dxil-spirv-xbox) (a
  fork of dxil-spirv), in its own repository.
- **The installation's own libraries**, used as they are: its video, web and ray-tracing libraries.
- **A few public libraries** that are built on your own PC and never stored here: AMD's address library, FFmpeg's
  XMA2 decoder, libopus and bcpack-rs. See [NOTICE.md](NOTICE.md) and [docs/BUILD-AND-RUN.md](docs/BUILD-AND-RUN.md).

## How this repository is kept

- **One commit per step, in documentary form.** Each step of the work is one commit whose message is its account:
  what ExCorvus asked, what the call got before, what was built, and what the port start showed
  ([AGENTS.md](AGENTS.md), "Commits").
- **The account is here, the code stays on the PC.** The weave's code in this repository is the decluttered weave
  of 2026-12-03, the last commit that carries code, with its release "weaving towers". Every step since then is
  described here, in [FINDINGS.md](FINDINGS.md) and its run folder, while its code stays on the PC. The forks keep
  their newest commits on the PC too.
- **No more releases.** "weaving towers" is the last one.
- **What was found** goes into [FINDINGS.md](FINDINGS.md) as dated entries; a driver or machine failure in a run is
  written there first.

## Find your way

| If you want to ... | read |
| --- | --- |
| know where things stand, and every measurement behind it | [FINDINGS.md](FINDINGS.md) |
| know what is settled and must not be undone | [READ-FIRST.md](READ-FIRST.md) |
| follow the game's start-up as one sequence | [docs/SEQUENCE.md](docs/SEQUENCE.md) |
| see each port start: its log and what was seen | [runs/](runs/README.md) |
| look something up by topic | [docs/INDEX.md](docs/INDEX.md) |
| build it and run it with your own copy of the game | [docs/BUILD-AND-RUN.md](docs/BUILD-AND-RUN.md) |
| see what each file of the weave is | [weave/README.md](weave/README.md) |
| see what the game asks of each console library | [docs/console-libs/](docs/console-libs/) |
| read what was read in the program during the work | [docs/readings/](docs/readings/README.md) |
| read the idea as a theory, with everyday comparisons | [docs/CODEWEB-THEORY.md](docs/CODEWEB-THEORY.md) |
| avoid the traps we fell into | [docs/MAPPING-PITFALLS.md](docs/MAPPING-PITFALLS.md) |
| repeat our measurements on your own copy | [measure/](measure/) |
| know the rules of the project | [AGENTS.md](AGENTS.md), [CONTRIBUTING.md](CONTRIBUTING.md) |
| see how and for what agents are used here | [docs/HOW-AGENTS-ARE-USED.md](docs/HOW-AGENTS-ARE-USED.md) |
| know who did what, and what credit reuse needs | [ATTRIBUTION.md](ATTRIBUTION.md), [NOTICE.md](NOTICE.md) |

## Build

```
weave\build.cmd
```

This builds the weave in this repository and its tools, and runs its 19 tests. No game files and no graphics card
are needed for it. To run the weave with your own copy of the game, see [docs/BUILD-AND-RUN.md](docs/BUILD-AND-RUN.md).

---

## In more depth

Everything above is the short version. This part is for readers who want the reasoning.

### What the weave is

**A weave, not a web.** The web is the whole software: the program, the console libraries it asks for, the
libraries the installation ships beside it, its shaders and its memory. Everything in it hangs together. The
program file is the weaver (ExCorvus, 2026-11-30): an elaborate runtime of its own, which weaves its memory, its
timing, its shaders and its textures itself. The weave is the active process, what happens while the executable
runs: call by call, the program and the weave work through each other. The name refers to that process, to how
the software behaves when it runs, not to a structure that sits still.

**One fabric, not layers next to each other.** The program, the console libraries it imports, the libraries the
installation ships beside it, its shaders, and the memory that the processor and the graphics chip both use do not
sit side by side. They sit inside each other, like the loops of a crochet: every loop holds the loops beside it.
The program's memory, its hang watchdog, its timing and its frame pacing are one system. Pull the wrong thread,
answer one call in a way the rest does not expect, and the whole fabric comes apart. Usually that happens
somewhere else, under a name that points away from the real cause.

**The start is where it goes wrong.** The place where a run stops is the end of a chain, not its cause. A run is
read from its first line forward, in the order the program asks, and the first call that did not get its full
answer is where the work is done. Everything later in the run waits for it. The repeating messages of every frame
are not read one by one: they wait for the one missing piece they all need.

**Where the weave reaches out.** Inside the fabric nothing is meant to be translated into something else. The
program's x64 code runs as is, and the libraries shipped with it load unchanged. Only the weave reaches out of
the fabric: to Windows, to the graphics card and to the sound device. That border is the only place where the
console and the PC meet, and it is the only place this project writes code. The program's shaders are the one
thing that has to be written again there: they are made for the console's graphics chip, so the door, in the
graphics fork, writes each of them in the PC graphics card's own words. Every shader the program hands over is
meant to reach the card.

**Every call gets its correct answer.** What Windows has, Windows answers; what the installation ships, the
installation's own library answers; only the console's own hardware and system is answered by the weave, the way
the console answers it. The weave never says "refused" or "does not exist" for something that exists: where it
has no answer yet, it says "not yet". It never changes the program's own checks so that a failure looks like
success, it never answers "done" for work that was not done, and it never does the program's own work (its
memory, its timing, its shaders, its pictures) in its place. Whatever the weave writes down while the program runs
is meant to stay out of the program's own calls, so that it does not slow the flow the program is timed to.

**Why this matters on a PC.** The console is close to a PC: the same kind of processor, Windows underneath,
Direct3D 12 for graphics. Most of what the program asks of its console libraries is ordinary Windows and
Direct3D 12, with a few additions. Whatever Windows already has, Windows answers. Where the PC's own libraries
refuse something the program gives them (a flag, a shader instruction, a memory kind), the fix belongs in the
library at the border, so that it takes what the program gives. The program is never bent to fit the library.
That is why the weave carried its own forks of vkd3d-proton and dxil-spirv; since 2026-12-04 the PC device is
Windows' own Direct3D 12, and the door's road is Windows' own DXIL (written so far for the ray-tracing builder's
shaders).

**A consideration for other games.** The weave is measured on one program so far. Every game on the Xbox is its
own web: it hangs its parts together in its own way, asks the console libraries in its own order, and makes its own
choices about timing, memory, shaders and sound. What holds here (the meeting points, the order of the flow, which
parts sit inside the weave) is not assumed to hold for another game. Each game's web has to be followed and mapped
on its own, with its own tests, the errors met along the way and the odd behaviours seen. The method carries over;
the map does not.

So the weave is neither an emulator (no console hardware is recreated) nor a rewrite (the program's code is not
changed or rebuilt). It is the console's side of one fabric, made for a PC, with the unmodified program woven into
it.

The measurements behind each point are in [FINDINGS.md](FINDINGS.md).

### What earlier attempts got wrong

The earlier attempts are attempts by others to port Xbox games or to emulate them, with Leonida, by NotRexed, as
one of them. None of their code is here. The first work here began inside Leonida and followed its way at first
([docs/EARLY-HISTORY.md](docs/EARLY-HISTORY.md)); it did not reach the game's world, and the reasons are why this
project is shaped the way it is.

1. **It turned failures into successes.** When a memory request of the game could not be met, the runtime was
   patched so that the request came back as "done". Each patch moved the run further: a crash went away, the
   frames got brighter. The game still never reached its world, because it was now running on answers that were
   not true.
2. **It worked from inside the game instead of from outside.** The effort went into the game's own allocation
   and error paths. But the game's logic is not what is broken on a PC. What is missing is its surroundings.
   Fixing the inside hides that. (Corrected later: working from outside was not the answer
   either. The program and its surroundings are one fabric; see "What the weave is" above.)
3. **It gave the game's memory to the graphics card piece by piece.** Single regions were imported, copies were
   kept, single addresses were corrected one at a time. The game has no table for that, and the point is not one
   shared memory: "what i realized was not that they share a memory pool, but that it doesn't matter that they
   don't share one, due to the cpu doing all the job anyways" (ExCorvus, 2026-11-30). Every piece that was missed
   became an address the graphics card could not reach, and the crash at the start of the game world was exactly
   such an address.
4. **It measured progress by how far a run got.** A run that gets further looks like progress whether or not
   the answers behind it are right.

**Other attempts to run Xbox programs on a PC.** There are also projects, not built for one game, that run Xbox
programs on a PC, in the spirit of Wine. Their public descriptions say they provide their own, independently
written versions of the console libraries the PC lacks, and recompile the console's shaders with their own
translators (checked against their READMEs on 2026-11-27). The weave has to answer some of the same libraries. The
difference ExCorvus sees (her reading, not measured here) is that they map around the weave, while the weave hands
each call to whoever answers it on the console in its PC form, Windows first, and answers by itself only what
neither Windows nor the installation has.

What this project does instead, as fixed rules ([AGENTS.md](AGENTS.md)): read every run from its start; give
every call its correct answer from whoever has it, and never change the program's checks; never answer "done" for
work that was not done; treat the game's memory as one whole; and take the program file itself, not the length of
a run, as the reference. The longer account is in [docs/EARLY-HISTORY.md](docs/EARLY-HISTORY.md).

### The parts of the weave

Every file is described in [weave/README.md](weave/README.md). In groups:

| Part | What it is |
| --- | --- |
| `xmem` | the console's memory library, straight into Windows' own memory calls |
| `d3d12_xs` | the console's graphics entry points, over Windows' own Direct3D 12 device (the Agility SDK's runtime) |
| `shader_*` | the readers of the game's shader containers that the door's part needs, and the rectangle shader |
| `xg_xs`, `addr_bridge` | texture layout: how a texture's pixels are arranged in memory, through AMD's address library |
| `xcrdapi`, `inflate`, `bcpack_bridge/` | the console's file-read library, through Microsoft's DirectStorage for Windows, with the console's unpacking beside it |
| `xgameruntime` | the game runtime library, through Windows' own runtime: the player, the saves, the title's identity |
| `acp_hal`, `acp_chip`, `xapu`, `chad` | the console's sound libraries: the sound chip, the stream channel and chad, the console's convolution reverb |
| `amd_driver_standin` | the library the game's upscaler looks for under the name of AMD's driver |
| `own_process`, `console`, `xmem_start`, `fault_report` | the weave in the game's own process: its import table, the package drive, the window, and what is written when the game stops |
| `image`, `imports`, `loader`, `tools/` | a tool that loads the program file itself, used for measuring and tests |
| `tests/` | 19 tests on made-up inputs (no game files, no graphics card) |

The code in this repository is the weave of 2026-12-03. Steps since then, such as chad as the convolution reverb,
are described in [FINDINGS.md](FINDINGS.md); their code stays on the PC.

## License

Copyright (C) 2026 ExCorvus. Licensed under the GNU General Public License, version 3 or later. See
[LICENSE](LICENSE) and [NOTICE.md](NOTICE.md). Game titles and related names are trademarks of their owners. This
project is not affiliated with or endorsed by them.
