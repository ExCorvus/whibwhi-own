# Where the long start goes (2026-11-29 ~15:00, read from run-20261129-143652, no new run)

ExCorvus: "the watchdog itself doesn't kill the program, it is just watchig. it sends a signal through the framepace,
or vice verse which tells the game to stop. i am still wondering if you are stacking fixes or applying them in the
correct order. the loading times are odd, or is it vkd3d?"

MEASURED (line order of the run log, times from the timed lines around):
- Loading scope of the watchdog: open 3.2 s -> closed 61.1 s.
- Between 6.5 s (line 556) and 61.1 s (line 570) the log holds ONLY the storage library: shaders.rpf read 1,024 /
  2,048 / 4,096 times, 134 MB by request 4,096; status entry written after 4,199 requests; queue method +0x30
  (not recognised; public order: Submit); IsComplete -> yes; then at once the scope closes.
- In that stretch: no pipeline request (pipeline flow: 4.5 s then 62.5 s), no input reading, no plain Windows read,
  nothing of vkd3d. So the long start is NOT vkd3d: it is about 4,200 pieces of the shader archive going through
  the storage library, about 75 a second.
- weave/xcrdapi.cpp: every request is carried out INSIDE EnqueueRequest, on the asking thread, one after another:
  read, and for a zlib piece the weave's own inflate (weave/inflate.cpp). Submit 'has nothing to do'.
- On the Windows console the program enqueues all and submits once; the system carries them out (public
  DirectStorage: queued, batched, decompression off the asking thread). So the weave gives the right bytes in a
  different manner: serial, on the program's thread.
NOT MEASURED: how the 55 s split between reading and unpacking; whether the pieces are zlib; bytes out.
HONEST: this stretch has been ~52-58 s since 2026-11-27 at least; shader store, vkd3d cache and the measurement
cache were added around it to make starts shorter; where the start's time goes was never measured until now.
NEXT (to ask): counters in xcrdapi (measuring runs): time reading, time unpacking, bytes in / out, pieces by kind.

## 2026-11-29 ~15:20
- ExCorvus: "i think the way this project works makes your loop through reasoning because it walks along the threads";
  "yes, do that please. i have given you more reasoning, i hope it helps you keep more of the picture in focus.  the
  storage answer is probaly the game again" (the last sentence: reading NOT confirmed - asked).
- THE WHOLE RUN ON ONE PAGE: Temp\opencode\run_page.ps1 [-Run <folder|last>] -> <run folder>\page.txt (key moments,
  stretches by speaker, pictures each second, silences). RULE (hers): after EVERY run make and read this page first,
  only then go back to the thread.
- BUILT, uncommitted (weave/xcrdapi.cpp, measuring runs): namespace spent: per process time inside EnqueueRequest
  (reading / decoding), time between one request's end and the same thread's next request (the image's own), bytes
  read / written, threads; said at each status entry and at powers of two >= 256 ('measure, where the requests'
  time goes ...'). Build 27/27.
- ExCorvus (~15:25): "it's like encountering a wall from 2 sides- we should get a subagent to check the other side of
  the picture while you check this one. if we stich these results together, we should get past it. the gamelogic
  mustn't be exlucded, you need to tell them"
- SUBAGENT started (general, read only, session ses_dd86da147ffeP37iERHKdEiNV1): the program's side - A: who makes
  the ~4,200 storage requests, what it does between them, how it waits, what +0x30 is to it, the watch scope around
  loading; B: from loading toward the UI movie (who declares the movie's entry loaded, what must have happened before
  its root has a script object). Result: Temp\opencode\other_side\OTHER-SIDE.md. Never send it a follow-up while it runs.
- MY SIDE: the counter (xcrdapi.cpp 'spent') in a run = how the storage stretch splits (reading / decoding / the
  image's own time between requests). Needs her word for the run (game test, two starts).
- Looked up: docs/console-libs/xcrdapi-dstorage.md sections 4-7 (enqueue fn 0x28c9960, context fn 0x28c9460, 16
  queue contexts of capacity 4096 made by fn 0x28cb7d0 + one per streaming worker (fn 0x2a8b060); 'no explicit
  Submit in the module'; polling site not located). It says options 0 / 0x400000, the weave's code says 0 / 1 (zlib):
  contradiction, given to the subagent.

## THE COUNTER'S ANSWER (game test 14:55 / 14:56, measuring run run-20261129-145644) - COMMITTED 1207-1216 (head 4ad87a0)
- By the status entry after 4,199 requests: inside the library 55.30 s, reading 0.08 s, DECODING 55.15 s; the image's own time
  between requests 0.01 s; ONE thread; each piece 64 KiB unpacked.
- First 523 pieces: 3.1 MB read -> 34 MiB, decoding 0.07 s. Next 3,676: 128 MiB read -> 230 MiB, decoding 55 s (~4 MiB/s out).
- Whole run: 9,731 requests (3,254 plain, 6,477 to decode), 14 threads, library 57.5 s, reading 0.8 s, decoding 56.0 s.
- => the long start is the weave's own decoder weave/inflate.cpp. Not the program, not the disk, not vkd3d.
- Run pages: plain run fault at 70.0 s (loading scope 3.6-65.0 s); measuring run fault 91.1 s, breakpoint 0x14a6390 at ~94 s.
- ExCorvus: "the next ccommit needs to include a note about the radeon logo now showing up regularly" -> in FINDINGS + commit message.

## DECODED TWICE (run 15:05, run-20261129-150505, single measuring run, 80 s, ended by its time limit; page.txt made first)
- Built (weave/xcrdapi.cpp, namespace spent, decode_twice; UNCOMMITTED; build 27/27): every 64th decoded piece is decoded
  a second time from the same packed bytes into ordinary memory of the library; both times said; results compared.
- Result, 64 pieces by request 4,096, every pair 'the same bytes':
  - requests up to 523 (first batch): destination protection 0x4 as Windows says it: 0.10 ms against 0.10 ms - no difference.
  - requests after that (the 3,676 slow ones): destination protection 0x404: ~15-25 ms into the image's memory against
    ~0.45-0.5 ms into ordinary memory (about 30 to 50 times). Sum over the 64: 859 ms against 26.5 ms.
- 0x404 = Windows' PAGE_READWRITE | PAGE_WRITECOMBINE (public Windows names). The image asks its memory with that
  protection; weave/xmem.cpp passes it on to Windows as asked. The weave's decoder (weave/inflate.cpp) copies matches
  by reading back from what it has already written = reading from write-combined memory, which is slow by design
  (public knowledge about write-combined memory: made for writing in order, not for reading).
- So guess 2 is measured: the place, not the pieces. The decoder itself is fast on these pieces (0.5 ms per 64 KiB).
- Page of the run: loading scope 3.2 - 60.9 s as before (the second decode adds little); first pictures 67 s.
- PROPOSED (not built; her word needed): in carry_out decode into ordinary memory of the storage library, then hand the
  finished bytes to the image's destination in ONE copy written in order. Same bytes, same place, same moment
  (still inside the request). inflate.cpp untouched (shader store keeps its name). Expected: the 55 s become ~2-3 s.
