# TITLE: the title's own number given by the weave, in front of Windows' object
Kind: the weave's own answer (docs\SEQUENCE.md 65-67 marks it WHOLE; added to the list 2026-11-30, it had no item)

1. The log lines (MEASURED, port 01:35)
   - line 43: "[xgameruntime] the title's own number: read from the installation's identity file
     (MicrosoftGame.Config); the weave gives it, Windows' runtime is not asked for it"
   - line 788: "[xgameruntime] QueryApiImpl: provider {973a344e-24bf-4d0f-8457-56c534892b29} interface
     {2549f142-6419-4a06-97b5-931aab7c2f34} - the title's own interface: Windows' own object, with the weave in front
     of it for the title' ..." (cut in the log reading)
   - lines 789, 941, 1138: "[xgameruntime] the title's own interface, method +0x18: the title's number - given by
     the weave from the installation's identity file"

2. How often, in which runs (MEASURED)
   - Line 43 once per run (port 43, boot1 187, boot2 193): it is written when the number is first read, here for the
     folder of permanent local storage (PLS). The +0x18 question three times in the port (the code logs the first
     four).

3. What the program asks
   - `QueryApiImpl` for the pair, then method +0x18 with one place for a 32-bit number; it lets the object go after
     (CODE comment 1454-1456, read in the program file then: fn 0x55dd264, four callers).

4. Where it asks from (CODE comment 1454-1456)
   - fn 0x55dd264, called by four functions; the program builds the name of its save configuration from the number.
     The log lines carry no return address.

5. What the program does with the answer (RECORD FINDINGS 3904-3910)
   - It names its save folder after the number. Run 14:36 (2026-11-29): with the number given the save folder
     carries it; the user-interface fault was unchanged.

6. The Windows twin
   - Windows' own runtime has the pair and answers +0x18 from the identity file MicrosoftGame.Config beside the
     process's program file: the title's own number when the program is started from its installation, 1 when no
     such file lies beside it (MEASURED 2026-11-29, CODE comment 1456-1460, RECORD FINDINGS 3905-3907).
   - In the port the program file lies in its installation (C:\whiwhi-alpha\game), so Windows itself would give the
     same number there (INFERENCE from the measured rule; Windows was not asked in this run). In the boot runs the
     process's program file is the boot tool in its work folder, where Windows would answer 1 unless the identity
     file is placed beside it (RECORD FINDINGS 3253, run_program.ps1 -Identity).

7. What the weave answers, and where (CODE weave\xgameruntime.cpp 1464-1603)
   - 1469-1481: the installation folder is WHIWHI_GAME_DIR, else the folder of the process's program file.
     1483-1537: the number between <TitleId> and </TitleId>, read once. 1568-1590: +0x18 answered with it; when the
     file cannot be read the question goes to Windows as before. 1592-1602: every other method of the pair is passed
     to Windows' object unchanged; letting go passes to Windows too.

8. Why (RECORD FINDINGS 3904-3908; CODE comment 1456-1463)
   - The save folder's name depended on the way of starting (1 in the boot tool's process). ExCorvus, 2026-11-29: "we
     need to build it for my profile".

9. Is there a fix already?
   - This front is the step; used in both ways of starting.

10. The record
   - FINDINGS 3253, 3904-3910; docs\SEQUENCE.md 65-67; docs\INDEX.md 242-243; docs\console-libs\xgameruntime.md
     26-27.

11. Port only? (MEASURED)
   - No. The same lines in all three runs. What differs between the ways is Windows' own answer, which the front
     hides: in the port Windows would give the number itself (6).

12. Data points still missing
   - Windows' own answer to +0x18 in the port's process was not asked (the front answers first). One run with the
     question passed through would show whether the front is needed in the port at all.

13. At the source, or stacked?
   - STACKED, in a small way: the front was made so that the boot tool's process gives the same number as a start
     from the installation. The source of the difference is the boot tool's own process (its program file is not in
     the installation), not the question. In the port, where Windows has the answer, the weave stands in Windows'
     place for it.
