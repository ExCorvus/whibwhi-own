# Device slot 49: a hint to the console's driver (read 2026-12-02)

Read on the port's copy of the program, read-only (measure/pe_image.py), in the logs of the filed starts, and in
Microsoft's public pages. ExCorvus: "i think this call goes to the monitor" / "it could potentially be in the xbox
overlay too, there is an hdr trigger" / "freesync?" / "we need to solve it now. all of them are important pieces of
the puzzle" / (on the open index of Microsoft's NDA topics, names and one-line summaries only) "read it".

## The call

- fn 0x2478440, right after the device is made (0x247867c to 0x2478698): the device's method +0x188 (slot 49) with
  two numbers, 0x11f and 1. What comes back is not looked at. It is the program's only call of that method on the
  device.
- Made only when the byte at 0xa9438f4 is 1 and the system's version (runtime provider {b884675d-...}, through
  fn 0x55dea0c) is 10.0.26100.9628 or newer.
- Just before the call the program sets its own byte at 0x765a6d9 to 1.

## The gate byte

- 0xa9438f4 lies in the program's display record. Before it: a width and a height at 0xa9438cc / 0xa9438d0, and a
  second width and height at 0xa9438ec / 0xa9438f0. fn 0x1f77f70 takes the second pair instead of the first when the
  byte is set (it keeps one divided by each).
- In the filed starts since 2026-12-01 15:00 (73 logs): as a Series X (window asked 3840 x 2160; the starts of
  2026-12-02 03:04, 03:32, 03:44): no call. As a Series S (window asked 1920 x 1080): the call, in every start
  since 2026-12-01 16:30. Who answers FSR makes no difference.
- **Corrected 2026-12-02 15:35.** This reading first said the call needs HDR to be on, because the starts before
  2026-12-01 16:30 had neither HDR nor the call. That was two changes of one build laid on one cause: in those
  starts the weave still refused the runtime's version part ({b884675d-...}, "no such interface"), so the program
  could not ask the system's version and did not give the hint. The start of 2026-12-02 15:30, the first with
  Windows' own answer "HDR not switched on", gives the hint all the same. HDR is not a condition.
- As a Series S the program presents two planes of different sizes. With HDR on (start 14:48): plane 0 of
  3840 x 2160, format 28, colour space 0; plane 1 of 1920 x 1080, format 24, colour space 12 (HDR10). With HDR not
  on (start 15:30, and 2026-12-01 16:12): plane 0 of 1920 x 1080 and plane 1 of 3840 x 2160, both format 28,
  colour space 0 - the two planes come in the other order.
- So the byte says: a second plane with its own size is in use. The earlier reading "a second back-buffer surface
  when 0xa9438f4 == 1" (docs/readings/SOUND-SENDOUT.md) is the same thing.

## What the program does differently

- The byte 0x765a6d9 has one reader: the per-frame function fn 0x162ddb0 (at 0x162de23 to 0x162de54). When the gate
  byte is 1 and 0x765a6d9 is 0, it calls fn 0x25f3a60 and keeps the answer; otherwise it keeps 0. The answer goes
  into a table of two bytes at 0x765a53e, one per frame side.
- fn 0x25f3a60 (called from this one place only) takes "the current one" of a pool of named objects (the number at
  0x8002edc, through fn 0x51b4150), reads its name-number at +0x5c and answers yes when it is one of 17 fixed
  numbers.
- Not found: who reads the table at 0x765a53e (no other code names it), who sets 0x8002edc, and what the 17
  names are.

## The name

- Microsoft's open index of its console graphics topics (docs.xbox.com, "NDA topic directory": names and one-line
  summaries; the topics themselves were not opened) lists, among the device's methods, "SetDriverHintX: sets a
  driver hint", and for the Series consoles the type D3D12XBOX_DRIVER_HINT: hints passed to the driver to enable
  specific functions. No other device method there takes "a thing and its value" of this kind. The index gives no
  slot numbers and no values.
- Microsoft's SimpleHDR sample (public): the system needs an SDR picture beside the HDR one for recording and
  streaming; a title draws it into a second swap chain buffer or lets the system make it; on the Series consoles
  this is "handled in display hardware".
- So, by shape and name (not proven): slot 49 is the device's "set a driver hint", hint 0x11f switched on. Which
  function of the console's driver hint 0x11f switches on is not known.
