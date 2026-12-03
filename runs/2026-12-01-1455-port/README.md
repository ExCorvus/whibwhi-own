# The port start of 2026-12-01, 14:55:45: past the loading, into the first mission, then the texel place not answered

ExCorvus started the port by her own hand at 14:55:45 as a Series S, with the crash files moved off the save drive at
start and AMD's Balanced mode (whiwhi 5da2374): "visibly unchanged, data will say what is up". The weave moved the two
crash files of the start before off T:. The program did not stop at its loading check: it ran 107.9 seconds, frame
1733, a mission running, five script threads, the player placed in the world, and fell reading at its texture's
address plus 0x80004001 - the "not implemented" the weave's texture layout library answered for its object's method
+0x30, the texel's place (image+0x51df08a).

- [weave-log.txt](weave-log.txt) - the weave's own log of that start (the PC account's name replaced by `<user>`).
- [crash-note.txt](crash-note.txt) - the program's own crash note (its identifiers taken out).

See [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "into the first mission".