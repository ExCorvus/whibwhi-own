# SSTG: SetStagingBufferSize answered success, there is no staging buffer
Kind: the weave's own answer

1. The log line (MEASURED)
   - port 01:35, line 31: "[xcrdapi] SetStagingBufferSize: 33554432 bytes - no staging buffer on a PC (reads go
     straight into the destination); answered success"

2. How often, in which runs (MEASURED)
   - Once per run: port 31, boot1 173, boot2 179 (the code logs only the first call, xcrdapi.cpp 310-315).

3. What the program asks
   - The storage factory's method +0x40 with one value, 0x2000000 (32 MiB) (RECORD docs\console-libs\
     xcrdapi-dstorage.md 39-41 and 77: the call is V, the name SetStagingBufferSize is I there).

4. Where it asks from (RECORD xcrdapi-dstorage.md 31-41, V there)
   - fn 0x1d8e4d0, right after `DStorageGetFactory` (SFAC), once per process.

5. What the program does with the answer (RECORD xcrdapi-dstorage.md 39)
   - It requires success; a failure ends in the program's own breakpoint (no failure path).

6. The Windows twin
   - DirectStorage for PC, `IDStorageFactory::SetStagingBufferSize` at +0x38 of the PC factory (RECORD
     xcrdapi-dstorage.md 86-88). On the PC the staging buffer holds data on its way to the graphics card or to
     decompression; 32 MiB is the public default size (INFERENCE from the public header, not read here).
   - dstorage.dll is not on this PC (see SFAC).

7. What the weave answers, and where (CODE weave\xcrdapi.cpp 308-317)
   - Success, nothing kept: the size is logged once and not stored.

8. Why (CODE comment in the log text; RECORD FINDINGS 547, xcrdapi-dstorage.md 126-128, 178-179)
   - Every read the program makes goes into its own memory (a file read or a memory copy); nothing is decompressed
     and nothing goes to the graphics card through storage, so there is no staging buffer the size could apply to.

9. Is there a fix already?
   - Nothing else exists or is needed by the record. The answer is used in both ways of starting.

10. The record
   - FINDINGS 283, 305, 321, 547; docs\console-libs\xcrdapi-dstorage.md 39-41, 77, 88-90, 126-128, 178-179.

11. Port only? (MEASURED)
   - No. The same line in all three runs.

12. Data points still missing
   - Whether the program uses the 32 MiB anywhere else (for example to cut its requests into pieces of that size)
     was not read. The record shows request sizes only from samples (xcrdapi-dstorage.md 101-108).
   - The public name of +0x40 rests on the record's inference (same size, same place among the methods that take a
     byte count).

13. At the source, or stacked?
   - AT THE SOURCE: answered where the program sets it, by the weave's own factory (SFAC).
   - Not stacked. It is a "success" for a setting that has nothing to apply to; it holds as long as no read goes to
     the graphics card or through decompression (xcrdapi-dstorage.md 104-106: the sampled requests never do).
