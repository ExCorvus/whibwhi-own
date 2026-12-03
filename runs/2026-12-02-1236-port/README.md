# Port start 12:36:47, 2026-12-02

ExCorvus started the port by her own hand as a Series S with the view for the graphics side only made on the card and the program's page table handed to the driver (whiwhi c6c34a9, vkd3d-xbox 62f6a5b3). ExCorvus: "i started it. felt long driver error, but not the same kind as before".

The view was made on the PC device at the first page-table call: 0x400000000 bytes from 0x500000000 (protect 0x801), 15 of 15 reserved buffers. Every page-table call was handed to the PC queue (the first four, then at powers of two up to call 256: pages shown and no longer shown); vkd3d wrote no error about them. Root views "not passed on": 4, all with address 0 (list slot 45, parameter 5); before, 12 to 16 at addresses the PC could not open.

**No lost device:** no "vr -4" in the whole log, and Windows' system log has no event of the graphics driver. The ray-tracing library's list slot 80 was carried out (eight written). At 140.2 s the program stopped on its own: a read at address 0xe6 at image+0x43c6087 (unwind +0x43c600d, +0x43c5dc6, +0x44ba454, ...). Crash note: Game Running Time 2:16, frame 874. FSR had not run its first dispatch yet.

Files: weave-log.txt and crash-note.txt (the PC account's name replaced by <user>, the note without its session ids). The dump stays on the PC.