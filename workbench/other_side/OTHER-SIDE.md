# The other side of the wall: from the program's start and loading toward the user-interface fault

Read-only helper result, 2026-11-29. Everything marked MEASURED was read in the program file (addresses are
offsets from the image base) or in the log of run-20261129-143652 (said where). INFERRED = my conclusion, the
basis is named. NOT READ = not looked at. Nothing was run, nothing outside this folder was written. Raw listings
and scripts are in this folder (Temp\opencode\other_side\: fn_*.txt, walk_*.txt, refs_*.txt, vt_*.txt).

## 1. In plain words

- The long start is the program reading its shader database through the storage library, in a few big batches.
- After each batch the program says "go" and then stands still until the library says "done".
- Between two pieces the program itself does almost nothing. Its own work per piece is not where time goes.
- The call our library does not recognise is that "go" (public name: Submit). It carries nothing with it.
- The program is built for a library that works in the background; ours does each piece at once.
- For the shader database that changes nothing for the program. For files streamed in later it can change which file is ready first.
- Not decided yet: whether the long minute is inside our library or in the program sorting the database afterwards. One time stamp in the log decides it.
- A user-interface movie comes in through the streaming system and is handed over from memory.
- The program tells the movie part to finish loading before it answers. So "its content is still arriving" does not fit the code.
- What the program does not wait for: other movies this movie takes parts from. Streaming only knows one helper per movie, its texture set.
- Parts from other movies are looked up by name, among the movies that are ready at that moment. A movie that comes later is not found.
- That is the one place on this road where order and time decide something. I found no direct link from the shader loading to the empty movie.
- Both copies of the host movie give the same empty answer, so the cause sits in how the movie was made ready, not in one unlucky moment.
- Ahead on the road: a request shape our library would refuse today (pieces going straight into graphics memory). No run has met it yet.

## 2. Question A - the program's side of the storage stretch

### A.1 Who calls EnqueueRequest, the loop, the thread

- MEASURED: the storage device is one object with a long method table at 0x62fc550 (this is the table
  xcrdapi-dstorage.md calls "the manager"). Its storage methods: +0x210 fn 0x28c9460 (make a queue context),
  +0x218 fn 0x28c9610 (destroy), +0x220 fn 0x28c9680 (enqueue one piece), +0x228 fn 0x28c9730 (enqueue a
  resource range, body fn 0x4ffd520), +0x230 fn 0x28c97c0 (enqueue a list of pieces), +0x240 fn 0xe88f0
  (status entry + submit), +0x248 fn 0xe8960 (wait until complete, blocking), +0x260 fn 0x4f65820 (ask whether
  complete, not blocking).
- MEASURED: EnqueueRequest (queue method +0x18) is called at three places only in this device: 0x28c9a0b
  (fn 0x28c9960, the builder for archive pieces) and 0x4ffd76f / 0x4ffd825 (fn 0x4ffd520, the builder for
  resource ranges).
- MEASURED: the shader archive pieces come through this chain: fn 0x314330 (the packed archive's "read N bytes of
  an entry" method; pointer in a method table at 0x62fd4d0; also called by fn 0x28cd3b0) -> fn 0x1330560 (walks
  the entry's piece table, collects whole pieces that fit the read, at most 0xfff pieces per batch) ->
  fn 0x13307e0 (one batch) -> fn 0x28cfa70 (takes the lock at 0x79f6d80, calls device +0x230 with the ONE global
  queue context kept at 0x79f6d70) -> fn 0x28c97c0 (the loop over the pieces) -> fn 0x28c9680 -> fn 0x28c9960 ->
  EnqueueRequest. Directly after fn 0x28cfa70 returns, fn 0x13307e0 calls fn 0x4f657a0 (submit and wait, A.3).
  A piece that is not whole goes another way (fn 0x13308e0, through a 64 KiB buffer; NOT READ further).
- MEASURED: what the program itself does between two requests (fn 0x28c97c0 loop body + fn 0x28c9680 +
  fn 0x28c9960): unpack the piece's 64-bit descriptor (fn 0x550db40: sizes and kind), add up the running
  destination offset, and only when the destination lies inside the graphics view: look up its page run
  (fn 0x4ffd8c0, fn 0x4ffd920), take the page lock at 0x71bfad8 and add one reference per page (fn 0x4f21b40 ->
  fn 0x931e0), remember the page run in the context (+0x28 cursor). No hashing, no allocation, no wait, no sleep.
  A few dozen instructions per piece.
- INFERRED (from that): if a run's counters show much time "between one request's end and the next request" inside
  a batch, it is not the program's work on a piece; the only thing that can wait there is the page lock 0x71bfad8
  (another thread holding it), and only for destinations in the graphics view.
- MEASURED (run log, lines 525-565): the shader stretch is FIVE batches on one queue: 42, 6, 1, 474 and 3,676
  requests (status entry written after 42 / 48 / 49 / 523 / 4,199), each followed by the +0x30 call and one
  IsComplete(0). Not one batch of 4,199.
- MEASURED: who reads the database: fn 0x374f2d0 (opens a watch scope, A.4) -> fn 0x2499630 (text "fxdb"): asks the
  file's size (device method +0x98), allocates a buffer of the WHOLE size (fn 0x5cac7f0) and reads the whole file
  into it with ONE read call (fn 0x5cd3d50 -> device +0x50), then takes everything from that buffer
  (fn 0x51d2260 is the buffered take). INFERRED: the batch of 3,676 pieces (about 240 MB) is this one read; the
  four smaller batches are other whole-file reads before it (which files: NOT READ).
- Thread: MEASURED chain upward: fn 0x374f2d0 <- fn 0x1eb9fd0 (graphics set-up, 2,129 bytes) <- fn 0x593bd40 <-
  fn 0x3750ce0 <- named only by an address load at 0x5b4333e in fn 0x5b43330. NOT READ: what fn 0x5b43330 registers
  it with, so the kind of thread is not established from the file (INFERRED: a start-up step, not a worker job;
  the run log could say by thread number).

### A.2 What a request looks like (the contradiction between the weave's comment and the map document)

Both are right, for different fields; neither is complete.
- MEASURED, fn 0x28c9960 (archive pieces; request zeroed, 0x40 bytes): +0x00 options = (0x400000 when the source
  is memory, else 0) OR 1 when the piece's kind is 3 (0x28c99d5-0x28c99e8; the kind is the top two bits of the
  piece descriptor, fn 0x550db40). +0x08 destination (base + offset). +0x18 destination bytes (for kind 3 the
  unpacked size, else the stored size). +0x20 the file object (file source) or the source ADDRESS (memory source).
  +0x28 the file offset (file source only). +0x30 source bytes. So "1 = decode" (weave comment) and "0x400000 =
  memory source" (map document) both exist; "never decompression" in the map document is wrong: the `or` of the
  kind bit was missed. INFERRED: kind 3 = zlib (from the runs: all such pieces decoded as zlib).
- MEASURED, fn 0x4ffd520 (resource ranges; reached through device +0x228 = fn 0x28c9730; used by fn 0x28cedb0 for
  16-byte headers and, INFERRED from its shape, by the streaming system for resource pages). Two shapes:
  (a) no piece table: plain reads cut into pieces of at most 0x8000000 bytes: options 0, plain destination
  address, +0x18 = +0x30 = size, +0x28 offset.
  (b) with a piece table (8-byte descriptors): options = bit 0 from descriptor bit 29, plus (k x 2) for a 4-bit
  kind k below 8, or for k = 9..13 one of 0x20 / 0x40 / 0x60 / 0x80 (jump table at 0x6751520, cases at
  0x4ffd882-0x4ffd8a8), plus 0x200000 when the destination lies in the graphics view. In that last case +0x08 is
  NOT the destination address but the address of the program's page-table entry for it (fn 0x4ffd8c0 ->
  fn 0x4ffd900, table at 0x71bfb10), and +0x10 holds the low 16 bits of the address (the place inside the
  64 KiB page).
- MEASURED (run log): no request was refused in run-20261129-143652 (no "NOT carried out" line), so shape (b)
  with other option bits or with 0x200000 has not been met before the fault. weave/xcrdapi.cpp refuses every
  option other than 0 and 1 and every non-zero +0x10: when resources are streamed into graphics memory this
  shape will come. INFERRED: 0x200000 = "the destination is given as pages" (public knowledge, from memory: the
  console request options have a field of that meaning; its bit position is not something I can vouch for).

### A.3 After enqueuing: +0x20, +0x30, waiting, completion

- MEASURED, fn 0xe88f0 (device +0x240; holds return address 0xe8950; arguments: device, context): first it
  carries out the context's waiting page mappings, if there are any (list at +0x38; the small piece at 0xf2c460
  goes on into the page mapper fn 0xf2c470 of MAP.md 1.3; the list is filled by device +0x250 = fn 0x28c9910 ->
  fn 0xf7c20); if the count of open requests (+0x64) is zero it then only sets the "submitted" byte (+0x78) and
  returns. Otherwise: for every page run remembered for this
  batch (+0x70, count +0x6c) it raises a per-page counter (fn 0x4f65910 with 1: `lock inc` of a byte in the table
  at [0x71bfab0]); then queue +0x20 with (queue, the status array from +0x30, index 0); then +0x64 is raised by
  one; then queue +0x30 with NO argument but the queue itself; then byte +0x78 = 1; returns 1.
- MEASURED: so the "(0x7ffffffffffffffc, 0)" in our log are not arguments: rdx and r8 are simply what the call
  before left in the registers. The result of +0x30 is not looked at (nothing reads eax after 0xe894d).
- INFERRED: +0x30 is Submit. Basis: a call with no argument directly after the status entry, result ignored; and
  the three measured places (+0x18 request, +0x20 status array + index, +0x40 no argument at teardown in
  fn 0x28c9610) all fit the PUBLIC order of the PC queue: EnqueueRequest, EnqueueStatus, EnqueueSignal, Submit,
  CancelRequestsWithTag, Close (public knowledge, from memory), which puts Submit at +0x30 and Close at +0x40.
- MEASURED, waiting, two forms:
  fn 0xe8960 (device +0x248, blocking): loop { if byte +0x78 is 1 and (count +0x64 is 0 or status array method
  +0x18 with index 0 answers non-zero) -> done; else Sleep(1) (0x92eca0 is the Sleep import) }.
  fn 0x4f65820 (device +0x260, not blocking): the same test once; answers 0 when not submitted or not complete.
  On "done" both do the same: lower the per-page counters again (fn 0x4f65910 with 0), empty the page-run list,
  give back the per-page references taken at enqueue (fn 0x4f658c0 -> fn 0xe8890), set +0x64 = 0 (the blocking
  form also clears +0x78).
- MEASURED: only IsComplete (status array +0x18) is asked. Neither wait form asks for the result code (+0x20), so
  a failed batch looks the same as a good one at this place. NOT READ: whether anything else asks for it.
- MEASURED, the shader path's wait, fn 0x4f657a0: takes the lock 0x79f6d80; device +0x240 (status + submit) on the
  global context; then a loop of device +0x260 with only a `pause` between two tries (a spin, no sleep, no event);
  then device +0x248 once; unlock. Callers: fn 0x13307e0 (above) and fn 0x28cda50 (reads the 16-byte headers of a
  list of entries).
- Does the design expect the work to happen elsewhere? MEASURED signs that it does: the "submitted" byte, the
  two wait forms, a status array, batches cut at 0xfff for a queue made with room 0x1000 (+0x3f), and the page
  counters that are raised at submit and lowered at completion (they guard pages while someone else writes).
  But on the shader path the asking thread does nothing else meanwhile: it spins on the spot, holding the lock.
- What would be different if requests completed later instead of inside the call: for the shader path nothing
  in the program's logic (it waits right there). For queue contexts that are polled without blocking (device
  +0x260; the streaming worker fn 0x2a8bfc0 calls +0x260, +0x248 and +0x218 - NOT READ beyond that) the caller
  would go on with other work and take results later, so the order in which separately requested files become
  ready could differ from ours, where every file is ready the moment it is asked for. INFERRED.
- One thing our library does in another order than the design: it writes the destination at EnqueueRequest
  time, which is before fn 0xe88f0 raises the per-page counters. MEASURED that a reference per page is already
  taken before the request is enqueued (fn 0x4f21b40 in fn 0x28c9680 / fn 0x28c9730), so I see no harm; NOT READ
  who else looks at the counter table [0x71bfab0].

### A.4 The watch scope around this loading, and what else is inside it

- MEASURED: fn 0x374f2d0 is one of the eleven scope callers of MAP.md 4.4. Body: open scope (fn 0xb5b6b0); set a
  path (fn 0x715730); store a do-nothing function (0x4380) as the progress callback at 0x8fcf918; fn 0x2499630
  (the database, below; a failure is a breakpoint at 0x374f361); two flag bytes set (fn 0x5eb2e60, fn 0x5eb2e50);
  fn 0x938790(4, 0); close scope (fn 0xb5b6f0).
- MEASURED: fn 0x938790 -> fn 0x248e070, itself a scope caller (nested scope; it builds hash tables; texts
  "invalid hash bucket count"), plus fn 0x248dc70, fn 0x58044a0, fn 0x5a161e0, fn 0x248d9b0, fn 0x248dc30 (NOT READ).
- INFERRED: the scope of the run (open 3.2 s, closed 61.1 s, count 1 all the time) is fn 0x374f2d0's; the log's
  reader samples, so the short nested one need not show.
- MEASURED, what fn 0x2499630 does after the whole-file read, all from memory: checks the file's 4-byte mark;
  reads a parameter block and processes it (fn 0xf9ffa0); six lists (fn 0x2499e50, 0x2499f40, 0x249a030,
  0x249a120, 0x249a210, 0x249a300): for each element a name, a size, and a program object made from the bytes
  (lists one to five: fn 0x247f590 - allocation from a pool via fn 0x247fc20 -> fn 0x4fac3c0, copy; list six:
  fn 0x247cfb0); then, under the lock 0x760af90, a count and a loop over effects: name, hash look-up, fn 0x247b6c0
  (the effect loader known from INDEX.md), fn 0x247c8c0.
- MEASURED: fn 0x247cfb0 (list six and the effect loader) -> fn 0xf9f650 queues a job whose function is
  fn 0x247fd00 -> fn 0x247fd30 -> fn 0x2480050; those are exactly the frames of the first compute pipeline
  requests in the run log (0x24800db 0x247fe2a 0x247fd11 0x221c29c 0x2215eca), on a worker thread
  (fn 0x221c1f0 under the thread trampoline fn 0x2215ea0).
- NOT DECIDED (important): where the 55 s go. The log has no time stamp on storage lines. Reading one: the
  3,676 requests take that long inside our library. Reading two: the batch is quick, and the silent stretch is
  the program's own work on lists one to five (thousands of allocations and copies, nothing that the weave
  writes a line for) until list six starts the compute jobs that appear right after in the log. The code allows
  both. See section 5, measurement M1.

## 3. Question B - from loading toward the user-interface movie

### B.1 Where a movie's bytes come from and who says "loaded"

- MEASURED: fn 0x4e7ac10 (the "loaded" test) reads a handle word: when bit 30 is set it answers yes at once;
  otherwise it takes the index (low 28 bits) and tests one bit in a bit table at [streaming manager + 0x16850]
  (manager from fn 0x4d9eda0); on yes it also sets bit 30 in the handle.
- MEASURED: that bit is written in ONE function only, fn 0x54bd9c0 (set at 0x54bda6e and 0x54bdcba, cleared at
  0x54bdbb3 and 0x54bddf9). Its callers: fn 0x9d9750 (sets), fn 0xe9520, fn 0x258ca80 and fn 0x2590e60 (these
  three clear after the module's "remove" method +0x50). So "loaded" is declared by the streaming system itself.
- MEASURED: user-interface movies are objects of a streaming module the program itself names "ScaleformStore":
  object at 0xab42f70, made by fn 0x5c6c4c0, final method table 0x65689a0 (written by fn 0x5c6c480), pool
  records by index (fn 0x3b530). Its "place" method (+0x18) is fn 0x4033bd0, called from the streaming system at
  0x2593e8e in fn 0x2593560 (reached from fn 0x2592c50; who runs fn 0x2592c50: NOT READ - no direct caller, no
  pointer found).
- MEASURED, fn 0x4033bd0 (place): the bytes are already in memory (address and size come in a small record). It
  writes a name of the form "memory:$<address>,<size>,0:str:<store index>(<streaming index>)" into the pool
  record at +0x14 (fn 0x14e7eb0, format text at 0x677cd6d), asks the user-interface loader for a movie
  definition under that name (fn 0x5a99d30 -> fn 0x5a99d60 -> fn 0x1d16b00) with flags = [[store+0xb8]+0x18] OR
  0x80001, stores the definition in the record at +8, and stops at a breakpoint (0x4033ca4) if there is none.
  This is the name seen in the run's memory ("...314641,0:str:00049(...)" = store index 49).
  One condition in front (0x4033bf3): when the pool record's first word is empty, place returns without making
  anything. NOT READ: who fills that first word.
- INFERRED: the bytes reach memory through the streaming system's own reads, i.e. the storage queue's resource
  shape of A.2 (fn 0x4ffd520) or plain reads; I did not read the streaming reader itself (fn 0x2593560 is 3,978
  bytes; only the place call and the two "is my dependency loaded" tests at 0x25936ec and 0x2593d82 were read).
- MEASURED: before placing, fn 0x2593560 tests the "loaded" bit of the object's dependencies and leaves when one
  is missing. A movie's dependency list (module method +0xa0 = fn 0x4033cc0 -> fn 0x4033d20) is at most ONE
  index, in the module whose number is kept at 0xab42e90. That module is the one the program names "TxdStore"
  (object at 0xab42e88, fn 0x1dc8660): the movie's texture set. No other movie is ever in that list.

### B.2 What must have happened between "loaded" and a root with a script object, as far as the program shows

- MEASURED, the loader call fn 0x1d16b00 (texts "Loader failed to open", "Failed to load SWF file", and in
  fn 0x18a1b20 "Failed to bind SWF file"): with flag bit 0 set, the loading task is run on the calling thread
  (0x1d16cbb: bit 0 -> direct call of the task's method +8) instead of being handed to the task object at
  [state+0x28] (fn 0x3176010); the same for the second (binding) task at 0x1d16d8d (bits 0x11). The program always
  sets bit 0 (the OR with 0x80001). So when place returns, the movie's own data is loaded and bound, on the
  placing thread, before the streaming system can call it "loaded". The candidate "its content is brought by
  another thread and is not complete" does not fit this path.
- MEASURED, fn 0x590d60 (the movie start, state 0): it tests only its OWN entry: index valid (fn 0x1723240), the
  "loaded" bit (fn 0x4e7ac10 on entry+4), a definition present (fn 0x1722f80: pool record, word +8). Then
  fn 0x40420f0. No other entry, no imported movie, no font library, no frame count is tested on this path.
- MEASURED: an entry is 12 bytes {name hash, streaming handle, flags} (fn 0x1b95820), kept in a sorted list of
  the user-interface loader object ([0x999aba8] + 0x60, count +0x68, 24 bytes per record) under the lock
  0x999a0f8 (fn 0x59dd40). fn 0x59dd40 also issues the streaming request (fn 0x20a8e60) and writes the
  dependency index into the movie's store record at +0x10 (fn 0x5810100; the index comes from fn 0x4f66800 and
  fn 0x4033d60, NOT READ; that it means the texture set follows from fn 0x4033d20 reading the same word). Only when the entry's flag bit 0 is set and the movie is
  not loaded yet does it block right there in the engine's run loop (fn 0x1c82b20) until things are in;
  otherwise the start is left to the state machine.
- MEASURED, how a movie finds parts in OTHER movies - the program's own name translator fn 0x1a30040 (a state
  object of the loader, class 0x62f3380, installed by fn 0x5b3a660 as state kind 0xd with the text
  "_xboxseriesx"; the same function installs state kind 0x15 with the text "font_lib_efigs.swf"): for a name
  asked for, it (1) turns "gamepad_icons.gfx" into "gamepad_icons" + that suffix + ".gfx"; (2) fn 0x1a30100 ->
  fn 0x1a30210 walks the loader's entry list and fn 0x1a302a0 compares each entry's name with the asked name;
  on a match it takes the store record of that entry and answers with the text at record+0x14, i.e. the
  "memory:..." name; (3) no match: a path-style answer (fn 0x1a30310, NOT READ further).
- INFERRED (the point of all this): record+0x14 is written only by place (fn 0x4033bd0); a fresh record is
  zeroed (fn 0x198d210 clears 0x110 bytes from +8). So when movie A is being placed and asks for movie B, B is
  found only if B has an entry in the list AND has itself been placed before. If B has an entry but is not
  placed yet, the translator answers with B's still empty name; if B has no entry, the path-style answer. The
  streaming system cannot prevent this: it does not know that A needs B (B.1, last line). I found no program
  code on the path fn 0x59dd40 -> fn 0x590d60 -> fn 0x40420f0 that orders movies among themselves or re-binds
  a movie later.
- MEASURED in the earlier run notes (fault_161b994.md, step 5): on the host movie hangs the name
  "memory:...777092,0:str:00047(...)" beside "input_icons". INFERRED: for input_icons the translator did
  answer with a filled name, so input_icons was placed before generic_movie was bound in that run. Which other
  names generic_movie asks for is in the movie file, which I did not read.
- MEASURED in the earlier run notes (step 4): two owners of the same movie both have a root answer "null". INFERRED:
  both instances come from one definition (one store record), so the cause is in the definition as it was bound,
  or in what both get at creation - not in the timing of one instance's first step.
- NOT READ: what the middleware's first step needs to give the main timeline a script object. That is its inner
  machinery.

### B.3 Things on these paths that depend on time or on another thread

- The order in which separately requested movies (and a movie's texture set) are placed: decided by when their
  bytes are in, per streaming request. Parts from another movie resolve only against what is placed at that
  moment (B.2). This is the dependency on order I can show in the program's own code.
- fn 0x59dd40 can block the creating thread in the run loop (fn 0x1c82b20) while it holds the lock 0x999a0f8; the
  translator on the placing thread takes the same lock (fn 0x1a30210). MEASURED both; whether they ever meet:
  NOT READ.
- fn 0x530df70 (the state machine of the screen object that owns the movie's component; it builds the flags
  0x86 seen in the run at component+0xcc and sets the manager's "current component" through fn 0x59cab0): state 0
  -> 1 when the component is made, 1 -> 2 when the component's state (+0xd0) is 1, i.e. after fn 0x40420f0 ran.
  It tests states, not time.
- The "loaded" bit and handle bit 30 are written with locked instructions by whichever thread runs the streaming
  step; the user-interface job (worker fn 0x2a81170 -> fn 0x530d380) only reads them.
- No frame count and no timer on the path fn 0x590d60 -> fn 0x40420f0 -> fn 0x124a200. The root is asked once.

## 4. What was already known, and what I found different from our documents

Already known (looked up first): the one import and the factory (xcrdapi-dstorage.md 1-3); the queue context of
0x80 bytes and fn 0x28c9960 as the builder (4); up to 16 contexts of room 0x1000 and one of 0x100 per streaming
worker (7); the request layout "read off a run" with options 0 / 1 (weave/xcrdapi.cpp, FINDINGS 2026-11-26 line
~671); the +0x30 call "from image+0xe894a, what it is has not been read" (FINDINGS same entry); the watchdog,
its scope functions and the eleven scope callers without their meaning (MAP.md 4); the loading stretch as
measured (loading_time.md); the whole user-interface reading from the fault inward, steps 1-10
(fault_161b994.md), including fn 0x590d60, fn 0x40420f0, fn 0x1722dd0, the "_root" answer and the names in memory.

Different or new:
1. xcrdapi-dstorage.md 6 says no Submit call exists and guesses a console method order with Submit before
   EnqueueStatus. MEASURED: the submit call is at 0xe894d in fn 0xe88f0 (outside the address range the document
   searched, but in the device's own table at +0x240); the measured shapes fit the public PC order. The
   weave's log text "queue method +0x30 called with (..., 0x7ffffffffffffffc, 0)" shows register leftovers.
2. Same document, 6, "the polling site was not located": it is fn 0xe8960 (blocking, Sleep(1)) and fn 0x4f65820
   (not blocking); the status array method at +0x18 is used as a yes/no answer with index 0, which confirms
   IsComplete at +0x18. The result code is not asked there.
3. Same document, 4, "options 0 or 0x400000, never decompression": bit 0 is set for piece kind 3 (A.2). And the
   weave comment's "+0x20 the file object" is a memory address for memory-sourced requests.
4. A third request shape exists (fn 0x4ffd520): more option bits, and with 0x200000 a destination given as the
   program's page-table entry plus a 16-bit place at +0x10. The weave refuses it today; not met in a run yet.
5. loading_time.md: "the program enqueues all and submits once" - MEASURED five batches, each submitted and
   waited for with a spin; the per-piece work of the program is tiny.
6. MAP.md 4.4, "U each one's exact operation": fn 0x374f2d0 is the shader database load ("fxdb"); fn 0x248e070 is
   nested inside it through fn 0x938790.
7. fault_161b994.md step 3 lists "content comes in on another thread and is not complete" as a candidate: the
   program asks for completion before the definition is returned (flag bit 0, B.2). Its "loaded" is the
   streaming bit of B.1, and a movie's only declared dependency is its texture set.
8. New on the user-interface side: the store's name in the program ("ScaleformStore"), its place function, the
   name translator with the platform suffix "_xboxseriesx", the default font library name as a loader state, and
   that parts from other movies are found by name among already placed movies.

## 5. Where the two sides could meet

- Place 1 - order of placing. fn 0x4033bd0 (place, writes record+0x14) against fn 0x1a302a0 (reads record+0x14 for
  another movie's request). Condition for a good binding of movie A: every movie A takes parts from has an entry
  in the list at [0x999aba8]+0x60 and was placed earlier. Our storage library makes every request complete at
  once, so the placing order in our runs follows the asking order alone; with a library that works in the
  background it follows completion. Whether that changes anything for generic_movie is not known.
- Place 2 - the texture set. A movie is placed only after its TxdStore object is "loaded" (tests at 0x25936ec,
  0x2593d82). Placing a texture set goes through the graphics side that the weave answers (INDEX.md: texture
  views for file textures unanswered). If that object is placed incompletely, the movie still becomes "loaded".
  NOT READ: the TxdStore place function.
- Place 3 - the loader's states at fn 0x5b3a660: the suffix text and the font library name are fixed in the
  program; they do not come from a system answer. The device type or a system text does not enter here.
  (This answers the earlier question whether a renamed console tag is asked from the system at this place: at
  this place, no.)
- Place 4 - the two instances with the same answer (fault notes step 4) point at the definition, i.e. at what
  happened inside fn 0x4033bd0 -> fn 0x1d16b00 for store record 49, on the placing thread, some time before the
  fault.

Candidates for ONE measurement in a run (described only, not built):
- M1 (decides the 55 s question, storage side): put the process time on the lines the storage library already
  writes for "status entry written" and "IsComplete", and on the first compute pipeline request. If the status
  entry after 4,199 requests comes within a few seconds of the one after 523, the storage answer is quick and
  the long silence is the program's own work on the database (lists one to five in fn 0x2499630, A.4). If it
  comes shortly before the scope closes, the time is inside the batch, and the counters already built
  (inside the library against between requests) say which part.
- M2 (decides Place 1, user-interface side), read-only at the fault like the existing look at the host movie:
  walk the loader's entry list ([image+0x999aba8]+0x60, count as 16 bits at +0x68, records of 24 bytes: hash,
  entry pointer, counter pointer); for each entry read its three words (hash, handle, flags), from the handle
  the store index, from the pool at image+0xab42f70 the record: word +8 (definition there or not), the dependency
  index at +0x10, and the text at +0x14. This shows which movies were requested, which are placed, and each
  one's own memory name; compared with the names that hang on the host movie it shows whether the host asked for
  a movie that has an entry but an empty name, or for one with no entry at all.
- M3 (order, if M2 leaves it open): in a measuring run let the storage library write one line per request after
  the loading scope has closed (file, offset, both sizes, thread, process time). The movies' sizes are in their
  memory names (314,641 and 777,092 bytes), so their arrival order can be read off.

## 6. Where reading stopped and why

- The loop that gives the 3,676 batch its bytes is read to the end on the program's side; what happens inside
  our library per request was not my task (weave/inflate.cpp looked at briefly: one table of 32,768 entries per
  code set, rebuilt per block; nothing that explains milliseconds per piece by itself - INFERRED, not measured).
- fn 0x5b43330 (what start-up list fn 0x3750ce0 is put in) not read: the thread kind of the database load is
  therefore inferred only.
- The four smaller batches before the big one: which files they are was not read.
- The streaming system (fn 0x2592c50, fn 0x2593560, fn 0xe9520, fn 0x9d9750, the worker fn 0x2a8bfc0 and its queue
  contexts) was read only at the places named: the place call, the dependency tests, the bit writes. Who runs it,
  how it reads resource bytes, and where exactly "loaded" follows place were not read: it is large and has no
  names, and the two questions could be answered without it.
- fn 0x1d16b00 was read only for what flag bits 0 and 4 do. What the word at [[loader state]+0x48] is (it forces
  bits 0x11 when present, 0x1d16b55-0x1d16b63) and what bit 0x80000 and the bits from [[store+0xb8]+0x18] do: not
  read.
- The path-style answer of the translator (fn 0x1a30310) and the file opener behind it (fn 0x1621ae0 and
  fn 0x59feb00 know the names "memory:" and "growbuffer:") were not read: where a name that matches no entry is
  opened from.
- Reading stopped at the middleware's first step (the methods fn 0x40420f0 calls on the movie, and how a main
  timeline gets its script object): machine code without names, endless branching, and the middleware's own
  documentation is not a source here.
- The movie files themselves were not opened: which other movies generic_movie takes parts from is in the file.
