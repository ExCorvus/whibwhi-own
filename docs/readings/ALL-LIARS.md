# The liars we met: what each looks like, and what it really is (list and marks 2026-11-30 before 14:30; earlier stamps here were estimates)

> Written in the agent's working folder on 2026-11-30 and committed as it was written (ExCorvus, 2026-11-30: "you
> can commit every file we create, just not the illegal ones"). A reading, not checked by a second reader. The raw
> listings it names stay on the PC: listings of the program's code are not committed (AGENTS.md, safety rule 2).
> Line numbers of FINDINGS.md in it are those of that afternoon; the Current state block at its top has grown since.

ExCorvus: "before we tread ahead, you should make a small list of all the liars we encountered" -> "you need to mark
them as what they really are somehow, but still know what kind of group they look like".
Earlier words of hers: "even the descriptions of the kinds of textures are wrong. like some of the shaders, i think they
are also not what they say they are ... we need to analyze what these liars really are" (11-29); "have to keep in mind
that they might lie" (11-29); "your search results get tainted because hundreds of data from the intro video are
liards" (11-30 ~01:40).

THE MARK (proposed, for every place in our notes where one of them is named): the name it is found under stays, and
next to it, in one fixed form:  (looks like: <the group it seems to belong to>; really: <what it is>)
so a search finds it under either name, and nobody takes the look for the thing.
Marks of evidence: MEASURED (run or file), READ (program file), HER WORDS, NOT LOOKED AT. Sources in brackets.

## Looks like a texture
1. The program's tiny textures (white, black, flat surface... in every shape: flat, volume, cube, stack).
   (looks like: textures of every shape; really: stand-ins a shader gets when nothing is bound, and tables the program
   bakes itself - curves in one-line textures, empty volumes other shaders fill)
   Their shape is true (a one-pixel volume is one pixel); the lie is in reading the shape as the purpose. The kind
   asked most often looked like a big volume texture and is one white pixel. [MEASURED + READ: FINDINGS 4048-4067,
   4104-4116; liars\LIARS.md (a); texture_flow.md 284-314]
2. The big canvas (1280 x 720). (looks like: two textures, one of whole numbers, one of colours; really: one memory,
   written under one description and read under another) Since 11-30 the view names the placed texture; a view in
   another family of a drawing target is still refused. [MEASURED: FINDINGS 4073-4077; 11-30 04:38]
3. The shadow blocks. (looks like: three textures - six faces, one large face, a stack of three - one of them
   "writable by compute"; really: one block per light used three ways; "writable" is a copy job between blocks; the
   depth format is read and written under its other public names) [MEASURED + READ: FINDINGS 4304-4306, 4343-4356]
4. The layout number "0" on the program's own textures. (looks like: a layout the program chose; really: a left-over
   in memory - the program asked the library to choose and, unanswered, wrote nothing) [READ: liars\LIARS.md 31-37]

## Looks like a player
5. The "video player" (Bink). HER WORDS: "there still is a 'video player' in the files... another liar".
   (looks like: a video player; really: a filler of the program's own picture buffers, which the program then uses
   like any texture) It imports no GPU decoding. [FINDINGS 4189-4192; Bink imports read 11-30]

## Looks like memory
6. The second address. (looks like: memory of its own, empty - only set aside, nothing behind it; really: a second
   address of the program's big pool, tied page by page by the program's own page list) Two buffers and nine
   one-channel textures were asked there; our code took the address at its word until 11-30. [MEASURED: FINDINGS
   11-30 'who asks for the two small pieces', 'buffers named in the view ...', 'a texture in rows at an address the
   page record maps onto the pool']

## Looks like the title
7. The program file. HER WORDS (11-29 ~18:55): "it is another liar- the original exe was the correct one. it is just not
   the one who it say it is". (looks like: the title, and for a while to us the key; really: the weaver - an
   elaborate runtime that does memory, pages, time, shaders and textures itself) HER WORDS (11-30, about 14:25): "i was
   wrong, the watchdog isn't the weaver. the executable is. and not the key. your deduction is correct. we did build a
   library, but it was not a wrong one". Corrects FINDINGS 1974 ("The watchdog is the weaver") and 3575 ("the
   executable is the key"), and README.md 112 ("The program file is the key"). [REAL-BOOT.md 4-10 and the entry of her correction]
   HER WORDS (11-30, ~18:55-19:05): "in the very beginning there shoots a thread from the fake exe to the real one, not
   that the real one starts somewhen the criteria are fulfilled"; "the both exes start at the same time even if you only
   click one"; "it isn't a real exe, it is a liar". (looks like: one real program, game_scarlett_master.exe - the only
   .exe of the installation, listed once in the installation's identity file; really: a liar, the fake exe, with the real
   one inside it, both started by the one click) NOT LOOKED AT: which thread shoots over at the first moment.

## Looks like an answer from the PC side
8. vkd3d's "out of memory" (0x8007000e). (looks like: memory is full; really: the driver refused to take the memory
   over - "invalid external handle") [CODE memory.c 1113, 1168; MEASURED 05:55, 06:18, port 10:14]
9. vkd3d's "success" when taking over memory. (looks like: success, one memory; really: vkd3d used memory of its own -
   two memories, the program writes one, the card reads the other) [MEASURED 05:55, 06:18; FINDINGS 11-30 step 6/7]
10. Windows' "in front" / "has the focus", and the window's white or black. (looks like: what is on the screen;
    really: Windows' answer to a question; the white and the black were not the program's picture) Only her eyes
    confirm. [fault_161b994.md 446-453; FINDINGS 1172-1178]

## Looks like Windows (our own)
11. The test tool. (looks like: Windows' loader; really: a tool that does part of it - when the program asked for its
    own file name it got the tool's, and from 11-26 to 11-30 no thread's start or end was handed on) The user-interface
    wall stands only in its way. [MEASURED: FINDINGS 11-30 'the user-interface wall stands only in the test tool's way',
    'the test tool hands each thread's start and end on']
12. Our "is this the program?" check (until 11-30 03:33). (looks like: a check that knows the program; really: a check
    that knew it only inside the test tool - in the port it said "a library", and none of the program's own pipelines
    were made) [FINDINGS 11-30 'the program's own root signatures in the port']

## Looks like a made shader (our own)
13. The trial road's "yes" (first way switched on; never in the port). (looks like: a made shader; really: nothing
    behind it - draws are then held and the program is not told) [CODE d3d12_xs.cpp 3456-3589; CHECK-BOTH-ROADS 2.1-2.2]

## Looks like a fact in our notes (our own names)
14. "packaged app" for the program's runtime word, bit 0x8. (looks like: a "packaged app" word; really: "the runtime
    library lies beside me" - the program sets it when it loaded the runtime file from its own folder; it names no
    "packaged") [refusals\reports\RFLAG.md] Still written in: FINDINGS 45, 4504; SEQUENCE 58, 100, 317;
    console-libs\xgameruntime.md 13, 55, 457; INDEX 220; weave\README.md 80; xgameruntime.h 6; xgameruntime.cpp 1613,
    1984, 2007 (the last one is a log text: it lands in every run's log).
15. fn 0x4e9b660 called the "fatal result" helper, marked measured (console-libs\xg-xs.md 45-46, 131). (looks like: a
    check that stops the game on any failure; really: it stops only for the four device-lost codes, every other failure
    passes through) [READ twice: TMAP report, CHECK-BOTH-ROADS 3.2]
16. "format codes the game's own format table does not know" (console-libs\xg-xs.md 20-22, 237). (looks like: the
    program does not know a format; really: the program asks on purpose - "let the library choose the arrangement")
    [READ: liars\LIARS.md 31-37]
17. "accessibility" (looks like: an accessibility part; really: a speaker) [FINDINGS 4318-4325]; "a ramp" (looks like:
    a ramp; really: a white line) [texture_flow.md 289]; "volume textures are by far the most" (looks like: many volume
    textures; really: one stand-in asked often) [FINDINGS 4058].

## Looks like a shader - NOT LOOKED AT YET, right where the next step goes
18. HER WORDS (11-29): "like some of the shaders, i think they are also not what they say they are"; "some of the
    things that are compute shaders really are just little files with 'go ahead' written onto them". (looks like:
    shaders; really: not known yet)
19. Our own shader refusals. (looks like: faults of the shaders; really: maybe the hole of one part seen alone - by her
    picture (11-29) a shader is two parts, the rule and what completes it as it is loaded) [FINDINGS 4084-4099;
    texture_flow.md 333-339]
