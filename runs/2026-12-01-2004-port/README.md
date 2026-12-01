# The port start of 2026-12-01, 20:04:32: constants read through the heap

ExCorvus started the port by her own hand at 20:04:32 with the door that reads constants through descriptions from the resource heap (dxil-spirv c6ed5079): "it crashed". The graphics library made every shader anew (first present at 8 s, the next at 57 s), then the pictures without a break (present 1024 at 92 s). 240 of 2048 made (237 before). The largest reason is now "a description taken from the resource heap by number and only read: read-only or writable is not known yet (MUBUF opcode 12)", 610: the same shaders, past their constants, stop at the next plain buffer read through the heap. The lens: 98 pictures, 2 with content. The program ended at 20:06 on the XboxBvhBuilder.dll exception, as before. After it ExCorvus asked whether the work goes in the right order; the layers, inside out, are in docs/SEQUENCE.md.

- [weave-log.txt](weave-log.txt) - the weave's own log (the PC account's name replaced by `<user>`).
- [lens-numbers.txt](lens-numbers.txt) - the lens's words for each picture; no picture.
- [crash-note.txt](crash-note.txt) - the program's own crash note (its identifiers taken out).

See [docs/SEQUENCE.md](../../docs/SEQUENCE.md), "The layers, inside out".