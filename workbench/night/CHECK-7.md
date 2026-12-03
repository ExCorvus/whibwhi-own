# CHECK-7 - second reader on FLOW-7-WHAT-MEMORY-WAS-REFUSED.md

**Verdict: GO WITH CHANGES** (the facts hold, the place is right and it changes no answer. Fix first: braces at 1255, the loop's
step and a cap, the thread wording; decide on the descriptor heap line; say in D what this line cannot show.)

Marks: MEASURED = log/file, CODE = source, INFERENCE = my reading.

## A. The measured facts
1. MEASURED, run-20261130-055515\run.err 10153-10158: 131,072 bytes at 000001F78C430000 first, then 65,536 at
   000001F78C420000; each refused for types 3 and 7, vr -1000072003, then the fallback ERR. The two touch: 0x...420000 +
   0x10000 = 0x...430000. No "Failed to allocate device memory" line (memory.c 1230) follows, so vkd3d's own memory was made.
2. Thread: the prefix is vkd3d's "%04x" (libs\vkd3d-common\debug.c 199/258), so "1234" is thread 0x1234 (hex). No weave
   line names that thread. "Worker thread" (plan A, FINDINGS 4743) is not measured: write "thread 0x1234".
3. Time: between rhythm 45.0 s (10148) and listen 46.0 s (10196); 44.0 s is 8958. vkd3d and the weave write separately,
   so the order is INFERENCE; "about 45 s" holds. MEASURED (FINDINGS 4742): it is after the fault at 39.5 s of that run.
4. Not the pool, by sums: pool 0x23affa30000, 99,776 pages x 64 KiB (run.err 518), so it starts above both pieces.
   INFERENCE: run.err 4817-4917 name bytes found through the page record at 0x1f78c340000-0x1f78c346000, 1 MiB lower.
   Whether the pieces lie in that view is not measured; Type and AllocationBase in the new line will show it.

## B. The weave side (CODE, weave\d3d12_xs.cpp)
5. span_heap 9643-9679: whole fit in a kept span (9647-9653), else whole fit in the pool (9655-9659), else rounds to 64 KiB
   (9665-9666) and calls OpenExistingHeapFromAddress1 (9668). It prints nothing. Callers: pc_address_of 9723, slot 133
   10258, view_buffer 10351 (view_buffer is reached from slot 70 at 11946, from 4729 and from pc_address_of 9729).
6. Only two weave calls open host memory: slot 74 (9592, the pool) and span_heap (9668). No other weave file calls
   OpenExistingHeap* (grep). Fork: the only non-NULL host_ptr is heap.c 331, from d3d12_heap_create(address) (device.c
   7592; 7745 passes NULL). OpenExistingHeapFromAddress/FromFileMapping (7602/7645) lead there too; the weave calls neither.
   The claim "the weave cannot see vkd3d's fallback" holds: the fallback's hr is returned (memory.c 1262-1267), and
   OpenExistingHeapFromAddress1 (7563-7600) checks nothing about the memory.
7. TRAP the plan does not name: span_heap reuses only a span that holds the WHOLE range, and the pool the same way. A range
   that partly overlaps a kept span or the pool is opened again over the same pages. Public Vulkan text
   (VkImportMemoryHostPointerInfoEXT): "implementations may fail to import the same payload multiple times into a given
   physical device", and other platform limits "must fail ... with VK_ERROR_INVALID_EXTERNAL_HANDLE". VirtualQuery cannot
   show an earlier import. Say in D that the line gives Windows' word on the pages, not "taken over twice or not". Any
   weave line about overlaps is another step; ExCorvus decides.

## C. Windows build (CODE)
8. VirtualQuery works in memory.c: it includes vkd3d_private.h (21), which brings windows.h through vkd3d_common.h ->
   include\vkd3d_windows.h 226 and vkd3d_threads.h 26-27 (WIN32_LEAN_AND_MEAN still has VirtualQuery, the same header
   as VirtualAlloc). memory.c already calls VirtualAlloc/VirtualFree under #ifdef _WIN32 (1289-1356): same pattern.
   Build: MSVC through meson/ninja (WORK build_vkd3d_xbox.cmd), c11, warning_level 2, werror false. Put the whole helper
   and its calls under _WIN32 (empty otherwise). Pick a new name; check it with grep first.
9. Format: AllocationProtect/State/Protect/Type are DWORD (%#lx), RegionSize is SIZE_T (cast to uint64_t, PRIx64),
   addresses %p. One ERR line is safe: the debug buffer takes 4096 bytes per line (debug.c 194/239).

## D. The two call places (CODE, memory.c)
10. 1255-1258: `if (FAILED(hr)) ERR(...)` has NO braces. A second statement must go inside new braces, or it also runs
    when USE_HOST_IMPORT_FALLBACK is set (1249, hr S_OK). Range: host_address and size = memory_requirements.size
    (1616), the size the driver was given. MEASURED: equal to span_heap's rounded spans (65,536 / 131,072).
11. 2580-2585 (image): host_address and size = align(memory_requirements.size, 0x1000) (resource.c 4485-4486), the import
    size: right. The weave's memory_at (10117) also prints on this refusal, first piece only, with the weave's own
    bytes, rate-limited (10111-10112). Two lines on one refusal, both raw, are not contradictory; FINDINGS should say
    which covers which range.
12. 2507-2513 (descriptor heap memory, resource.c 9464): same refusal, same arguments in scope. Add it (no cost unless
    refused), or say in C why not. The "did not describe" lines (2482/2559) are also a driver no about the same
    memory; optional.

## E. The walk
13. Step by the region's own end: next = (char*)BaseAddress + RegionSize, not address + RegionSize (the first BaseAddress
    may be rounded down). Stop when next >= end, when VirtualQuery returns 0 (public doc: it fails above the highest
    address the process can reach; it does not crash), when RegionSize is 0, or when next <= current. Print raw
    numbers; the first piece may start before the range and the last may end after it: say so, or clip and say so.
14. Fields (public doc, MEMORY_BASIC_INFORMATION): BaseAddress/RegionSize = the run of pages with the same attributes;
    AllocationBase/AllocationProtect = the allocation it belongs to and its protection at creation; State
    0x1000/0x2000/0x10000; Type 0x20000/0x40000/0x1000000; Protect = now. Undefined for MEM_FREE: AllocationBase,
    AllocationProtect, Protect, Type; for MEM_RESERVE: Protect. Print them as they are and say "undefined" in FINDINGS.
15. Cost only on refusals. Add a cap on the COUNT too: the pool (6,236 MiB) also goes through vkd3d_import_host_memory,
    and a refused pool walked view by view could be about 100,000 regions on the program's clock. E.g. count to 4,096,
    then "more". Four printed pieces may hide a 3840 x 2160 texture's middle: print the last piece too (INFERENCE).
16. INFERENCE: the query runs after the driver's no, on the same thread; another thread may change the pages in
    between. The line is Windows' word right after, not at, the refusal.

## F. Other ways, public documentation
17. No vkd3d facility does this: VKD3D_DEBUG=warn and log_memory_budget only show sizes and results (CHECK-6 13-14).
    memory_at cannot serve the spans (point 6). The fork is the right place for the spans, and fine for the image.
18. Public docs: Learn's OpenExistingHeapFromAddress says only "It wraps the entire VirtualAlloc region" and E_OUTOFMEMORY.
    vkd3d's version (device.c 7612-7636) also checks: address = allocation start = region start, MEM_COMMIT, one region.
    I found no Learn page for OpenExistingHeapFromAddress1 (404); only its signature (address, size, riid, heap).
    What it needs of the memory is not in public docs I found: INFERENCE/unknown. vkd3d 7563-7600 checks nothing.
19. Not own design: no answer changes, no fallback, no retry. Not stacked on step 6; it sits beside its lines.
