# Contributing

The rules for working on this project are in [AGENTS.md](AGENTS.md); they apply to people and agents alike. This
file adds the conventions for code and credit.

## Safety

- **No game data, ever**: no executable, archives, shaders in any form, textures, models, audio, video, or
  disassembly listings, and no logs that quote them. `.gitignore` blocks the common file types; check `git status`
  before you commit and run `python -I scripts/check_no_game_data.py <files>` (it must print `clean`).
- **No keys, decryption or protection workarounds**, and no links to where to get them. No Xbox sign-in.
- **The game folder is read-only.**
- **No third-party code in the repository.**

## The work

The goal (ExCorvus, 2026-11-30): "the goal is to port the game with the weave applied and commit our findings what
we already did". Every call of the program is attached to its correct answer (Windows', the installation's own
libraries', or the weave's where only the Windows console has one); the weave never refuses and never does the
game's job. See [AGENTS.md](AGENTS.md).

## Credit

The approach and findings originated with **ExCorvus**; see [NOTICE.md](NOTICE.md) for the credit that is
required when the work is reused.

## Code

- The runtime is in `weave/` (C++17, MSVC). Build and test with `weave\build.cmd`.
- A new module comes with a test in `weave/tests/`. Tests use made-up inputs built by hand, never game files.
- `scripts/check_no_game_data.py` uses only the Python standard library.

## Commits

- One commit per step, in documentary form (ExCorvus, 2026-12-03): the message is the step's account (first line:
  date, time and what happened; then Asked, Before, Built, Seen, Files). GitHub gets the step's documents and how the
  change works in words; the code stays on the PC (branch `pc`, never pushed). Written out in
  [AGENTS.md](AGENTS.md), "How work is done". Until 2026-12-03 every commit held one file and the code went up too.
- There is no pull-request workflow; commits go straight to the GitHub repository.
- Record what was done and found in [FINDINGS.md](FINDINGS.md). It is in every commit (ExCorvus, 2026-12-04:
  "findings is the thing we always commit"); what else goes up, measurement scripts included, is decided with each
  step. No releases since "weaving towers".
