# The port start of 2026-12-01, 15:07:14: a living world, then the ray-tracing library's 40-bit check

ExCorvus started the port by her own hand at 15:07:14 as a Series S, with the texel place answered (whiwhi 5a61241):
"it didn't get into game but i *felt* that it got further". The texel places were answered (layout 0x105). The program
ran 80 seconds, frame 941, its first mission running, with 74 people, 168 vehicles, 8,442 buildings and 6,701 objects
in its pools, and ended on a C++ exception (a long, 0x80070057) thrown by the installation's XboxBvhBuilder.dll:
"DestAccelerationStructureData can not have more than 40b of address set".

- [weave-log.txt](weave-log.txt) - the weave's own log of that start (the PC account's name replaced by `<user>`).
- [crash-note.txt](crash-note.txt) - the program's own crash note (its identifiers taken out).

See [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "a living world; memory below 1 TiB".