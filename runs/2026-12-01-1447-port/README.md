# The port start of 2026-12-01, 14:47:13: the save drive emptied; the program reaches loading again, the furthest yet

ExCorvus started the port by her own hand at 14:47:13 as a Series S, after the save drive T: was emptied (whiwhi
6f3f188, the same libraries as 14:42). The program did not fall after the press-A prompt; it wrote its 'Player' save,
went on to the loading and stopped itself 59.5 seconds in, the furthest yet, at its own check image+0x4ffd879: 64 KiB
asked of texture 29 of its table, whose first piece in the archive is 32 KiB (its piece table, in the fault report's
registers). ExCorvus: "it fell again, but i see that something is different from the texture proof program that opens
by itself. earlier they wer all black frames, but now some of them contain shaders."

- [weave-log.txt](weave-log.txt) - the weave's own log of that start (the PC account's name replaced by `<user>`).
- [crash-note.txt](crash-note.txt) - the program's own crash note (its identifiers taken out).

See [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "the archive's piece says 32 KiB".