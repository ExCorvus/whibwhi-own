# Who opens the video, read backwards from the video library's border (2026-12-03)

> **Corrected the same night** (`2026-12-03-the-video-manager-whole.md`): point 5 below and the sentence "it is a
> part of a user-interface movie" are wrong. The records are the video manager's own, one per video asked for. The
> claim was taken from the nearness of addresses, not from an instruction. The rest stands.

ExCorvus, 2026-12-03: "weave isn't all thin.. it is also meant to imitate the shellcode the executable includes, and
it might be that that is what renders the video... that is why it's always empty and expects data it doesn't get...
we are supposed to deliver it"; "it isn't the system side. there is literal shell inside the executable. remember,
it is just a windows device"; "read it but careful".

Read only, in the executable of the user's own copy, with `measure/pe_image.py` (callers, references, single
instructions). Addresses are offsets in the image. Nothing was built and nothing was started. This is a reading: it
says what the code is, not what to do.

## What the record already had

FINDINGS 2026-11-28 "the video decoder is set up and never asked to open a video": the video library
(Bink2Scarlett.dll, the installation's own) is set up and never asked to open; a video is opened from two places;
"behind that the callers carry no texts; not read further". This reading goes on from there.

## What was read

1. **The set-up (fn 0x15e3c10)** hands the video library the program's four file functions and two memory
   functions, starts up to four of the library's decoder threads, and then starts **one thread of the program's
   own** whose body is fn 0x442fa80 (stack 0x10000).
2. **That thread (fn 0x442fa80) is the only way to the opener.** It waits on a counter (image+0x9dd6e88), takes
   one request out of a ring of 66 requests of 0x3e0 bytes each (at image+0x9dc6e98), and does what the request's
   first byte says, one of six kinds. Kind 4 calls fn 0x442ea70, which calls the video library's
   BinkOpenWithOptions. So a video is opened when, and only when, a request of kind 4 lies in that ring.
3. **Requests are put into the ring by fn 0x20eebc0**, reached from five small functions (0x442edc0, 0x442ee50,
   0x442f170, 0x442f260, 0x442fd10). The one that makes a request of kind 4 is fn 0x442ee50.
4. **fn 0x442ee50 is called from one place: fn 0x3a18620**, a large function (5,541 bytes) that works on one
   record of 0x940 bytes. It is called once per record by fn 0x3a1ac50, which walks an array of such records (at
   image+0x9165b98, their count at image+0x9187418); that is called by fn 0x3a1aeb0, which does nothing unless the
   byte at image+0x91874b2 is 1. Above it: fn 0x2611090 (19,691 bytes, reached from the job entry fn 0x3d95e20) and
   fn 0x2257700.
5. **The records are the program's user-interface movies.** The same functions use image+0xab42e20 to
   image+0xab42e39, which lie directly before the store the record names "ScaleformStore" (image+0xab42f70) and the
   texture module "TxdStore" (image+0xab42e88) (FINDINGS 2026-11-29 "the user-interface movies and what they depend
   on"). So the video is not a thing of its own: **it is a part of a user-interface movie.** The second opener, the
   one through a texture named 'TXT_' (fn 0x199ef20), is reached from the same function.
6. **What fn 0x3a18620 tests before it sends the request to open** (the instructions before image+0x3a18bd0):
   - the record's video object (at record+8) is in state 1 at its +0x1c4, or in state 3 when the record's byte
     +0x5f2 is 1;
   - before that, for the record's own list of things asked of the streaming (at record+0x570, their count at
     record+0x5f4), it asks for each whether it is loaded (fn 0x55347e0); where one is not, it leaves without
     sending anything and comes again at the next walk.

## What it says

- Nothing outside the program is asked for the video. The program's own user-interface code decides it, in its own
  walk over its user-interface movies, on a thread of its own.
- The request to open is sent only after things the movie's record has asked of the streaming are there. Until
  then the walk comes again and again and sends nothing: no call fails, nothing is refused, and the video library
  stays untouched. This is what every start has shown at the video library's border.
- So what the video waits for is delivered through the program's streaming: the user-interface movie and what it
  depends on.

## What it does not say

- Which user-interface movie carries the intro video, and whether its record exists in a port start.
- Who puts the video object into state 1, and whether that happens in a port start.
- Which streamed things the record waits for, and whether they arrive. The record of 2026-11-29 says a movie's one
  declared dependency is a texture set; that the list at record+0x570 is those is not read.
- The second way into the ring (fn 0x442f170, from fn 0x1850b00) was not read.
- Whether the walk runs at all in a port start (the byte at image+0x91874b2).
