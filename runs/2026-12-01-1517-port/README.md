# The port start of 2026-12-01, 15:17:01: the graphics driver timed out

ExCorvus started the port by her own hand at 15:17:01 as a Series S, with the program's memory below 1 TiB (whiwhi
27e2d17): "careful, driver timeout." ... "the driver timeout didn''t do harm, i think." At 78.0 s the program made its
first FSR dispatch; right after it the graphics driver refused about 970 times to take over pieces of the program's
memory at the new low addresses (VK_ERROR_INVALID_EXTERNAL_HANDLE), submissions then failed (VK_ERROR_OUT_OF_DEVICE_MEMORY)
and the device was lost. The program left no crash note and no dump.

- [weave-log.txt](weave-log.txt) - the weave's own log of that start (the PC account's name replaced by `<user>`).

See [FINDINGS.md](../../FINDINGS.md), 2026-12-01, "DRIVER TIMEOUT at the port start of 15:17".