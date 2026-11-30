# Audit: the graphics device and its descriptors/heaps (read-only comparison, 2026-11-28)

MATCH: 51 | OWN DESIGN: 3 | MISSING: 6 | MAP OUTDATED: 8 | UNCLEAR: 2 (70 entries; two entries carry a split verdict that is cross-referenced)
Three most important findings: (1) The device is a thin wrapper that forwards public slots up to 43 and overrides console slots by hand; the map's statement that console-only slots above 43 are "not provided" and that a run stops at slot 48 is outdated - slot 48, 61, 70, 74, 78-81, 127 and 133 are implemented. (2) DESCRIPTORS.md E.5 says the weave has no mechanism to keep the two copies of a heap in step; newer code and FINDINGS 18:03/18:19/18:36 answer that with one memory for heaps shaders see (vkd3d-xbox calls XMemAlloc) plus speak_slots for the heaps held twice. (3) Real gaps remain: device slot 71 (second view path), slot 148 (upload memory), texture views through slot 70, and console-only format codes above 0x63; CHANNELS.md section B's slot numbers (11, 13-18, 25) are older than the map's own slot 14, 17-21 and 133.

Sources: docs/exe-map/GRAPHICS-CALLS.md, DESCRIPTORS.md, CHANNELS.md, COMMAND-LIST-ORDER.md; FINDINGS.md 2026-11-26/27/28 entries; weave/d3d12_xs.cpp and weave/d3d12_xs.h. Pipeline/shader slots 55, 57, 62, 67, 86 and command lists/queues are covered elsewhere and are only cross-referenced here.

---

## GRAPHICS-CALLS.md 1.2 - D3D12XboxCreateDevice

1. **Map says:** one call after the program made its window; args (adapter null, 64-byte block, riid, out); block logged, fields unknown (GRAPHICS-CALLS 28-41). **Weave does:** `D3D12XboxCreateDevice` 7600-7611 logs the block's first dwords, checks `device`, ignores `parameters` (d3d12_xs.cpp:7600-7611). **Verdict: MATCH** (creation and logging as described).

2. **Map says:** the device is asked with the public identifier of ID3D12Device11 (GRAPHICS-CALLS 174). **Weave does:** the passed `riid` is never read; `D3D12CreateDevice` is called with `D3D_FEATURE_LEVEL_12_1` (fallback 11_0) and `__uuidof(ID3D12Device)` (7622-7627). **Verdict: OWN DESIGN** (weave chooses which interface it asks Windows for).

3. **Map says:** the device pointer is kept in the program's global 0x8759d00 and ten copies (GRAPHICS-CALLS 38-41). **Weave does:** one `g_device` wrapper (1261); every object's slot 7 GetDevice returns it (`w_get_device` 1263-1275). **Verdict: MATCH**.

4. **Map says:** slot 49 is the first call, only when settings byte 0xa9438f4 is 1 and version >= 10.0.26100.9628 (GRAPHICS-CALLS 45, 144). **Weave does:** no slot-49 override in the device table (7635-7675); FINDINGS 2026-11-28 02:24 measured the byte at 0 for the whole run, so slot 49 is never called. **Verdict: MATCH** (not reached in runs).

5. **Map says:** slot 26 returns a properties block with place first, device second (GRAPHICS-CALLS 46, 167-169). **Weave does:** `struct_return_thunk<26,20>` (7657, 836-880) detects which of the first two arguments is a wrapper and writes to the place. **Verdict: MATCH**.

6. **Map says:** slot 8 creates the pool queue with a 16-byte constant description (GRAPHICS-CALLS 47, 183). **Weave does:** `create_thunk<8,2,3,kQueue>` (7637) returns a real PC queue in a wrapper. **Verdict: MATCH**.

7. **Map says:** slot 48 creates four objects with 16-byte descriptions {2,0,1,0}, {2,0,2,0}, {2,0,3,0}, {2,0,0,1} (GRAPHICS-CALLS 48, 110, 185). **Weave does:** `w_device_slot48` (5764-...) makes real PC queues of type/priority from the first two numbers; the third and fourth are logged and not applied (comment 5758-5763). **Verdict: MATCH** (with a stated choice about the two unknown numbers).

8. **Map says:** slot 41 creates five command signatures, root signature null (GRAPHICS-CALLS 50, 198). **Weave does:** `w_device_slot41` (2652-2693) makes four real PC signatures and keeps argument type 105 as a description only. **Verdict: MATCH**.

9. **Map says:** slot 9 creates command allocators (GRAPHICS-CALLS 51, 186). **Weave does:** `create_thunk<9,2,3,kAllocator>` (7638), allocator wrapper with its slot 9 memory hook (3047-3049). **Verdict: MATCH**.

10. **Map says:** "the console-only slots above 43 are answered as not provided today ... A run stops at the first of them, slot 48" (GRAPHICS-CALLS 129-131). **Weave does:** slots 48, 61, 62, 70, 73, 74, 78-81, 86, 127 and 133 all have overrides (7637-7675). **Verdict: MAP OUTDATED** (GRAPHICS-CALLS 2.2b 181-204 and FINDINGS 2026-11-26 "boots b54-b64" supersede it).

## GRAPHICS-CALLS.md 1.3 - D3D12SerializeVersionedRootSignature

11. **Map says:** build version 2 / flags 0x80 description, call the import, use blob, create root signature through slot 16; the PC call is the same, so forward unchanged (GRAPHICS-CALLS 59-65). **Weave does:** exported function forwards to `pc_d3d12()`'s same-named function and logs a refusal with the description's parts and d3d12.dll's reason (7824-7884). **Verdict: MATCH**.

## GRAPHICS-CALLS.md 2.1 - public device methods

12. **Map says:** slot 14 is CreateDescriptorHeap (not 11), forward it and wrap the heap (GRAPHICS-CALLS 82, 99-104, 193). **Weave does:** `w_device_slot14` (5674-5756) refuses type 4, calls the PC device, records a `HeapRange`, and gives the program an address from XMemAlloc or from vkd3d-xbox's memory. **Verdict: MATCH**.

13. **Map says:** slot 15 returns descriptor increments; PC values, type 4 is not a PC type (GRAPHICS-CALLS 83, 192). **Weave does:** slot 15 has no override, so it is forwarded by the public order (7635-7675). **Verdict: MATCH**.

14. **Map says:** slots 17-21 create views, 22 CreateSampler, 23/24 copy descriptors (GRAPHICS-CALLS 85-90; DESCRIPTORS.md D 391-400). **Weave does:** all wired in the device table to `cpu_handle_thunk` (7644-7651); handles are translated with `handle_to_pc` before the PC call (1697-1727). **Verdict: MATCH**.

15. **Map says:** device slot 23 uses two handle arrays, slot 24 a count and two handles (DESCRIPTORS D 399-400). **Weave does:** `w_device_copy_descriptors` (1751-1773) translates both arrays, calls PC CopyDescriptors, then `speak_slots` for each destination range. **Verdict: MATCH**.

16. **Map says:** slot 25 returns allocation info; console flag bits 0x300000 dropped (GRAPHICS-CALLS 91, 195). **Weave does:** `w_device_allocation_info` (6723-6732) and slot 108 `w_device_allocation_info2` (6741-6752) both use `weave_allocation_info`, place-first. **Verdict: MATCH**.

17. **Map says:** slots 27, 36, 39 return PC resources/fences/query heaps (GRAPHICS-CALLS 93-95, 197). **Weave does:** `create_thunk<27,...>`, `<36,...>`, `<39,...>` in the device table (7662-7663), with wrapper objects. **Verdict: MATCH**.

18. **Map says:** slot 22 `CreateSampler` is called from nowhere in the program (DESCRIPTORS 13-15, D 398). **Weave does:** the device table still wires slot 22 to `cpu_handle_thunk<22,2,0>` (7649). **Verdict: OWN DESIGN** (an unused extra wiring, not an answer to a call).

## GRAPHICS-CALLS.md 2.2 - console-only slots

19. **Map says:** slot 61 creates a sampler (GRAPHICS-CALLS 114; DESCRIPTORS A). **Weave does:** `w_device_slot61` (1649-1693) - see entries 41-46; wired at 7653. **Verdict: MATCH**.

20. **Map says:** slot 70 creates a view from raw words (GRAPHICS-CALLS 117). **Weave does:** `w_device_slot70` (6536-6593), wired at 7655. **Verdict: MATCH** for buffer SRVs (FINDINGS 2026-11-26 21:29).

21. **Map says:** the same slot-70 call sites also build texture SRVs, block A types 2-4 (DESCRIPTORS B.4 288-298). **Weave does:** any type != 1 is logged "not answered yet (console texture layout)" and returns (6545-6551). **Verdict: MISSING** (FINDINGS 2026-11-26 21:29 confirms).

22. **Map says:** slot 71 is a second console view-creation path, called at 0xa71de0 and 0x511f160 (GRAPHICS-CALLS 118, 151; DESCRIPTORS D 403). **Weave does:** no slot-71 override, so it falls through to `stub_thunk` ("not provided"). **Verdict: MISSING** (map records the call but the weave does not answer it).

23. **Map says:** slot 74 registers the pool (GRAPHICS-CALLS 120, 201). **Weave does:** `w_device_slot74` (6192-...) opens the pool's memory as a PC heap with no copy. **Verdict: MATCH**.

24. **Map says:** slots 78-81 are the console frame clock (GRAPHICS-CALLS 121-124). **Weave does:** `w_set_frame_interval` (6005), `w_schedule_frame_event` (6041), `w_wait_frame_event` (6108), `w_device_slot81` (6070), wired at 7672-7675. **Verdict: MATCH** for answering the calls; pacing detail is covered elsewhere.

25. **Map says:** slot 119 has one call in teardown, slot 132 a notification (GRAPHICS-CALLS 125-126). **Weave does:** no overrides; both are stubs answering "not provided". **Verdict: MISSING** (the map records the calls; their meanings are unknown).

26. **Map says:** slot 133 places a resource at a program-chosen address (GRAPHICS-CALLS 127, 191). **Weave does:** `w_device_slot133` (6379-...), wired at 7671; opens the memory as a heap and places a PC resource with no copy. **Verdict: MATCH**.

## GRAPHICS-CALLS.md 2.2c - device table against the normal one

27. **Map says:** through index 43 the console table matches the public one; above 43 each slot has another shape (GRAPHICS-CALLS 135-139). **Weave does:** `wrap_object(pc, kDevice, "device", 43, {...})` forwards 3..43 by the public order and overrides the console slots (7635-7675). **Verdict: MATCH**.

28. **Map says:** rows 61 and 70 say "not read yet" (GRAPHICS-CALLS 147, 150). **Weave does:** both slots are implemented with the shapes now read in DESCRIPTORS.md A/B and FINDINGS 2026-11-28 02:37/03:25. **Verdict: MAP OUTDATED** (name DESCRIPTORS.md A.1-3, B.1-3 and FINDINGS 2026-11-28 15:35).

29. **Map says:** the device pointer at 0x8759d00 is the same value as at 0x75df000 (GRAPHICS-CALLS 162-163). **Weave does:** one wrapper, returned from GetDevice on every object (1261-1275). **Verdict: MATCH**.

## GRAPHICS-CALLS.md 2.2a - argument order

30. **Map says:** device slots 25 and 26 pass the place first, object second (GRAPHICS-CALLS 165-172). **Weave does:** `struct_return_thunk` checks `is_wrap(a1)`/`is_wrap(a2)` and forwards in the measured order (836-880). **Verdict: MATCH**.

31. **Map says:** descriptor heap slot 9 returns its 8-byte start with the object first, in the register (GRAPHICS-CALLS 170-172). **Weave does:** `w_heap_start<0>` (1497-1519), wired at 3094; returns the value in the register for the object-first call. **Verdict: MATCH**.

## GRAPHICS-CALLS.md 2.2b - what runs showed

32. **Map says:** slot 70 "not provided; the image does not check the result" (GRAPHICS-CALLS 194). **Weave does:** `w_device_slot70` now makes buffer views (6536-6593). **Verdict: MAP OUTDATED** (FINDINGS 2026-11-26 21:29 supersedes).

33. **Map says:** slot 61 "not provided" (GRAPHICS-CALLS 200). **Weave does:** `w_device_slot61` writes a Windows sampler (1649-1693). **Verdict: MAP OUTDATED** (FINDINGS 2026-11-28 15:35 supersedes).

34. **Map says:** slot 127 creates two displayable surfaces; the weave asks XMemAlloc for each (GRAPHICS-CALLS 196, 215-221). **Weave does:** `w_device_slot127` (6797-...) with `kDisplaySurfaceAttributes` 0x00808000 and a stated choice about exact size; pixels live in PC device memory. **Verdict: MATCH** (with the stated choice).

35. **Map says:** five command signatures, one with argument type 105 that a PC device does not have (GRAPHICS-CALLS 198). **Weave does:** `w_device_slot41` (2652-2693) keeps that one as a description only. **Verdict: MATCH**.

36. **Map says:** the program's allocation-routine hook chooses where a descriptor heap's memory lies, and the weave does the same (GRAPHICS-CALLS 206-213). **Weave does:** `heap_memory::allocate` (1329-1342) calls XMemAlloc with attributes 0x00800004 inside the creating call; slot 14 takes the memory as `range.title` (5711-5718). **Verdict: MATCH**.

37. **Map says:** display surfaces come out of a 64 MiB block the program budgets (GRAPHICS-CALLS 215-221). **Weave does:** one XMemAlloc request per surface with attributes 0x00808000 (6797-..., comment 6763-6771); nothing is stored in the block. **Verdict: MATCH** (with a stated choice, recorded in FINDINGS).

## GRAPHICS-CALLS.md 5 and 6

38. **Map says:** order-of-work item 5 names "upload memory (148)" (GRAPHICS-CALLS 353-354; CHANNELS.md B row 11). **Weave does:** no slot 148 anywhere in d3d12_xs.cpp; it is a stub above the forwarded range. **Verdict: MISSING**.

39. **Map says:** the meaning of the device-creation block is still unknown (GRAPHICS-CALLS 362). **Weave does:** logs the first dwords only (7603-7606). **Verdict: UNCLEAR** (needs a measurement of the block's fields; no answer depends on it today).

40. **Map says:** slot 48's objects, slot 49's two integers, slots 119/71/61 shapes unknown (GRAPHICS-CALLS 363). **Weave does:** slot 48 answered by shape, slot 49 not reached, 119/71 stubs, slot 61 now read. **Verdict: UNCLEAR** for slot 48's objects and slot 49's integers; the map's slot-61 wording is superseded (entry 28).

## DESCRIPTORS.md A - slot 61 sampler creation

41. **Map says:** slot 61 takes (device, description, destination), not a structure-returning method (DESCRIPTORS 28-32). **Weave does:** `w_device_slot61(Wrap*, const void* description, void* destination)` (1649). **Verdict: MATCH**.

42. **Map says:** the description is 0x54 bytes of a console layout, field by field (DESCRIPTORS A.2 35-71). **Weave does:** reads `can_read(description, 0x54)`, copies it into `std::uint32_t w[21]` and `float f[21]` (1650-1660). **Verdict: MATCH**.

43. **Map says:** address modes at +0x18/+0x1c/+0x20 are already public; bias +0x30, Min/MaxLOD +0x24/+0x28, border +0x44 (DESCRIPTORS A.3 81-93). **Weave does:** builds `D3D12_SAMPLER_DESC` from exactly those words (1669-1680). **Verdict: MATCH**.

44. **Map says:** destination = `[0x75e7428] + id * [0x75e7438]`, a position in the program's sampler heap (DESCRIPTORS A.1, A.4 138-140). **Weave does:** writes at the `destination` the program passes, after `handle_to_pc` (1681-1683); the program itself computes the address. **Verdict: MATCH**.

45. **Map says:** the three globals 0x75e7428/0x75e7438/0x75e7010 are fields of heap objects the program builds (DESCRIPTORS A.5 142-164). **Weave does:** never reads them; it translates the handle it is given. **Verdict: MATCH** (the program owns the arithmetic).

46. **Map says:** fn 0x4ecc830 with flag 1 calls device slot 24 with one descriptor, type 1 (DESCRIPTORS A.6 170-179). **Weave does:** slot 24 is wired to `cpu_handle_thunk<24,2,3>` (7651), which calls PC CopyDescriptorsSimple and `speak_slots` (1725-1727). **Verdict: MATCH**.

47. **Map says:** E.2 says the filter/comparison/mip fields "have no established mapping - a sampler made from default records cannot yet be given the right filter" (DESCRIPTORS 422-427). **Weave does:** the flags word is read as Windows' filter number and taken apart into Filter, reduction and comparison function (1661-1677), per FINDINGS 2026-11-28 15:35. **Verdict: MAP OUTDATED** (name FINDINGS 2026-11-28 15:35 and the corrected DESCRIPTORS A.3 row at line 57).

## DESCRIPTORS.md B - slot 70 view creation

48. **Map says:** slot 70 is (device, block A, block B, destination) and leaves the descriptor in place (DESCRIPTORS B.1 185-192). **Weave does:** `w_device_slot70(Wrap*, const unsigned char* block_a, const unsigned char* block_b, unsigned long long destination)` (6536-6537). **Verdict: MATCH**.

49. **Map says:** block A is a 0x38-byte texture/shape description; type 1 is a hand-built buffer (DESCRIPTORS B.2 194-213, B.4). **Weave does:** reads the type at block_a+0 (6543-6544); for type 1 it takes the byte count at +0x10 and opens that memory as a PC buffer (6552-6561). **Verdict: MATCH** for the buffer case.

50. **Map says:** the same block A carries types 2-4 for textures (DESCRIPTORS B.2 202). **Weave does:** logs "a texture view ... not answered yet" and returns (6545-6551). **Verdict: MISSING** (same gap as entry 21).

51. **Map says:** the first 0x28 bytes of block B are the public D3D12_SHADER_RESOURCE_VIEW_DESC (DESCRIPTORS B.3 225-280). **Weave does:** `static_assert(sizeof(view) == 0x28)` and `memcpy(&view, block_b, 0x28)` (6556-6558). **Verdict: MATCH**.

52. **Map says:** the resource's GPU address is at block B +0x28 (DESCRIPTORS B.3 263, B.4 310-311). **Weave does:** `memcpy(&address, block_b + 0x28, sizeof(address))` (6555) and opens the buffer there. **Verdict: MATCH**.

53. **Map says:** six sites go through fn 0x4ecc800 and five call slot 70 directly (DESCRIPTORS B.4 286-308). **Weave does:** one generic function answers every buffer-SRV call; no per-site choice is made. **Verdict: MATCH** for buffers (the sites differ only in how they build the two blocks).

54. **Map says:** the format byte is DXGI-ordered but has values above DXGI's range (0x76, 0x79-0x7b) (DESCRIPTORS B.2 215-223, E.4 435-437). **Weave does:** hands `view.Format` from the public struct straight to `CreateShaderResourceView` and uses `element_bytes(view.Format)` for the 64 KiB shift (6556-6585). **Verdict: MISSING** (no translation table for console-only format values).

## DESCRIPTORS.md C/E - the descriptor memory

55. **Map says:** dword 0x75e7000 is the type-0 descriptor size from slot 15 (DESCRIPTORS C.1 322-331). **Weave does:** slot 15 forwarded (entry 13); heap ranges record the PC increment from `GetDescriptorHandleIncrementSize` (5702-5704). **Verdict: MATCH**.

56. **Map says:** the program copies descriptor records as 32 raw bytes and switches to device slot 24 when device byte +0x18 is non-zero (DESCRIPTORS C.2 333-360). **Weave does:** `wrap_object` sets that byte to 1 (1173-1177, stated choice in the comment) and `speak_slots` mirrors a written descriptor into the program's memory for held-twice heaps (1429-1449, called from 1684, 1724-1726, 1772, 6586). **Verdict: MATCH** (FINDINGS 2026-11-28 18:36 measured the effect).

57. **Map says:** E.5: "Today the weave has no mechanism for that [a raw copy the program makes itself]" (DESCRIPTORS 438-444). **Weave does:** `speak_slots`, `listen`, `compare_heaps` and the one-memory path now exist (1324-1371, 1429-1449, 1836-2003). **Verdict: MAP OUTDATED** (name FINDINGS 2026-11-28 17:02, 18:19, 18:29, 18:36).

58. **Map says:** C.3 - the program chooses the address of all five heaps and stops if the heap's start differs (DESCRIPTORS 371-381). **Weave does:** with `heap_memory::g_on`, slot 14 takes the memory XMemAlloc returned inside the creating call as `range.title` (5689-5718); otherwise it allocates the address itself (5724-5739). **Verdict: MATCH** (FINDINGS 2026-11-28 18:07/18:19 PASS).

59. **Map says:** E.7 - null descriptors are made through public slot 18 and referenced by index (DESCRIPTORS 447-449). **Weave does:** slot 18 is wired to `cpu_handle_thunk<18,3,0>` (7645) and translates the handle before the PC call. **Verdict: MATCH**.

## COMMAND-LIST-ORDER.md section 4 (device slots 61, 70 only)

60. **Map says:** 4.1 - slot 61 takes two arguments and writes one sampler into a 128 x 16-byte heap, then slot 24 publishes it (COMMAND-LIST-ORDER 264-283). **Weave does:** `w_device_slot61` translates the 0x54-byte description and writes a Windows sampler at the destination, then `speak_slots` (1649-1693). **Verdict: MATCH** (the map's field notes agree with the corrected DESCRIPTORS A.2).

61. **Map says:** 4.2 - slot 70 takes three arguments and is the fallback for formats past the program's own format-table limit (COMMAND-LIST-ORDER 285-302). **Weave does:** same function as entries 48-54; a buffer SRV is made, a texture SRV is refused and logged. **Verdict: MATCH for buffers, MISSING for textures** (counted in entries 21 and 50).

## CHANNELS.md section B (console graphics channels)

62. **Map says:** row 7: device slot 11 CreateDescriptorHeap (CHANNELS.md 22). **Weave does:** heap creation is at slot 14 (7642, 5674-5756). **Verdict: MAP OUTDATED** (GRAPHICS-CALLS 2.1 82 and FINDINGS 2026-11-26 "graphics boundary" supersede CHANNELS.md).

63. **Map says:** rows 8 and 9: device slots 13-18 Create*View and slot 25 CreatePlacedResource (CHANNELS.md 23-24). **Weave does:** views are at slots 17-21, 61 and 70 (7644-7655); slot 25 is allocation info (6723); placed resources are at slot 133 (7671, 6379). **Verdict: MAP OUTDATED** (same newer sources; the weave follows the corrected numbers).

64. **Map says:** row 10: device slot 74 pool registration (CHANNELS.md 25). **Weave does:** `w_device_slot74` (6192-..., wired 7669). **Verdict: MATCH** (same as entry 23).

65. **Map says:** row 12: device slots 78-81 frame events and queue slots 30/32 PresentX (CHANNELS.md 27). **Weave does:** the four device slots are wired (7672-7675); queue slot 32 is `w_presentx` (3045, 7391-...), slot 30 has no override. **Verdict: MATCH for the device slots and slot 32; queue slots are covered elsewhere.**

66. **Map says:** row 6: queue slot 31 CopyPageMappingsBatchX (CHANNELS.md 21). **Weave does:** `w_queue_slot31` exists (3044) - queue side covered elsewhere. **Verdict: MATCH** (cross-reference only).

## The device's IDXGIDevice (FINDINGS 2026-11-27, not on the map pages listed)

67. **Map says:** FINDINGS 2026-11-27 20:05/20:27 - device QueryInterface(IDXGIDevice) -> GetAdapter(+0x38) -> EnumOutputs(0) -> output +0xa8 mode list; answered from Windows' adapter and monitor. **Weave does:** `w_qi` special-cases the device (1094-1103); `dxgi_way_back` builds three objects and answers from Windows (894-1083, especially 964-1057). **Verdict: MATCH** (with stated choices: format 0 becomes format 28, every other method stubbed).

## Heaps held once or twice (FINDINGS 2026-11-28, newer than DESCRIPTORS.md E)

68. **Map says:** FINDINGS 2026-11-28 18:07/18:19 - one memory for heaps shaders see; vkd3d-xbox asks the memory library inside the creating call and the driver takes that memory as its heap; heaps shaders do not see stay held twice. **Weave does:** `heap_memory::attach/allocate/release` (1324-1371) and slot 14's `one_memory` branch (5689-5718). **Verdict: MATCH**.

69. **Map says:** FINDINGS 2026-11-28 17:37/17:40 - `VKD3D_CONFIG=no_default_heap_robustness` removes vkd3d's 64-byte block in front of the slots. **Weave does:** the weave sets that environment variable unless it is already set (SetEnvironmentVariableA at 7578-7581; FINDINGS 2026-11-28 17:37/17:40 records the measurement). **Verdict: OWN DESIGN** (an environment choice, not an answer to a program call).

70. **Map says:** FINDINGS 2026-11-28 17:02/18:29/18:36 - compare the two memories slot by slot, listen at one beat per 33 ms on submission, and speak written descriptors back into the program's memory. **Weave does:** `compare_heaps` (1836-1909, called every 10 ticks at 128-130), `listen` (1918-2003, woken by `listen_beat` 2005-2010), `speak_slots` (1429-1449). **Verdict: MATCH** (read-only/listening code counted separately below).

---

## Code in this area that the map pages do not mention at all

- `weave/d3d12_xs.cpp:1170-1188` `wrap_object` - allocates the 4 KiB image-writable area, sets the device's descriptor-copy byte, fills forward/stub slots.
- `weave/d3d12_xs.cpp:1277-1323` "descriptor heaps" comment block and `HeapRange`/`g_heaps` - the chosen-address model and the registry of program/PC heap addresses (in FINDINGS, not in the map pages).
- `weave/d3d12_xs.cpp:1373-1388` `forget_descriptor_heap` - removes a heap range and gives its program memory back.
- `weave/d3d12_xs.cpp:1390-1396` `give_back_requested_block` - returns a display surface's requested block.
- `weave/d3d12_xs.cpp:1398-1418` `is_target_heap_type`, `handle_to_pc` - decides RTV/DSV handles stay as addresses; translates other heap handles.
- `weave/d3d12_xs.cpp:1521-1534` `cpu_handle_in_heap` - tests whether a handle names a position in one of the weave's heaps.
- `weave/d3d12_xs.cpp:1588-1612` `note_target_view` - tracks which program positions hold a live RTV/DSV view.
- `weave/d3d12_xs.cpp:1613-1635` `measure_view_in_image_heap` - reads a view's bytes in the program's heap memory (measurement).
- `weave/d3d12_xs.cpp:7681-7689` `D3D12ConfigureVirtualMemoryX` - answers success and logs the block (map section 1.1, outside the listed sections).
- `weave/d3d12_xs.cpp:7691-7700` `whiwhi_d3d12_apply_page_mappings` / `whiwhi_d3d12_view_page` - test/tool hooks for the queue's page-mapping record.
- `weave/d3d12_xs.h:63-82` `whiwhi_d3d12_object_layout`, `whiwhi_d3d12_report_image_writes` - expose the weave's object layout and image writes to tools/tests.
- `weave/d3d12_xs.cpp:7886-7890` `D3D12CreateRootSignatureDeserializer` - forwarded for the installation's upscaler (root signatures are covered elsewhere).

## Measurement-only code (logging, counting, rings; not answers to the program)

- `weave/d3d12_xs.cpp:106-...` `rhythm` namespace - once-a-second counts of presents, waits, submissions and gaps; calls `compare_heaps` every ten ticks (111-130).
- `weave/d3d12_xs.cpp:1836-1909` `compare_heaps` - compares program memory with driver memory slot by slot; no write, no call answered.
- `weave/d3d12_xs.cpp:1918-2003` `listen` / `listen_beat` - shadow copies and per-beat change counts; listening only.
- `weave/d3d12_xs.cpp:1428` `g_spoken` and the counter printed in the `[listen]` line - counts bytes mirrored by `speak_slots`.
- `weave/d3d12_xs.cpp:1697-1747` the `wants_path` ledger calls inside `cpu_handle_thunk` and slot 14 - a record of which step the program reached.
- `weave/d3d12_xs.cpp:1588-1635` `note_target_view` / `measure_view_in_image_heap` - bookkeeping and a read of the image's heap memory.
- `weave/d3d12_xs.cpp:7824-7884` the refusal-detail logging inside `D3D12SerializeVersionedRootSignature` - the answer stays d3d12.dll's.

