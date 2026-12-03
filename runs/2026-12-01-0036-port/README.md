# The port start of 2026-12-01, 00:36:43: the door reads the setup words

ExCorvus started the port by her own hand at 00:36:43, with the door that reads the shader's setup words (whiwhi
716d6b2 for the weave, vkd3d-xbox 69a8067c, dxil-spirv-xbox 484e3bcf); the program ended at 00:38:18.

- [weave-log.txt](weave-log.txt) - the weave's own log of that start, as it was written (the PC account's name in
  paths replaced by `<user>`). The program wrote no crash note.

ExCorvus: "no picture, still. let's check why". Of the first 2,048 calculating shaders asked, the door made 107 (128
reached the graphics card in all); the largest reason left was a user register its table does not name (969
shaders, which read s0 to s3). Each frame drew one full-screen rectangle and, soon after the start, held one or two
calculating jobs. [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "why no picture: what the frames ask for".