# Port start 01:18:27, 2026-12-03

ExCorvus started the port by her own hand (whiwhi 8f71b65: AMD's Direct3D FSR beside the program again, with the weave's stand-in under the driver library's name brought in at the weave's start): "ok started". The log ends at about 89 s in the loading; no fault, no lost device.

**What it shows** (log lines 3, 4 and 1290 to 1324):

- The stand-in was loaded at the very start; no library of that name was in the process before it.
- At the game's "make FSR" (34.4 s) AMD's Direct3D FSR asked the driver library for its interface and was given the stand-in's. The driver's own FSR 4 library was found among the driver's files and loaded; FSR's question (a block of 96 bytes) was handed to it, and it answered with success.
- FSR then asked for the first interface known only by its number and was given the object, and through that object asked twice for an interface nobody has described (f714e11a-b54e-4e0f-abc5-df58b18133d1): answered "no such interface".
- **The "make" came back, with success.** On 2026-12-01 and 2026-12-02 it did not come back. The game's question after it (the jitter phase count) was answered with success too.
- **Asked which one it is, FSR named itself "3.1.6"** (its number 0xf5a5ca1e00c01006). With the Vulkan library it had named itself "4.1.2". So the Direct3D FSR runs, and what it made here is the older upscaler, not FSR 4.

Files: weave-log.txt (the PC account's name replaced by <user>).
