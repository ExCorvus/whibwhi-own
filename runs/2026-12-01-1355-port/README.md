# The port start of 2026-12-01, 13:55:09: the settings screen seen; the program stops after a refused Map

ExCorvus started the port by her own hand at 13:55:09 as a Series S, with the present's two planes laid as the
display lays them (whiwhi bbde99c). She saw the program's own screens and picked her settings: "i was there and i
picked settings that i saw and read with my own EYES". The program saved them ('SettingsProfileSettings') and stopped
at 13:56:45, 96 seconds in, with an access violation of its own: a write at address 0 at image+0x3259358 on one of its
job threads - right after the weave refused a Map of a texture the program had placed at an address (128 x 72, format
41, 7 levels).

- [weave-log.txt](weave-log.txt) - the weave's own log of that start (the PC account's name replaced by `<user>`).
- [crash-note.txt](crash-note.txt) - the program's own crash note (its identifiers taken out).

See [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "the settings screen seen; a refused Map".