# The sound area: XApuConnect fills the slot the program holds out (flow, 2026-11-30 ~17:10)

ExCorvus: "ok, first the opus thing and then opening the weave." / "the part that collects the sound is what kickstarts
the rest of the graphics..." / "the knot, or the heart. it is the beat of it all."

## A. What is measured

- Her port start 16:50 (log %LOCALAPPDATA%\whiwhi\port-logs\20261130-165000-7164.log; copy
  WORK\port_test\port-20261130-165000\run.err, 1,344 lines; started by her hand, plain, not measuring):
  - L707 `[xapu] XApuConnect(config=image+0x9ae9890 {0x1 0x100 0x2 0x104000 0x0 0x1}, buffers=image+0x9ae98a8,
    client=image+0x9ae8960): connected, client handle ... written`.
  - L1286 `[xapu] open: stream 0, +0x18 = 1 (0x1), answered opened` - the first sound stream ever opened in a port start
    (none in the 13 earlier port logs, 11-29 21:25 to 11-30 16:11).
  - L1287-1306: fault at 14.993 s on thread 12584: write at 0x0 in VCRUNTIME140's memcpy, returning to image+0x4f20b1c;
    rcx (destination) 0, rdx = the packet's source, r8 0xa0 (160 bytes); rbx = image+0x9ae8960 (the client block).
  - L1307-1314: 8 x Map refused for the one-channel textures on the pool's own pages; L1315-1334: fault at 15.757 s,
    write at 0x0 inside Bink2Scarlett.dll (the second step, not this one).
  - The program's own crash note on T: "Game Running", 14 s, frame 49. ExCorvus's eyes: black.
- The program file (read-only, 2026-11-30 ~17:00, WORK\refusals\look.py / ref.py):
  - XApuConnect's one call: wrapper fn 0x43aee50 passes rcx = 0x9ae9890 (lea at 0x43aee54), rdx = 0x9ae98a8 (lea at
    0x43aee5b), r8 = the client slot 0x9ae8960 (docs/console-libs/acp-xapu.md 5.1: call site 0x43ad945).
  - The program's initializer fn 0x5a87480 (runs before the connect): 0x5a87962 copies 16 bytes from .rdata 0x617c360
    to 0x9ae9890; 0x5a8796e writes rcx (8 bytes) to 0x9ae98a0; 0x5a8797c zeroes 16 bytes at 0x9ae98a8.
  - Every instruction that names 0x9ae98a8: 0x43aee5b (its address handed to XApuConnect), 0x5a8797c (zeroing), and
    three that READ the qword stored there:
    - 0x4f20afe in fn 0x4f20ad0 (the sound send): `add rdi, qword [0x9ae98a8]` with rdi = index * 640 (index from
      [0x9ae8960 + id*12 + 0x338], 0x4f20ae9) -> the packet is copied to [slot] + index*640 (memcpy at 0x4f20b17,
      [obj+8]-2 bytes from [obj]+2);
    - 0x4f20b64 in fn 0x4f20ad0: output = [slot] + index*0x1e00 + 0x14000, put into the command at +0x38;
    - 0x4e64b45 in fn 0x4e64b10: reads [slot] with index*0x1e00 (the decoded output).
    No other writer. 0x9ae98b0 (the second qword the initializer zeroes): no instruction names it.
  - So the program expects XApuConnect to write an address into the slot at 0x9ae98a8. With 0 there, the first packet
    is copied to index*640 = 0 -> the fault of 14.993 s.
  - Size (INFERENCE): the descriptor's fourth dword is 0x104000 = 0x14000 + 128 x 0x1e00, and 0x14000 = 128 x 640:
    an input part of 640 bytes and an output part of 0x1e00 bytes for each of 128 streams.
- Our record is wrong here: docs/console-libs/acp-xapu.md 198-200 ("copies a packet's bytes to 0x9ae98a8 +
  stream_index * 640") and 218-220 read the slot's address as the area. The program adds the qword stored there.
- The weave: weave/xapu.cpp XApuConnect (242-260) writes only the client handle, logs `buffers` and answers 0
  ("connected") - success with the area not given (AGENTS.md rule 4).

## B. The flow as pushes; where the weave sits

1. The program's initializer writes its descriptor at 0x9ae9890 and zeroes the slot at 0x9ae98a8.
2. The program calls XApuConnect(descriptor, &slot, &client). The library writes the client handle into the client slot
   and the area's address into the area slot. (On the Windows console the system's sound library; here the weave's
   xapu.dll. Today the second write is missing.)
3. The beat: fn 0x6d8da0 (980 bytes; called from fn 0x43ae230 at 0x43ae2f2 and from fn 0x537f810 at 0x537f82d), one
   pass after another:
   - at 0x6d8ede it calls 0x4eaa820, a jump piece -> 0x4eaa830 -> fn 0x4eaa840: the results are collected
     (XApuGetResultCount, XApuDequeueResult; this is how the "no direct caller" of acp-xapu.md 5.3 / item 7 is reached);
   - at 0x6d9140 it calls fn 0x4f20630 -> ... -> fn 0x4f20ad0: a packet is copied into [slot] + index*640 and command 3
     names +0x2c = that address and +0x38 = [slot] + index*0x1e00 + 0x14000;
   - and about twenty other calls (fn 0x55945b0, 0x4d9f630, 0x43a6b40, 0x5562330, 0x4da9500, 0x5148d00, 0x4ecea30,
     ...), not read.
4. The weave's xapu checks the packet with libopus, decodes it from +0x2c and writes floats to +0x38; result type 3
   with the bytes written; in a later pass the program collects it and copies the samples into its own ring.
The weave sits in XApuConnect (the area) and in the command handling (unchanged).

## C. The change (weave/xapu.cpp only)

- XApuConnect, when `buffers` is given: size = the descriptor's fourth dword (config + 0xc). If config is missing, the
  size is 0, or larger than 64 MiB (a bound of the weave's, said in the line), write nothing, log it and answer
  E_INVALIDARG - the failure stands (the program's own "cannot fail" check then stops it). Else ask Windows for that
  much zeroed memory (VirtualAlloc, reserve + commit, read/write), write its address into the slot, and log once:
  "XApuConnect: the area for the program's sound pieces, N bytes at 0x.. (the size its description names), its
  address written into the program's slot at 0x..". If Windows gives none: E_OUTOFMEMORY, nothing written.
- One area per client; a second XApuConnect gets the same area (logged). XApuDisconnect keeps it (the program may still
  hold the slot; it is given back when the process ends). The second qword after the slot is left as the program set it.
- Memory from Windows, not from the weave's memory library: the area belongs to the sound library, not to the program.
- Comment at the top of xapu.cpp corrected (the area). Docs in the same step: acp-xapu.md 5.1 and 5.2 corrected,
  docs/SEQUENCE.md strand A entry, FINDINGS entry.

## D. Not known

1. Whether 0x104000 is the area's size (the arithmetic only).
2. Whether the packets are Opus (each is checked with libopus first; anything else is answered 0 bytes and logged).
3. Her lead: what the beat fn 0x6d8da0's other calls do, and whether they start the graphics.
4. Whether the program waits for results to come later (the weave answers at once; SEQUENCE "the same rule in many
   places").
5. Why the program opened a stream only in her start of 16:50 (handed-back compute shaders since 15:00, a player at the
   controller, the window in front: not separated).

## E. What may follow (said before)

- Game test: XApuConnect is called in every boot run (the boot's third "cannot fail" step), so the area is given there
  too; the boot runs end before a stream is opened, so nothing else should change there.
- Her port start: the first piece lands in the area; xapu decodes it or answers 0 bytes; the beat goes on. Then most
  likely the pictures' "where may I write" refusal again (8 x Map, then Bink writes to address 0 at about 15.7 s) - the
  second step. If the sound is the beat that starts the rest, something before that may change too.

## F. Test

- weave\build.cmd (27 tests); scripts\game_test.ps1 with -Show, started by the agent in a visible window, PASS; commit
  xapu.cpp (then the docs), push; xapu.dll into C:\whiwhi-alpha\game, weave_files.txt; her start.
