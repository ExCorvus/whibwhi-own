# SFAC: the storage factory is the weave's own
Kind: the weave's own answer (docs\SEQUENCE.md 117 marks the strand WHOLE)

1. The log line (MEASURED)
   - port 01:35, line 30: "[xcrdapi] DStorageGetFactory: riid {62959d11-d45f-4884-a0a3-f7862ea243ae} (the console
     factory IID the image asks for) - answering with our own factory (console vtable layout)"

2. How often, in which runs (MEASURED)
   - Once per run: port 30, boot1 172, boot2 178. The code logs only the first call (xcrdapi.cpp 918).

3. What the program asks
   - `DStorageGetFactory(&{62959d11-...}, &out)`: the storage factory of the Windows console, by its own interface
     id (RECORD docs\console-libs\xcrdapi-dstorage.md 21-27; the id read from the program file at 0x62fc7d8, the
     output slot 0x78f5e78).

4. Where it asks from (MEASURED bin\SFAC.txt, RECORD xcrdapi-dstorage.md 21-54)
   - The only call site, 0x1d8e4f0 in fn 0x1d8e4d0 (86 bytes, once per process), behind the one-time guard
     fn 0x1d8e470, which six layers reach: fn 0x968490 (a device resolver; it names "tcpip:", "globalroot",
     "\??\T:", "/??/T:"), fn 0x1d4c7e0, fn 0x2236e00 (the storage set-up), fn 0x2240d40 (it names "default"),
     fn 0x2932600, fn 0x2a8b060.

5. What the program does with the answer (RECORD xcrdapi-dstorage.md 31-41, V there)
   - No failure path: a breakpoint unless the factory pointer is set and the answer is success. Then it calls the
     factory's +0x40 with 32 MiB and requires success again (SSTG). Then OpenFile +0x20, CreateStatusArray +0x28,
     CreateQueue +0x50 from the file device fiDeviceDirectStorage (module 0x28c6050-0x28ca400).

6. The Windows twin
   - DirectStorage for PC: dstorage.dll with `IID_IDStorageFactory` {6924ea0c-...}. It is not part of Windows:
     not in System32, not in the original installation, not in the port (MEASURED today, file checks only).
   - Its method order differs: on the PC the factory ends at +0x38 (SetStagingBufferSize); the program calls
     +0x40 and +0x50 (RECORD xcrdapi-dstorage.md 86-91). Asked for the program's interface id it would answer
     E_NOINTERFACE (RECORD, marked I there).
   - Under the storage layer the PC twin of each read is Windows' own file reading (CreateFileW, ReadFile).

7. What the weave answers, and where (CODE weave\xcrdapi.cpp)
   - 911-932: always the weave's own factory (`make_factory`), success; the PC interface id is kept unused (929).
     The factory, the file, the status array and the queue are the weave's objects in the program's own method
     order; a read is a Windows file read straight into the program's memory (RECORD xcrdapi-dstorage.md 170-187).

8. Why (RECORD xcrdapi-dstorage.md 10-17, 126-128; FINDINGS 281, 304, 321)
   - The interface id and the method order are the Windows console's own; a PC factory handed over would be called
     at places it does not have. The reads land in memory the weave already holds, so no copy is needed.

9. Is there a fix already?
   - This is the step that answers it (stage 1 and 2 of the record's plan). Used in both ways of starting.
   - Stage 0 of the record (forward to dstorage.dll) is no longer in the code; xcrdapi-dstorage.md 162-168 still
     describes it as "this change" (a stale page).

10. The record
   - FINDINGS 173, 207, 281, 304, 321, 1875 (the interface id's digit corrected); docs\SEQUENCE.md 117;
     docs\console-libs\xcrdapi-dstorage.md (whole page).

11. Port only? (MEASURED)
   - No. The same line in all three runs. In the port the archives are opened from beside the program file (line
     32: "G:\appdata0.rpf" -> "C:\whiwhi-alpha\game\appdata0.rpf"); in the boot runs from the game folder named.

12. Data points still missing
   - Which of the six layers reached the guard first in a run is not logged.
   - Where the program reads a request's completion (IsComplete / GetHResult) is not found (RECORD 142-145, U).

13. At the source, or stacked?
   - AT THE SOURCE: answered at the program's one call site, where it first meets storage. The weave's own objects
     are there because Windows has no object of that form (no DirectStorage of the Windows console's shape); the
     work underneath is Windows' own file reading.
   - Not stacked. Related answers of the same objects follow as their own items: SSTG (the staging size), SDONE
     (requests finished inside the call), S30 (queue method +0x30 not recognised).
