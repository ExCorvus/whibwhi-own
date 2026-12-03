# The port start of 2026-11-30, 20:15: the program's sound

ExCorvus started the port (the whole installation in `C:\whiwhi-alpha\game`, with the weave's libraries beside the
program file) by her own hand at 20:15:02. The weave's libraries were the build of commit 0a24453 with the vkd3d
fork at 9e3048b2.

ExCorvus: "AUDIO!!!!"; "the sound i heard was clicking the A button and the intro music starting!"; "there is still
not really a picture".

- [weave-log.txt](weave-log.txt) - the weave's own log of that start, as it was written (the PC account's name in
  paths replaced by `<user>`).
- [program-crash-note.txt](program-crash-note.txt) - the note the program itself wrote when it stopped (its
  "SharedId" value taken out). It says "Game Running", frame 172 at 17 seconds, and "Conole Type: Anaconda": the
  program reads the value ExCorvus put into Windows as the Series X.

The run stopped at 19.1 seconds at the program's own breakpoint image+0x4ffd879, in its storage request builder,
right after the first request that names its destination by the program's page-table entries was carried out
([FINDINGS.md](../../FINDINGS.md), 2026-11-30, "ExCorvus hears the program"). The memory dump the program's crash
handler wrote beside its note is not here: it holds the game's memory (AGENTS.md, safety rule 2).
