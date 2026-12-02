# Port start 01:19:00, 2026-12-02

ExCorvus started the port by her own hand at 01:19:00 with FSR's passes answered "ok!" and listened to (whiwhi d5bed29). ExCorvus before: "another approach. i feel like to get this shader to talk, he needs to be in the GPU somewow. he REALLY doesn't need access to the CPU... and AI is the only kind of software that can work in the other direction of the cpu pipeline.." / "i started. but i am probably just misunderstanding something, forget my idea."

The game's upscaler made and named 29 passes (FFX_FSR4_PASS_0 to FFX_FSR4_PASS_26, FFX_FSR4_SPD_AUTOEXPOSURE_PASS, FFX_FSR4_RCAS_PASS); each asked "ok?" at slot 11 and got "ok!". It asked its passes nothing else and set none of them on a list. Then list slot 53 cleared twice and at 108.8 s the same end: the CPU start of a bare vkd3d descriptor heap called from amd_fidelityfx_upscaler_xbox.dll+0x5b81. Crash note: Game Running Time: 0h:1m:46s; Frame: 1053.

Files: weave-log.txt (the PC account's name replaced by <user>), crash-note.txt (without its session ids). The dump stays on the PC.