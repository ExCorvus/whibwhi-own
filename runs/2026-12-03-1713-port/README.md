# Port start 17:13:25, 2026-12-03 (started and watched by the agent)

d3d12core of vkd3d-xbox 8bb0adbb: the door reads the 16-bit class test (v_cmp_class_f16, v_cmpx_class_f16).

**How it ended, written first:** a fault at 197.876 s (17:16:46) inside Windows' `ntdll.dll` 10.0.26100.9974,
exception 0xc0000005, offset 0x16aad7 (Windows' application log), the same module and offset as the end of 16:48.
The PC went on working.

- Device slot 67 at 12.0 s: 32 asked, 32 on the card; no stop at 12.1 s any more (opcode 143 is read).
- Its first "not yet" at 36.5 s (the PC device answered 0x80004005); the log has no door line naming where.
- At 2,048 asked: 298 on the card, 1,750 by the second road (16:48: 273 and 1,775).
- The door at 65,536 seen: 65,482 written, 54 stopped, all one drawing shader (078c2d5f4b0270d4).
- The screen: black, a loading artwork at about 3 min, black again.

Files: weave-log.txt (the PC account's name replaced by <user>).
