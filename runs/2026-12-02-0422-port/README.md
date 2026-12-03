# Port start 04:22:25, 2026-12-02

ExCorvus started the port by her own hand as a Series S with list slot 80 carried out as a dispatch (whiwhi 47ca260, vkd3d-xbox 62f6a5b3). ExCorvus: "i think it ran a bit longer".

The game's FSR's first dispatch came at 157.4 s. Then XboxBvhBuilder.dll sent list slot 80 more than once this time (eight written, the weave writes only the first eight: 1 x 1 x 1 groups, the switches 0x8020), each carried out as a dispatch on the PC list; before, it sent it once and the device was lost right after. About twenty lines later the device was lost (vkd3d: "Failed to submit queue(s), vr -4"), after the 142.5-second mark of the texture follow. No crash note of the program was found.

Files: weave-log.txt (the PC account's name replaced by <user>). The dump stays on the PC.