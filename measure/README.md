# measure/ — repeat the measurements yourself

Every result in [FINDINGS.md](../FINDINGS.md) that was read from the executable should be repeatable by anyone
who has their own copy of the game. The scripts here do that: each one reads the executable **read-only, in
memory**, checks the statements of one group of FINDINGS entries, and prints `same` or `DIFFERS` for each.
Nothing of the game is written anywhere, and the scripts themselves hold only addresses and the numbers found
there (rule 2 in [AGENTS.md](../AGENTS.md)).

These are measuring tools, not part of the weave's build. The game test (`scripts\game_test.ps1`,
docs/BUILD-AND-RUN.md) runs every one of them on your copy before it starts the game, and its verdict is FAIL when
one says `DIFFERS`. It finds each script's file from the usage line (`"<your game folder>\\<file>"`), so a new
script needs that line; a script that checks results without it makes the game test fail rather than skip it.

## What you need

- Python 3.10 or newer, and `pip install numpy capstone` (capstone is the disassembler; it is installed
  separately and not part of this repository).
- Your own copy of the game, version 1.0.2.1. You pass the path of its executable to each script.

## Running

```
python measure/audio.py "<your game folder>\game_scarlett_master.exe"
```

The last line says how many statements are the same as FINDINGS.md; the exit code is 0 when all are.

All of them at once, with one short report you can post as it is (it holds the verdict lines, the size and
SHA-256 of each file read, and the tool versions; nothing of the game):

```
python measure/run_all.py "<your game folder>" --report report.txt
```

Add `--pipelines <built builder_pipelines.exe> [--validate]` to include the one that needs the graphics card. If
your copy is another version, the report shows straight away which results hold there and which do not.

## The scripts

| script | repeats |
| --- | --- |
| `pe_image.py` | not a measurement: the shared reader (sections, functions from the executable's own `.pdata`, callers, rip-relative references, the number or offset in one instruction). Its `callers` and `callers_and_jumps` see only functions listed in `.pdata`; `reached_by` also follows small pieces of code that have no `.pdata` entry, which is where several wrong "no caller" claims came from (FINDINGS 2026-11-27) |
| `audio.py` | FINDINGS 2026-11-27, "the program's audio setup" and its follow-ups: the 350 sound records, the setup/start/stop/data commands, the XMA2 packet walk, what the device writes back, the stream channel's float output turned into 16-bit samples; and FINDINGS 2026-11-30, "the sound area": the slot that holds the area's address (only zeroed at start-up, then read), the descriptor from the program's constants, and why its fourth word is the area's size |
| `topology.py` | FINDINGS 2026-11-27, the topology entries: the renderer's topology field, the places that set rectangle lists (0x11) and quad lists (0x13), the rectangle drawn from three vertices, the class the draw path makes for the pipeline key |
| `texture_formats.py` | FINDINGS 2026-11-27, "the console format 118": the program's own table of bits per pixel (fn 0x4d9f3c0), checked on public formats first, and the console's numbers 116 to 127 that the weave's texture library takes from it |
| `run_all.py` | not a measurement: runs every script here on your game folder side by side and prints one report (which hold, which differ, which could not run) |
| `dxil_bitcode.py` | not a measurement: the shared reader of shader containers and of the LLVM bitcode inside them (record kinds, declared functions, metadata text) |
| `builder_shaders.py` | FINDINGS 2026-11-26/27 about the installation's `XboxBvhBuilder.dll`: its 52 shaders, their parts, the root signature bits 0x3000000, stages and thread groups, insertvalue, the 33 console shader compiler functions, the 32-lane switch. Takes the library's path, not the executable's. Not yet repeated here: the operation numbers of those functions |
| `imports.py` | FINDINGS 2026-11-26, "the installation's own libraries": the executable's 68 libraries and 587 functions, the seven of those libraries that ship in the installation, and what the shipped builder, Bink and FidelityFX libraries ask of the console libraries |
| `watchdog.py` | what FINDINGS 2026-11-26 "the program's progress reports" stands on: the program's hang watchdog (who writes the progress stamp, how wide each of its words is, the one-second pass, the 2 s and 300 s limits, the 30 passes, the stop, the run loop, the watch scopes) |
| `stops.py` | the places in the executable where FINDINGS says a run stopped or reached a new call: the audio setup's breakpoint at image+0x43ad94e (the ways that lead to it, the unwind chain of boot b169), the pipeline store checked before device slot 86, the builder's construction at image+0x247944f, the program's own compute shaders through device slot 62 at image+0x247fe66 |
| `compute_objects.py` | FINDINGS 2026-11-30, "the program's own compute shaders are handed back unchanged": the store asked before device slot 62, the compute object's +0x120 that slot 62 fills, what a negative answer releases, and the one function that sets such an object on a command list (what it reads from the object without a check, the two 16-byte blocks it copies, its record or slot 25, the root signature through slot 33), and the indirect dispatch after it (slot 61) |
| `memory.py` | the memory start-up (the two views, D3D12ConfigureVirtualMemoryX, the nine fixed pools and their allocators), the streaming page pool, the page mapper and its six operation kinds, who else touches the page tables |
| `descriptors.py` | the descriptor record size, the five places where the program copies 32-byte descriptors itself and the device byte +0x18 that sends them to device slot 24, the canned null descriptors, the check that the type-0 heap starts at the requested address |
| `graphics_calls.py` | the one call that asks for the device (after the program's own window), its 80-byte creation block and arguments, what the set-up asks of the device right after, the builder library's seven methods and their call sites, the one builder object |
| `command_lists.py` | the fields of the command list object the program reads and writes itself in its four flush functions, the record words it writes when there is room, and each method slot at each place it is called (public-shaped, "emit this record", only on the Windows console) |
| `console_libs.py` | docs/console-libs/chad.md, xcrdapi-dstorage.md section 1, xg-xs.md sections 1, 2.1 and 4, network.md sections 0-2 and xgameruntime.md section 1: which functions of each library are asked for, through which jumps, from which functions, and the program's own check after them where the map names one. It found that XDspActivate is reachable (chad.md said dead) and a wrong digit in the storage factory's interface id (2026-11-27), then that the three game-runtime methods xgameruntime.md called "no caller at all" are reachable, that the sandbox-text method has four callers, and a second way into WSAStartup's assertion (2026-11-27, first seen with Ghidra through REA) |
| `streaming_range.py` | FINDINGS 2026-11-30, "where the length of the range at the stop comes from": the texture table and its filler, the streaming function and the storage call through the method +0x228 (fn 0x28c9730, which hands on to fn 0x4ffd520: corrected 2026-12-01), the three places the lengths come from (the tiles, the program's table of sizes, the graphics device asked with the layout left at 0 after the texture library's chooser) |
| `fidelityfx.py` | FINDINGS 2026-12-01, "where the program keeps FSR": the four FidelityFX imports and their jump pieces, the five functions that reach them as entries of one table of methods no place in the file names, the upscaler made with no check before the create call, and the description types (all of FSR's upscaling family, none of frame generation) |
| `upscaler_choice.py` | FINDINGS 2026-12-01, "why FSR is never made: on a Series X the program takes its own upscaler": the Series S question (device type 6), the kind (7 only as a Series S with bit 0x40 of a settings word, else 6), the chooser and its two objects and method tables, and the function that makes one the active upscaler |
| `texture_pool_room.py` | FINDINGS 2026-12-01, "the pool's room is a Series S constant": 0x1290 pages as a Series S, 0x2c60 otherwise, kept at one place, and the texture pool's builder that stops itself when its need is larger |
| `display_modes.py` | FINDINGS 2026-12-01, "where the program's 4K comes from": the only window functions the program imports, its own table of five modes, and the display object that fills its list from it |
| `driver_hint.py` | FINDINGS 2026-12-02, "device slot 49 is a hint to the console's driver": the one call of the device's method +0x188 with 0x11f and 1, its two conditions (the display record's byte for a second plane, the system version 10.0.26100.9628 or newer), the byte the program sets before it, that byte's one reader in the per-frame function, and the table the answer goes into |
| `fsr_passes.py` | FINDINGS 2026-12-02, "FSR's 'ACCC' part, its layout only": the 29 shader containers the installation's upscaler library carries as data, and the layout of each one's 'ACCC' part (the tag, the four pieces, where the note starts and how long it says it is). Takes the library's path, not the executable's. Layout only: the library's code is not read and no word of a pass's code is printed or decoded |
| `builder_room.py` | FINDINGS 2026-12-02, "slot 80 read": in the installation's `XboxBvhBuilder.dll`, the dispatch written as a five-word record when the list has room, and list slot 80 with the same values when it has none. Takes the library's path, not the executable's |
| `command_words.py` | FINDINGS 2026-12-01, "three readings of the program file made repeatable": the program's code holds none of the hardware command words that set a shader's registers or start work (AMD's public command format), so the rule for what the Windows console's system puts into a calculating shader's first registers is not in the program's own code |
| `builder_pipelines.cpp` | FINDINGS 2026-11-27, "the builder's 52 shaders made with their own root signatures" (game test 01:34): all 52 compute pipelines made on one PC device, each with its own root signature, in the builder's measured order; no error line of the PC library; with `--validate`, no message of the Vulkan validation layer. Needs a PC and its graphics card (see below) |

## The ones that need the graphics card

`builder_pipelines.cpp` is a small C++ program, because it has to talk to the PC graphics library. It hands the
builder's shaders to your graphics driver to be compiled into pipelines, and runs none of them. It needs:

- the vkd3d-proton fork built as in [docs/BUILD-AND-RUN.md](../docs/BUILD-AND-RUN.md), and its `d3d12.dll`
  (renamed `d3d12_vk.dll`) and `d3d12core.dll` beside the built program;
- for `--validate`, the Vulkan SDK (its validation layer).

```
cl /std:c++17 /EHsc /O2 measure\builder_pipelines.cpp
builder_pipelines.exe "<your game folder>\XboxBvhBuilder.dll" --validate
```

The same program run beside an unchanged vkd3d-proton (71cae09) makes 9 of the 52: the 9 shaders that use none of
the console shader compiler's own functions. That is the check that it can tell a difference.

`device_caps.py` makes the PC device the way the port's weave makes it (the fork's `d3d12_vk.dll` and
`d3d12core.dll` from the port's folder, the weave's vkd3d settings, feature level 12_1 asked) and prints what it
gives for what the console's device creation block can switch on: the highest feature level and shader model, ray
tracing, mesh and amplification shaders, and each of the graphics library's conditions for feature level 12_2; and
the step between two places of each heap type the program asks for at its start, 0 to 4 (FINDINGS 2026-12-04, "the
step of a heap of type 4"). It draws and dispatches nothing, reads no file of the game and writes nothing (the pipeline cache is turned off). Its
answers belong to your PC and its driver, so it prints them instead of checking FINDINGS, and `run_all.py` and the
game test do not run it (FINDINGS 2026-12-04, "the device's creation block counts as the driver's business"). With
`--windows` it asks Windows' own Direct3D 12 and the card's own D3D12 driver the same questions, for comparison
(FINDINGS 2026-12-04, "why the port's device says 12_1").

```
python measure/device_caps.py "<the port's folder>"
python measure/device_caps.py --windows
```

`card_memory.cpp` (a program, not a script) makes each kind of memory the weave's memory library gives the program
(committed memory, the sections that hold its physical pages, ranges for pages) and asks Windows' own Direct3D 12
with the Agility SDK's runtime to open each for the graphics card; on each heap Windows opens, the card copies bytes
out and in, and the program compares them at the program's address and through a second view of the same memory
(FINDINGS 2026-12-04, "which of the program's memory Windows' own Direct3D 12 opens for the card"). It reads no file
of the game and prints the PC's answers. The folder `D3D12` beside it holds the Agility SDK's `D3D12Core.dll` and
`d3d12SDKLayers.dll` (docs/BUILD-AND-RUN.md). Build it in a Visual Studio x64 prompt and run it:

```
cl /std:c++17 /EHsc /O2 /W4 measure\card_memory.cpp onecore.lib dxgi.lib
card_memory.exe
card_memory.exe surface
```

With `surface` it asks only about the program's screen surface (device slot 127: 3840 x 2160, format 28, drawn into
and written by shaders): placed in rows with the cross-adapter flag, and in the card's own arrangement, on blocks of
committed memory opened by their addresses and on a section's pages opened by its handle; where Windows places it, the
card copies it out, writes by shaders into one corner and draws into the far one, and the program reads those at the
block's address (FINDINGS 2026-12-04, "the screen surface's form on the program's memory").

`texture_sizes.py` asks a PC device how much memory textures like the program's need (GetResourceAllocationInfo,
the question the program asks at device slot 25): its screen surfaces, a render target, a depth target and a
block-compressed texture, each with and without the public usage bits. With `--windows` it asks Windows' own
Direct3D 12 and the card's own driver, whose answer shows what the driver adds beside the picture for a render or a
depth target (FINDINGS 2026-12-04, "the night's open points taken further"). It creates and reads nothing else, and
prints the PC's answers instead of checking FINDINGS.

```
python measure/texture_sizes.py --windows
python measure/texture_sizes.py "<the port's folder>"
```

More scripts are added as the earlier results are turned into repeatable steps.
