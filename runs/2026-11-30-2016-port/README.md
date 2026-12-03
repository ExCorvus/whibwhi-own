# The port start of 2026-11-30, 20:15:57: the second start of that evening

ExCorvus started the port (the whole installation in `C:\whiwhi-alpha\game`, with the weave's libraries beside the
program file) by her own hand at 20:15:57, right after the start of 20:15:02 and with the same build (commit 0a24453,
the vkd3d fork at 9e3048b2).

- [weave-log.txt](weave-log.txt) - the weave's own log of that start, as it was written (the PC account's name in
  paths replaced by `<user>`).
- [program-crash-note.txt](program-crash-note.txt) - the note the program itself wrote when it stopped (its
  "SharedId" value taken out): "Game Running", frame 192 at 18 seconds.

The run stopped at the same place as the start before it: the program's own breakpoint image+0x4ffd879 in its storage
request builder. Its crash dump shows the same request: 4 KiB from the start of a packed piece of 16 KiB, for the same
texture ([FINDINGS.md](../../FINDINGS.md), 2026-11-30, "where the length of the range at the stop comes from"). The
memory dump is not here: it holds the game's memory (AGENTS.md, safety rule 2).
