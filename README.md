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
- **whibwhi is the shell in between.** It does not replace the libraries the game asks for. It talks to what a PC
  has, and passes each call on to whoever answers it there: Windows, the libraries the game's installation ships,
  and public libraries. It answers by itself only where a PC has nothing to talk to: the Windows console's own
  hardware and system (its memory pages, its file-reading queue, its sound chip, its texture arrangement, the user
  and the saves). It also brings an open source graphics runtime, and the game's shaders written again for the
  PC's graphics card. Nothing of the game is changed or replaced.
- **It is not an emulator.** No console hardware is imitated.
- **It is not a rewrite.** The game's code is not rewritten or rebuilt: the game itself is ported, with the weave
  applied.
- **It is tested with one game so far:** Grand Theft Auto VI (Xbox Series 1.0.2.1), chosen as the hardest case.
- **It is tested on Zen 5 and RDNA 4 only:** one PC, with an AMD Ryzen 9 9950X3D processor and an AMD Radeon
  RX 9070 XT graphics card. Other processors and graphics cards have not been tried.
- **It does not show the game yet.** See [Where it stands](#where-it-stands).

## The idea

whibwhi started as a shell: something wrapped around an unmodified program, answering what the program expects
from the console it was made for. Then came the find (ExCorvus, 2026-11-26):

> By its code it still is one. But measuring the program showed that it is not wrapped around the executable. It is
> woven all through it.

That is what this project is built on. In small pieces:

- **One fabric.** A game and its system are not two things side by side. They sit inside each other, like the
  loops of a crochet.
- **Errors point away.** Pull the wrong thread, and the fabric comes apart somewhere else. So an error is never
  patched where it shows.
- **Be what the program expects.** Every answer is measured in the program first. A failure is never made to look
  like a success.
- **Only the border is ours.** Inside the fabric nothing is changed. Code is written only where the fabric meets
  Windows, the graphics card and the sound device.
- **Every game is its own web.** The method carries over. The map does not.

Each of these is explained properly [further down](#in-more-depth).

## Where it stands

*State of 2026-11-29. The exact state is the "Current state" block at the top of [FINDINGS.md](FINDINGS.md).*

**What works**

- The game starts from its original program file and loads within seconds.
- It opens all its archives, creates its window and runs in its own steady frame rhythm.
- Its shaders are read and written again for the PC's graphics card. Tens of thousands of its drawing set-ups
  are made this way.
- Many of its textures are answered on the PC's graphics card.
- The player, the save files and the controller are answered on the PC.
- The network is refused: the game is offline, on purpose.

**What does not work yet**

- **There is no picture of the game.** The frames the game draws at this stage are black, and it stops with a
  fault while it builds its user interface, before its intro.
- There is no sound.
- Some kinds of shaders and textures are not answered yet.

## What it is made of

- **This repository: the weave** ([`weave/`](weave/)). These are the system libraries of the console that a PC
  does not have: memory, graphics calls, sound, storage, texture layout, the game runtime.
- **Two forks**, in their own repositories:
  [vkd3d-xbox](https://github.com/ExCorvus/vkd3d-xbox) (a fork of vkd3d-proton) and
  [dxil-spirv-xbox](https://github.com/ExCorvus/dxil-spirv-xbox) (a fork of dxil-spirv). They carry the game's
  graphics calls and shaders down to the graphics card.
- **A few public libraries** that are built on your own PC and never stored here. They are named in
  [NOTICE.md](NOTICE.md).

## Find your way

| If you want to ... | read |
| --- | --- |
| know where things stand, and every measurement behind it | [FINDINGS.md](FINDINGS.md) |
| look something up by topic | [docs/INDEX.md](docs/INDEX.md) |
| build it and run it with your own copy of the game | [docs/BUILD-AND-RUN.md](docs/BUILD-AND-RUN.md) |
| see what each file of the weave is | [weave/README.md](weave/README.md) |
| see what the game asks of each console library | [docs/console-libs/](docs/console-libs/) |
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

This builds the weave and its tools and runs the 27 tests. No game files and no graphics card are needed for it.
To run the weave with your own copy of the game, see [docs/BUILD-AND-RUN.md](docs/BUILD-AND-RUN.md).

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

**Where the weave reaches out.** Inside the fabric nothing is meant to be translated into something else. The
program's x64 code runs as is, and the libraries shipped with it load unchanged. Only the weave reaches out of
the fabric: to Windows, to the graphics card and to the sound device. That border is the only place where the
console and the PC meet, and it is the only place this project writes code. The program's shaders are the one
thing that has to be written again there: they are made for the console's graphics chip, so the weave reads them
and writes them for the PC's graphics card.

**Be what the program expects.** Every answer the weave gives is measured in the program first: what it calls,
with which values, and what it does with the answer. When something is missing, the weave provides that thing.
It never changes the program's own checks so that a failure looks like success, and it never answers "done" for
work that was not done. A failure stays recorded as a failure until its cause is found.

**Why this matters on a PC.** The console is close to a PC: the same kind of processor, Windows underneath,
Direct3D 12 for graphics. Most of what the program asks of its console libraries is ordinary Windows and
Direct3D 12, with a few additions. Whatever Windows already has, Windows answers. Where the PC's own libraries
refuse something the program gives them (a flag, a shader instruction, a memory kind), the fix belongs in the
library at the border, so that it takes what the program gives. The program is never bent to fit the library.
That is why the weave carries its own forks of vkd3d-proton and dxil-spirv.

**A consideration for other games.** The weave is measured on one program so far. Every game on the Xbox is its
own web: it hangs its parts together in its own way, asks the console libraries in its own order, and makes its own
choices about timing, memory, shaders and sound. What holds here (the meeting points, the order of the flow, which
parts sit inside the weave) is not assumed to hold for another game. Each game's web has to be followed and mapped
on its own, with its own tests, the errors met along the way and the odd behaviours seen. The method carries over;
the map does not.

So the weave is neither an emulator (no console hardware is recreated) nor a port (the program's code is not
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
difference ExCorvus sees (her reading, not measured here) is that they map around the weave, while the weave
answers each call with what was measured in the executable it runs, and leaves to Windows every part Windows has.

What this project does instead, as fixed rules ([AGENTS.md](AGENTS.md)): provide what the game expects and never
change its checks; never answer "done" for work that was not done; treat the game's memory as one whole; and take
the program file itself, not the length of a run, as the reference. The longer account is in
[docs/EARLY-HISTORY.md](docs/EARLY-HISTORY.md).

### The parts of the weave

Every file is described in [weave/README.md](weave/README.md). In groups:

| Part | What it is |
| --- | --- |
| `xmem` | the console's memory library |
| `d3d12_xs` | the console's graphics entry points, over a PC Direct3D 12 device |
| `shader_*` | reading the game's shaders and writing them for the PC's graphics card |
| `xg_xs`, `addr_bridge` | texture layout: how a texture's pixels are arranged in memory |
| `xcrdapi`, `inflate` | the console's file-read library, with its own unpacker |
| `xgameruntime` | the game runtime library: the player, the saves, the title's identity |
| `acp_hal`, `xapu`, `chad` | the console's sound libraries |
| `offline` | refuses every network request of the game |
| `image`, `imports`, `loader`, `tools/` | a tool that loads the program file itself, used for measuring and tests |
| `tests/` | 27 tests on made-up inputs (no game files) |

## License

Copyright (C) 2026 ExCorvus. Licensed under the GNU General Public License, version 3 or later. See
[LICENSE](LICENSE) and [NOTICE.md](NOTICE.md). Game titles and related names are trademarks of their owners. This
project is not affiliated with or endorsed by them.
