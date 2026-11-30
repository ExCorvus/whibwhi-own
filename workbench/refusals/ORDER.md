> **2026-11-30, ExCorvus: "your reasoning is littered with traps and errors".** Report writing stopped after FENCE. Every report uses the template's split 'what the program asks / what the weave answers' (one program: the wrong framing), and the older reports were written with the same habits: re-read all before use.

# Every no, own answer and copy, in start-up order (the working list)

ExCorvus, 2026-11-30: "yes. exactly." to: fix at the place where the program first meets the weave and change the
default there, not add exceptions further down; and across all of them, in the order the program starts up, from its
memory outward, one after the other - not in the order the errors show up. Each report gets field 13: at the source,
or stacked on top of something. Nothing is built until she says.

Frame: docs\SEQUENCE.md (beats); inside a beat the order of the port's log of 01:35 (line numbers). Items marked (S)
come from SEQUENCE.md's own marks (OWN / NO / NEVER) and have no line of their own in INVENTORY.md.

## Before the first instruction, and beat 1 (the first tenth of a second)
1. RFLAG (S) the start's packaged word kept by the weave - Windows woken as an ordinary PC program (L19)
2. R4 the network part: the weave's own object in front of Windows' own (L23-25)
3. XUSER (S) the user object is the weave's own (L27-28, beat 5 in SEQUENCE)
4. SFAC the storage factory is the weave's own (L30)
5. SSTG SetStagingBufferSize answered success, no staging buffer (L31)
6. PLS (S) permanent local storage answered by the weave (L42-45)
6b. TITLE (S) the title's own number given by the weave in front of Windows' object (L43, L788-789; added while
    writing: SEQUENCE marks it WHOLE, but it is the weave's answer where Windows has one in the port)
7. VCVM ConfigureVirtualMemoryX answered success (L17)
8. WIN the window made without a frame over the whole screen (L48)
9. K1 shared fences -> a regular fence; fence flags ignored (L85-86)
10. V48 queue descriptions: numbers not applied (L88)
11. V73 command list descriptions: numbers not applied (L103)
12. command list methods not provided - split while writing, by where each first appears:
    12a. C132 C131 on the five frame lists right after they are made (L104-105, beat 1; a consequence of V73)
    12b. C71 C72 C74 C146 around the first submission (L500-506, beat 3)
    12c. C126 C75 C47 C142 C70 C44 C48 in the draw path fn 0x32520 / root-parameter path fn 0x32130 (L599-609, beat 3)
    (Links found: V48 and K1 are the same five queues; V73 is the source of C131/C132.)
13. MODES (S) the list of screen modes asked in format 28 instead of 0 (L119)
14. FRAME the frame clock is the weave's own; the program's depth stored, not used (L121-122)
15. V133f resource flag bits not applied (L125)
16. K2 descriptor handle size of an unknown heap type 0x4 (L127)
17. V14 a descriptor heap's memory held in no region (L131)
18. HEAP2 (S) heaps the shaders do not see are held twice, copied back (OWN)
19. FENCE (S) a fence's completed value kept current by the weave (L585)
20. K3 root signature flags ignored (L153; the builder library's pipelines)
21. V41 a command signature of a type the PC has not - kept as a description (L285)
22. K4 the page pool larger than the PC's largest buffer (L290)
23. TSWZ XGSuggestSwizzleMode answered rows (L302)

## Beat 2 ("I am loading", first time)
24. SDONE (S) storage requests finished inside the call that asks (OWN)
25. S30 storage queue method +0x30 not recognised (L312)
26. V25 a texture's size given in the weave's untiled layout (L144)
27. V127 a drawing surface made on the PC, its bytes also asked of XMemAlloc (L145-147)
28. PRES the program's surface copied into a swap chain at every present (L543-545)

## Beat 3 ("I am loading", second time)
29. V57 V67 the first way (finished code) refused unless switched on (L333-375)
30. V62 V62t the program's own compute shaders not made (L376-382)
31. P01-P31 the reasons a graphics pipeline was not made (from L292 on)
32. TSTAND a real PC texture stands for the one the program placed (L470)
33. V70b a buffer view not on whole elements - no view made (L492)
34. A9 the program's function for command memory kept, never called (L497)
35. Q35 submit: frame token and last argument not used (L505)
36. CBV (S) constants: the size rounded up (L299)
37. DRAWHELD (S) draws held while no PC pipeline stands behind them
38. PTOPO a pipeline description of topology type 19 (L614; the rectangle list drawn through a geometry shader?)
39. TLAY a tiling number - the PC texture gets its own layout (L568)
40. SOUND (S) the sound parts' answers at set-up (L656-665)
41. FSTATS (S) frame statistics: one kind never answered (L686)
42. Q31 page mappings recorded, nothing reads them (L783-784)
43. N1 getaddrinfo refused (L787); N2 HCInitialize refused (L792)

## Beat 4 ("I am loading", third time)
44. TX50 the texture object's method +0x50 not provided (L800)
45. TFCOPY archive textures made as PC textures on the PC's card (L479)
46. TF4 views of volume textures not answered (L888)
47. TFARR views of arrays and cubes not answered (L900)

## Beat 5 (from loading to the running front end)
48. XSAVE (S) saves on T:, the box 'Player' is the drive (L942-945)
49. R3 a save piece not there, 0x80830008 (L986); R2 a save container not there, no call back (L988)
50. VNOPSO a dispatch with no pipeline set - NOT DRAWN (L992; port only)
51. TDUAV a depth texture writable by compute made as depth only (L1061); TUAV0 its writable views of no resource (L1069)
52. TFLEV a file texture whose levels are counted differently (L1091)
53. N3 socket refused (L1104)
54. TIMP the driver did not take over the program's memory - a PC texture instead (L1107-1112; port only)
55. TMAP Map refused (L1117; port only) -> FAULT the access fault image+0x13360a3 (L1118; port only)
56. FAULTB (S) the boot runs' end: the user-interface fault image+0x161b994
57. R1 a runtime interface answered E_NOINTERFACE (L1143; crash reporting); N4 WinHttpOpen refused (L1144)

## Across the whole sequence
58. NEVER (S) three call-backs that never come: held / woken, made small / made full, a user changed
59. PFIELDS (S) the present's fields not used, no colour space on the swap chain
