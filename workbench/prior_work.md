# Prior work check (2026-11-28 ~13:30, web search, READMEs only - no code read)

Same technical approach (Xbox Series GDK exe runs natively on Windows, console libraries answered on the PC):
- xcl-dev/xcl (XCL, Rust, "in the spirit of Wine/Proton"; d3d12_xs.dll, kernelx, XGameRuntime; RDNA2 -> HLSL -> DXIL;
  Minecraft Preview + Unicorn Overlord playable; design spec dated 2026-11-20; xcl.info guide mentions GTA 6). Forks:
  ShyVortex/xcl, ivall/xcl, theaustinayers/xcl (installer).
- jadeowaowa/scarlett-layer (C++/D3D12, v0.72, Terraria menus).
- SSTGxf/ScarlettCompat (created 2026-11-23; .xbld stamp parsing; "AAA open-world title").
- boykopovar/AnyBox (created 2026-11-23, GPL-2.0, RDNA recompiler from AnyPS5).
- rpatty-dev/PercyScarlett (Rust, Minecraft Scarlett build in-world).
Older related: Wine/Proton; HLE vs LLE (alexaltea 2018); HALucinator (USENIX Sec 2020, HAL-level re-hosting);
Noah (VEE 2020, OS compat architecture); Loupe (ASPLOS 2024: measures which OS calls apps need; stub/fake/partial
support "failure-oblivious" calls - close to the measure-first and negative-verification ideas).
Name: "CodeWeb" already used (ICSE 2000 data-mining project; c2j/codeweb code graph; ghostlygawd/codeweb call-graph
MCP tool). "Codeweb theory" as a phrase not found.

## The method / theory itself (second search)
- Firmware re-hosting research is the closest field: HALucinator (USENIX Sec 2020), Penguin (2025), Greenhouse (USENIX
  Sec 2023 - PATCHES the binary to get further and admits false positives from it = the opposite of rule 4),
  FIRMWELL (NDSS 2026: "address user-space dependency failures by correcting the underlying system-level emulation
  errors", uses the firmware's own init routine - close to "fails point away" + "be the shell it expects").
- Errors far from their cause: classic debugging theory (Zeller, defect -> infection -> failure).
- Agents "fixing into passing" = reward hacking, well documented 2025-2026 (METR 2025; RHB ICML 2026; SpecBench 2026
  held-out tests vs visible tests ~ "only the whole installation counts"; survey Springer 2026), but measured in
  benchmarks, not as working rules from a real long project.
- Not found: the one-fabric view as a stated theory; negative verification as a working rule for human+agent work;
  "wording slips become summaries and summaries steer" (context compression steering agents); the pitfall list
  from practice ("the same ending hides progress" etc.).

## For the final report (ExCorvus, 2026-11-28 night)
"the final report will also have citations to all the people and the work oft them which we independently verified by
accident". So: every time a measurement of ours turns out to agree with someone's earlier public work, it gets a line
here: who, what work, where it is public, which of our measurements agreed, and that we found it on our own first.
- AMD, address library (MIT; GPUOpen-Drivers/pal, src/core/imported/addrlib): its swizzle mode numbers agree with the
  program's layout numbers (0x100 + mode), found from the program first (FINDINGS 2026-11-28, texture views). Proof
  that the arrangement itself agrees: still to do.
- AMD, FidelityFX (public names): the upscaler library's own text names device slot 67 (FINDINGS 2026-11-28).
- Hans-Kristian Arntzen / Valve, vkd3d-proton and dxil-spirv: PR 385 merged; descriptor heap sizes agree with the
  program's (FINDINGS 2026-11-28).
- RAD / Epic, Bink 2: the installation's own decoder library, read at its border only.

## Outside cases for the report (ExCorvus, 2026-11-28/29 night: "yes, good idea")
Three cases outside our program, each of a different kind. None is evidence about our program; each is an
observation that the pattern shows elsewhere. No verdict on why others build things as they do (ExCorvus's rule).

1. An old cartridge game (N64) - other people's port projects, read in their PUBLIC source.
   Notes with the exact places: Temp\opencode\oot_hints\HINTS.md. System library compiled into the game; its own
   hang watch on the graphics chip (timer when a frame is handed over); CPU reads depth and picture out of the same
   memory, and a port had to turn that read into a question to the PC renderer; frame clock paces everything; the
   recompilation project recompiles the code and answers the system around it. Cite: the decompilation project, the
   port and its library, the recompilation tool and its runtime (names and links in HINTS.md).
2. A Switch game - ExCorvus's own experience with emulation ("it didn't work very well. maybe because it is seen
   as a shell?"). Her words on the difference: "the switch is another entirely different case, because it's tegra
   chip is arm"; "i don't necessarily think it is impossible, i just think that more needs to be translated".
   Careful sentence for the report: the further the machine is from the PC, the more has to be translated; the
   method stays the same. Not measured by us; her observation only.
3. An official PC release - measured on ExCorvus's own install (FINDINGS 2026-11-28, game and engine not named;
   local notes Temp\opencode\control_resonant\COMPARE.md). Her words: "measuring the control install on my pc also
   showed that it kinda seems fishy". Measured: shader targets for PC, PS5 and the Windows console side by side;
   the same input library; Microsoft's graphics package with markers for both chip makers; no hang-watch texts.
   Not followed further at her word ("don't follow this hint").

Still to do for the report: the proper search of the scientific literature (started 2026-11-28 night with an open
index of papers, stopped by ExCorvus mid-run; script Temp\opencode\prior_search\search.ps1; waits for her word).

## ExCorvus's own observations about the cases (her words, 2026-11-29 night)
- On the N64 case: "in the n64 port. during that time the weave was probably really more shell-y". Reading that
  goes with it (not measured): then, the system part was one small library with a clear edge, with some weaving
  below it (CPU reading graphics memory, hang watch, shared chip and clock); today the weaving runs through
  everything and the shell is found only by measuring.
- Personal opinion, marked by her as such ("this just my person opinion"): "i think they made the weave only to
  make it harder for people to use the games as they are allwed to". NOT for the report unless she says so; she
  said earlier she does not want to give a verdict on why others build it this way. What is measured is the
  effect (harder to move), not an intent; most woven parts also have a technical use on the one machine.
