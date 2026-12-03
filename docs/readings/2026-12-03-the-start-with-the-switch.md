# The start with the switch, from its first call on (reading, 2026-12-03)

ExCorvus, after the start of 10:49: "i have still no picutre. do the same research now for it, before we get lost again. don't apply the fix where the issue is they belong to the start. make this viable, synthesie a perfect start. make no mistakes".

Nothing was built for this reading. It ends with what it says.

## What was read

- The logs of the starts of 10:34, 10:40 and 10:49 (`runs/2026-12-03-1034-port`, `-1040-port`, `-1049-port`) and, to compare, of 03:31: their summary lines, the lines that are not a full answer in the order they first appear, and the lines around the first draw. The frame's flood was not read.
- The program file, read-only: the function that fills the pipeline stream (fn 0x86f090), and the ten shader containers that lie in the file, handed to the door outside the game (nothing of them written to disk).
- The door (dxil-spirv-xbox 65d84fb6), the graphics library (vkd3d-xbox 906a51ac), the weave's own translator, READ-FIRST.md and the record.

## Part 1. What is established

**1. No rectangle draw reaches the card.** The loading screen and the video are drawn as rectangles. In the starts of 10:34, 10:40 and 10:49 the log holds no line of a rectangle pipeline. In the start of 03:31, before the switch, the first rectangle pipeline was made and drawn through at the first draw.

**2. The first rectangle pipeline is asked at the first draw, and it is held.** Start of 10:49: the request naming the console's rectangle type (19) is the first of its kind and comes while the program sets up its first draw; in the next frame "a draw with a drawing pipeline of the program's that the door cannot read yet (time 1)" follows on the same set-up. Before the switch the same place shows the pipeline set and the rectangle draw.

**3. Why it is held is not in the log.** The door names the first 24 shaders it stops at one by one (all calculating shaders, a sampler from no sampler table) and after that only sums up at every doubling of its count. Its last sum is at 65,536 shaders, before the first rectangle request. What stopped that pipeline's shader was never written.

**4. Two waves of requests.** Start of 10:49, device slot 86:

| Up to request | On the card | Held |
|---|---|---|
| 47,452 | 47,196 | 256 |
| 50,700 | 50,189 | 512 |
| 54,301 | 50,205 | 4,096 |

Up to about request 47,000 nearly everything is made. From request 50,700 on nearly everything is held: 16 made, 3,584 held.

**5. Of the held ones, 2,930 never reach the door.** The graphics library turns them down itself ("Cannot deduce pipeline type from shader stages"): their stream names subobject type 24 where the vertex shader stands, and the PC reads 24 as an amplification shader, which needs a mesh shader beside it.

**6. Where type 24 comes from (read in the program file).** fn 0x86f090 writes type 1 into the stream's vertex place. It then looks at the vertex shader's own record: when both of the two bits 56 and 57 of the 64-bit value at +0x50 of that record are set, it writes 24 over the 1. The shader stays in the same place of the stream. So 24 is the program's mark on certain vertex shaders, not a further stage beside a vertex shader.

**7. What the door stops at in drawing shaders, as far as its sums reach.** By request 4,114, 18 pipelines were held and the door's sum had grown by 18: 12 at a sampler that comes from no sampler table (MIMG opcode 32, the plain sample of a pixel shader) and 6 at a scalar register read at the start beyond the user registers. At 65,536 shaders: 108 and 54 of those. The load by element number from a constant buffer is gone from the list: 25,795 at 10:34, none at 10:49.

**8. The first wave stands in the program's line.** Between the first and the second present:

| Start | Graphics library's cache | Beats between the first two presents |
|---|---|---|
| 03:31 (before the switch) | - | 21 |
| 10:34 | none (new library) | 1,428 |
| 10:40 | of 10:34 | 45 |
| 10:49 | none (new library) | 2,377 |

Every new graphics library begins with no cache. With the cache of the start before, the wave is short.

**9. The door reads the same shader again for every pipeline that names it.** Its count is of visits: the same fingerprints come again and again (the first two pipelines' shaders are named four times each in the first lines).

**10. The calls that get no full answer, in the order the start makes them** (start of 10:49; each line is the first of its kind):

| Where in the start | The call | The answer it gets now |
|---|---|---|
| the device is made | the lane count asked of the graphics library | "4096, may be inaccurate" |
| the heaps | the step between two places of a heap of type 4 | the graphics library: "unhandled type" |
| the root signatures (17 times) | root signature flags 0x3000000 | ignored by the graphics library |
| before the first shaders | a buffer of 4,170,186,752 bytes | larger than the card's largest buffer |
| the first calculating shaders (slots 62, 67) | a sampler that comes from no sampler table | held, or "not yet" and the second road |
| load time | device slot 57, the pipeline from finished code | "not provided yet, not implemented" |
| the first lists | list slots 71, 72, 146, 74 | "not provided yet, not implemented" |
| the load wave | device slot 86, about 47,000 requests | made, in the program's line (point 8) |
| the set-up of the first draw | list slots 126, 75, 142, 70 | "not provided yet, not implemented" |
| the first draw | the rectangle pipeline, asked at the draw | held; the reason not written (points 2, 3) |
| after it | the pipelines marked 24 | turned down by the graphics library, held (points 5, 6) |
| later | XUser method +0xb8; list slot 62; three kinds of texture view | "not implemented" / not answered |

The calls of the list and of device slot 57 were answered the same way before the switch (03:31), when the loading screen was drawn.

**11. The ten shaders in the program file.** One vertex shader and nine pixel shaders. The door makes seven. Three pixel shaders stop at an export to a colour output that is not float. That reason is not in the port's sums up to 65,536.

## Part 2. What is not established

- What stopped the first rectangle pipeline's shader, and so what the loading screen waits for. Not the constant-buffer load (gone from the list). Whether it is one of the reasons of point 7 or another one is not known.
- What the mark of point 6 means on the Windows console: what bits 56 and 57 say about a vertex shader, and which stage such a container declares. The graphics library turns the stream down before the door sees the container.
- What the 910 pipelines held by the door after request 47,452 stop at.
- Whether the pipelines on the card draw what they should. No rectangle draw was passed on, so the picture cannot say yet.
- Whether any of the unanswered list calls of point 10 belongs to what the loading screen needs. They were unanswered while it was drawn.

## Part 3. The start as it has to run, from what is established

Each line names the place in the start where an answer is missing, not the place where the picture fails.

1. **The drawing pipelines are known at load time, not at the draw.** The program asks for them first on its first road (device slot 57, finished code) and gets "not implemented"; only therefore does every one come to slot 86, and the rectangle pipeline only at the first draw. This is the first call of the chain that has no answer.
2. **The load wave does not stand between the first and the second present.** It does so only where the graphics library has no cache (point 8) and because each shader is read anew for each pipeline (point 9).
3. **The mark 24 gets its answer where the stream is taken over** (device slot 86), once it is known what it says. Until then these pipelines cannot reach the door at all.
4. **The door writes down what stops a drawing shader the first time each different reason comes,** in a measuring run only (READ-FIRST section 2: no notes outside one). Without it the log cannot say what the rectangle pipeline waits for.
5. **The pieces the door still names** (a sampler from no sampler table; a scalar register at the start beyond the user registers; an export that is not float) are the door's own, each tested without the game.

## What can be found out without building anything

One measuring start of the port (`WHIWHI_MEASURE=1`, the weave's own switch; the door then writes each shader's reading into `%LOCALAPPDATA%\whiwhi\door` on the PC) names the reason for every shader the door stops at, the rectangle pipeline's among them. A measuring start is a run of its own (rule 13) and is not the port as she plays it.
