# The port start of 2026-12-01, 21:58:02: the audio heap without room

ExCorvus started the port by her own hand at 21:58:02 with the program's memory below 1 TiB again and the graphics library without its second memory (whiwhi 45bf2db, vkd3d-xbox 581dfd5f). ExCorvus: "i think the first start flatlined because it wasn't able to create all the pipelines, but the second one worked". The weave's log has, as its last line before the end: "[acp_hal] ApuCreateHeap(0xff00000, 0x226e00): no room below 4 GiB (error 487)"; the program stopped at 52.6 s on a breakpoint of its own (image+0x43ad94e), in "Game Init", frame 0. Windows had placed the program's memory, now asked for below 1 TiB, in the lowest 4 GiB first.

- [weave-log.txt](weave-log.txt) - the weave's own log (the PC account's name replaced by `<user>`).
- [crash-note.txt](crash-note.txt) - the program's own crash note (its identifiers taken out).

See [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "the audio heap's room".