# Port start 15:19:21, 2026-12-02

ExCorvus started the port by her own hand as a Series S (whiwhi 2276159: device slot 49, the hint to the console's driver, taken and kept; vkd3d-xbox 62f6a5b3 in the port). ExCorvus: "the start is over, let's check the slot". What she saw of the picture was not said.

Device slot 49 was taken: "the program gives the driver a hint (hint 0x11f, value 1 ...) - taken and kept" (log line 91), once, right after the device was made. Fifteen calls are still answered "not implemented", once each: device slots 67, 57, 71; list slots 71, 72, 146, 74, 126, 75, 142, 70, 62, 85, 101, 86.

FSR's constants were passed on as they are (list slot 41, the card's own address 0xdbfde0000). FSR's first dispatch came at 150.8 s. After it the ray-tracing library's list slot 80 was carried out (eight written), and right after that the device was lost (vkd3d: "Failed to submit queue(s), vr -4", log line 2987). In the start of 14:48 the eight slot 80 dispatches and the loss came before FSR's first dispatch; here after it. In both the loss follows the eight slot 80 dispatches directly. The sound went on after the loss (the log's last lines are the sound decoder's). The program wrote no crash note.

Files: weave-log.txt (the PC account's name replaced by <user>).
