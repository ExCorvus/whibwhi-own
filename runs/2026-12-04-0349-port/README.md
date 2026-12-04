# Port start 03:49:24, 2026-12-04 (the weave's logs say nothing is console-only; started, checked and ended by the agent)

The port as at 03:18, with two libraries built anew with the weave's log wording of 2026-12-04 (AGENTS.md rule D):
`d3d12_xs.dll` (sha256 876c56f0bbc7a863...) and `XCRDAPI.dll` (ece9fc8d0107bbfc...); the ones before
(01ab7db210362e9c..., 39d25598c5c904b1...) in `set-aside-before-no-console-only`. What changed is in FINDINGS.md,
"the weave's logs say nothing is console-only".

- The log: none of the old wordings ("console-only", "not one a PC ... has", "a console tiling number"); the same
  lines now say "resource flag bits 0xc00000 are not handed to the PC device yet" and "the program's texture layout
  number 0x102 is not handed on; the PC texture gets the PC device's own layout".
- The screen (the agent's screenshot): black at about 40 s, as in the starts before.
- **How it ended:** the agent ended the program at 03:50:23, about 59 s in, once the log was read; no graphics driver
  report in Windows' error reporting.

Files: weave-log.txt (the PC account's name replaced by `<user>`).
