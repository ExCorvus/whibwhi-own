# The port start of 2026-12-01, 02:22:13: the door's layers, and the structurizer falls

ExCorvus started the port by her own hand at 02:22:13, with the door's layers (whiwhi 688f7bb, vkd3d-xbox e24be546,
dxil-spirv-xbox fdab0d52). ExCorvus: "now it flatlined". The program stopped at 02:23:09, 57 seconds in, still in its
start-up (its crash note: "Game Init", frame 0): a write at address 0x20 in d3d12core.dll, inside dxil-spirv's
structurizer.

- [weave-log.txt](weave-log.txt) - the weave's own log of that start (the PC account's name replaced by `<user>`).
- [crash-note.txt](crash-note.txt) - the program's own crash note (its identifiers taken out).

See [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "the tetromino".