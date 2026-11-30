# WIN: the program's window made without a frame, over the whole main screen
Kind: the weave's own answer (the request handed to Windows in another shape)

1. The log line (MEASURED)
   - port 01:35, line 48: "[window] the program's window (asked: style 0xcf0000, 3840 x 2160) made as on the
     console: no frame (style 0x80000000), over the main screen \\.\DISPLAY1 at 0,0, 3840 x 2160 -> made"

2. How often, in which runs (MEASURED)
   - Once per run: port 48, boot1 194, boot2 201. Right before the device is made (port 49).

3. What the program asks
   - `CreateWindowExA` with no extended style, style 0xcf0000 (an overlapped window with a frame), its own width
     and height 3840 x 2160, then `ShowWindow` once (CODE comment console.cpp 389-391; RECORD FINDINGS 2401).

4. Where it asks from (CODE comment 389; RECORD FINDINGS 250, 2401)
   - fn 0x2478440, after `RegisterClassExA`. The program's window function hands every message to
     `DefWindowProcA`: it handles no window message, no key and no switch to full screen, and never changes the
     window afterwards.

5. What the program does with the answer
   - It hands the window to the device it makes next (D3D12XboxCreateDevice, port 49) and draws for it through its
     own surfaces (PRES). A failure path was not read (Windows made the window in every run).

6. The Windows twin
   - `CreateWindowExA` of user32.dll, Windows' own. Windows itself would make the framed window the program asks
     for, 3840 x 2160 at a place Windows chooses, larger than the screen once its frame is added (INFERENCE; not
     run). On the Windows console the program's one window is the screen (CODE comment 391-392).

7. What the weave answers, and where (CODE weave\console.cpp 387-429)
   - Only a top-level window with a frame is changed (407-409; any other window is handed on unchanged): style
     WS_POPUP with the program's other bits kept (415), placed over the whole main screen in its pixels (410-417),
     made by Windows' own `CreateWindowExA`; Windows' handle and its last error are handed back (418-428).

8. Why (CODE comment 392-395)
   - "On the console that window is the screen." ExCorvus, 2026-11-28: correct it at its source, not with a way back
     (an earlier window script changed the window afterwards).

9. Is there a fix already?
   - This is it; used in both ways of starting (CODE: the shim is attached in the program's import table in both).
   - WORK\real_boot notes name fullscreen_window.ps1, an older way back; whether to delete it is her decision
     (pending).

10. The record
   - FINDINGS 42 (Current state), 250, 2401; docs\INDEX.md 256; docs\SEQUENCE.md (beat 1, the window: OWN).

11. Port only? (MEASURED)
   - No. The same line in all three runs. On this PC the main screen is the 4K screen at 150 % on the RX 9070 XT.
   - Whether the window comes to the front is a different question: in the port the start is the player's own hand
     (her rule). Only her eyes confirm what is on screen.

12. Data points still missing
   - What the program does if the window cannot be made (its failure path after `CreateWindowExA`) was not read.
   - Whether the program reads the window's size back anywhere (for its surfaces it uses its own 3840 x 2160).

13. At the source, or stacked?
   - AT THE SOURCE: changed at the program's one call, made by Windows. Not stacked.
