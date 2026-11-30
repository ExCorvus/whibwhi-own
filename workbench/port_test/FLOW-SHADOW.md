# The port's first stop: the shadow texture. FLOW (2026-11-29 ~21:10). Nothing built yet.

ExCorvus started the port (C:\whiwhi-alpha\game\game_scarlett_master.exe, the weave of head 42ab692 beside it) at
21:02. "ok. why did it crash.-> no overeasoning". Read from the program's own dump on T: (exception stream):
breakpoint 0x80000003 at image+0x14a6390; its crash note: Game State 'Game Init', Frame 0. = the stop known since
2026-11-29 03:09 (FINDINGS; docs/SEQUENCE.md beat 5, strand G). She said "yes" to: write the flow for that one
answer, short, then build it.

## What the program does (P) and where the weave stands (W)
P1  Lighting set-up makes its shadow target (chain fn 0xcba630 -> ... -> fn 0x14a62e0 -> the texture maker; a null
    result = its own breakpoint 0x14a6390). It asks device slot 133: place a texture at my address: 2D, 768 x 768,
    six slices, one level, format 53 (16 bits, typeless), clear value in format 55 (16-bit depth), marks 0x80300006 =
    depth target + writable by compute + two marks of the Windows console, FIRST STATE 3 (= 'writable by compute' in
    the newer numbering the slot uses).
W1  TODAY (weave/d3d12_xs.cpp placed_texture): the description goes to the PC device with the two console marks
    taken off. The PC refuses: Direct3D 12 does not allow 'depth target' and 'writable by compute' on one texture.
    The weave hands the refusal back, the program stops itself.
W1  NEW: a texture that carries BOTH marks and is a depth texture (clear value in a depth format) is made on the PC
    as a DEPTH TARGET ONLY. The 'writable by compute' mark is left off, the first state becomes the neutral one. The
    weave remembers on its object: 'the program also marked this writable by compute'. Said in the log once per
    kind. Rule, not an address: it holds for every texture with that pair of marks.
P2  (never seen so far, because the program stopped at P1) views on it, state changes, clears, draws, maybe compute.
W2  State changes (list slot 26): where the program names 'writable by compute' as a state of such a texture, the
    weave names the neutral state on the PC.
W3  If the program asks a WRITABLE VIEW on such a texture: the PC cannot give it on this object. The weave says so by
    name, counts it, and does not pretend: what would be written through it is not written. That moment goes to
    ExCorvus with the facts (what asked, how often, what it writes) before anything further is built.

## Honest points
- The PC gets the same texture minus one ability it cannot give in one piece. What the program does with that
  ability is not known; it shows only after the program gets past P1. (Earlier inference, not measured: a small
  compute fill of a depth target = a clear.)
- The mark pair comes from the program's general target maker (fn 0x14a6140 puts two of its own flag bits on every
  target it makes), so 'writable by compute' may be a general mark and not a use.
- No copying, no second texture, nothing of our own design at this step.

## Second small piece (so that a start of the port leaves a record)
When the program is started by itself there is no text window and the weave's words go nowhere. The weave writes them
into a file of its own (%LOCALAPPDATA%\whiwhi\port-logs\<time>.log) when the process has no place for them. This is
step 8 of the flow agreed for the program file (Temp\opencode\executable_flow.md). How each library writes its log
and whether one place at start-up reaches all of them: to be read before building.

## Test
The game test (two starts, boot tool), commit; the port's libraries made current; then ExCorvus starts the port.
## ExCorvus, after the flow (verbatim) and what each means
- "we have done a lot of things to vkd3d" = the refusal comes from vkd3d, and vkd3d is our fork: first ask whether the
  fork can accept the texture with BOTH marks as the Windows console does (then the weave passes the request on
  unchanged); only if the driver itself refuses does the weave leave a mark off. My 'the PC does not allow it' was
  too quick. Not built: the 'leave the mark off' version, until both answers are in (vkd3d's own rule: the second
  reader; the driver: one direct question, not measured yet).
- "have to keep in mind that they might lie" = nothing here is taken at its word: not the names of the two marks
  (a mark names a shape, not a use - as with the textures' kinds and the shaders), and not a 'yes' or 'no' from
  vkd3d or the driver either. What counts is what the program DOES with the texture once it gets past this point
  (which views, which state changes, which writes), and on screen her eyes.
## RESULT - game test 21:20 / 21:21 (run-20261129-212046 plain, run-20261129-212110 measuring): both PASS
- Run pages read first. Plain run: fault image+0x161b994 at ~13 s, run over before the shadow textures are asked (0 lines).
  Measuring run: fault image+0x161b994 at 38.4 s, THEN the shadow textures (41 s), and the program goes ON:
  breakpoint image+0x14a6390 is GONE, no texture refused, no device lost.
- THE MEANING (her "they might lie" holds): the mark 'writable by compute' is USED. Right after the textures the
  program asks WRITABLE VIEWS of them (device slot 19), at least 256 times in the last seconds, from one place
  (returns to image+0x1647616), in view format 56 (a 16-bit one-channel NUMBER format, not a depth format), as flat
  views (kind 4) and as stacks (kind 5). So on the Windows console the same memory is a depth target AND a 16-bit
  number picture that compute shaders write into. The weave's answer today: the view is made of no resource, the
  writes are not done, said loudly in the log. That is a hole left open on purpose, now KNOWN to be used.
- Second thing seen: the shadow textures live in SLOTS of 8 MiB one after another (addresses 8 MiB apart), and the
  SAME slot is described three ways: six faces of 768 x 768, one of 2048 x 2048, three layers of 1024 x 1024, all
  format 53. One memory, three shapes (the same pattern as 'one address, two descriptions' of the 1280 x 720 canvas).
  The weave makes a PC texture per description; whether the PC textures of one slot must share their content: not known.
- After it a NEW wave of pipeline requests (41.0-41.3 s, about 1,500 asked, 3 made) with new reasons (pixel decode
  'program ends at word N but M words after it', EXP 0, SOPK 21, MIMG 8, 'root signature not created by the program's
  own code') = the next group of shaders (taken to be the lighting's; not read).
- The driver (asked directly earlier): 16-bit number format: writable yes, depth target no; depth formats: depth
  target yes, writable no. So a real answer needs TWO PC textures for one slot and a rule when one is carried into the
  other = a flow for ExCorvus, not built.
- Log lines of xmem / fault report / libraries arrive in run.err as before ([libraries] 67 lines; the fault report whole).

## COMMITTED 21:23 - head dca84b1 (1264 commits, releases build-1255, build-1260); nothing uncommitted
- The port C:\whiwhi-alpha\game made current at 21:24 (d3d12_xs.dll, xmem.dll replaced; all 14 hashes equal to
  E:\whiwhi\weave\build; exe identical to the original; weave_files.txt rewritten). T: cleared of the 21:02 crash
  note and dump. Firewall rules on. The port's log folder %LOCALAPPDATA%\whiwhi\port-logs does not exist yet: the
  weave makes it at the first start by itself.
- NEXT: ExCorvus starts the port by its own program file; afterwards read the newest file in port-logs and the
  program's crash note on T:. What is on screen only she can say.
- OPEN for her (flow first, nothing built): the writable views of the shadow textures (two PC textures per slot?);
  one slot described three ways.
