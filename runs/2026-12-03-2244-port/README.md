# Port start 22:44:29, 2026-12-03 (the page pool on the card in pieces of at most 2 GiB; started and watched by the agent)

The port as in 22:30, with the weave's `d3d12_xs.dll` (sha256 9032713e5df9b6c5...): device slot 74 opens the program's
page pool on the PC device as heaps of at most 2 GiB, one after the other.

**How it ended, written first:** at 136.100 s the weave's log has a fault (exception 0xc0000005, a read at
0xffffffffffffffff, at 0x7fff1fbc654c, outside the program's image), and before it six "device lost" lines (vr -4) of
the graphics library. Windows' error reporting listed LiveKernelEvent reports of codes 141, 117 and a1000001 at
22:46:48-49; which of them belong to this start is not separated. The machine kept running. Not read further (rules A
and B).

- **The pool:** "the pool's own memory is open on the PC device as 2 heap(s) of at most 2 GiB"; no line about
  maxBufferSize; no bytes across the border of the two pieces.
- The screen (the agent's screenshots): black at about 25 s and 65 s; at about 90 s the studio's logo, dim; at about
  110 s the loading screen with its picture; black at about 130 s; an even dark grey at about 150 s and 175 s, the
  program not answering Windows; at about 205 s the desktop with a black background.
- ExCorvus, watching: "still runs but there is kinda something missing x)"; then: "well get ther, iot went further
  then ever".

Files: weave-log.txt (the PC account's name replaced by <user>).
