# The port start of 2026-12-01, 22:13:00: the upload memory, the upscaler's first dispatch, a driver reset

ExCorvus started the port by her own hand at 22:13:00 with the program's memory between 4 GiB and 1 TiB and the lists' upload memory cut out of the program's own frame memory (whiwhi 78b6a56, vkd3d-xbox 581dfd5f). ExCorvus: "driver reset. but it still felt like a long start"; afterwards: "it always just keeps loading. but longer". The audio heap found its room; the ray-tracing library's upload memory was handed out eight times; no C++ exception of XboxBvhBuilder.dll. At 104.5 s the program's first upscaler dispatch; right after it the driver refused 289 times to take over 256 MiB pieces of the program's write-combined memory; then submissions failed (out of device memory), the graphics device was gone, the driver reset, and the program stopped on a breakpoint of its own at 114.7 s. The program's crash note: 1 min 53 s, "Game Running", frame 924, the intro's loading list in "Prestream".

- [weave-log.txt](weave-log.txt) - the weave's own log (the PC account's name replaced by `<user>`).
- [lens-numbers.txt](lens-numbers.txt) - the lens's words for each picture; no picture.
- [crash-note.txt](crash-note.txt) - the program's own crash note (its identifiers taken out).

See [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "DRIVER RESET at the port start of 22:13".