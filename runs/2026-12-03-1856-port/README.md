# Port start 18:56:04, 2026-12-03 (through the package with the PC device family; started by the agent, watched)

As 18:44, with one change: the package's copy of `MicrosoftGame.Config` names the executable for the device family
`PC` (installation: `Scarlett`). The weave and the graphics library as in 18:44.

**How it ended, written first:** a fault at 163.114 s inside the program's own code (image+0x4e51965), exception
0xc0000005, a read at 0xffffffffffffffff. Not inside the graphics driver this time. Not read further (rules A and B).

- **Windows knows this process as a package: yes;** the start word 0xa went to Windows' runtime as given, answered
  0x00000000.
- **Windows' runtime refused the same parts as in 18:44, with 0x8924010d:** the network part, the package interface,
  permanent local storage, display mode, speech, the pair {b884675d-...}. The title's number was answered by Windows.
  The device family made no difference to these answers.
- **Device slot 67:** at 2,048 asked, 320 on the card and 1,728 by the second road. The door at 2,048 seen: 707
  written, 1,341 stopped (as 18:44).
- **The screen** (the agent's screenshots): black at about 1:00; at about 2:05 and 2:10 a loading artwork at full
  brightness and in its own colours (in 18:44 and 17:54 the screenshots caught it dim and tinted; whether that was
  the moment of a fade is not known); the desktop at about 2:50.

Files: weave-log.txt (the PC account's name replaced by <user>).
