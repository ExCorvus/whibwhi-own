# Where FSR's per-frame call hangs: the picture side, not the heart (read 2026-12-02, in the program file, read only)

ExCorvus, 2026-12-02: "it's probably the idiot who we suspected from the beginning. the framepacer watchdog audio
calls" / "yes, read it. and yes we need to do step 75, but let's not lose focus and get tangled in AI code".

Follows [2026-12-02-fsr-per-frame-call.md](2026-12-02-fsr-per-frame-call.md) and answers its first two open points.
Read on a copy of the port's game_scarlett_master.exe (1.0.2.1) outside the PC, with the system's objdump and the
function bounds of the program's own exception directory; read only, nothing run, no listing kept. Addresses are
offsets in the program file. Marks: MEASURED (read in the program file), INFERENCE (my reading of it).
Not checked by a second reader.

## 1. The three callers of fn 0x17bd7f0 (MEASURED)

- None is reached by a direct call from the heart (fn 0x6d8da0) or from the sound thread's loop. All three are
  picture work the program hands to its render side as a function to run.
- fn 0x4adb70 (through the jump at 0x4adb60): fn 0x200eb80 hands it to fn 0x4ff02e0 with the number 0xf.
  fn 0xfdaae0 (through the jump at 0xfdaad0): fn 0x200f460 hands it to fn 0x4ff02e0 with the number 0x1e. Both
  small functions stand in tables of the program (0x63de328, 0x63de6c8). fn 0x4adb70 passes its own number
  ([rcx+8]) to fn 0x17bd7f0. INFERENCE: these are two draw commands of the game's full picture.
- fn 0x4fd1b20 is called only by fn 0x4fd1ad0, and fn 0x4fd1ad0 is set as the render function (fn 0x1b507a0) by
  fn 0x22571e0 and fn 0x1b50740. fn 0x22571e0 also sets the value at 0x7453ed0 to 1 (through fn 0x22572d0).
  INFERENCE: the loading screens' start and the loading screens' own picture function.
- fn 0x4fd1b20 reads the value at 0x7453ed0 first: 0 = it returns at once. It calls fn 0x17bd7f0 (with -1) only
  when that value is 5 (0x4fd1c56 -> 0x4fd1ebf -> 0x4fd1ef7). In every other mode it draws without that call.
- Who sets the value at 0x7453ed0: only fn 0x22572d0. Its callers: fn 0x22571e0 (1), fn 0x11f740 (2),
  fn 0x1d5d040 (0, the shutdown; it also sets other render functions: fn 0x2257860 through fn 0x2257da0 for the
  modes 3, 4 and 5), and fn 0x1d67570 (a value handed in; its callers pass 1, a kept value, or 3 / the answer of
  fn 0x2258e00). The number 5 is written nowhere as a plain number.

So: before the game's full picture is drawn, the program asks the upscaler for per-frame work only from the
loading screens' picture function, and only in its mode 5. In the modes 1 and 2 the program itself draws without
FSR. INFERENCE: the wait until 150 s in the start of 13:20 is the program's own order, not an answer the weave
holds back. NOT MEASURED: which mode the loading screens are in before 150 s in a port start.

## 2. The settings' byte +0x3c (MEASURED; the name is INFERENCE)

- fn 0x17bd7f0 writes it at 0x17be6a7 from a byte it read at 0x17bda90: the first byte fn 0x5245a00 answers for
  the object kept at 0x74f8ab8 (fn 0x52459f0).
- fn 0x5245a00 answers one of two bytes of that object, +0x10 or +0x11, by the asking thread (the thread kept in
  the object's first field gets +0x10, every other thread +0x11): one value, kept once per side.
- The same object keeps a mask of reasons at +0xc; fn 0x27e5980 (object, on/off, reason) sets and clears reasons
  in it. The loading screens' shutdown calls it for mode 5 with "off" and the reason 0x40.
- INFERENCE: the object is the game's "paused" state and the byte is "paused, as the render side sees it". Paused:
  no upscale, method +0x78 instead and the last result copied; not paused: FSR's upscale.
- It is the program's own value. Nothing in this chain asks the weave: no frame clock, no frame statistics.

## Open

- Which mode the loading screens are in before 150 s in a port start, and where mode 5 comes from.
- What fn 0x459680 does (FSR's method +0x78).
- Who writes the two bytes +0x10 / +0x11 of the object at 0x74f8ab8.
