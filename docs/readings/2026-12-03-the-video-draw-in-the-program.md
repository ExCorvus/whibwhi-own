# Looking in the program for the draw of the video's layers (2026-12-03)

ExCorvus, 2026-12-03, after the starts of 03:27 and 03:31 (black, with the look on and off): "Yes, read it" - which
shader the program uses to mix the video's layers, and whether it is among those the weave wrote for the PC.

Read only: the record, the executable of the user's own copy with `measure/pe_image.py`, and the log of the start of
03:27 (`runs/2026-12-03-0327-port`). Nothing was built and nothing was started. This is a reading: it says what is
there, not what to do.

**The answer was not found.** What was read on the way is below, with what stays open.

## The video's object, as far as read

- +0x50: the video library's handle. +0x58: the library's record of the frame buffers; in it +0x6c is the set of
  layers in use now, and from +0x70 each set has five places of 0x10 bytes (address, wanted, row length): brightness,
  two colour layers and two more that this video does not use.
- +0x160: the list of the layers' texture objects, five to a set. +0x1a8: for each set, the number of the frame in
  which it was last written. +0x1c4: the state (9 is playing).

## What the program does with the layers in each frame

- fn 0x442f760 opens every wanted layer through the program's texture-open function (fn 0x5121690, mode 2) and
  closes it at once (fn 0x4e8abe0); it keeps the address it was given and hands all of them to the video library.
- fn 0x2ef0e0 lets the library decode, writes the frame's number for the set at +0x1a8, and calls fn 0x532f140.
- fn 0x532f140 goes over the bytes of each layer of the set in use and writes them out of the processor's cache
  (`clwb`, line by line; the size comes from the texture's width and height). On the console that makes the bytes
  the processor wrote lie in memory for the graphics side. It asks nothing of the graphics library.
- So after decoding the program does nothing further to hand a frame over. The layers are textures the graphics side
  reads where they lie.

## The draw: not found

- Searched: functions that read the list of layers (+0x160) together with the set in use (+0x6c) or the frames'
  numbers (+0x1a8). Found: fn 0x532f140 only, and large functions that have nothing to do with the video.
- fn 0x1850b00, which lies beside the door for asking a video and uses the video manager's tables, was read at its
  start: it looks names up in those tables. It is not the draw.
- The program file holds no name of a shader for the video. Its texts about the video are the library's calls,
  "bink_%u", "bink_script_utils" and "movies/". The program names its shaders by number and takes them from its
  shader archive, which is not opened (safety rule 3).

## What the log of 03:27 holds about that second

- In the second the nine layers are made (between the looks of 66.7 s and 68.7 s) three kinds of line appear for the
  first time in the start: a sampler table set through the program's own layout, an index buffer set, and two
  numbers set for a drawing shader. Their counts double to 64 within about three seconds. So draws of the program's
  own that read textures through samplers begin with the intro.
- One drawing pipeline is answered "no" in that second (device slot 86, request 57760, 688 bytes: its vertex shader
  reads an input nothing provides). Up to then 49,568 were made and 8,192 were not.
- The two large screen surfaces are made with flags 0xc00005: they can be drawn into, and they can also be written
  by a calculating shader. The log of this start has no line about the program's calculating shaders in those
  seconds.

## What it says

- Which shader puts the layers into the large plane is not known, and not whether it is a drawing shader or a
  calculating one.
- Two things would each explain a dark plane with bright layers, and neither is shown: a drawing pipeline answered
  "no" when it was asked (one of the 8,192) and not asked again; or a calculating shader that writes into the plane
  and is not run.
- The record of 2026-12-01 ("looking for the video's shader") came to the same two and could not tell them apart;
  then the intro was not playing. Now it plays, and the question is still open.

## Not read

- The callers of fn 0x2ef0e0 (fn 0x2349d80 and fn 0x51b45b0) beyond their calls.
- Who reads the texture objects of the layers on the drawing side. The program may reach them through another object
  than the video's own.
