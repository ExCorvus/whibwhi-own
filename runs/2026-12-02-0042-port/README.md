# Port start 00:42:18, 2026-12-02

ExCorvus started the port by her own hand at 00:42:18 with command list slot 53 answered (whiwhi e413505). ExCorvus: "started".

The chain as at 00:33: AMD's D3D12 loader, the weave's thin file, make and ask answered 0 by the installation's own upscaler (16.5 s). At its first dispatch: its compute pipeline through device slot 62 handed back unchanged, that pipeline's slots 6 and 11 answered "not provided yet, not implemented", then command list slot 53 cleared a writable view on the PC list twice (log lines 2860-2861: places 0x120 and 0x100 into the heap, both translated), and at 99.3 s the same end: a bare vkd3d descriptor heap's CPU start called from amd_fidelityfx_upscaler_xbox.dll+0x5b81. The bare heap's address lies only on the faulting thread's stack (the upscaler's own frame, rsp+0x70, and Windows' copy of the registers). No driver refusal, no lost device. Crash note: Game Running Time: 0h:1m:34s; Frame: 894.

Files: weave-log.txt (the PC account's name replaced by <user>), crash-note.txt (without its session ids). The dump stays on the PC.