# Port start 15:30:05, 2026-12-02

ExCorvus started the port by her own hand as a Series S (whiwhi a77c411: Windows answers whether HDR is on; vkd3d-xbox 62f6a5b3 in the port). ExCorvus: "the driver got murdere, maybe i have to restart. the start is finished".

Windows' own runtime answered "HDR not switched on" (0; three times), passed back as it is. Both planes came in the plain colour space: plane 0 of 1920 x 1080 and plane 1 of 3840 x 2160, format 28. The driver hint (device slot 49) was given all the same: it does not hang on HDR (FINDINGS, the correction of 2026-12-02).

FSR's first dispatch came at 143.7 s, then the ray-tracing library's eight list slot 80 dispatches, then the device was lost (vkd3d: "Failed to submit queue(s), vr -4", log line 2806). No crash note. Windows' Application log has a burst of LiveKernelEvent reports at 15:32:34 (141, a graphics engine that did not answer in time; 117; 1b8; 1a8; a1000001), and AMD's own programs were started anew at 15:32:46.

Files: weave-log.txt (the PC account's name replaced by <user>).
