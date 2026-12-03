# Port start 17:22:36, 2026-12-03 (started and watched by the agent)

d3d12core of vkd3d-xbox d99f7b51: the door writes its stop line once for each shader (the first 64).

**How it ended, written first:** "[fault] at 186.306 s" in the weave's log (about 17:25:42); the window closed.
Windows' application log has no entry for it. The PC went on working.

- Device slot 67 at 13.2 s: 32 asked, 32 on the card.
- Its first "not yet" at 37.6 s, three, each right after a door line: a register at the start its setup words do not
  give (8d25e84afce69df0, s12) and a packed 16-bit vector operation, VOP3P opcode 33 (v_fma_mixlo_f16), twice.
- At 2,048 asked: 298 on the card, 1,750 by the second road.
- The screen: black, then a loading artwork from before 1:50 to about 3:00, then the desktop.

Files: weave-log.txt (the PC account's name replaced by <user>).
