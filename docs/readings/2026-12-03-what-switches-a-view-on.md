# What switches a view of the scene on (2026-12-03)

ExCorvus: "do you understand now? it's not just doing upscaling work. it renders all of the video"; "Yes, read
them". So the intro is drawn as a view, and FSR makes its whole picture. The question read here: the three callers of
the frame function (fn 0x17bd7f0), and what each one waits for. Read from the program file only; nothing inside FSR
was opened.

## The three callers, read in full

**fn 0x4adb70 (handed over as stage number 0xf).**
- It does not call anything directly. A small function at 0x200eb80 hands the address of its jump stub (0x4adb60)
  to fn 0x4ff02e0 together with the number 0xf. fn 0x4ff02e0 enters it with the object at 0x9c3b740 (fn 0x4ff03c0).
  The function itself starts with fn 0x369a80(…, 0xf, 1), the same number.
- **Inside it there is no condition before the frame function.** The byte at 0x9fd62ed only decides whether
  fn 0x4e1710 is called first; both ways reach the call at 0x4add51. **Corrected:** the previous reading named that
  byte a condition; it is not one.
- So it draws a view whenever stage 0xf is run.

**fn 0xfdaae0 (handed over as stage number 0x1e).**
- Handed over the same way: fn 0x200f460 gives its jump stub (0xfdaad0) to fn 0x4ff02e0 with the number 0x1e. It
  starts with fn 0x369a80(…, 0x1e, 1).
- It calls the frame function (0xfdab76, with the number at its object's +8) only when bit 0 and then bit 1 of its
  object's +0x15e4 are set.
- So it draws a view when stage 0x1e is run and its object has both bits.

**fn 0x4fd1b20 (called from fn 0x4fd1ad0).**
- fn 0x4fd1ad0 is handed over by address from two places: fn 0x1b50740, and fn 0x22571e0, which starts the module
  the function belongs to. That module keeps its state at 0x7453e88 to 0x7453f18.
- The module has a mode number (dword 0x7453ed0) and an on-switch (byte 0x7453ee0). fn 0x4fd1b20 returns at once when
  the mode is 0, when fn 0x4fd2280 says yes, when the on-switch is 0, when fn 0x120530 says yes, or when fn 0x11f950
  or fn 0x120ce0 says no.
- **It calls the frame function only when the mode number is 5** (0x4fd1c56, then 0x4fd1ef7, with the view number
  -1, after a one-time setup at 0x4fd2171). **Corrected:** the previous reading said the mode must *not* be 5; it
  must be 5. In modes 1 to 4 this caller draws no view with FSR.
- The two-plane byte (0xa9438f4) does not decide this call; it decides other work further down in the same function.

## Where the mode number comes from

- One function sets it: fn 0x22572d0 (it tells fn 0x5b5d3d0 the old and the new mode, then keeps the new one).
- **Mode 1:** when the module starts (fn 0x22571e0), and from fn 0x21b8960 (called from fn 0x81b270), through
  fn 0x1d67570 with 1.
- **Mode 2:** fn 0x11f740, the first thing fn 0x4fd1ad0 calls, moves the mode from 1 to 2 when byte 0x7453ebd is 0.
- **Mode 3:** fn 0x2b1cbb0 asks for the current mode or 3; fn 0x1d67570 only acts when the mode is 0, so this gives 3.
- **Mode 0:** fn 0x1d5d040 sets it back to 0 when it leaves a mode (it also clears the on-switch when called with 1).
- **Any other mode, 5 among them, comes from a record the game has loaded:** fn 0x2754d40 and fn 0x2756e90 look up a
  record (the second through fn 0x2748e80), and when the record's byte +0x80 is 1 they pass its number +0x84 to
  fn 0x2754dc0, which leaves the current mode (fn 0x1d5d040) and enters the record's mode (fn 0x1d67570). No line of
  code in the file writes the number 5 into the mode itself.
- The on-switch 0x7453ee0 is set to 1 at the end of the module's start (0x22572bc), cleared by fn 0x1d5d040, and also
  written by fn 0x2247940 (0x2247a20).

## What it says

- Two of the three callers draw a view whenever a numbered stage (0xf, 0x1e) is run; nothing in them stands in the way
  once they run. Which stages run, and when, is decided by whatever runs the stages handed to fn 0x4ff02e0. That has
  not been read.
- The third caller draws a view only in mode 5, and mode 5 is entered only from a record the game has loaded (a
  record with +0x80 = 1 and +0x84 = 5). By its shape, that is how the game moves into a piece of content such as the
  intro: the content's own record names the mode.
- **Not read:** whether the intro is one of these records, which of the three callers the intro uses on the console,
  what runs the numbered stages, and who sets the two bits at +0x15e4. In a start of the port the mode number and the
  on-switch have never been read.

## Read on: how the intro's mode is entered, and what keeps the port from it (ExCorvus: "the A button promos is probably rendered in the mode 2 and the a button switched to mode 5"; "think deeper")

After the starts of 13:19 and 13:47: the module goes 0 -> 1 -> 2 and stays in mode 2 to the end; with A pressed the screen stays empty.

- **A record's mode (5 among them) can only be entered from mode 0.** fn 0x2754dc0, the one way a loaded record's mode is entered, returns without doing anything when fn 0x4f862d0 says yes, and fn 0x4f862d0 is "the mode number at 0x7453ed0 is not 0". It also needs fn 0x5220e10 (the two words at 0xa210d60 and 0xa210d70 both 0) and its own record not entered before (bit 0 of +0x150).
- **So mode 2 has to end, back to 0, before A can bring the intro's mode.** Mode 0 is set in one place, fn 0x1d5d040 ("leave the mode"). It is reached three ways:
  - from the game's scripts: fn 0x58a1490 hands fn 0x1d5d040 over under the number 0x21b66612 (fn 0x1bb1c30, the list of commands the scripts can call);
  - fn 0x5b2ac00 (called from fn 0x21f81a0 and fn 0x2754dc0), when bit 0 of the byte 0x7453f08 is set and either bit 0 of 0x7453f09 is set or fn 0x4fd2280 says yes, and fn 0x5b2ac50 says yes;
  - fn 0x6ae580, the counterpart of fn 0x2754dc0, which leaves a record's mode that was entered.
- **What it says:** in the port nothing leaves mode 2. By the file, leaving it is either a command of the game's scripts or the flags at 0x7453f08 and 0x7453f09; which of them does it on the console is not in the file. ExCorvus's reading: the A prompt is drawn in mode 2 and A leads to mode 5. The code agrees in shape: from mode 2 the way to 5 goes through 0.
- **Not read:** which of the three ways leaves mode 2 on the console, and what the game's scripts are waiting for in the port. Nothing built.

## Read on: what asks to leave mode 2 (ExCorvus: "read it")

After the start of 14:04, in which the two flags that ask to leave the mode (0x7453f08, 0x7453f09) stayed 0 throughout.

- **The flags are set only by fn 0x1cd70a0, and it is called only from fn 0x2b1cbb0.** fn 0x2b1cbb0 has two callers, fn 0x2b1c950 (it passes 1) and fn 0x2b1c9c0 (it passes 0); neither is called directly. Both are written into one table of pairs by code at 0x5ba94c0 to 0x5ba953e (a "begin" at +0x18 and an "end" at +0x50 of the same entry; the other entries are fn 0x2b1c750, 0x2b1c7f0, 0x2b1ca30, 0x2b1cb20 and 0x59d4aa0). The function that fills the table has no entry of its own in the program's unwind table, so its start and its caller were not found in this reading.
- **The "end" (fn 0x2b1c9c0, passing 0) is the one that asks to leave the mode.** In fn 0x2b1cbb0 with 0: when the object's +0x34 is 0 and the byte 0x98f84aa is 0, then, if the byte 0x7bd5688 is 0, fn 0x1cd70a0 sets the two flags; the byte 0x7bd5688 is set to 1, and fn 0x1d87eb0 is called with the description's +0x8, a colour kept at 0x7bd568c and 2.
- **The "begin" (fn 0x2b1c950, passing 1):** when the description's +0x18 is 1 and the byte 0x7bd5688 is 1, the module is put into its current mode or 3 (fn 0x1d67570) and 0x7bd5688 is set back to 0; when the object's +0x34 is 1, a colour is made from the description's +0xc, +0x10 and +0x14 (each held to 0..255, full opacity), kept at 0x7bd568c and handed to fn 0x3ddc2b0 with its +0x8 and +0x20.
- **By its shape** this is the pair of a timed event with a colour: its end asks the loading mode to be left and starts something with that colour; its begin brings the module back. That is a reading of the shape, not a name found in the file.
- **What it says:** in the port, the "end" of this event is never reached, or is reached with the object's +0x34 not 0 or with the byte 0x98f84aa not 0. The byte 0x98f84aa is written by fn 0x21b6e20, fn 0x29deb90 and fn 0x5b4c030.
- **Not read:** which list of events this table serves and who plays it; what writes the event's object. Nothing built.

## Read on: what plays the colour event (ExCorvus: "we need to find what it reacts to"; "Yes, read it")

After the start of 14:16, in which the event's end was never played although its byte 0x98f84aa was 0.

- **The events belong to one object made at start-up.** fn 0x2b1cd90 (handed over at 0x58a33bf, in the program's list of start-up steps, acting in step 2) makes it once and keeps it at 0xa9ec928; fn 0x2b1c610 gives it its table (+0x70), written by fn 0x5ba9480/0x5ba94b0. The table has seven kinds, each a begin (+0x00 + 8 x kind) and an end (+0x38 + 8 x kind). **The colour event is kind 3** (begin fn 0x2b1c950, end fn 0x2b1c9c0).
- **An event is begun with fn 0x1dc5300 and ended with fn 0x1dc53d0** (the object, the kind, and more). Kind 3 is begun or ended from three places:
  - fn 0x5bbef50: with its second argument 1 it ends kind 3 (fn 0x1dc53d0, kind 3, the name 0x28dc4bea); with 0 it begins it. It is called from:
    - fn 0x28bbf90 (with 1, so it ends it), unless the number at 0x98f828c is 12; it also sets the byte 0x9df77c0 to 1. fn 0x28bbf90 is reached from fn 0x27de340 (a choice by number) and fn 0x27de2f0 above it;
    - fn 0x2afc890 (with 1), in a state machine of its own (its states at +0x70 to +0x7c, 0 to 9), which is handed a name number; it is called from fn 0x1b6b6b0, fn 0x1db2820 (handed over at 0x5ba9460) and fn 0x21b9bd0 (from fn 0x292c820), the last two with the name number 0x31b22b23.
  - fn 0x3cdee60 begins it and fn 0x3ce15f0 ends it, from fn 0x3cd6350 and fn 0x3cd38f0, which have no caller or reference in the program's code (by their shape, commands the game's scripts call through a list kept in data).
- **What it says:** the end that asks to leave mode 2 is played either by the game's own state machine for named screens (fn 0x2afc890), by fn 0x28bbf90, or by a command of the game's scripts. In the start of 14:16 none of them ended kind 3.
- **Not read:** which of the three plays it on the console after the A prompt; the state of fn 0x2afc890's machine in a start; the number at 0x98f828c in a start. Nothing built.

## Read on: what is drawn in mode 2, and where an even colour can come from (ExCorvus: "yes, read it. maybe it is switching between modes there")

After the watched start of 14:39: an even dark grey (17 of 255) where the A prompt and the intro should be, then the loading pictures.

- **The module itself does nothing for the picture in mode 2.** In modes 2 to 5, fn 0x11f740 goes to fn 0x1cfb220, which only keeps the time in milliseconds (fn 0x4e4ba80) at 0x7453ecc.
- **The third view-drawer in mode 2** (fn 0x4fd1b20, everything but mode 5) clears with an opaque black (the four numbers at 0x6520df0: 0, 0, 0, 1; fn 0x11f830 -> fn 0x1209b0) and hands its screens on (fn 0x11fb90). Black, not grey.
- **The colour event can cover the screen with one even colour.** Its begin (fn 0x2b1c950) makes a colour from three numbers of its description, held to 0..255, with full opacity (0xff000000), keeps it at 0x7bd568c and hands it to fn 0x3ddc2b0; its end hands the same kept colour to fn 0x1d87eb0 with 2 and asks to leave mode 2. By that shape: begin = cover with the colour, end = take the cover away and leave the loading mode. In the starts of 14:32 and 14:39 the end is played only at 160.5 s and 168.6 s, after the grey and long into the loading pictures.
- **On "switching between modes":** the look reads once a second, so a mode held for less than a second is not seen. The byte that says the end has asked (0x7bd5688) stays 1 until the next begin sets it back, so an end is seen even when it is short; a begin followed by an end inside one second is not.
- **What it says:** the even grey fits the colour event's cover, held until its end. It is a shape, not a measurement: the colour kept at 0x7bd568c has not been read in a start.
- **Not read:** what fn 0x3ddc2b0 and fn 0x1d87eb0 do with the colour; the colour's value in a start. Nothing built.
