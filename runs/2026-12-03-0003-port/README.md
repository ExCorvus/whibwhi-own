# Port start 00:03:15, 2026-12-03

ExCorvus started the port by her own hand and let it run (whiwhi 6dd9d87; d3d12core.dll of the fork's 0398e582: the door filters the vector registers by layers too): "ok, what is missing from the start".

**The start.**

- The door's reason "the program reads a thread number its setup words do not give it" (1,051 of 4,096 at 23:51) is no longer among its ten largest. The layers filter on the vector side did what it was built for.
- Device slot 67: 2,048 asked, 135 reached the graphics card (132 before).
- The door over the first 4,096 shaders, every pipeline made anew: 302 made (289 in the last such start, 22:57), 3,794 not yet. Its reasons, largest first: a descriptor whose words do not come from one table place 808 in three lines; a description taken from the resource heap by number and only read 706; a sampler from no sampler table 474 in two lines; a scalar register this door does not carry 373; a register at its start that its setup words do not give it 339; a user register its table does not name 273; a packed 16-bit vector operation 79.

**The end, for the record.** The game's first FSR dispatch at 210.5 s (log line 1988), then the device lost (line 1979); the driver failed, the machine stayed up.

Files: weave-log.txt (the PC account's name replaced by <user>).
