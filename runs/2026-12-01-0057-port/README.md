# The port start of 2026-12-01, 00:57:06: what the frames run

ExCorvus started the port by her own hand at 00:57:06, with the door that counts what every shader's code does and
the weave that names the frame's calculating jobs (whiwhi 1ad5a44 for the weave, vkd3d-xbox da234bb9, dxil-spirv-xbox
da7cfed6); the program ended at 00:58:33.

- [weave-log.txt](weave-log.txt) - the weave's own log of that start, as it was written (the PC account's name in
  paths replaced by `<user>`). The program wrote no crash note.

The frames ran three different calculating shaders of the program's in about a minute and a half (1,024 frames
presented): one held in nearly every frame (its first job 5 x 5 x 33 groups of 8 x 8 x 1 threads; the door stopped it
at an image read with 16-bit addresses or data) and two small ones that ran on the graphics card. The door's analysis
of every shader stays on the PC (game data); what it showed is in [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "what
the frames run".