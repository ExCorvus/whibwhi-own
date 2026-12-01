# The port start of 2026-12-01, 15:40:11: the first mission again, then the ray-tracing library's 40-bit check

ExCorvus started the port by her own hand at 15:40:11 as a Series S, with the door answering the flat-scratch base
as the driver's (vkd3d-xbox 93dffe82, dxil-spirv 21720afc). The program ran 2 minutes 11 seconds, frame 1028, 79 people and 190 vehicles in its pools, its first mission running,
and ended on the C++ exception (a long, 0x80070057) thrown by the installation's XboxBvhBuilder.dll, as at 15:07.
The graphics driver stayed well. ExCorvus: there is still no intro video.

- [weave-log.txt](weave-log.txt) - the weave's own log of that start (the PC account's name replaced by `<user>`).
- [crash-note.txt](crash-note.txt) - the program's own crash note (its identifiers taken out).

See [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "the video draws into the shown layer".