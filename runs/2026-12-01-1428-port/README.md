# The port start of 2026-12-01, 14:28:36: further into loading; the program stops at the same check

ExCorvus started the port by her own hand at 14:28:36 as a Series S, with rows never chosen for a tiled texture
(whiwhi f1087f4): "i've played through until the point where it stops". The program stopped itself 52.5 seconds in
(ten seconds later than the start before) at its own check image+0x4ffd879: 64 KiB asked of texture 29 of its table,
read from its own crash dump.

- [weave-log.txt](weave-log.txt) - the weave's own log of that start (the PC account's name replaced by `<user>`).
- [crash-note.txt](crash-note.txt) - the program's own crash note (its identifiers taken out).

See [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "the balanced flag".