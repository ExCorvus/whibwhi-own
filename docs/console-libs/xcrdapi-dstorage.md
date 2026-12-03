# XCRDAPI.dll and the game's DirectStorage use — what the exe does, and our PC answer

Every statement is marked **V** (read in the executable's own listing, RVA named), **I** (inferred from those
listings) or **U** (unknown). RVAs are image-relative (image base `0x140000000`). No game data is quoted; the
console DirectStorage API itself is public (Microsoft Game Development Kit, header `dstorage_xs.h`, and the PC
header `dstorage.h`) and is cited only by name.

## 0. Short version

The game imports exactly one function from `XCRDAPI.dll` — `DStorageGetFactory(REFIID, void**)` — and the whole
file layer (`fiDeviceDirectStorage`) hangs off the object it returns. The interface it asks for is the console
DirectStorage factory, with its own IID and its own vtable, and the game uses two slots the PC factory does not
have in that position. So "forward the call to `dstorage.dll`" cannot be the final answer: the factory, the
queue, the file and the status array all have to be **our objects** with the console layout, translating onto
plain `ReadFile` reads into the game's own memory. The reads land in the game's unified virtual address space —
memory our `xmem` library already owns — so the PC answer is a host read into that address, zero-copy, no GPU
resource, no staging buffer.

## 1. The import and its one call site

- **V** `XCRDAPI.dll!DStorageGetFactory` has exactly one call site in the image: `0x1d8e4f0`, inside function
  `0x1d8e4d0` (86 bytes). The import is the only XCRDAPI import (1 function, 1 call site).
- **V** The factory IID the game passes is at `0x62fc7d8`:
  `{62959d11-d45f-4884-a0a3-f7862ea243ae}` (corrected 2026-11-27: this line said `-4888-`; the bytes `84 48` at
  `0x62fc7de` give `0x4884`, and the weave's own log of the program's request shows `-4884-`; measure/console_libs.py).
  It is **not** the PC `IID_IDStorageFactory`
  (`{6924ea0c-c3cd-4826-b10a-f64f4ed927c1}`, public `dstorage.h`). The output slot is `0x78f5e78`.
- **I** Because the IID differs, a PC `dstorage.dll` asked for that IID answers `E_NOINTERFACE`, so a verbatim
  forward fails even before the vtable question comes up.

Function `0x1d8e4d0` is the process-once set-up:

1. **V** writes a table address (`0x62fc550`, the vtable of the game's own storage manager singleton) into
   `0x78f5e80`;
2. **V** calls `DStorageGetFactory(&{6295…}, &0x78f5e78)`;
3. **V** `int3` unless the factory pointer is non-null **and** the HRESULT is success — the game has no
   failure path here, it asserts instead. A PC answer that returns an error stops the game in its own assert;
   that is the game's logic and stays untouched.
4. **V** calls factory vtable slot `+0x40` with one argument, `0x2000000` (32 MiB), and requires success.
   **I** this is `SetStagingBufferSize(32 MiB)`: same name, same size, same HRESULT return as the public
   console/PC method, and it is the only one-argument factory method that takes a byte count.

Guard: `0x1d8e470` is the thread-local one-time guard in front of it (compares a per-thread generation dword
with a TLS index taken from `0x6e08b2c`, exactly the pattern the rest of the image uses). It has six callers,
i.e. six layers reach the storage device:

| caller | what it is (from its own code) |
|--------|-------------------------------|
| `0x968490` | device/scheme resolver: splits a URL prefix at `:` and returns a device manager for it; the DirectStorage manager is one of its answers (V) |
| `0x1d4c7e0` | device creation dispatch on a 32-bit type tag; one tag arm constructs the DirectStorage file device through `0x28cb210` (V) |
| `0x2236e00` | set-up path that also builds the read-worker table (V: allocates workers with the same shape as below) |
| `0x2240d40` | start of the queue-pool creation, tail-calls `0x28cb7d0` (V) |
| `0x2932600` | returns the DirectStorage manager or another manager depending on a flag byte (V) |
| `0x2a8b060` | streaming worker pool: allocates a worker object, creates a queue per worker, tears them down (V) |

## 2. The file device: `fiDeviceDirectStorage`

- **V** `0x28cb210` is its constructor: stores the manager pointer at `+8`, a path (0x100 wide chars) at
  `+0x10`, a flag byte at `+0x114`; it can resolve the manager itself through `0x968480` when none is passed.
- **V** The queue and status-array debug names it creates are the literal string `fiDeviceDirectStorage`
  (`0x67835d6`). That name is the anchor for everything below: the module `0x28c6050`–`0x28ca400`
  (104 functions) is this device.
- **I** The device is registered under the image's `fiDevice` abstraction, so the package reads of the whole
  streaming layer go through it; the alternative device constructor nearby (`0x29324d0`, 0x230-byte object)
  is the other arm of the same dispatch.

## 3. Factory vtable slots the game actually uses

All of these are calls through the object `DStorageGetFactory` returned. Offsets are the byte offsets used by
the image's `call [rax+disp]`.

| slot | called from | arguments seen | identity |
|------|-------------|----------------|----------|
| `+0x10` | `0x28cb1e0` | none | **V** `Release` (shutdown path, after a null check) |
| `+0x20` | `0x28c8be0`, `0x28c9cd0` | path buffer, IID at `0x62fdac8` = `{43704fc6-279f-4a9f-8815-d16527894df4}` (misread: the program passes `{43704f9f-27c6-4a9f-8815-d16527894df4}`, port start 2026-12-03 20:31), out | **V** `OpenFile`; both call `GetFileAttributesW` first and skip the open when the file is absent |
| `+0x28` | `0x28c9460` | `1`, name pointer, IID at `0x62fc7e8` = `{8627f744-cd66-52d7-1b3f-adfda6e27090}` (misread: the program passes `{cd66d752-2786-44f7-9070-e2a6fdad3f1b}`, port start 2026-12-03 20:32), out | **V** `CreateStatusArray(capacity, name, riid, ppv)` — capacity 1 per queue context |
| `+0x40` | `0x1d8e4d0` | `0x2000000` | **V** call, **I** `SetStagingBufferSize` |
| `+0x50` | `0x28c9460` | descriptor, IID at `0x62fc7f8` = `{3c02cb0c-c050-4195-99a1-a1ce94ba33c5}`, out | **V** `CreateQueue(desc, riid, ppv)` |

The queue descriptor is built inline on the stack (V): `+0x00` source type (0 = file, 1 = memory),
`+0x08` a 16-bit capacity, `+0x0a` a priority byte with values 0/1/2, `+0x10` a name pointer, `+0x18` a
64-bit `1`. That is the public console `DSTORAGE_QUEUE_DESC` shape plus one trailing field — **I** the
extended descriptor of `CreateQueue1` on the console factory's X2 interface, whose documented purpose is to
override the queue's auto-submit behaviour.

**This is the decisive difference from the PC interface.** On PC (`dstorage.h`) the factory vtable is
`CreateQueue` at `+0x18`, `OpenFile` `+0x20`, `CreateStatusArray` `+0x28`, `SetDebugFlags` `+0x30`,
`SetStagingBufferSize` `+0x38`, i.e. five methods ending at `+0x38`. The console object the game uses has at
least two more methods, and `CreateQueue` sits at `+0x50`. A raw PC factory pointer handed to this image would
answer `+0x40` with `SetStagingBufferSize`-by-luck and `+0x50` with whatever follows the vtable — undefined
behaviour. **The factory must be wrapped.**

## 4. The queue context and how requests are made

`0x28c9460` allocates and fills an 0x80-byte context (V), magic `0x6d736473` at `+0`, then:

`+0x10` manager, `+0x18` queue object (from `CreateQueue`), `+0x20`/`+0x28`/`+0x38`/`+0x40`/`+0x48` u32
arrays for the request bookkeeping, `+0x30` the status array, `+0x60` capacity, `+0x64` in-flight count,
`+0x68`/`+0x6c`/`+0x70` a second array and its cursor, `+0x78` a flag byte.

Enqueue (V, `0x28c9960`): a 0x40-byte request is zeroed on the stack and filled, then
`queue->[+0x18]` = `EnqueueRequest(request)` is called with that one pointer. Observed fields:

- `+0x00` options: `0` for a file-sourced request, `0x400000` for a memory-sourced one — **I** bit 22 is
  `SourceType` in the public console options bitfield, so the game uses plain file reads and pure
  memory-to-memory copies, **never** a decompression or swizzle mode in the code paths we sampled;
- `+0x08` destination = caller base + offset, a plain unified VA (**V**);
- `+0x18` a 32-bit source selector, `+0x28` source size when file-sourced (**V**), everything else zero.

Before enqueuing, the destination range is walked by `0x4ffd8c0` / `0x4ffd920` (**V**), which compare the
address against the two view globals `0x9e1dac0` (CPU view base), `0x9e1dad0` (GPU view base), `0x9e1dac8`
(view size) and count 64 KiB pages inside them. Those are the same globals the memory start-up
(`0x1e1cf60`) and the streaming page pool (`0x1e6c110`) set.

## 5. Where the read data lands

**V** The destination of every request is a plain unified virtual address that the caller (the package/RPF
streaming layer) supplies; the DStorage call itself only ever sees that address plus size. In our weave those
addresses are:

1. the 24 GiB CPU view (`0x9e1dac0`) — host memory the `xmem` library reserved and the game commits pages in;
2. the streamed page pool (`0x71bfaa8`), which is `XMemAllocatePhysicalPages` + `XMemMapPhysicalPages`-backed,
   i.e. the region whose pages the game re-points with queue slot 31 `CopyPageMappingsBatchX` — again host
   memory in our model.

**Conclusion (I, from the above):** a PC answer does not need a GPU resource, a staging buffer or a copy
engine. It is `read the file range into that host address`, and the GPU later reads the same memory through
the weave's flat backing. That is exactly the "flat-out zero-copy" footing: no shadow copy, no disk mirror.

## 6. Completion

- **V** Each queue context owns an `IDStorageStatusArray` created with capacity 1 and a debug name; the only
  direct status-array vtable call inside the module is `Release` at teardown (`0x28c9610`).
- **V** Teardown also calls `queue->[+0x40]` with no arguments after the status array is released; **I** that
  is `Close()` in the console queue layout (`EnqueueRequest`, `Submit`, `EnqueueStatus`, `EnqueueSignal`,
  `CancelRequestsWithTag`, `Close`, …) — the console interface inserts its two extra enqueue methods after
  `Submit`, which pushes `Close` one slot past the PC position.
- **V** `queue->[+0x18]` = `EnqueueRequest`; no explicit `Submit` call exists anywhere in the module.
  **I** the queue is created with auto-submit enabled (the trailing `1` in the descriptor), so the game leans
  on the hardware-side auto-submit and only uses the status array / its own counters to know when a batch is
  done.
- **U** the exact polling site is outside the module (the context pointer travels through a table at
  `0x9c3e088` built by `0x28cb7d0`); we did not locate the `IsComplete`/`GetHResult` caller. The public
  semantics are enough for our answer: `IsComplete(index)` ⇔ `GetHResult(index) != E_PENDING`, and the game
  only needs it to become true.

Because our reads complete before the enqueue call returns, our status array answers `IsComplete = true`,
`GetHResult = S_OK` — honest, not faked: the data really is in memory.

**Corrected 2026-12-01 (evening).** The two inferences above ("no explicit `Submit` call", "auto-submit enabled")
do not hold for the program file in the port. Microsoft's public documentation of `IDStorageQueueX` gives the rule:
"A DirectStorage queue holds entries until the title calls Submit on the queue, or one of the Enqueue methods fills
more than half of the queue's capacity since last submission and triggers an automatic submission. All entries in a
DirectStorage queue complete in the order they are enqueued." The public `DSTORAGE_QUEUE_DESC` has four fields
(source type, capacity, priority, name); no auto-submit field. The weave's log shows the program calling, in every
round, `+0x18` (requests), `+0x20` with a status array and an index (`EnqueueStatus`), then `+0x30` (`Submit`, with
whatever its registers hold), then `IsComplete`: Microsoft's public order of the queue's methods. The weave answered
`+0x30` "not implemented" until then. Since then (weave/xcrdapi.cpp, `submit_locked`) the queue holds its entries,
Windows' own I/O ring reads them at the go straight into their places, and the program's page-table entries are
looked up at the go. Since 2026-12-01 night the go hands the reads to Windows' I/O ring and returns without waiting;
Windows' answers are taken when the program next asks a status or enqueues, a read into pages whose entry is still
empty waits until the program names its page, and each status is written when every entry before it is finished (the
requests themselves finish in whatever order Windows answers).

## 7. How many queues, and with what shape

- **V** `0x28cb7d0` creates up to 16 queue contexts, each with capacity `0x1000` (4096) requests, priority 2,
  and stores them in a table at `0x9c3e088`; a first creation that returns null is an `int3`.
- **V** `0x2a8b060` creates one more per streaming worker with capacity `0x100` (256).
- **V** Capacity written into the descriptor is `requested + 0x3f` (63), i.e. the game adds a request that
  many slots above what it uses — **I** headroom so the half-full auto-submit never blocks it.

## 8. Proposed PC design

Three stages, each useful on its own.

**Stage 0 — the export and the forward (this change).**
`weave/xcrdapi.cpp` exports `DStorageGetFactory`. It logs once to stderr (`[xcrdapi]`), `LoadLibrary`s
`dstorage.dll`, resolves `DStorageGetFactory` and forwards, translating the game's factory IID to the PC
`IID_IDStorageFactory`. If `dstorage.dll` is absent (it is **not** part of Windows — verified on this machine,
`C:\Windows\System32\dstorage.dll` does not exist and it is not in the game folder either) it returns
`E_FAIL` without touching `*ppv`. Value: proves the import is answered, proves which IID the game asks for,
and makes the absence explicit instead of a missing-export crash.

**Stage 1 — our factory wrapper (the real answer).** Our object implements the console vtable layout:

- `QueryInterface`/`AddRef`/`Release` — ours, ref-counted.
- `OpenFile(path, riid, file)` — our file object: `CreateFileW(path, GENERIC_READ, FILE_SHARE_READ)`; the
  game already probes with `GetFileAttributesW` before opening, so a plain Win32 open is the faithful mapping.
  The PC `IDStorageFile` (or the PC factory at all) is not needed for reads; it is only needed if we later want
  the PC's own async path.
- `CreateStatusArray(capacity, name, riid, array)` — our array, all entries complete.
- `SetStagingBufferSize(bytes)` — success, logged: we have no staging buffer because nothing is decompressed
  and the destination is already host memory.
- `SetDebugFlags` — no-op success.
- `CreateQueue`/`CreateQueue1(desc, riid, queue)` — our queue object: keeps the descriptor (source type,
  capacity, priority, name), a cancel-tag list, and enqueues synchronously.

**Stage 2 — our queue.** `EnqueueRequest`: read the file range (`ReadFile` with an `OVERLAPPED` offset, or
`SetFilePointerEx` + `ReadFile`) straight into the request's destination address; memory-sourced requests
become a `memcpy`; honour `CancellationTag` best-effort; `Submit`/`Close` are no-ops because work is already
done; `Query` reports the descriptor back. Destination is validated by the weave's memory registry so a
request into an unmapped title address is logged, not silently written (the game asserts on its own mistakes,
we do not paper over them).

Why our own queue instead of the PC `IDStorageQueue`: (a) the request structure differs (the console
`DSTORAGE_REQUEST` carries `File*`/`FileOffset`, `SourceSize`, `IntermediateSize`, `DestinationSize` and a
swizzle/BCPACK option word, the PC one addresses D3D12 resources), (b) the console queue has
`EnqueueStatus`/`EnqueueSignal` slots the PC one does not have in that position, (c) a synchronous read has no
completion state to poll, which is exactly what the game's capacity-1 status array expects.

**Not** proposed: handing the game the PC factory object as-is (wrong vtable, wrong IID), or emulating the
console staging buffer. Neither is needed and the first is undefined behaviour.

## 9. Unknowns / next measurements (need a boot, i.e. ExCorvus's word)

- **U** the concrete paths that reach `OpenFile`. The strings around the device resolver are console
  mount-style prefixes; on PC the game's mount table has to point at the read-only game folder. This is the
  same problem class as the rest of the file layer, and it is the first thing a boot with the stage-1 wrapper
  should log (path, offset, size, destination).
- **U** whether the package files are opened once per `.rpf` or per member (the descriptor has no "member"
  notion, so the RPF offsets are expected to arrive as `FileOffset`).
- **U** the exact console vtable positions we did not observe (factory `+0x18`/`+0x30`/`+0x38`/`+0x48`,
  queue `+0x20`…`+0x38`): our wrapper still has to answer them, and the honest answer for an unused slot is
  `E_NOTIMPL` logged once, like `d3d12_xs` does.
- **U** whether the trailing descriptor field means auto-submit on or off; our queue is synchronous, so it
  does not matter to us, but it matters if we ever delegate to the PC queue.
- **U** whether any request ever sets a decompression or swizzle option. None of the sampled builders set one;
  a boot log of the options word settles it.
## 9. Corrections of 2026-11-29 (read again in the executable, and checked against the weave's run logs)

The sections above were written on 2026-11-25 from the builders sampled then. Three of their statements do not
hold:

- **Section 4, the options word.** The archive-piece builder fn 0x28c9960 sets bit 0 of the options when the
  piece's kind is 3: such a piece is to be decoded (zlib) on its way to the destination. The weave's logs agree:
  of the 4,199 pieces of the first loading batches every one carries option 1 (FINDINGS 2026-11-29). `0x400000`
  is still "the source is memory". A third builder, fn 0x4ffd520 (resource ranges, the device object's method
  +0x228), builds a richer request: bit 0 from the descriptor, further kind bits, and `0x200000` when the
  destination lies in the graphics view - then `+0x08` is the address of the program's own page-table entry and
  `+0x10` the place inside the 64 KiB page. No run has met that third shape yet; the weave refuses it and says so.
- **Section 6, "no explicit Submit".** fn 0xe88f0 (the storage device object's method +0x240) writes the status
  entry (queue method +0x20) and then calls queue method +0x30 with no further argument; by the public queue
  order (EnqueueRequest, EnqueueStatus, EnqueueSignal, Submit, CancelRequestsWithTag, Close) that is `Submit`
  (inference from the order; its result is not looked at). The weave's log line "queue method +0x30 not
  recognised" is this call. The waiting is done by fn 0xe8960 (blocking, `Sleep(1)`) and fn 0x4f65820 (not
  blocking); both ask only `IsComplete` of the status array, never the result code.
- **Section 7, "nothing is decompressed".** The weave decodes option-1 pieces with its own zlib decoder
  (`weave/inflate.cpp`), into its own memory, and hands the decoded bytes over in one copy (FINDINGS 2026-11-29,
  "the loading minute").

The storage device object's own methods, as read (method table 0x62fc550): +0x210 make a queue context
(fn 0x28c9460), +0x218 destroy, +0x220 enqueue one piece (fn 0x28c9680), +0x228 enqueue a resource range
(fn 0x28c9730, body fn 0x4ffd520), +0x230 enqueue a list of pieces (fn 0x28c97c0), +0x240 status entry and
submit (fn 0xe88f0), +0x248 wait (fn 0xe8960), +0x260 ask without waiting (fn 0x4f65820). The shader pieces of
loading come through fn 0x314330 -> fn 0x1330560 (at most 0xfff pieces a batch) -> fn 0x13307e0 -> fn 0x28cfa70
(one global queue context) and arrive in five batches of 42, 6, 1, 474 and 3,676 requests, as the weave's logs
show. The program's design expects the work to go on in the background after Submit; the weave carries each
request out when it is enqueued, which is the same result for a caller that waits, and could change the order
in which separately requested files become ready for a caller that only asks (the streaming worker,
fn 0x2a8bfc0): not measured.

## 10. The third shape carried out (2026-11-30 evening)

- **Where the program stopped.** The six port starts of 2026-11-30 from 19:19 to 19:40 ended at the breakpoint of
  the resource-range builder fn 0x4ffd520 at image+0x4ffd879. The builder walks the archive's table of pieces
  (8-byte entries: start in 4 KiB units in bits 30 to 51, the kind of packing in bits 26 to 29, the place in the
  file in the low 24 bits times 256, the padding at the end in the top 12 bits) and stops the program itself when
  the range asked does not fit: at 0x4ffd879 when a packed piece is asked for less than its whole. In every start: a
  range of 4 KiB from the start of a packed piece of 16 KiB (first misread here as 8 KiB together with the whole
  packed piece of 4 KiB before it, which was a request of its own; corrected from the program's own crash dumps,
  FINDINGS 2026-11-30 "where the length of the range at the stop comes from"). The stop comes before any request for
  that range; the result of the request before is not looked at there. The range's length is the graphics device's
  answer to "how much memory does this texture need" with the arrangement left to the device, which the weave gives
  as plain rows (same entry).
- **The destination by page-table entry.** When the destination lies in the graphics-only view and its page is
  mapped, fn 0x4ffd8c0 gives the address of the program's own entry for that 64 KiB page (a table of one entry per
  page of the view, beside the table of the page record's state), and the request carries option 0x200000, that
  address at +0x08 and the destination's low 16 bits (the place in the page) at +0x10. The program writes each entry
  (code at image+0x55aa6a0, and the same in its page mapper fn 0xf2c470) as the number of the physical page it maps
  there times 16: the form in which the memory library hands out physical pages (XMemAllocatePhysicalPages). On the
  console the storage engine writes into the memory the entries name.
- **Since 2026-11-30 evening** the weave carries such requests out, plain or zlib (options 0x200000 and 0x200001):
  the storage library reads (and decodes) the bytes and the memory library writes them into the physical pages the
  entries name, from the place in the first page on into the next (whiwhi_xmem_write_pages); every range the pages
  are mapped into shows them. The other kinds of packing (option bits from the kinds 1 to 7 and 9 to 13) stay
  refused: how they are coded is not known.

## 11. Microsoft's DirectStorage for Windows answers (2026-12-03)

ExCorvus, 2026-12-03: "the console just using directstorage with different destinations. so direct storage has to
directly inhale it." Since then `weave/xcrdapi.cpp` hands the program's DirectStorage to Microsoft's DirectStorage for
Windows 1.4.0 (`dstorage.dll` and `dstoragecore.dll` beside the program, Microsoft's NuGet package
`Microsoft.Direct3D.DirectStorage`), and its own factory, file, status array, queue and I/O ring reads are gone.

- **Checked against the real piece first.** Microsoft's two libraries, its header and its metadata hold none of the
  program's four names (factory, file, status array, queue); they hold Microsoft's factory name. So the five
  differences of FINDINGS 2026-12-03 ("the program's DirectStorage beside Microsoft's DirectStorage for Windows, call by
  call") are real, and they are said in Microsoft's words; nothing else is in between.
- **Microsoft's own objects:** the files (factory +0x20, the console's drive G: being the installation's folder) and
  the status arrays (+0x28). The program's EnqueueStatus, Submit and Close, and every other place of the queue after
  +0x18, go to Microsoft's queue as they are.
- **Said in Microsoft's words:** the names; factory +0x40 is Microsoft's SetStagingBufferSize (+0x38 there); +0x50
  (and +0x18) is Microsoft's CreateQueue, with the description's last field, 1, as no device (Microsoft's queue takes
  none when every destination is memory); queue +0x18 takes the console's 0x40-byte record and gives Microsoft its
  `DSTORAGE_REQUEST` (104 bytes): the same file, place and size, the destination as memory, the record's +0x38 as the
  cancellation tag. With option bit 22 the source is memory (+0x20, +0x30 its size), not seen in a run.
- **Plain bytes** go straight into the program's memory; into pages its entries name, when every entry is filled at
  the program's EnqueueRequest, straight into the pages (one piece per run of pages that lie side by side in memory).
- **The console hardware's part** goes through Microsoft's place for a program's own decoding
  (`IDStorageCustomDecompressionQueue`, format 0x80): Microsoft reads the bytes and hands them over; the library
  unpacks zlib, then BCPack (whiwhi_bcpack.dll), and writes into the program's memory, or into the pages the entries
  name when the bytes are there (waiting while the program has not named one yet). Each is answered with what happened:
  success, a failure, or "not yet" (E_NOTIMPL) for swizzle and a source in physical pages, which are not carried out.
  Microsoft's status array then tells the program.
- **Written down:** which file each OpenFile opened (up to 64), the first failure Microsoft reports on a queue, and
  each kind of failure or "not yet" of the hardware's part (failures up to sixteen times). No line per request.
- **Test** (`weave/tests/test_xcrdapi.cpp`, against Microsoft's libraries beside it): a plain read and a zlib piece into
  memory; bytes that are no zlib stream and a swizzle mode leave the destination alone and fail their status; pages
  named before the request, pages named after it, a page named only after the bytes are there, and a place outside a
  page.
