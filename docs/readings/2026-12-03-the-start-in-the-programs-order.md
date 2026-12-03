# The start, in the program's order (reading of the start of 11:18, 2026-12-03)

ExCorvus: "you analyzed the wrong thing"; "THE PROBLEM IS NOT THE CRASH THE START IS THE ISSUE". Rules A, B and C of AGENTS.md.

Read: the log of the start of 11:18 (`runs/2026-12-03-1118-port`) from its first line forward, line by line, up to the first drawing pipeline request (line 417, at 3.8 s of the run); and the record for what is already known of each call. Nothing was built. Nothing after line 417 is part of this reading.

## What is answered in full before the graphics device

Lines 1 to 57: the weave attaches itself, Windows' own runtime answers, the twelve archives are opened, the storage place is given, the window is made. One answer of Windows' own that is a "no": HDR is not switched on for the PC's screen (lines 56 and 139); it is Windows' answer and passed back as it is.

## The calls of the start that are not answered in full, in the order the program makes them

| Line | The call | What it gets |
|---|---|---|
| 18 | D3D12ConfigureVirtualMemoryX, before the device | "success", nothing done (READ-FIRST: the driver knows the memory - settled) |
| 59 | D3D12XboxCreateDevice with four parameter words (0x20004, 0, 0x100000, 0) | a PC device; what the words ask is not said |
| 83 | the lane count, asked by the graphics library of itself | "4096, may be inaccurate" |
| 94 | device slot 49, a hint to the driver (0x11f, 1) | taken and kept, nothing done with it |
| 98 to 114 | five fences asked as shared ones (flag 0x1) | ordinary fences; the flag ignored by the graphics library |
| 101 to 105 | **device slot 48: four more queues**, descriptions {2, 0, 1, 0}, {2, 0, 2, 0}, {2, 0, 3, 0}, {2, 0, 0, 1} | four PC queues of type 2; "the third and fourth numbers are not understood and not applied" |
| 120 to 133 | **device slot 73: six command lists**, descriptions {0, 2, 1, 0}, {2, 2, 1, 0} four times, {0, 6, 1, 0} | PC lists of type 0 or 2; "the other three numbers are not understood and not applied" |
| 121 to 131 | list slots 132 and 131: the program names each list's own memory | taken and kept; nothing is done with that memory |
| 149, 150 | device slot 133: a buffer over 182 MB of the program's memory, flags 0x20004 | made; flag bits 0x20000 "not understood and not applied" |
| 153 | the step between two places of a heap of type 4 | the graphics library: "unhandled type" |
| 168 | device slot 17: a constant-buffer view of 0 bytes | handed on as given |
| 173, 174 | device slot 127: the two large screen surfaces (3840 x 2160), flags 0xc00005 | made on their own blocks; flag bits 0xc00000 "not understood and not applied" |
| 188, 189 | device slot 127: the two small screen surfaces (1920 x 1080), flags 0x300005 | made on their own blocks; flag bits 0x300000 "not understood and not applied" |
| 201 and 16 more | root signatures with flags 0x3000000 | made; the flags ignored by the graphics library |
| after the ray-tracing library's 60 pipelines | device slot 41: a command signature with argument type 105 | "a type the PC device does not have. Kept as a description only: executing it draws nothing" |
| before the first pipeline | device slot 74: the program's page pool, 3,977 MiB, opened as one heap | the graphics library: larger than the card's largest buffer (2 GiB) |
| 417 | device slot 86, the first drawing pipeline | made |

## What the record already says about them

- Slot 48 and slot 73 (FINDINGS, 2026-11-23/24 entries and the table of what is ignored): "two or three numbers of each description are ignored"; "Not read here: ... what the objects of slot 48 are". The numbers have never been read.
- The console-only flag bits 0x20000, 0x300000 and 0xc00000 are "dropped" since the first boots; what they say has never been read. The large surfaces carry 0xc00000, the small ones 0x300000.
- Argument type 105: "a description only; executing it draws nothing", since the first boots.
- The root signature flags 0x3000000: the two console-only bits, ignored by the graphics library by design of the fork.
- The list's own memory: giving a list memory of its own was built and taken out again (READ-FIRST section 3).

## What the reading says

By rule C the reading stops at the first call that is not answered in full. Walking the lines:

- Lines 18 to 94 are either settled (the memory), Windows' own answer, or kept without effect (the hint).
- **The first calls the weave answers itself without understanding what is asked are the four queues of device slot 48 (line 101) and, right after, the six command lists of device slot 73 (line 120).** The program makes four queues that differ only in the two numbers the weave drops, and lists that differ only in numbers the weave drops. Every drawing and every calculating job of the whole run goes through these queues and lists.
- The next are the screen surfaces (lines 173 to 199): the two kinds differ in the flag bits the weave drops.

## Not established

- What the third and fourth numbers of a queue's description ask, and the three numbers of a list's.
- What the flag bits 0x20000, 0x300000 and 0xc00000 ask.
- Whether any of these is why the picture is missing. They are the first unanswered calls of the start; that they matter for the picture is not shown.

## Passed over in the table above: the heaps are sorted at the start

ExCorvus, on this reading: "i think you are doing FSR's job again, you are sorting heaps". The table left these lines out because each ends in "made". Read again, in full:

- **Line 90, before the device is handed to the program:** "heaps of types 0 and 1 are made on the memory library's memory (one memory)". The rule is set there: which heaps get one memory is decided by their type.
- **Lines 154 to 167, the six heaps the program makes:**

| Heap | Flags | Where the program sees it | Where the PC heap is |
|---|---|---|---|
| type 0, 1,245,184 places | 0x1 | 0x1b6200000 | the same place (one memory) |
| type 1, 128 places | 0x1 | 0x100010000 | the same place (one memory) |
| type 1, 128 places | 0x0 | 0x100020000 | somewhere else (held twice) |
| type 2, 4,096 places | 0x0 | 0x100030000 | somewhere else (held twice) |
| type 3, 2,048 places | 0x0 | 0x100050000 | somewhere else (held twice) |

- **From then on, through the whole run:** the log's own words for it are "heaps held twice", "resource heaps shaders do not see", "resource heaps shaders see", "sampler heaps shaders do not see", "sampler heaps shaders see", and slots "spoken into the program's memory".

So at the start the weave and the graphics library sort the program's heaps into two kinds, by type and by the flag: those that are one memory with the card's, and those kept a second time elsewhere and carried across. That is a sorting of heaps (rule 11: not sorted artificially; "they are all meant to go into the cpu togehter").

A second place sorts as well, in the door: where a shader takes a description from the resource heap by number, the door wants to know whether it is read-only or writable before it goes on, and stops where it cannot tell (346 different drawing shaders in the measuring start of 11:03).

Not established: what the picture loses through either sorting. Nothing was built.
