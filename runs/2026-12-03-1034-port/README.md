# Port start 10:34:39, 2026-12-03

ExCorvus started the port by her own hand, the first start with the switch (whiwhi 72ad11f and the graphics library of 896df14a, branch `door-drawing`: device slot 86 hands the program's drawing shaders to the door unchanged, a pipeline not on the card is held). No measuring switch set.

**How it ended, written first:** the log holds no fault line and no lost device; the graphics driver did not fail. More than 2,048 frames were presented.

**What she saw:** "picture is completly gone".

**What the log states:**

- Device slot 86, at its request 54,582: 21,812 answered with a pipeline on the graphics card, 32,768 held. The held ones were answered by the PC device with 0x80004005 (the door's reading stopped) or, 2,930 times, with 0x80070057 (the graphics library's line: "Cannot deduce pipeline type from shader stages", for the stage sets 0x40 and 0x50).
- The door, at 65,536 shaders seen: 39,429 written for the card, 26,107 where the reading stops. Where it stops: 25,795 times at a buffer access by element number whose element size the shader's table does not give in whole words (MUBUF opcode 14); 229 times at a sampler that comes from no sampler table (MIMG opcodes 32, 36, 71); 78 times at a drawing shader that reads a scalar register at its start beyond its user registers; 5 times at a register at its start the setup words do not give.
- Draws with a held drawing pipeline: more than 8,192, plain and indexed.
- No line of the rectangle pipelines: no rectangle draw reached one.

**Not established:** which pipelines drew the picture that was there before the switch, and whether they are among the held ones or among those on the card.

Files: weave-log.txt (the PC account's name replaced by <user>).
