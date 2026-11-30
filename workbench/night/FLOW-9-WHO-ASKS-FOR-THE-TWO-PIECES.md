# Night step 9 - who asks for the two small pieces (a measuring note, measuring runs only)

Written 2026-11-30 ~07:00 during the night. For the second reader, then for her.

## A. What is known (MEASURED) and what not
- Measuring runs 05:55 and 06:18: two pieces side by side (131,072 bytes and 65,536 bytes) were offered to vkd3d to take over;
  the driver refused (-1000072003), vkd3d used memory of its own (two memories). Windows says: reserved memory with nothing
  behind it, inside a 24 GiB no-access allocation, the same allocation in which the weave finds texture bytes through the
  program's page record (FINDINGS 2026-11-30 "what Windows says about memory the driver refused").
- NOT known: which call of the program asked for them. No weave line names those addresses: weave/d3d12_xs.cpp span_heap
  (9643-9679) prints nothing when it opens a new part of the program's memory on the PC device.

## B. The flow as pushes, and where the weave sits
1. The program names an address of its own memory in a call (a buffer placed at an address, device slot 133; a buffer view,
   device slot 70; an address handed to a command list) - one of the weave's entry points.
2. The weave turns the address into PC memory in span_heap: a part already open, else the page pool, else it asks vkd3d to
   take the 64 KiB-aligned range over (OpenExistingHeapFromAddress1). vkd3d asks the driver; the driver said no; vkd3d gave
   memory of its own and answered success.
3. NEW, measuring runs only: at step 2, when span_heap opens a part for the first time, one line says the address and size,
   what the weave knew about that memory before (address_kind, 9682-9713: the graphics-side view at a page the page record
   names / a reserved range / the program's readable memory ...) and the first return address in the program's image on that
   thread's stack (RtlCaptureStackBackTrace; program_image::holds from step 1). Nothing else changes.

## C. The change (weave/d3d12_xs.cpp only)
- A forward declaration of address_kind before span_heap; in span_heap, right before OpenExistingHeapFromAddress1, if
  measuring(): note_new_span(address, bytes, base, span_bytes).
- note_new_span: the line "[spans] a part of the program's memory opened on the PC device for the first time: N bytes at 0x..
  (as a part from 0x.., M bytes); before: <kind>; asked from image+0x.. (the first return address in the program's image on
  this thread)". Printed for every part that is NOT the program's own readable memory (up to 32), and for the first 8 of
  those that are.

## D. What may follow, said before
- The plain run of the game test does not change at all (measuring off). The measuring run gets a few more lines.
- If the two pieces come again in the measuring run, the line names the program's call. Then a fix at the source can be
  planned (flow + reader + her word if it touches her rules): the weave should not offer reserved memory to be taken over;
  what the program means there are the pool pages its page record names. Not part of this step.

## E. Test
- weave\build.cmd (27 tests), game test with -Show (I start it, on screen). PASS -> commit (d3d12_xs.cpp), push, FINDINGS
  entry; port: d3d12_xs.dll, weave_files.txt (the port runs without measuring, so for it nothing changes).
