# Port start 18:51:03, 2026-12-02

ExCorvus started the port by her own hand as a Series S (whiwhi a0c69a6: the heart's pace counted in xapu.dll; vkd3d-xbox 62f6a5b3 in the port): "done, started, waited a bit at A, and then let the loading play through". The log ends at 145 s, in the loading, before the ray-tracing library's dispatches and before FSR's first dispatch.

The heart's pace (13 lines "[xapu] the heart's pace"): the sound chip's result count was asked 187.5 times a second in every five seconds from the first to the last, 938 or 939 times in each, from one thread; between two of them 3.4 ms at the shortest and 11.6 ms at the longest. In the last thirty seconds, during the loading, a second thread asked too (shortest 1.3 ms). The first sound stream opened after A (log line 1796).

No device lost, no fault, no report of Windows about the graphics driver.

Files: weave-log.txt (the PC account's name replaced by <user>).
