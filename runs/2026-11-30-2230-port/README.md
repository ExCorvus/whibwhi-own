# The port start of 2026-11-30, 22:30:56: the first start that does not stop

ExCorvus started the port by her own hand at 22:30:56, with the texture answer of that evening (commit a110c4f, the
vkd3d fork at 9e3048b2): the graphics device's "how much memory does this texture need" for a texture whose
arrangement the device chooses is answered with the Windows console's arrangement and its size.

- [weave-log.txt](weave-log.txt) - the weave's own log of that start, as it was written (the PC account's name in
  paths replaced by `<user>`). The program wrote no crash note: it did not stop.

ExCorvus: "it doesn't crash anymore. no picture, but the game keeps running with empy heaps, which is ok. that is
what the next step will solve." The program ran until she closed it, about two minutes later (log written at
22:33:08), and presented more than 2,048 frames to its window. The stop of the starts before (image+0x4ffd879) did
not come. Nothing of its picture is on the screen: its shaders do not reach the graphics card yet. What else the log
shows is in [FINDINGS.md](../../FINDINGS.md), 2026-11-30, "the first start that does not stop".