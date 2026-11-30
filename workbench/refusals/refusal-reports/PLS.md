# PLS: permanent local storage answered by the weave
Kind: the weave's own answer (OWN; docs\SEQUENCE.md 68-72)

1. The log lines (MEASURED, port 01:35)
   - line 42: "[xgameruntime] QueryApiImpl: provider {f4faf4d4-2d04-4fce-b3e0-474a713a3e84} interface
     {41a4e10c-5a7e-41d9-8c37-37bde62a07d6} - permanent local storage: the weave's own object, the PC's answer (a
     folder in the user's local application data)"
   - line 44: "[xgameruntime] permanent local storage: the place is C:\Users\<user>\AppData\Local\whiwhi\permanent\
     7952987a\ (there)"; line 45: "... method +0x20: where it is (room 256) - the place given"

2. How often, in which runs (MEASURED)
   - Once per run, the same three lines: port 42-45, boot1 186-189, boot2 192-195.
   - In the folder the program made three folders of its own: cloudcache, cloudpers, settings (all empty, made
     2026-11-29 19:12; MEASURED today, names only).

3. What the program asks
   - `QueryApiImpl` for the pair, then method +0x20 with room 0x100, a buffer of its own and no length place (CODE
     comment 1606-1610, read in the program file then: fn 0x28cb050).

4. Where it asks from (RECORD in the code comment 1608-1610)
   - fn 0x28cb050 asks; fn 0x22367a0 builds "<answer>settings/" from the text. The log lines carry no return
     address.

5. What the program does with the answer (CODE comment 1609-1610)
   - With the place it builds its settings folder there (seen: the three folders). With no answer it names a
     settings folder inside the installation instead.

6. The Windows twin
   - Windows' own runtime has the part (by its shape the public XPersistentLocalStorageGetPath, CODE comment
     1610-1612). In this process Windows refuses it either way: woken as a packaged app with 0x8924010d, woken as an
     ordinary PC program with 0x80004005 (MEASURED 2026-11-29 / 2026-11-30 with the start test program; RECORD
     FINDINGS 4486-4488). Microsoft's page names the PC's answer "a local storage folder's location on the PC"
     (quoted in the code comment).

7. What the weave answers, and where (CODE weave\xgameruntime.cpp)
   - 2086-2096: the pair answered by the weave's own object. 1638-1667: the place is
     %LOCALAPPDATA%\whiwhi\permanent\<the title's number in hexadecimal>\ (made before it is named, ending with its
     separator); WHIWHI_PERMANENT_ROOT puts it elsewhere. 1669-1699: +0x20 gives the text, +0x28 its length; a room
     too small is answered with Windows' "buffer too small" (0x8007007a). Every other method: "not implemented"
     (1701-1710; none was called in these runs).

8. Why (CODE comment 1606-1619)
   - ExCorvus 2026-11-29: "the game asks for the savefolder but it doesn't say where it is, because the weave is
     telling it where"; and: put it where Windows keeps a program's own data. Windows gives no path to a program
     that is not a package.

9. Is there a fix already?
   - This object is the answer; used in both ways of starting. No other road exists: Windows refuses the part in
     both starts.

10. The record
   - FINDINGS 38-41 (Current state), 1987-1988 (the installation asks for 2048 MB of it), 2026-11-29 evening
     "permanent local storage"; docs\SEQUENCE.md 68-72, 256-259; docs\INDEX.md 244-246;
     docs\console-libs\xgameruntime.md 16, 26.

11. Port only? (MEASURED)
   - No. The same in all three runs, the same folder.

12. Data points still missing
   - The 2048 MB the installation asks for: the weave does not give or check a size; whether the program asks for
     the room left (another method) was not seen.
   - What the program will keep in cloudcache and cloudpers, and when, is not read (by their names a cache of the
     cloud saves: INFERENCE).

13. At the source, or stacked?
   - AT THE SOURCE: answered where the program first asks for the part, by decision, because Windows refuses it to
     a process that is not a package.
   - It rests on the title's number (TITLE) for the folder's name. Not stacked on another fix.
