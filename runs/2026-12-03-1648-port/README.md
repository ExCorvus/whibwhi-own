# Port start 16:48:04, 2026-12-03 (started by the agent, with the shader check)

d3d12core of vkd3d-xbox e17f2996 (the same build as 16:43); vkd3d's pipeline cache set aside first, so every shader
was made and written again; the switch file `shader-check` on for this start only.

**How it ended, written first:** a fault at 210.472 s (16:51:39) inside Windows' `ntdll.dll` 10.0.26100.9974,
exception 0xc0000005, offset 0x16aad7 (Windows' application log). The weave's log ends with its first fault line;
no crash note of the program was written. The PC went on working.

- The SPIR-V handed to the driver, checked outside the program with spirv-val: 1,989 of 1,989 valid.
- Device slot 67 at 12.0 s: its first 32 shaders written by the door and on the card; its first shader not written at
  12.1 s (a vector compare, opcode 143). At the last count 2,048 asked, 273 on the card, 1,775 by the second road.
- The door: 65,536 seen, 65,470 written, 66 stopped.
- The screen: black at about 25 s and 55 s, an even dark grey at about 1:55, a loading picture at about 3 min.

Files: weave-log.txt (the PC account's name replaced by <user>; vkd3d's 104,565 lines "Dumping blob to ..." of the
shader check left out, they name only the file each shader was written to on the PC).
