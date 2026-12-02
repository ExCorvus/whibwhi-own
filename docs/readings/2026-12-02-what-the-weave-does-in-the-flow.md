# What the weave does inside the program's calls: a first list (2026-12-02 evening)

For AGENTS.md rule 13 ("our measurements must not be in the way of the flow"). ExCorvus, asked whether the weave
should be gone through slowly, as a list for her first and not as a run of builds: "yes, please".

Made by reading the weave's own source (`weave/`) and the log of the port start of 19:47. Nothing was built or
changed for this list, and nothing was started. It is a first pass by one reader: the call paths of the graphics
library were gone through by a script that counts what each does besides answering, and the helpers it names were
read; the other libraries were only counted. What was not looked at stands at the end.

"Inside a call" means: on the program's own thread, between the program's call and the weave's answer.

## A. Watching and counting inside the program's calls, with no switch

These run in every port start. None changes an answer.

| # | where (weave/d3d12_xs.cpp unless said) | when | what it does there |
| --- | --- | --- | --- |
| 1 | `constants_measure::note` | every constant-buffer view the program makes | writes a sentence of up to 420 characters about where the constants lie, takes a lock, counts the sentence in a table; a line at every power of two |
| 2 | `writers::note_unanswered` | every view the weave could not answer (device slots 17 and 70) | takes a lock and keeps the place in a table of up to 1,000,000 entries |
| 3 | `frame_jobs::note` | every dispatch with a calculating shader of the program's | takes a lock, counts the job in a table by shader, writes a line at a shader's first job and at powers of two |
| 4 | `unchanged::note_held` | every draw or dispatch the weave holds | counts it; a line at every power of two |
| 5 | `fold::copy` | every copy between pictures (list slot 16) | asks the PC device for the description of both pictures before it finds that its look is switched off |
| 6 | `attached::note` | every picture handed over (present) | takes a lock and asks the PC device whether it is lost |
| 7 | namespace `fsr_shader` (`heard_on_list`, `heard_forward`, `fill_listeners`, `slot11`, `name_it`, the "ok!") | every pipeline set that was handed back unchanged, every held dispatch, every call of the console's upscaler | a lock and a table look-up "is this one of FSR's passes"; since this evening's set-up the console's upscaler is not called at all, so all of it answers "no" and does nothing else |
| 8 | weave/xcrdapi.cpp, the storage tally | every storage request | counts the request in tables by file and kind (text keys) and writes them out in tally lines: 1,086 of the 3,260 lines of the last start |
| 9 | log lines in the call paths | every call that has one | each kind is cut off after its first few lines, so little is written; the test of the counter stays in the call |

## A, worked through the same evening (ExCorvus: "Yes, begin part A")

**Two items of the table above were wrong.** Items 1 and 2 (`constants_measure::note`, `writers::note_unanswered`)
have no switch of their own, but every place that calls them asks `writers::on()` first, which is "a measuring run
with the first way". They do not run in the port. I had read the helpers and not the places that call them.

What was done with the others (weave/d3d12_xs.cpp, weave/xcrdapi.cpp; no answer changed):

| # | what | now |
| --- | --- | --- |
| 3 | the count of the frame's calculating jobs | only in a measuring run |
| 4 | the count of held draws and dispatches | **left as it is**: one number counted up, and its line is how the log says that work was not run (rule 9: "the weave still hands them back, and its log says so") |
| 5 | the fold look's question about both pictures of a copy | asks only when the look is on |
| 6 | the question "is the device lost" at every picture handed over | only in a measuring run (vkd3d's own line says when a device is lost) |
| 7 | the listening at the console's upscaler | the code stays, because it is also what answers that upscaler when it is used; while it has made no pass in a start, the test is one flag, no lock and no look-up |
| 8 | the storage tally | outside a measuring run only the number of requests carried out is counted; no name is put together for each request and waits are not counted by file. Requests **not** carried out are still counted and written by file and reason |
| 9 | the counter tests of cut-off log lines | not touched |

## B. Already beside the flow (for orientation)

Switched off outside a measuring run (`measuring()`, WHIWHI_MEASURE=1, since 2026-11-28): the rhythm of frames
(`rhythm`), where a request's code lies (`code_place`), who asks for a pipeline (`lighting_map`), the order of
pipeline requests, the shapes of finished code, the ray census, and, since this evening, the count of a container's
parts. Switched off by a file that is not there: the lens and its looks (`look`, `fold::draw`, `written_eye`: the log
says "off"), the texture proof, the list of wanted calls (`want`), the trail. Taken out this evening: the map of
FSR's passes, slot 67's reading of every request, the pair check, the count of the heart's pace.

## C. Real work of the weave in the program's line

Not measurement. Each is something the weave does in a place where the Windows console would not spend that time,
or does in the program's own queue. Each needs its proper answer and a plan before anything is built.

| # | what | where it stands in the flow |
| --- | --- | --- |
| 1 | **The follow** (`file_textures`): what the program writes into a placed texture is carried onto the card | a thread of the weave's reads all placed textures again once a second (last start: 18,074 textures, 390 MB, about 0.22 s each time); what changed is copied onto the card on the program's drawing queue, before the program's lists (`before_execute`, called when the program submits) |
| 2 | **Pipelines made inside the request** (device slots 62 and 86) | the door writes the card's shader and the driver builds the pipeline before the call returns; tens of thousands of requests in a loading |
| 3 | **Storage** (weave/xcrdapi.cpp) | zlib and BCPack data is unpacked by the weave before the program gets it |
| 4 | **Work that is held** | draws and dispatches with a shader the door cannot read are not carried out at all (2,048 calculating shaders in the last start); this is not time taken but work missing from the frame |

## D. Not looked at yet

- The functions of weave/d3d12_xs.cpp that are not call paths of the device, the lists, the queue or a resource
  (about 380 of 441), and what the call paths do in their own bodies beyond the helpers named above.
- weave/xgameruntime.cpp (125 lines in the last start, four places that write files), weave/xg_xs.cpp (128 lines in
  the last start; its file of every size answer was last written on 2026-12-02 01:15 and seems to be off, not
  checked in the source), weave/xmem.cpp, weave/loader.cpp.
  (Gone through later the same evening: see "D, gone through" below; the remark about the size file was wrong.)
- The fork: vkd3d's own lines (131 in the last start) and the door's notes about each shader it reads (its
  analysis, its "readings", its tally of reasons), which are written while a pipeline request waits.

## D, gone through the same evening (ExCorvus: "yes"; read only, nothing changed)

Looked at: the files the weave's folders received during the port start of 19:47, the weave's other libraries, the
threads the weave starts itself, and how the fork's door writes its notes. Two things were found that belong at the
top of part A, and both write files during every start.

**Found: measurement that writes files inside the program's calls**

| # | where | when | what it does there |
| --- | --- | --- | --- |
| 10 | weave/d3d12_xs.cpp, `size_readings::note` | every answer about a texture's size (device slot 25 and its kin) | takes a lock, writes one line with the whole description to `%LOCALAPPDATA%\whiwhi\sizes\sizes-<process>.txt` and has it written out at once. Last start: 48,789 lines, 6 MB. Built on 2026-12-01 for the question of the texture pool's room, which was answered that day |
| 11 | the fork, dxil-spirv `bc/module_xbox_ir.cpp`, `note_analysis` and `note_reading` (inside d3d12core.dll) | every shader the door reads, inside the pipeline request | puts a text together about what the shader's code does, takes one lock shared by all threads that have a shader read, opens `%LOCALAPPDATA%\whiwhi\door\analysis-<process>.txt`, appends, closes it again. Last start: 15,166 lines, 2.4 MB, and 0.7 MB of "readings" beside it |

**Item 10, done the same evening** (ExCorvus: "Yes, size file first"): the file is written only in a measuring run. With it
went a second thing found beside it: for every size answer the weave asked the texture library a second time, for the
same texture in plain rows, only to write it into the file and to look for "an answer out of the ordinary". That
second question is asked only in a measuring run too. The answer the program gets does not use either.

Item 11 lies in the fork, not in the weave: changing it means building the fork's graphics library again, and the
fork's head holds two newer changes (the drawing stages) that are not in the port. That is a decision of its own.

**Item 11, done the same evening** (ExCorvus: "Yes, build it"): in the fork, on a branch of its own made from the
port's state (vkd3d `port-notes` c0a16428 = 62f6a5b3 and one change; dxil-spirv `port-notes` fc53aea9 = c6ed5079 and
one change), the door makes its notes about a shader only in a measuring run. The drawing stages of the fork's head
are not in it. The door's own test passes on it. d3d12core.dll of that state is in the port.

**Looked at and found in order**

- weave/xg_xs.cpp: its lines are cut off by counters (128 lines in the last start); it writes no file. My note in
  the first list that "its file of every size answer seems to be off" was wrong twice: the file is the graphics
  library's (item 10), and it is written in every start.
- weave/xgameruntime.cpp: 125 lines in the last start, each kind cut off; the files it writes are the program's own
  save data, not notes.
- weave/xmem.cpp, weave/loader.cpp: a handful of lines at the start.
- The threads the weave starts itself: the frame clock, the sound chip's thread, the video decoder's and the
  controller's pollers do the answering of their parts; the follow is part C; the threads of the rhythm count, the
  heap listening, the lens, the written eye, the texture proof and the Windows check start only in a measuring run
  or with their own switch file, and the last start's log has no line of them.

**Still not looked at**

- What the call paths of weave/d3d12_xs.cpp do in their own bodies beyond the helpers named in this list, and the
  functions that are not call paths (about 380).
- vkd3d's own lines in the fork (131 in the last start) and anything else the fork notes while it works.

## What this list is not

It does not say which of these costs how much, and it does not need to (ExCorvus: "it doesn't matter which of them
costs the most, they all need to be translated"). It is the order of work: part A can be taken out or put behind
the switch piece by piece; part C is one plan each.
