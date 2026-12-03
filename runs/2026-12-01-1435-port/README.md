# The port start of 2026-12-01, 14:35:37: with the balanced flag the program falls right after the press-A prompt

ExCorvus started the port by her own hand at 14:35:37 as a Series S, with AMD's chooser asked in Balanced mode
(opt4space) and the setreg reason named at the translator's gate (whiwhi bab21e1): "ook it went worse now"; "A button
was ther eiwth icon and all, but it fell right afterwards". The program fell 21.1 seconds in (frame 158) with an access
violation of its own: a read at 0x1e829e18001 at image+0x27d954 (fn 0x27d780), a place never seen before.

- [weave-log.txt](weave-log.txt) - the weave's own log of that start (the PC account's name replaced by `<user>`).
- [crash-note.txt](crash-note.txt) - the program's own crash note (its identifiers taken out).

See [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "the balanced flag undone".