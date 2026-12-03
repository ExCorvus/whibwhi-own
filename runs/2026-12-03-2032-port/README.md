# Port start 20:32:22, 2026-12-03 (the program's DirectStorage answered by Microsoft's DirectStorage for Windows; started by the agent, watched)

The port as in 19:13, with the weave's `xcrdapi.dll` handing the program's DirectStorage to Microsoft's DirectStorage
for Windows 1.4.0 (`dstorage.dll` and `dstoragecore.dll` beside the program), asking Microsoft with its own names at
OpenFile, CreateStatusArray and CreateQueue. The two starts before it (20:30, 20:31) ended at the first OpenFile:
Microsoft did not know the name the record had for a file.

**How it ended, written first:** a fault at about 158 s, exception 0xc0000005 (a read at 0xffffffffffffffff), the
stack words naming AMD's Vulkan driver `amdvlk64.dll`. The driver and the machine kept running. Not read further
(rules A and B).

- **DirectStorage:** "the program's DirectStorage goes into Microsoft's DirectStorage for Windows". The program's
  names: file {43704f9f-27c6-4a9f-8815-d16527894df4}, status array {cd66d752-2786-44f7-9070-e2a6fdad3f1b} (both
  misread in the record), queue {3c02cb0c-c050-4195-99a1-a1ce94ba33c5}. Every file the program opened was opened by
  Microsoft (64 written down).
- **The console hardware's part:** BCPack through whiwhi_bcpack.dll; one piece of BCPack mode 6 (BC6H, 669,735 bytes)
  "not yet", and Microsoft reported that request's failure (0x80004001). No zlib piece failed; no write into pages
  failed or waited.
- The screen (the agent's screenshots): black, an even dark grey, the loading artwork at full brightness, the desktop.

Files: weave-log.txt (the PC account's name replaced by <user>).
