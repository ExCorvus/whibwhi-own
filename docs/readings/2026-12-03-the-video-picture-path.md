# The way of the video's picture, from the video library to the card (2026-12-03)

ExCorvus, 2026-12-03, after the start of 02:22 ("Black, with sound"): "Yes, read it" - how the video's layers get
from the video library to the graphics card.

Read only: the record (FINDINGS), the executable of the user's own copy with `measure/pe_image.py`, and the log of
the start of 02:22 (`runs/2026-12-03-0222-port`). Nothing was built and nothing was started. This is a reading: it
says what is there, not what to do.

## What the record already holds

- FINDINGS 2026-11-28, "the video's layers in the program's memory": the program places the video's layers as
  textures at addresses of its own and writes the decoded frames into them itself, through its own texture-open
  function (fn 0x5121690), which asks Map and writes at the address it is given.
- FINDINGS 2026-12-01, "the video draws into the shown layer": the video is 3840 x 2160. Its layers are nine
  one-channel textures (format 61) in rows: three sets of one 3840 x 2160 (brightness) and two 1920 x 1080 (the two
  colour layers). The weave makes each on the pool's own pages that the page record names, as one memory with the
  card's texture, and answers the program's Map with those pages. A view the program asks at such an address names
  that very texture (`named_placed`). Built then; never seen working, because the video did not play.

## What the program does for each frame (read in the executable)

- A video object in state 9 (playing) is worked on by fn 0x2ef0e0. It leaves at once in any other state. It is
  called from fn 0x2349d80 (which lies in a table of function addresses) and from fn 0x51b45b0.
- For the frame's set of layers it calls fn 0x442f760, which calls the program's texture-open function
  (fn 0x5121690) five times, takes the addresses it is given, and hands them to the video library
  (BinkRegisterFrameBuffers).
- Then it asks the video library to decode the frame on the library's own threads (BinkDoFrameAsyncMulti,
  BinkDoFrameAsyncWait) and to go to the next frame (BinkNextFrame). When it does so is the library's word: it asks
  BinkWait and BinkShouldSkip first.
- So the decoded picture is written by the video library's threads, on the processor, straight into the memory the
  program got from Map. No shader and no copy of the program's stands between.
- Not read: the draw that takes the three layers of a set and puts their picture on the screen.

## What the start of 02:22 shows about it

- At 71.5 s, the second the video's object leaves "prepared", the nine layers are placed (log lines 1528 to 1536):
  three of 3840 x 2160 and six of 1920 x 1080, format 61, each "on the pool's own pages ... made there in rows -
  one memory, nothing copied".
- Right after, the program asks Map for them, returning into its texture-open function (image+0x5121894), and each
  is answered with its pool pages (lines 1599 to 1606; eight are written, the line is limited in number).
- So the program's side of each frame is there: the layers exist, Map is answered, and the object is held as
  playing for sixteen seconds with its sound.
- **Not in the log:** whether any byte arrives in those pool pages while the video plays. Nothing counts them.
- **Not in the log:** a view of one of the nine layers handed to a draw. The 32 lines "a view names the texture the
  program placed" were not used up until about 80 s, eight seconds into the video, and none of them names a layer.
  The lines are limited and there is more than one road for a view, so this is not proof that no view was asked.

## What it says

Between the video library and the screen there are four places, in this order:

1. the video library's threads write the frame into the pool pages the program got from Map;
2. the card's texture, made on those same pages, shows what was written;
3. the program's draw is handed the three layers of a set as views;
4. that draw lands in the picture that is presented.

The start of 02:22 shows everything before place 1 as there, and nothing about places 1 to 4. Which of them is the
first that does not hold cannot be said from this reading.
