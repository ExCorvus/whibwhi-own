# The port start of 2026-12-01, 14:06:06: screens and loading screen seen, the intro empty; the program stops at loading

ExCorvus started the port by her own hand at 14:06:06 as a Series S, with Map of a placed texture answered by its
address (whiwhi 0289297). Her words: "i heard the intro. i head all the soundeffects. i saw the prompt with A in the
start. then the empy intro. afterwards the settings, everything has graphics. then the loading screen, visible too."
The program stopped itself 42.7 seconds in at its own check image+0x4ffd879 (a breakpoint, 0x80000003), in its storage
request builder: one page asked of texture 757 of its table, read from its own crash dump.

- [weave-log.txt](weave-log.txt) - the weave's own log of that start (the PC account's name replaced by `<user>`).
- [crash-note.txt](crash-note.txt) - the program's own crash note (its identifiers taken out).

See [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "the intro empty, the loading stopped".