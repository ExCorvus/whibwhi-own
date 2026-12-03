# Port start 18:44:33, 2026-12-03 (started through the program's package by the agent, and watched)

The port registered with Windows as the program's package (`scripts/register_package.ps1`) and started through its
app entry (`scripts/start_package.ps1`); the weave's `xgameruntime.dll` of whiwhi f1941b7c, d3d12core.dll of vkd3d-xbox
040ea85e as in 17:54.

**How it ended, written first:** a fault at 176.824 s inside AMD's Vulkan driver (`amdvlk64.dll` in the stack
words), exception 0xc0000005, a read at 0x9. The PC went on working.

- **Windows knows this process as a package: yes.** The program's start word 0xa went to Windows' runtime unchanged
  and was answered 0x00000000.
- **Windows' runtime then refused the parts that hang on a package** with 0x8924010d, as it does when no package is
  known: the network part, the package interface, permanent local storage, display mode, speech, and the pair
  {b884675d-...}. With the word 0x2 (until this start) it gave four of them. The title's number and the system
  interface were answered by Windows (0x00000000).
- **Device slot 67:** its first shaders on the card at 12.3 s; at 2,048 asked, 320 on the card and 1,728 by the
  second road (as in 17:54).
- **The door's counts at the same marks are not the same as in 17:54:** at 2,048 shaders seen, 707 written and
  1,341 stopped (17:54: 2,048 and 0). Not explained.
- **The screen** (the agent's screenshots): black at about 15 s, an even dark grey at about 1:00, a loading artwork
  at about 2:30, dim and tinted purple; the desktop at about 3:15.

Files: weave-log.txt (the PC account's name replaced by <user>).
