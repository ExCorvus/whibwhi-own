# The port start of 2026-11-30, 21:25:57

ExCorvus started the port by her own hand at 21:25:57, with the build of the textures streamed in tiles (commit
0a24453, the vkd3d fork at 9e3048b2) - before the texture answer of the same evening.

- [weave-log.txt](weave-log.txt) - the weave's own log of that start, as it was written (the PC account's name in
  paths replaced by `<user>`).
- [program-crash-note.txt](program-crash-note.txt) - the note the program itself wrote when it stopped (its
  "SharedId" value taken out): "Game Running", frame 171 at 18 seconds; its memory report shows zeros everywhere.

It stopped where the starts of 20:15 stopped: the program's own breakpoint image+0x4ffd879 in its storage request
builder, at 20.0 seconds of the process ([FINDINGS.md](../../FINDINGS.md), 2026-11-30, "where the length of the range
at the stop comes from"). The memory dump is not here: it holds the game's memory (AGENTS.md, safety rule 2).