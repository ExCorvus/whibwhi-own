# The port start of 2026-12-01, 14:42:19: the same fall without the balanced flag

ExCorvus started the port by her own hand at 14:42:19 as a Series S, with the balanced flag taken out again and the
flat-scratch base answered as the driver's (whiwhi b42fac1). The program fell 22.4 seconds in (frame 180) at the same
place as the start before: a read at 0x2163b20c001 at image+0x27d954, the same unwind. So the balanced flag was not the
cause of that fall.

- [weave-log.txt](weave-log.txt) - the weave's own log of that start (the PC account's name replaced by `<user>`).
- [crash-note.txt](crash-note.txt) - the program's own crash note (its identifiers taken out).

See [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "the save drive emptied".