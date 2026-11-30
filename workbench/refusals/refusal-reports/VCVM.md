# VCVM: D3D12ConfigureVirtualMemoryX answered success, nothing done
Kind: the weave's own answer

1. The log line (MEASURED)
   - port 01:35, line 17: "[d3d12_xs] D3D12ConfigureVirtualMemoryX: block dwords 0x0 0x4 (on a PC the driver
     manages virtual memory; answered success)"

2. How often, in which runs (MEASURED)
   - Once per run, the first graphics call of all: port 17, boot1 143, boot2 143. Before the runtime is loaded
     (port 18) and long before the device (port 49).

3. What the program asks (MEASURED in the program file, read 2026-11-30)
   - One argument: a 32-byte block on its stack, zeroed, with one 32-bit number written at +4. The number is the
     answer of fn 0x4da2350 plus 2; fn 0x4da2350 is given the size the program is about to reserve, in units of
     16 GiB. The size is 16 GiB or 24 GiB, chosen by a byte the program reads through fn 0x75140. In these runs the
     number is 4 and the rest is 0 (the log line).

4. Where it asks from (MEASURED)
   - The call at 0x1e1cfe0 in fn 0x1e1cf60 (1,677 bytes), through the jump piece 0x5f3fd60 to the import. fn 0x1e1cf60
     is the program's memory start-up (RECORD docs\console-libs\xcrdapi-dstorage.md 110-113: it sets the view
     globals 0x9e1dac0 / 0x9e1dad0 / 0x9e1dac8). It is reached through jump pieces 0x5c356e0 and 0x5c356d0 (no
     .pdata entry for the latter).

5. What the program does with the answer (MEASURED)
   - No failure path: a negative answer ends in the breakpoint at 0x1e1cfe9. Right after a success it reserves its
     memory with `XMemVirtualAlloc` (jump piece 0x5f3fcc0): no address, the 16 or 24 GiB size, type 0x20402000,
     protection 0x21 and a fifth value 4; it keeps the base at 0x71bf970 and the size at 0x71bf980; a null base
     ends in the breakpoint at 0x1e1d01b.
   - So on the Windows console this call tells the graphics side about the memory before it is reserved
     (INFERENCE from the order; what the block's numbers mean is not established, RECORD FINDINGS 249-253).

6. The Windows twin
   - The PC's D3D12 has no such function. On a PC the graphics card's virtual addresses are managed by the driver
     and Windows' video memory manager; a program cannot lay them out (RECORD FINDINGS 208: "a PC driver manages
     virtual memory").
   - The memory itself is reserved through the weave's xmem.dll (`XMemVirtualAlloc`), whose Windows twin is
     VirtualAlloc.

7. What the weave answers, and where (CODE weave\d3d12_xs.cpp 12923-12931)
   - Logs the first two numbers of the block and returns 0. Nothing is kept.

8. Why (CODE log text; RECORD FINDINGS 208)
   - "on a PC the driver manages virtual memory". First answered so in the earliest boots (FINDINGS 183-190: without
     it the process died at this call).

9. Is there a fix already?
   - No other answer exists. The places where the weave later makes the program's memory visible to the graphics
     card (the fork's heaps on the memory library's memory, textures in the program's memory) do not read anything
     from this call.

10. The record
   - FINDINGS 183-190, 206-210, 249-253, 319, 434-440 (boot b45 faulted inside the answer to this call once; cause
     not established); docs\console-libs\xcrdapi-dstorage.md 110-113; docs\exe-map (locked; its pages are questions).

11. Port only? (MEASURED)
   - No. The same line, the same numbers, in all three runs.

12. Data points still missing
   - What the number 4 and the zero fields mean for the Windows console's graphics side; what fn 0x4da2350 computes;
     what the byte read by fn 0x75140 says (16 or 24 GiB). Not read yet.
   - The block is 32 bytes; the log shows only the first two 32-bit numbers.

13. At the source, or stacked?
   - AT THE SOURCE in place: it is the first time the program meets the graphics library, and it is about the
     program's memory. The answer keeps nothing.
   - INFERENCE: this call and the memory reservation right after it are the earliest beat of the strand "the
     picture in one memory". Everything the weave later does to show the program's memory to the graphics card
     (HEAP2, TIMP, TSTAND, TMAP and the others of that strand) starts further down, one resource at a time, and
     none of it starts here.
