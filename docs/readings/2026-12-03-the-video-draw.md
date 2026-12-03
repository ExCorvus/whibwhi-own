# The draw that would put the video on the screen: what the record and the logs hold (2026-12-03)

ExCorvus, 2026-12-03, after she saw the intro in the lens's window ("In the lens window"): "Yes, read it" - the one
draw that uses the video's layers, its shader and its target.

Read only: the record (FINDINGS), the weave's code, and the logs of the starts of 01:51 and 02:44. The program was
not read again: nothing in the record or the logs gave a place in it to read from. Nothing was built and nothing
was started. This is a reading: it says what is there, not what to do.

## Where the video's picture has to go

- FINDINGS 2026-12-01, "the Series S start plays the intro": at every present the program hands over two planes.
  Plane 0 is the scene (1920 x 1080). Plane 1 is a plane of 3840 x 2160, format 28, that holds the menus, the
  loading art, the HUD and the intro video, laid over the scene with its own transparency. The weave lays the two
  planes into the window's picture (built that day).
- FINDINGS 2026-12-01, "the video draws into the shown layer": the rectangle the program draws in every frame goes
  into the program's two 3840 x 2160 screen surfaces, and those are plane 1.
- So the video's draw has to land in one of those two surfaces. Tonight they are at the program's 0x9c1960000 and
  0x9c3940000 (log of 02:44, lines 764 and 799).

## What the logs say about draws into those surfaces

- Up to 47.5 s there is exactly one draw into a picture of 3840 x 2160 or larger for every present, and it is the
  rectangle, drawn through the weave's rectangle pipeline (the counts of both are the same at every power of two).
- After that there are more: 2,048 such draws by 70.2 s and 4,096 by 90.8 s, while the 2,048th present comes at
  83.4 s. So from some time after 47.5 s several draws for every present go into pictures of that size.
- That is not the video's doing alone: in the start of 01:51 the same counts are reached at the same times (2,048
  at 70.0 s, 4,096 at 90.5 s) and go on rising after the video has ended (8,192 at 106.6 s).
- The look that counts them writes down each different way of drawing once, and wrote two in each start, both the
  full-screen rectangle into one of the two surfaces. It does not tell one pipeline from another, so a second draw
  into the same surface with the same area is not a new way for it. **The logs do not show the video's draw, and
  do not show that there is none.**

## What the record and the logs say about the pipeline such a draw needs

- The program's drawing pipelines are asked at device slot 86. The weave makes each one by writing its vertex and
  pixel shader for the PC itself (the pass); where the pass cannot write a shader, the answer is "no"
  (0x80070057) with the reason by name.
- FINDINGS 2026-12-02, "the drawing shaders to the driver: the plan": the program keeps a pipeline that was answered
  "made" for the whole start and **asks again after a "no"** (read at image+0x2479a87). The same entry holds the
  plan to hand the drawing shaders to the door unchanged, as the calculating shaders are; its first pieces are built
  and are not in the port.
- In the start of 02:44 the count of "no" at device slot 86 doubles again and again: 1,024, 2,048, 4,096, 8,192 by
  about 68 s, against about 49,500 made. A count that doubles like that is the same requests coming again, which is
  what "asks again after a no" looks like from outside.
- The reasons written for a "no" in that start, each once: for a pixel shader "a texel read whose values go to an
  instruction the pass cannot type", "MIMG 32, a sampler the pass cannot tell", "a resource taken from the descriptor
  heap by number"; for a vertex shader five reasons; and "the stream's root signature was not created by the
  program's own code".
- **No line in either log says "asked with no pipeline state set - NOT DRAWN".** The weave writes that line for a
  draw on a list without a pipeline. So the program does not draw with a pipeline it was refused: it leaves the draw
  out and asks for the pipeline again.

## What it says

- If the pipeline of the video's draw is one of those answered "no", the program never asks for that draw at all.
  Nothing fails, nothing is held, and the layers are filled and handed over for a draw that does not come. That fits
  everything seen tonight.
- It is not shown. The logs do not say which pipeline the video's draw uses, nor which of the refused requests
  come again while the video plays.

## Not read

- The video's pixel shader itself, and where in the program its pipeline is asked for.
- Whether the draw is asked and lands in a surface that is then not the one laid into the window (the laying of the
  two planes has never been seen with a picture in plane 1 other than the menus').
