## Current state (2026-11-29 night, game test 22:26 / 22:27)

Read [docs/SEQUENCE.md](docs/SEQUENCE.md) first: the same state as one start-up sequence, strand by strand. Look
things up in [docs/INDEX.md](docs/INDEX.md), sorted by topic.

- **Two ways of running.** The port: the installation's own program file, started by itself, with the weave's
  libraries beside it (the weave attaches itself in its memory library's start-up moment and writes its own log
  file). The boot tool: the weave's measuring tool, which loads the program file into itself; the game test uses
  it, twice (plain, and with the measuring notes on).
- **Where a run ends.** Boot-tool runs (both PASS): the program loads in about six seconds, shows its first
  pictures at about eleven, runs its frame rhythm and falls at image+0x161b994 in its user interface: the
  interface's host movie was made and stepped once, and answers "nothing" when asked for its root. Its watchdog
  and frame pacer run normally up to that moment. The port (start of 2026-11-29 21:25): twelve seconds, the
  program's own crash note says "Game Running", frame 6; it stopped at its own breakpoint after a depth texture
  in format 118 was refused. That format is known in the vkd3d fork since tonight; not yet seen with the program.
- **A run that is watched is started by the player's own hand.** Only then does Windows let the window come to
  the front. What is on the screen is confirmed by eyes, not by log lines.
- **Build and test:** `weave\build.cmd` (27 tests, sample programs only, rule 11). `scripts\game_test.ps1` measures
  only when something changed, then makes the two runs and judges each.
- **Loading:** the shader database (about 4,200 pieces) is unpacked in about three seconds. Until 2026-11-29 it
  took 55 s: the weave's unpacker read back from memory the program asks as write-combined.
- **Windows answers where it has the same thing:** the runtime's base object and task queues, IDXGIDevice,
  GameInput (the installed 4.0), FidelityFX (the AMD driver's library; not called before the runs end).
- **The weave's own answers on the player's side:** the user is the one signed in to Windows on this PC, an
  ordinary adult who may, answered the same on every question; the saves are kept on the T: drive (its name,
  "Player", is the save box the program asks for); permanent local storage is a folder of the PC; the title's
  number is read from the installation's identity file. Nothing of this reaches Windows' Xbox part.
- **Not answered by anyone yet:** three interfaces Windows' runtime refuses inside the program's process (the
  package, the display mode, the speech synthesizer). XNetworking stays held; the network stays refused.
- **The window** is made at the program's one call: no frame, over the whole main screen.
- **Graphics:** a Direct3D 12 device on Vulkan through the vkd3d fork. The heaps the shaders see share one memory
  with the program. Textures from the archives are found by the program's page record, rearranged by AMD's public
  rule and given to the card; textures the program lays itself are handed on as they lie. Constants are found in
  the program's memory. Rectangles are drawn through a geometry shader. The shadow textures (depth targets the
  program also marks "writable by compute") are made as depth targets; the writes through their writable views
  are not done.
- **Shaders:** the program asks for finished code first (device slots 57, 67, then 55) and falls back to
  containers (slots 86, 62). The weave translates the graphics containers of slot 86 (about 49,500 pipelines
  made; a late group refused, each with its reason). Behind a switch (`WHIWHI_FIRST_WAY=1`) it accepts the
  finished code and makes PC pipelines from it for the shapes read so far, the two the program draws its frames
  with among them. The program's own compute shaders are not made in either way; only the builder library's PC
  compute shaders are.
- **What is on screen:** every picture is black, and that is what the program draws at this stage: one draw with
  the colour (0,0,0,0) into a layer, one draw laying that layer onto the picture. The video decoder has been
  handed its functions and has never been asked to open a video. The weave's frame clock is its own and lets the
  program show three pictures in each frame.
- **Older state:** the block of 2026-11-28 22:52 is replaced by this one; the dated entries below keep it.
