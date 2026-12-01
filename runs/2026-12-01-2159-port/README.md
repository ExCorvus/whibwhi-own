# The port start of 2026-12-01, 21:59:07: past the ray-tracing library's address line, to its upload memory

ExCorvus started the port by her own hand at 21:59:07, the same build as 21:58 (whiwhi 45bf2db, vkd3d-xbox 581dfd5f): "the second one worked". No C++ exception of XboxBvhBuilder.dll; no refusal of the driver to take over the program's memory; no device loss. By the storage tally: 46,513 requests carried out, 1 not (the BC6H piece of lighting.ttpf, not yet); no read had to wait for its page. The program's crash note: 1 min 29 s, "Game Running", frame 865, the scene loading list fbk_stry000_FBK_STRY000_INTRO_min. The end: XboxBvhBuilder.dll called the command list's method slot 148 (offset 0x4a0), the weave answered "not implemented", and the library wrote to that answer, 0x80004001, as to an address (an access violation, called from the program at image+0xfe4ff2).

- [weave-log.txt](weave-log.txt) - the weave's own log (the PC account's name replaced by `<user>`).
- [lens-numbers.txt](lens-numbers.txt) - the lens's words for each picture; no picture.
- [crash-note.txt](crash-note.txt) - the program's own crash note (its identifiers taken out).

See [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "the audio heap's room".