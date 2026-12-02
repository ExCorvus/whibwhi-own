# Who calls FSR's per-frame work (read 2026-12-02, in the program file, read only)

ExCorvus, 2026-12-02: "why does FSR start there? it should start from the beginning. all things thread out from the
start of the game" / "it's because FSR is essential for everything, including drawing the video" / "ok, take special
notes for this. is it FSR frame generation?"

Read with measure/pe_image.py on the port's copy of game_scarlett_master.exe (1.0.2.1), read only. Addresses are
offsets in the program file. Marks: MEASURED (read in the program file or a log), RECORD (our notes).

## Not frame generation

- RECORD, repeatable with measure/fidelityfx.py: every description type the program's five FidelityFX functions write
  is of FSR's upscaling family (0x10000, 0x10001, 0x10004, 0x10005, 0x10008, 0x1000b and the backend 0x1000002); none
  of frame generation (0x2000x). The installation has no frame generation library (2026-11-28).

## The start of 13:20 (MEASURED, the log's first FSR lines only)

- 22.8 s: create #1 (upscaler flags 0x29, largest render size 1280 x 720, largest output 1920 x 1080) answered 0;
  query #1 (0x10004, the jitter phase count) answered 0. During the create FSR asked the device the size of a heap
  place (slot 15, 0x20 three times), the copy layout of its pictures (slot 38), and named its pictures (slot 6); every
  one answered.
- Nothing between the program and FSR after that until 150.0 s, dispatch #1; FSR's passes are made then.

## The per-frame call (MEASURED)

- The active upscaler is kept at 0x7b98478 (fn 0x575a080, measure/upscaler_choice.py). Eight places in the code name
  it. One of them, fn 0x290b0a0, calls the object's method +0x60, entry 12 of its table: FSR's per-frame upscale
  (fn 0x28ef700, the one that calls ffxDispatch). **Correction:** FINDINGS 2026-12-01 ("why FSR is never made") says
  no helper calls +0x60 directly; fn 0x290b0a0 does (0x290b100).
- fn 0x290b0a0 (rcx = a 0x38-byte result it fills, rdx = a block of the frame's settings): it keeps the settings'
  byte +0x3c at 0x7b98480. When that byte is 0 it calls the upscale (+0x60) with the result and the settings; when it
  is not 0 it calls method +0x78 instead (FSR's entry 15: 0x28f0700, a short piece that jumps to fn 0x459680 with the
  object's +0x150 and +0x58; kind 6's entry 15 is fn 0x28f3d80) and copies 0x38 bytes from fn 0x290b070's answer, and
  the upscale is not called. After either: when the kept byte is set, or the settings' byte +0x3e is not 1, it calls
  fn 0x5cd5f10 and goes on in fn 0x290b140.
- fn 0x290b0a0 has one caller: 0x17be982 in fn 0x17bd7f0 (22,344 bytes), which passes its own locals (rsp+0x2e0 as
  the settings, rsp+0xe28 as the result). fn 0x17bd7f0 is called from three places: 0x4add51 (fn 0x4adb70), 0xfdab76
  (fn 0xfdaae0), 0x4fd1ef7 (fn 0x4fd1b20).

## Open

- What the settings' byte +0x3c means (upscale or not this frame) and who writes it in fn 0x17bd7f0.
- Whether fn 0x17bd7f0 runs before 150 s at all, and if so, which way fn 0x290b0a0 takes.
- What fn 0x459680 does (FSR's method +0x78).
