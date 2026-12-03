# Audit 5 - texture library (xg_xs) and storage (XCRDAPI / DirectStorage, files, T: drive)

MATCH: 16 | OWN DESIGN: 5 | MISSING: 6 | MAP OUTDATED: 11 | UNCLEAR: 1
1. The weave answers the texture layout, copies and sizes itself, but the newest entry (2026-11-28 13:52, FINDINGS.md:2685-2688) still reports the program's breakpoint after a "no size" answer for format 115: weave/xg_xs.cpp:63-92 has no size for 115, while measure/texture_formats.py:27-28 measures 16 bits for it in the program's own table.
2. The map pages in this area are older than the code and than FINDINGS: xg-xs.md:281-283, 335-339 say no layout code was written and both exports refuse; xg_xs.cpp now creates the object, fills the layout and copies rows, and FINDINGS.md:630-638, 2370-2373 record the change.
3. The storage map's stage 0 (forwarding to a PC dstorage.dll, xcrdapi-dstorage.md:162-168) is long superseded: xcrdapi.cpp:763-784 hands out its own factory and never loads dstorage.dll; xcrdapi.h:8-12 is stale on this point too.

Sources read: E:\whiwhi\docs\INDEX.md, E:\whiwhi\docs\console-libs\xg-xs.md, E:\whiwhi\docs\console-libs\xcrdapi-dstorage.md, E:\whiwhi\docs\exe-map\GRAPHICS-CALLS.md §3 (and §2.1/2.2b for slot 25), E:\whiwhi\FINDINGS.md (Current state + dated entries), E:\whiwhi\measure\texture_formats.py, E:\whiwhi\weave\xg_xs.cpp/.h, E:\whiwhi\weave\xcrdapi.cpp/.h, E:\whiwhi\weave\d3d12_xs.cpp (slot 25), E:\whiwhi\weave\console.cpp and E:\whiwhi\weave\tests\test_xg.cpp / test_xcrdapi.cpp. The `[file]` / WHIWHI_FILE_TRACE lines are in weave/console.cpp, not in d3d12_xs.cpp.

## A. xg_xs.dll and the texture description

**A1. The two imports and their relationship**
- Map says: `XGCreateTextureComputer` and `XGSuggestSwizzleMode` are the two imports; the swizzle call is a sub-question inside the program's texture-description builders (xg-xs.md:13-23).
- Weave does: both exports exist (xg_xs.cpp:412-447); the swizzle call still refuses (line 440-447), the computer call answers (412-438).
- Verdict: MATCH.

**A2. Why the program needs them: footprint, own memory, placed resource, row copy**
- Map says: the program asks device slot 25 for the footprint, allocates, creates a placed resource (slot 133), then copies rows through the computer object (xg-xs.md:25-29; GRAPHICS-CALLS.md:127).
- Weave does: slot 25 takes its size from `whiwhi_xg_total_bytes` (d3d12_xs.cpp:6656-6682); slot 133 is a real PC placed resource (GRAPHICS-CALLS.md:191, FINDINGS.md:652-656).
- Verdict: MATCH.

**A3. XGSuggestSwizzleMode call shape and refusal**
- Map says: `(description, 0, &description->swizzle)`; the result goes through the program's fatal-result helper, so a refusal stops it only on 0xff formats (xg-xs.md:32-49, 63-67).
- Weave does: `XGSuggestSwizzleMode(description, second, mode)` ignores `mode`, logs once and returns E_NOTIMPL (xg_xs.cpp:440-447); xg_xs.h:64-68 documents the refusal.
- Verdict: MATCH.

**A4. The swizzle-mode enumeration and the tiled branch**
- Map says: values 0x100/0x102/0x10a/`format|0x100`; only reader found is the footprint function for 3-D mode 0; whether the program takes its tiled branch is unknown (xg-xs.md:51-60, 330-332).
- Weave does: the layout number in the description is ignored in `make_plan` / `weave_allocation_info` (xg_xs.cpp:121-151, d3d12_xs.cpp:6680-6683).
- Verdict: UNCLEAR. From map and code alone one cannot tell whether a run ever takes the tiled branch; a run logging layout numbers at slots 25/108 would settle it.

**A5. Description field +0x24**
- Map says: +0x24 is a 32-bit element size, `1 << table[class-1]`, and is not bits per pixel (xg-xs.md:104, 111-112, 269-276).
- Weave does: `WhiwhiXgDescription.samples` sits at +0x24 (xg_xs.h:37); the weave reads the byte size from a public format table instead (xg_xs.cpp:65-92).
- Verdict: MAP OUTDATED. FINDINGS.md:630-634 (boots b65-b74) measured that +0x24 is samples per pixel; the newer entry wins over xg-xs.md §3.

**A6. The export's argument list**
- Map says: "Our export currently declares three more; they are not set by the game" (xg-xs.md:114-117).
- Weave does: both exports take two/three arguments matching the call sites (xg_xs.cpp:412, 440); FINDINGS.md:583-585 records the fix.
- Verdict: MAP OUTDATED. xg-xs.md describes an old export signature.

**A7. Object method +0x50**
- Map says: called at 0x3441f0, fills a 12-byte-per-mip table plus a total; the result code is not tested and the program packs the table into 4 bytes per mip (xg-xs.md:166, 184-186, 121-125).
- Weave does: slot 10 of the method table is `method_not_provided`, logs once, returns E_NOTIMPL (xg_xs.cpp:321-342, 344-357); the program keeps its own zeros (FINDINGS.md:2359-2362, 2450-2451).
- Verdict: MISSING.

**A8. Object method +0x10 (layout)**
- Map says: `(obj, void* out)` fills the 0x6c8-byte block (xg-xs.md:163, 285-286).
- Weave does: `method_layout` calls `fill_block` (xg_xs.cpp:223-229, 161-175).
- Verdict: MATCH.

**A9. Object method +0x40 (copy into texture memory)**
- Map says: called per slice and mip with `(obj, dst base, 0, subresource, src, row bytes, height)`; destination offset must come from the layout; result not checked (xg-xs.md:164, 178-183, 140-145).
- Weave does: `method_copy_in` has those seven arguments and computes `slice * slice_stride + mip.offset` (xg_xs.cpp:259-286, 233-257).
- Verdict: MATCH. The VirtualQuery guard at xg_xs.cpp:177-199 is an extra safety check, not part of the map.

**A10. Object method +0x48 (copy out)**
- Map says: eight arguments `(obj, dst, 0, index, 0, src, rowPitch, size)`, used for the staging path; the fourth argument and the difference from +0x40 are explicitly unknown (xg-xs.md:165, 172-177, 326).
- Weave does: `method_copy_out` requires argument 5 to be 0 and reads the last two as its own row/slice sizes (xg_xs.cpp:288-319).
- Verdict: OWN DESIGN. The map names these meanings unknown; the weave chose them.

**A11. Layout as a pure function of the description**
- Map says: the layout cache is keyed by a hash of the description, so the same description must always yield the same 0x6c8 bytes (xg-xs.md:147-154).
- Weave does: `make_plan`/`fill_block` depend only on the description (xg_xs.cpp:121-151, 161-175).
- Verdict: MATCH.

**A12. Layout block shape**
- Map says: 0x38 header + 15 records of 0x70 = 0x6c8 (xg-xs.md:190-197).
- Weave does: `kStartBytes = 0x38`, `kRecordBytes = 0x70`, `WHIWHI_XG_MAX_MIPS = 15` (xg_xs.cpp:39-41, 161-175; xg_xs.h:45-46).
- Verdict: MATCH.

**A13. Layout fields the program reads and the weave writes correctly**
- Map says: header+0x10 slice stride, rec+0x00 mip size, rec+0x08 mip offset, rec+0x28 layout mip size, rec+0x34 layout row bytes (xg-xs.md:199-211).
- Weave does: `fill_block` writes exactly those values from `Plan` (xg_xs.cpp:161-175).
- Verdict: MATCH.

**A14. Layout field rec+0x18 (staging size)**
- Map says: rec+0x18 is the staging-buffer size for a mip and the linear answer should put the mip byte size there (xg-xs.md:207, 221-223, 261).
- Weave does: `fill_block` never writes +0x18; the block is zeroed first (xg_xs.cpp:161-174; xg_xs.h:81-90 lists only the written fields).
- Verdict: MISSING. The program's staging path in fn 0x979e30 would allocate zero bytes for that mip.

**A15. Layout fields rec+0x10 and rec+0x1c**
- Map says: rec+0x10 has unknown meaning; rec+0x1c is the high dword of rec+0x18, also unknown (xg-xs.md:206, 208).
- Weave does: writes one 2-D slice's bytes at rec+0x10 and row bytes at rec+0x1c (xg_xs.cpp:170-171; xg_xs.h:85-86).
- Verdict: OWN DESIGN. Weave's own comment calls the rec+0x10 value "inferred"; no map or FINDINGS measurement fixes either meaning.

**A16. Mip arithmetic**
- Map says: `max(side >> n, 1)`, round up to a multiple of 4 for block formats, tightly packed mips and slices (xg-xs.md:230-242).
- Weave does: `mip_side` and `make_plan` implement that arithmetic (xg_xs.cpp:113-151).
- Verdict: MATCH.

**A17. Bits per pixel / the format that still stops the program**
- Map says: a linear answer needs the program's format→bits-per-pixel table; the description's element size is not enough; 121-124 and 127 are left open (xg-xs.md:252-283).
- Weave does: `bits_per_pixel` uses the public list plus 118-120 (xg_xs.cpp:63-92), but has no entry for 115, which returns 0 and makes slot 25 answer all ones (d3d12_xs.cpp:6682-6692). The program asks for 2560x1440 format 115, flags 0xc00001 (FINDINGS.md:2685-2688) and stops at image+0x344196; measure/texture_formats.py:27-28 measures 16 bits for 115 in the program's own table.
- Verdict: MISSING. The map's arithmetic is implemented, but one format the program actually asks for has no size.

**A18. "No code was written for the layout"**
- Map says: no layout code, both exports still refuse (xg-xs.md:252-283, 335-339).
- Weave does: the object, layout and both copy methods exist (xg_xs.cpp:203-358, 412-438).
- Verdict: MAP OUTDATED. FINDINGS.md:630-638 (boots b67-b74) and 2370-2373 (format 118) describe the later code; the map page was not updated.

**A19. Public structure layout**
- Map says: the GDK reference is access-restricted; the page "does not claim our offsets match it" (xg-xs.md:299-307).
- Weave does: `static_assert(sizeof(WhiwhiXgDescription) == sizeof(D3D12_RESOURCE_DESC))` (d3d12_xs.cpp:6659) and the field list in xg_xs.h:24-43.
- Verdict: MAP OUTDATED. FINDINGS.md:630-634 measured that the description has the public resource description's fields in public order.

**A20. Destination offset rule of +0x40/+0x48**
- Map says: the methods get a base and an index; whether the library adds rec+0x08, and whether the offset is relative or absolute, is not shown (xg-xs.md:321-326).
- Weave does: `locate` adds `slice * slice_stride + found.offset` to the base (xg_xs.cpp:233-257).
- Verdict: OWN DESIGN. The weave picked a rule; FINDINGS.md:591-594 only shows that the base is the same for every call.

**A21. The 0x6c8 block as "the contract"**
- Map says: the layout block is the contract the library must answer, and its exact field meaning is not established (GRAPHICS-CALLS.md:288-301).
- Weave does: fills the block and copies rows (xg_xs.cpp:161-175, 223-319).
- Verdict: MAP OUTDATED. FINDINGS.md:595-597, 630-638 and the code establish more than the map page says.

## B. Device slot 25 / the "no size" answer

**B1. GetResourceAllocationInfo for textures**
- Map says: slot 25 is the public GetResourceAllocationInfo; for textures its result is the footprint the program sets aside; GRAPHICS-CALLS.md:195 says "PC values" for it.
- Weave does: `weave_allocation_info` uses the texture library's own total, rounded to 0x1000 or 64 KiB, ignores the console layout number, and sends buffers to the PC device (d3d12_xs.cpp:6638-6721, 6723-6733).
- Verdict: MAP OUTDATED. FINDINGS.md:639-651 (boots b67-b74) records that the shell answers for textures itself, not the PC footprint.

**B2. Failure value and the program's own stop**
- Map says: the program stops itself when the size's upper 32 bits are not 0 (xg-xs.md:244-250, FINDINGS.md:2349-2352).
- Weave does: on an unanswered description it sets size to all ones and logs "no size ... answered the failure value" (d3d12_xs.cpp:6684-6692, 6716-6719).
- Verdict: MATCH. (Which formats are unanswered is A17.)

## C. XCRDAPI.dll and DirectStorage

**C1. One import, own objects**
- Map says: `DStorageGetFactory` is the only import; factory, queue, file and status array have to be our objects with the console layout (xcrdapi-dstorage.md:19-22, 8-17, 91).
- Weave does: one export creates its own factory (xcrdapi.cpp:763-784, 320-324); file, status array and queue are its own COM objects (xcrdapi.cpp:326-375, 377-441, 443-759).
- Verdict: MATCH.

**C2. IID and the stage-0 forward**
- Map says: stage 0 loads dstorage.dll, translates the IID and forwards; if absent it returns E_FAIL (xcrdapi-dstorage.md:162-168, 23-29).
- Weave does: `kPcFactoryIid` is declared but unused (`(void)kPcFactoryIid`, xcrdapi.cpp:51, 781); the export always answers with its own factory (763-784).
- Verdict: MAP OUTDATED. FINDINGS.md:278, 1918-1919 record the stage-1/2 wrapper and the corrected IID {62959d11-d45f-4884-...}; xcrdapi.h:8-12 still describes stage 0.

**C3. File device and concrete paths**
- Map says: `fiDeviceDirectStorage` is the program's own device; the concrete paths that reach OpenFile are listed as unknown (xcrdapi-dstorage.md:56-65, 200-205).
- Weave does: `map_path` maps G:\ and relative names onto the read-only game folder (xcrdapi.cpp:58-115); console.cpp:32-38, 62-80, 103-231 maps G:\ file calls and refuses writes.
- Verdict: MAP OUTDATED. FINDINGS.md:1934-1948 measured which files the program opens (12 archives on G:\, plus xgameruntime.dll); the map's unknown is now answered.

**C4. Factory vtable slots the program uses**
- Map says: +0x10 Release, +0x20 OpenFile, +0x28 CreateStatusArray, +0x40 SetStagingBufferSize, +0x50 CreateQueue (xcrdapi-dstorage.md:67-91).
- Weave does: `factory_vtable` places exactly those at indices 2, 4, 5, 8, 10 (xcrdapi.cpp:225-318); `f_setstaging` logs the 32 MiB and returns success (285-294).
- Verdict: MATCH.

**C5. Queue descriptor**
- Map says: the descriptor carries source type, capacity, priority, name and a trailing 1; stage 1 says the queue "keeps the descriptor (source type, capacity, priority, name)" (xcrdapi-dstorage.md:80-84, 181-182).
- Weave does: `make_queue` reads capacity at +0x08 and priority at +0x0a only; source type, name and trailing 1 are not kept (xcrdapi.cpp:750-759).
- Verdict: OWN DESIGN. The map describes a fuller descriptor than the weave stores.

**C6. Request shape and option word**
- Map says: options 0 (file) or 0x400000 (memory), destination, selector at +0x18, source size at +0x28; no decompression or swizzle mode in the sampled paths (xcrdapi-dstorage.md:101-108, 200-214).
- Weave does: `carry_out` reads eight words with option 1 meaning "the file bytes are one zlib stream" and decodes it through `inflate_zlib` (xcrdapi.cpp:558-570, 571-652, 630-651).
- Verdict: MAP OUTDATED. FINDINGS.md:661-664 measured option 1 as zlib and 4,199 pieces of the shader package decoded to 65,536 bytes each; the map's sampled paths do not cover this.

**C7. Destination validation**
- Map says: stage 2 says the destination is validated by the weave's memory registry so an unmapped title address is logged, not written (xcrdapi-dstorage.md:184-189).
- Weave does: `can_write` walks committed writable pages before every read (xcrdapi.cpp:462-483, 611-613).
- Verdict: MATCH.

**C8. Reads land in the program's memory, zero-copy**
- Map says: a PC answer is a read into the program's host address; no GPU resource, no staging buffer, no shadow copy (xcrdapi-dstorage.md:115-128, 126-128).
- Weave does: `read_exactly` reads straight into the request's destination, with a per-thread event (xcrdapi.cpp:485-537, 617-628); zlib pieces use a temporary input buffer only (630-651).
- Verdict: MATCH.

**C9. Status array completion**
- Map says: stage 1 says "our array, all entries complete"; §6 says the answer is IsComplete=true, GetHResult=S_OK because reads finish before the enqueue returns (xcrdapi-dstorage.md:177, 147-148).
- Weave does: entries start E_PENDING/false (xcrdapi.cpp:177-188); a queue method recognized by argument shape writes the entry when the program asks (689-728); `sa_iscomplete`/`sa_gethresult` read it (409-419).
- Verdict: OWN DESIGN. The weave's own comment (378-385) says the method order is an inference, and it does not mark entries complete at creation.

**C10. Queue Close and Submit**
- Map says: teardown calls queue +0x40 (Close); there is no explicit Submit and auto-submit is on; stage 2 says Submit/Close are no-ops because work is already done (xcrdapi-dstorage.md:134-141, 184-189).
- Weave does: `q_method<0x40>` (and every other unrecognised slot) answers E_NOTIMPL unless it recognises a status array (xcrdapi.cpp:689-728, 730-748).
- Verdict: MISSING.

**C11. SetDebugFlags**
- Map says: stage 1 asks for "SetDebugFlags — no-op success" (xcrdapi-dstorage.md:180).
- Weave does: factory +0x30 is `f_unused`, which logs once and returns E_NOTIMPL (xcrdapi.cpp:240-245, 305-318).
- Verdict: MISSING. The map itself notes at 208-210 that an unused slot's honest answer is E_NOTIMPL; the two map statements disagree, and the weave chose the latter.

**C12. Unobserved factory slots**
- Map says: answer unobserved slots with E_NOTIMPL logged once, like d3d12_xs (xcrdapi-dstorage.md:208-210).
- Weave does: `f_unused` at +0x18/+0x30/+0x38/+0x48 logs once and returns E_NOTIMPL (xcrdapi.cpp:240-245, 305-318).
- Verdict: MATCH.

**C13. Memory-sourced requests**
- Map says: 0x400000 means a memory-to-memory copy, and stage 2 says memory-sourced requests become a `memcpy` (xcrdapi-dstorage.md:104-106, 184-186).
- Weave does: `carry_out` refuses every option except 0 and 1 as "option bits this library does not carry out" (xcrdapi.cpp:595-597); test_xcrdapi.cpp:176-178 checks that 0x400000 is refused.
- Verdict: MISSING.

**C14. Queue capacity and priority**
- Map says: the program creates up to 16 contexts, capacities 0x1000/0x100 plus headroom, priority 2 (xcrdapi-dstorage.md:150-156).
- Weave does: `make_queue` records capacity and priority from the descriptor (xcrdapi.cpp:750-759); the headroom and counts are the program's own arithmetic.
- Verdict: MATCH.

## D. Files and the T: drive (map has no dedicated page)

**D1. G:\ package drive**
- Map says: xcrdapi-dstorage.md:200-205 lists the paths reaching OpenFile as unknown.
- Weave does: console.cpp:62-80 maps G:\ to the package folder, refuses writes (100-117, 168-231); xcrdapi.cpp:58-115 maps the same drive for DirectStorage opens.
- Verdict: MAP OUTDATED (FINDINGS.md:1934-1948, 2322-2326).

**D2. T:\ telemetry cache and crash reports**
- Map says: no point about T: in the map pages; INDEX.md:122 points to FINDINGS.md:1949-1973.
- Weave does: T: is not mapped in console.cpp:62-80 or xcrdapi.cpp:58-115, so the program's `t:\telemetrycache.dat` goes to Windows as written and fails with error 3; BUILD-AND-RUN.md:19 says T: is meant to be a real drive. With a T: present in one test run the program created the file at 0x200000 bytes (FINDINGS.md:1966-1973).
- Verdict: MAP OUTDATED for the map's silence; the measured record is newer than the map. (No weave answer exists for T: today.)

## Code in this area the map does not mention at all

- `whiwhi_xg_counts`, `whiwhi_xg_bits_per_pixel`, `whiwhi_xg_layout`, `whiwhi_xg_total_bytes` - four extra exports used by tests and by the graphics library for slot 25 (xg_xs.cpp:449-478; xg_xs.h:70-97).
- `memory_is_usable` - VirtualQuery guard before each texture copy (xg_xs.cpp:177-199).
- `written_fields`, `log_description`, `method_not_provided`, `note` - logging/dedup of descriptions and method slots (xg_xs.cpp:53-61, 210-216, 321-342, 360-406).
- Device slot 108 / `w_device_allocation_info2` - the longer "how much memory" question, answered like slot 25 (d3d12_xs.cpp:6735-6749). GRAPHICS-CALLS.md does not list it; FINDINGS.md:640-651 does.
- `inflate_zlib` and `InflateOutcome` from inflate.hpp - the weave's own zlib decoder for request option 1 (xcrdapi.cpp:23, 459, 630-651).
- `read_event`, `read_exactly`, `log_read_failure`, `can_write` - overlapped read plumbing and refusal logging (xcrdapi.cpp:462-556).
- `map_path` and `game_folder` (xcrdapi.cpp:58-115), `on_package_drive` and the file shims (console.cpp:62-231) - drive mapping and the read-only package drive.
- `getfirstfailure` / `sa_getfirstfailure` - status-array method whose record layout is unknown, answers without writing (xcrdapi.cpp:420-424).
- File shims for GetDiskFreeSpaceExW, FindFirstFileW, CreateDirectoryW, DeleteFileW, RemoveDirectoryW, SetFileAttributesW, MoveFileExW (console.cpp:139-231) - the rest of the program's file calls.

## Measurement-only code (not an answer to the program)

- xg_xs.cpp: `g_creates`, `g_suggestions`, `g_copy_lines`, `g_refusal_lines`, `g_seen`, `g_seen_slots`, `note`, `refuse` (lines 37-61, 210-216, 378-406), and `whiwhi_xg_counts` (449-456) - counts and one-line logs only.
- d3d12_xs.cpp: the "a texture ... takes N bytes" and "no size ..." logs in `weave_allocation_info` (6684-6700) - reporting, not an answer change.
- xcrdapi.cpp: `g_log`/`logf` (36-46); `File::reads_open`/`most_open`, `OpenRead`, `g_overlap_lines` (153-175); `note_status_call` (387-392); queue counters `enqueued`/`carried_out`/`not_carried_out` (194-199, 654-673); the request/open/read failure lines (539-556, 623-650, 702-727).
- console.cpp: `g_file_trace`, `g_file_trace_lines`, `note`, `trace` (19-21, 40-60) and the `WHIWHI_FILE_TRACE=1` switch (373-380) - the `[file]` lines; they observe Windows' answers and change nothing.

