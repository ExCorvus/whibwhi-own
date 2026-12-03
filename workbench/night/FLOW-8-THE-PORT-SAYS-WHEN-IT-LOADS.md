# Night step 8 - the port's log says when the program is loading and when its watchdog would stop it (a measurement)

Written 2026-11-30 ~06:35 during the night. For the second reader, then for her.

## A. What is not known (MEASURED that it is not known)
- The port start of 03:59 ran for minutes (13,304 presents) without the user-interface stop the boot runs reach a few seconds
  after their loading ends. Whether the port's loading had ended is not known (docs/SEQUENCE.md, U entry): its log
  (WORK\port_test\port-20261130-035931\run.err) has no line about the loading and no clock lines at all.
- The boot runs know it only because the BOOT TOOL reads the program's watchdog state (weave/tools/boot_image.cpp 554-670:
  pause, kick, open watch scopes, stop, crash callback, the progress stamp; "[boot] watchdog state ..." and "[boot] progress
  stamp ..." lines, from which run_page.ps1 makes "the program says 'I am loading' (a watch scope opens)"). In the port there
  is no boot tool, so nothing reads it. The weave's own reader of the program's player table and per-tick loop
  (input_border.cpp, "[players]") runs only in measuring runs (input_border.cpp 466).

## B. The flow as pushes, and where the weave sits
1. The program's own code writes its watchdog state into its own memory: the open-scope count when it opens or closes a
   watch scope ("I am loading"), the pause and stop bytes, and the progress stamp at each pass of its reporter.
   MEASURED from the executable by measure/watchdog.py: open-scope count 0x71b6334 (written by fn 0xb5b6b0, fn 0xb5b6f0,
   fn 0x22161b0), pause 0x71b6330 and stop 0x71b6340 (fn 0x22161b0), progress stamp 0x71b6338 (the reporter), all
   image-relative.
2. The program's watchdog thread reads them (rule 6: left alone).
3. NEW, read only: the weave's graphics library (d3d12_xs.dll, present in both ways of starting) reads the same words from a
   thread of its own, 20 times a second, and writes one line when one of them changes, with the process clock. Nothing is
   written into the program's memory; nothing is reported to the watchdog.

## C. The change (weave/d3d12_xs.cpp only)
- When program_image::note has noted the image (D3D12XboxCreateDevice, step 1), it starts one thread (once): every 50 ms
  it reads the open-scope count (4 bytes), the pause and stop bytes and the progress stamp (8 bytes) at the image's base +
  those offsets, after checking once that the addresses lie inside the noted image and can be read.
- A line "[program state] N s of the process: open watch scopes S, pause P, stop T (read only)" at the start and at every
  change of S, P or T (at most 200 lines); the progress stamp only as "unchanged for 10 / 20 / 25 / 29 s" marks (once per
  silence, as the boot tool does), and "moved again after X s" when it moves after such a mark.
- In the boot runs the boot tool's own lines stay; the new lines stand beside them (the same words read twice).

## D. What may follow, said before
- Nothing changes for the program. The boot runs get a second, identical record of the loading scopes.
- Her next port start: the log says when each loading scope opened and closed, and whether the program's watchdog went
  quiet. If the port's loading ends and no stop follows, the port has passed the place where the boot runs stop.
- Left out on purpose: the per-tick loop's switch (input_border.cpp 207-212, read in the image on 2026-11-29): no script in
  measure/ repeats it (AGENTS rule 13).

## E. Test
- weave\build.cmd (27 tests), game test with -Show (I start it, one run, on screen). PASS -> commit (d3d12_xs.cpp), push,
  FINDINGS entry, SEQUENCE U entry; port: d3d12_xs.dll, weave_files.txt.
