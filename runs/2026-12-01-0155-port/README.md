# The port start of 2026-12-01, 01:55:21: the cube shader runs

ExCorvus started the port by her own hand at 01:55:21, with the door that reads 16-bit image accesses, the lens's eye
on what the program's shaders write, the program's FSR calls pointed at the AMD driver's own library and the video
archive noted (whiwhi 09f68f2, vkd3d-xbox 2757ac4b, dxil-spirv-xbox 31f3645f); the program ended at 01:56:56.

- [weave-log.txt](weave-log.txt) - the weave's own log of that start, as it was written (the PC account's name in
  paths replaced by `<user>`). The program wrote no crash note.

ExCorvus: "it didn't crash earlier, but there was also still no picture". The calculating job the frames held in
every frame before now ran on the graphics card in every frame (more than 1,024 jobs); the door made 123 of the first
2,048 calculating shaders. The program made no FSR call in this start, and asked no read of the video archive through
the storage library. The lens made no copy: it followed the public way to submit lists, which the program does not
use ([FINDINGS.md](../../FINDINGS.md), 2026-12-01, "the cube shader runs").