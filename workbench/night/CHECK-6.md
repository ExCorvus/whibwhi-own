# CHECK-6 - second reader on FLOW-6-THE-DRIVERS-OWN-NO.md

**Verdict: GO WITH CHANGES** (the plan's statements hold. The change only adds log lines and does not change any
answer. Three things need fixing first: how the import is detected, how the new line is worded, and the line that
says "fell back", which stays silent.)

Marks: MEASURED = seen in a log or file, CODE = read in source, INFERENCE = my reading.

## 1. vkd3d_try_allocate_device_memory (memory.c 971-1174)
1. CODE, confirmed: it calls vkAllocateMemory once for each candidate type (1106). Each failure is only a WARN with the
   VkResult (1113-1114). Every failure at the end returns E_OUTOFMEMORY (1168-1169). One more route also returns
   E_OUTOFMEMORY: "no suitable memory type" (1038-1039). That one is a FIXME and prints by default.
2. MEASURED + CODE, so for the image the driver's own vkAllocateMemory said no. In port log 03:59 the 31 fixme lines
   contain no "Found no suitable memory type", and the ERR at 2550 (no types in common) did not fire. The image path
   passes respect_budget=false and HOST_VISIBLE only, so the silent budget skip (1060-1072) and the heap-size skip
   (1079-1093) are not taken. Change 1 therefore catches every refusal route there.
3. CODE: callers that put a host-pointer import into pNext. In all three the import struct is at the HEAD of the
   chain: vkd3d_import_host_memory 1233-1240 (head, then the caller's flags_info), vkd3d_import_internal_buffer_memory
   2485-2491 (head, then flags_info), vkd3d_import_image_memory 2556-2562 (head, nothing after). Win32-handle imports
   (resource.c 4602-4609) reach the function under flags_info (memory.c 1525), not at the head. Other callers pass
   &flags_info (1606, 1611, 1247, 2421) or **NULL** (resource.c 3718-3719, sparse metadata).
4. TRAP: a raw `((VkBaseInStructure*)pNext)->sType` read crashes on the NULL caller (resource.c 3719). Use the fork's
   own helper vk_find_pnext(pNext, VK_STRUCTURE_TYPE_IMPORT_MEMORY_HOST_POINTER_INFO_EXT) (vkd3d_private.h 7302-7308):
   it handles NULL and walks the whole chain (upstream does the same at 1371-1387). Every pNext in the fork is a real
   Vulkan structure (CODE, all callers above). With that helper, no import failure is missed and no non-import
   failure gets louder; the fallback at 1247 passes the caller's chain without the import, so it stays WARN.
5. WORDING: the line is written inside the loop, once per candidate type. A later type can still succeed (import done).
   Word it as an attempt ("the driver refused type M: vr R"), and write the FINDINGS entry so it is not read as a
   refusal of the whole import.

## 2. vkd3d_import_host_memory (1226-1253) and the weave's heaps
6. CODE, confirmed: when the import fails, the only sign is a WARN at 1243. It then allocates HOST_VISIBLE|COHERENT
   memory of its own (1247-1249). After that, cpu_address stays the program's pointer (1624-1631) while the GPU memory
   is vkd3d's own: the CPU and the GPU are using two different memories, and nothing is printed at the default level.
   Path: d3d12_device_OpenExistingHeapFromAddress1 (device.c 7563-7600) -> d3d12_heap_create(host address) (heap.c
   331, 381) -> 1601. The weave uses it at device slot 74 for the page pool (d3d12_xs.cpp 9592) and at span_heap for
   the spans of slot 133 (9668). It is also reached when USE_HOST_IMPORT_FALLBACK is set (1238), which is silent;
   the weave never sets that flag (it sets only VKD3D_CONFIG=no_default_heap_robustness, 13233-13234).
7. MISSING: with change 1 a fallback would show a per-type ERR, but not the words "fell back to memory of its own".
   1243 stays WARN, and OpenExistingHeapFromAddress1 then succeeds, so the weave prints no refusal either. Either make
   1243 an ERR that says so (same commit), or write down that it stays silent. Small leftover gap: at 1239,
   respect_budget is true, so a budget skip (1063-1071) gives no line at all (INFERENCE: unlikely, because
   host-cached heap types are not budget types).
8. MEASURED, the record: FINDINGS 4678-4684 ("three night runs") is correct. WORK night\run_warn\run-20261130-045501
   (VKD3D_DEBUG=warn, 60 s, 834 lines) has 23 warn lines, none "Failed to allocate" and none "Failed to import host
   memory", 0 err lines. One warn line is "exceeds maxMemoryAllocationSize" (the pool). So the boot runs are expected
   to stay without a new ERR, as plan D says.

## 3. vkd3d_import_image_memory (2516-2584)
9. CODE: the ERR at 2564 can print memory_requirements.memoryTypeBits (the image's types),
   host_properties.memoryTypeBits (the pointer's types, from vkGetMemoryHostPointerPropertiesEXT 2539) and type_mask
   (the types both share, 2547). All three are in scope, so this is a plain change. Worth adding: memory_requirements.size
   next to `size`.
10. CODE: 2493 (vkd3d_import_internal_buffer_memory, the descriptor heap's memory, resource.c 9464) has the same text.
    The log tells them apart only by function name (MEASURED: port lines 1231/1234/1236 say vkd3d_import_image_memory).
    Optional: add the masks there too, or say why not.
11. Project rule (HEAPS TRAP): write the masks and the VkResult as raw numbers. Translate the VkResult only from the
    public header (e.g. -2 OUT_OF_DEVICE_MEMORY, -1000072003 INVALID_EXTERNAL_HANDLE). Do not sort the type indexes
    into kinds of memory.

## 4. Harm of more ERR lines
12. CODE: scripts\game_test.ps1 does not judge on ":err:" (patterns 121-140: still running / exception / watchdog /
    not provided). WORK run_page.ps1 only counts such lines under "no name" (Speaker 14-23). MEASURED:
    run-20261130-053036\run.err and run-20261130-053146\run.err have 0 ":err:" and 0 ":warn:" lines (30 fixme each).
    Size: one line per refused type per refusal. In the port that is a few lines; in boot runs it is 0 (point 8).

## 5. Is there a switch instead of the change?
13. VKD3D_DEBUG=warn already prints 1113 with the VkResult, with no code change. It was low volume in a boot run
    (point 8). But the target is reached only in her port start, which she begins by hand, so the variable would have to
    be in her Windows user environment, or the weave would set it (a weave-own choice; there is precedent at 13214-13234).
    The volume at warn level over a port start of several minutes is not measured, and the masks would still be missing
    (2550 prints them only when the types share nothing).
14. VKD3D_CONFIG=log_memory_budget (config_flag_decl.h 14): an INFO line for every allocation and every free, plus a
    report of every memory heap each time (memory.c 884-911, 941-957, 1144-1166). That floods the log. Its failure
    line (1157) has NO VkResult. Setting VKD3D_CONFIG by hand also removes the weave's default no_default_heap_robustness
    (d3d12_xs.cpp 13233), which is a trap. Not a substitute. So the fork's own log is the right place.

## 6. Traps in the plan
15. Not stacked, and not an own design: ERR vs WARN does not change the flow. Plan A's "e.g. this memory cannot be
    taken over" is an example, not a fact. Say in D that a VkResult of -2 would also not prove "out of memory" (for
    example, memory already taken over by another buffer is not measured; CHECK-5 point 13). The line gives the
    driver's word, not the cause.
16. The line numbers in the plan match the file today (971-1174, 1113-1114, 1168-1169, 2516-2583, 2548-2553).
