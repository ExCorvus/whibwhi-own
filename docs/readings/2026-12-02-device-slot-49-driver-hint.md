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

## Read again 2026-12-03: who takes the per-frame answer (ExCorvus: "Yes, read it")

Asked after the start of 12:05, in which slot 49 is the first call of the start not answered in full.

- The two bytes at 0x765a53e lie in a block of per-side frame state (about 0x765a480 to 0x765a640) that the per-frame function fn 0x162ddb0 writes and that fn 0x17bd7f0 reads; fn 0x17bd7f0 is the function from which FSR's per-frame work is called (docs/readings/2026-12-03-what-decides-fsrs-per-frame-work.md). Its neighbours are read there: 0x765a528, 0x765a530, 0x765a480, 0x765a640.
- **The two bytes themselves are named by one instruction in the whole program, the one that writes them** (0x162de45). No instruction names 0x765a53e or 0x765a53f directly, and no function that takes the address of anything between 0x7658000 and 0x765b000 reaches them from that base with a fixed distance. The byte pair before them (0x765a53c, written from fn 0x6aff40's answer two instructions later) is the same: written, not found read.
- So as far as the file shows, the answer of the 17 names is kept and nobody takes it. With the hint given the program skips the asking; with or without it, nothing in the program is found to act on the result.
- fn 0x25f3a60 as before: the current one of a pool of named objects (fn 0x51b4150), its name-number at +0x5c, yes for one of 17 fixed numbers. What the pool is and what the 17 names are: not read.
- Limits of this reading: only code the program's function table covers is seen; a reader that builds the address in steps (a base in a register kept over calls, or a copy of the whole block) would not be found this way.

**What it says about slot 49's answer:** what hint 0x11f switches on is not in the program file. The program hands the hint over, does not look at the answer, and changes nothing of its own that anything is found to read. The function is the console driver's, and what it is is still not known.

## Read 2026-12-03: what "the current one" is (ExCorvus: "is it AMD's framelimiter? not the framegeneration, tho maybe that too"; "my gf plays the game on the console atm, and the series S version does eem pretty framegeneration-y. read it")

- "The current one" is a single number kept at 0x8002edc (read by the small piece at 0x4da3590; fn 0x51b4150 checks it and turns it into its object through fn 0x4eda870).
- **It is one object that has claimed a place only one can hold.** The piece at 0x24a970 (called from fn 0x24ae30, fn 0x4c61b60 and fn 0x50f89c0) sets or clears an object's byte +0x45c. Setting: the object's number (+0x60) is written into 0x8002ed8 only if no number is there (the piece at 0x3145be0), and a byte of the object kept at 0xab5cdb8 (+0xe10) is set. Clearing: 0x8002ed8 is emptied only if it holds this object's number. A third number of the same kind lies at 0x8002ee0.
- Once per round the piece at 0x122a800 copies 0x8002ed8 into 0x8002edc: the claim made in one round is "the current one" of the next. fn 0x7e1070 empties them.
- The object carries its name-number at +0x5c and its own number at +0x60. The functions that set the claim carry no text. Of the 17 fixed numbers 11 were tried against some sixty guessed names (the engine's usual name hash); none fitted.
- **So the pool is not named by this reading.** What is read: one named thing at a time holds the place, and the per-frame answer says whether the holder is one of 17 particular ones. That is the shape of "while one of these 17 is in charge, treat the frame differently"; whether the 17 are cuts, screens or something else is not read.
- Her observation, as she said it: on the console the Series S version looks like frame generation.

## Read 2026-12-03: Microsoft's public page on the same call

- Microsoft's public page "Dynamic Power States" (learn.microsoft.com, Xbox sustainability, developer tools) names the call in the open: `SetDriverHintX(UINT feature, UINT value)`, a feature number and a value, 1 to switch on and 0 to switch off, on the Series consoles. **That is the shape of device slot 49's call (0x11f, 1): the name is confirmed by a public page, no longer only by an index line.**
- The one feature that page gives is the dynamic power state of the graphics chip (its raw number 0xEFF1C1E7, a named value from the June 2024 kit on): the chip then follows the frame's load with its power state, from frame statistics it keeps itself; the same page says the frame statistics call gained a kind for it.
- **0x11f is not that number.** It is another feature of the same call, and no public page found gives it. So what 0x11f switches on stays not known: the driver's frame generation (ExCorvus's thought, from what the Series S version looks like on the console), something about the screen's beat, or something else.
- ExCorvus set a value of her own in the PC driver's settings (afmf3dev = 1) and started twice (runs 2026-12-03-1220-port, -1222-port): nothing different seen, and the weave's log is the same.
