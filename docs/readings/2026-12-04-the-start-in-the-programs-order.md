# The start, in the program's order (reading of the start of 01:33, 2026-12-04)

**Corrected later the same night** ([2026-12-04-the-device-creation-block.md](2026-12-04-the-device-creation-block.md)):
the creation block is 80 bytes, not 64 as written below (the number was taken from the record).

ExCorvus: "ok how are we gonna continue"; "Yes, read it": read the start of 01:33 from its first line, in the order the
program asks, every strand, and stop at the first call that does not get its full answer. The sound strand is read in
its place, for her sentence of the step before: "the reason it always crashes there is probably because important
things rely on chad". Rules A, B and C of AGENTS.md.

Read: the weave's log of the start of 01:33 ([runs/2026-12-04-0133-port](../../runs/2026-12-04-0133-port/README.md),
27,061 lines) from its first line forward, each kind of line in its place. The 25,479 lines of one kind of the graphics
library's are counted, not read one by one (rule 10). For what is already known of each call: the reading of the start
of 11:18 ([2026-12-03-the-start-in-the-programs-order.md](2026-12-03-the-start-in-the-programs-order.md)), the list
of the start of 12:05 and the readings of device slot 48 (FINDINGS, 2026-12-03). For the calls the log no longer
names: the weave's code on the PC. The last part of the log, from line 26,881 on (about 180 lines), is where the
start ends and is not read (rule B). Nothing was built.

The log gives a time on a few lines only: 4.7 s (line 317), 5.3 s (547), 6.4 s (552), 8.0 s (650), 13.1 s (951),
22.3 s (973), 40.7 s (1685), 86.7 s (4254). The places below are lines, with the times around them.

## Answered, or settled, before the graphics device (lines 1 to 53)

- The weave attaches itself (18 entries of the program's import table); the package drive is the installation's
  folder, read-only.
- D3D12ConfigureVirtualMemoryX (line 15): "success", nothing done. Settled (READ-FIRST: the driver knows the memory).
- Windows' runtime answers every part the program asks at its start (lines 16 to 51). The user is the weave's own
  (safety rule 3), and questions about a server stay with the weave. "HDR not switched on" is Windows' own answer.
- GameInput is Windows'. The program's DirectStorage is Microsoft's; the twelve archives, `audio.rpf` among them, are
  opened by Microsoft (lines 29 to 46).
- The window (line 52).

## The calls not answered in full, in the order the program makes them

| Line | When | The call | What it gets |
|---|---|---|---|
| 54 | before 4.7 s | **D3D12XboxCreateDevice, with the program's 64-byte creation block** (0x20004 at +0, 0x100000 at +8, two settings bytes at +0x20 and +0x24, 1 at +0x28, 0x20 at +0x3c; FINDINGS 2026-11-27) | a PC device. Nothing of the block is applied; the log names its first four words |
| 91 to 100 | before 4.7 s | five fences asked as shared ones (flag 0x1) | ordinary fences; the graphics library ignores the flag |
| 101 to 108 | before 4.7 s | list slots 132 and 131: the lists' own memory | taken and kept, nothing done with it (READ-FIRST section 3) |
| no line | before 4.7 s | device slot 48: four more queues; device slot 73: the command lists | PC queues and lists of the type asked. Not applied: the queues' third number, which is their flags (1, 2 and 3 on three of them; the PC's public flags have only 1), and their fourth, the card mask (changes nothing on a PC with one card); the lists' other three numbers. The weave wrote this in its log until 2026-12-03 19:54, when its "created and wrapped" lines were erased; its code still drops them |
| 131 | before 4.7 s | the step between two places of a heap of type 4 | the graphics library: "Unhandled type 0x4" |
| 135, 146 | before 4.7 s | the screen surfaces, with the console's flag bits 0xc00000 (the large ones) and 0x300000 (the small ones) | made; the bits "not understood and not applied" |
| 155 and on | before 4.7 s | root signatures with the flags 0x3000000 | made; the two console bits ignored by the graphics library |
| 281 | before 4.7 s | device slot 41: a command signature with argument type 105 | "Kept as a description only: executing it draws nothing" |
| 322 | 4.7 to 5.3 s | device slot 57, six calls | "not provided yet, answered not implemented" |
| 449, 451 | 4.7 to 5.3 s | device slot 70: two buffer views, one with elements of 2,048 bytes at 0x6200 bytes after a 64 KiB boundary, one with elements of 320 bytes at 0x1c80 bytes after one | "not a whole number of elements - no view made": nothing is written where the program named |
| 456 to 577 | 4.7 to 8.0 s | list slots 71, 72, 146, 74, 126, 75, 142 and 70 | "not provided yet, answered not implemented" |
| 460 and on | from about 5 s | queue slot 35: a submission's frame token and last argument | "not used" |
| 650 | 8.0 s | device slot 67: calculating shaders the door does not write (the door's lines beside them: a packed 16-bit vector operation, VOP3P opcode 16; a scalar register it does not carry, code 131) | "not yet" (E_PENDING); the program takes its second road (slot 62) |
| 991 to 1018 | 22.3 to 40.7 s | device slot 86: three drawing pipelines the door does not write; then a drawing pipeline whose stream names subobject type 24 where the others name type 1, the vertex shader | not made. The graphics library reads 24 as an amplification shader and cannot tell the pipeline's kind ("Cannot deduce pipeline type from shader stages 0x50"). The program asks it again and again: the 25,479 lines of the whole log. The program writes 24 over the 1 when two bits of the vertex shader's own record are set (fn 0x86f090, FINDINGS 2026-12-03); what that mark asks is not established |
| 1068 | 22.3 to 40.7 s | XUser, method +0xb8 | "not measured with Windows yet, answered 'not implemented'" |
| 4148 to 4289 | 40.7 to 107 s | texture views | not answered: a texture whose levels the address library and the PC device count differently; textures in AMD's block arrangements whose bytes cannot all be read; textures only part of whose pages are shown |
| 4212 | 40.7 to 86.7 s | the store | "not yet" (E_PENDING); Windows' store is not asked |
| 4238 | 40.7 to 86.7 s | list slot 62 | "not provided yet, answered not implemented" |

## The sound strand, in its place (lines 620 to 628, between 6.4 s and 8.0 s)

| Line | The call | What it gets |
|---|---|---|
| 620 | ApuCreateHeap(0xff00000, 0x226e00) | a heap of the first size, below 4 GiB. The second number, whose meaning the record does not know ([acp-xapu.md](../console-libs/acp-xapu.md), unknown 3), is taken and not applied |
| 621 | AcpHalAllocateShapeContexts, 350 records | real zeroed memory |
| 622 | ApuAlloc, 0x222e00 bytes, kind 2 | memory from the heap |
| 623 to 626 | AcpHalCreate, the chip's start and its setup | the sound chip, with FFmpeg's XMA2 decoder; answered |
| 627 | XApuConnect | connected; the sound area from Windows |
| 628 | **XDspConnectWithMaximumStreamLimit (chad): the ring of 0x60000 bytes, 24 s of impulse response, 128 streams, 1 channel** | **connected; chad's worker runs beside the program** |

- chad has this one line in the whole log. No reverb stream is asked in this start.
- The stream channel opens its first stream later (line 4185), and libopus decodes its packets (100 by line 4293).
- The program's memory for chad (the ring, the impulse-response pool, the pool's allocator) comes from XMemAlloc,
  which goes straight to Windows and writes no line. The ring arrived: its address is in line 628.
- The program asks for its impulse-response files through its own loader, which goes into Microsoft's DirectStorage.
  The log writes the archive's opening (`audio.rpf`, line 45), not each request, so whether those files were read
  in this start is not in the log.
- The sound library writes only the first line of each of its calls. ApuAlloc has two call sites in the program
  (acp-xapu.md, section 2.2), so the heap cannot run short unseen.

## What the reading says

- **The first call of the start not answered in full is the graphics device itself: D3D12XboxCreateDevice.** The
  program hands it a 64-byte creation block; the weave makes a PC device and applies nothing of the block. What the
  block asks has never been read. The reading of the start of 11:18 listed this call ("what the words ask is not
  said") and then named device slot 48 first; the list of the start of 12:05 began after the device.
- After it, in the graphics strand, come the calls the record has named since 2026-12-03 (the fences' flag, the lists'
  memory, the queues' flags and the lists' numbers, the heap of type 4, the screen surfaces' bits, the root signature
  bits, the command signature of type 105, device slot 57 and the eight list slots). Not in those lists: the two
  buffer views of device slot 70 that are not made (about 5 s). The pipeline with subobject type 24 is in the record
  of 2026-12-03; here it is asked from between 22.3 s and 40.7 s on, to the end.
- Changed since the reading of 11:18: device slot 49's hint goes to AMD's driver (Fluid Motion Frames); the heaps are
  one memory; the video's buffer carries 0x20000 in Windows' form; the page pool is open on the card in pieces of at
  most 2 GiB; device slot 67's first shaders are on the card at 4.7 s and its first stop is at 8.0 s.
- **chad's part of the start is answered.** Its one call, the connect, comes between 6.4 s and 8.0 s, and nothing of
  chad's is asked before the end. The rest of the sound strand at the start gets its answers too, except the heap's
  second number, which is taken without its meaning known. Nothing in the start's lines shows something that rests on
  chad and goes without its answer.

## Not established

- What the device's creation block asks, and whether any of it reaches what comes later.
- Which of these calls, if any, is why the start ends where it ends.
- Whether the program's impulse-response files were read in this start.
