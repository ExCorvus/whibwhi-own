# Check 1 - the program's own root signatures in the port (second reader, read only)

Plan read: night\FLOW-1-PROGRAM-ROOT-SIGNATURES.md. Nothing built, run or changed except this page.

## 1. The measured facts (section A) - right
- MEASURED, boot runs: run-20261130-013117 run.err lines 442, 455, 490, 543 and run-20261130-013142 lines 513, 531,
  594, 706: "the program's root signature (92 / 116 / 1304 / 1280 bytes) made with its parameters as register
  spaces". End of both: "#53656 ... 49560 made, 4096 not so far" (013117 line 1408, 013142 line 5457).
- MEASURED, port 01:35 (port-20261130-013527 run.err): no such line; the only slot 16 line is line 154 ("a real PC
  root signature was created and wrapped", the library path). Line 580: "#32768 ... the stream's root signature was
  not created by the program's own code; 0 made, 32768 not so far". The same stream number pairs up: boot #7 made
  (013117 line 695), port #7 and #8 refused for this reason (lines 533-534).
- MEASURED, the plan leaves this out: the port start of 01:35 HAD the shader store loaded (port line 13, 8509 records).
  So the store is not the cause, and the Current state in FINDINGS ("not yet run with the store") is out of date.
- MEASURED: the same call site in both ways. Slot 86 returns to image+0x2479A8D in both (boot 0x142479A8D, port
  0x7FF6200C9A8D). Port image base 0x7FF61DC50000 (fault line 1119: 0x7ff61ef860a3 = image+0x13360a3). Boot base
  0x140000000. Windows moved the program in the port.

## 2. The cause (section C) - right
- MEASURED in code: d3d12_xs.cpp 7073-7076 decides "the program" = the return address is in no loaded module. The
  comment at 7067-7070 says why ("the image, placed by the weave"). Only that branch runs program_layout_signature
  (6897-7065) and fills layout_shape, layout_places, layout_pc_blob, layout_flags and sampler_heap_parameter
  (7096-7104). bindings_against_signature refuses when layout_shape is empty (7581-7582). It is called at 8424/8426
  (first way) and 8862 (slot 86).
- MEASURED: the same empty fields also change what happens later in the port: the sampler heap table on the lists
  (2719, 2728), the table places (4590) and the first way's roots (4157, 8182, 8250). All of it comes from this one
  decision, and the change fixes all of it.
- MEASURED: no other decision uses this test. The other GetModuleHandleEx calls find the weave's own file (5765,
  6265, 10223, 10768, 11593, 12423), the decoder's own module (decoder_border.cpp 137, works both ways), or only name
  a place in a log (6025; fault_report.cpp 101, 581).

## 3. Other things only the boot tool does (none of them feeds the slot 16 decision)
- nop_loader_stubs (loader.cpp 350-428, called 472): the boot tool patched 79 stubs (013117 line 67); the port patches
  none. MEASURED: the port log of 01:35 shows no breakpoint, only the access fault. Rule 4 allows this change only in
  loader.cpp. Whether the port needs it is ExCorvus's decision. It is not part of this plan.
- GetModuleHandleA/W(NULL) answered with the image (console.cpp 27-31, 518-527): boot tool only, on purpose. In the
  port Windows answers the program.
- PEB main-module path (boot_image.cpp 288-314): only with WHIWHI_PEB_GAME=1.
- Thread storage seat (loader.cpp 226-320) and the exception table (loader.cpp 571-584): boot tool only. Windows does
  both in the port.
- Unprovided-import stubs and the call ledger's counting stubs (loader.cpp 35-122, 495-546): boot tool only. They
  end in a jump, so return addresses stay the program's (MEASURED in code).
- Input border (console.cpp 466-470): boot tool only, measuring.
- Manifest saying Windows 10/11: boot tool only (FINDINGS 2026-11-30, left for later).
- The entry point runs on a thread the tool makes (boot_image.cpp 493). In the port it runs on the process's own
  first thread.
- Base address: no weave code depends on 0x140000000 (grep: only tests/test_image.cpp). Folder-from-exe lookups
  (d3d12_xs.cpp 12780-12827, xcrdapi.cpp 63-75, xgameruntime.cpp 1469-1481) are written for both ways.
  d3d12_vk.dll was found in both (port line 52, boot line 198).
- console.cpp is built twice: into xmem.dll and into the boot tool's static library (CMakeLists.txt 22, 98).
  g_hosted_base and g_package_root are set in xmem's copy in the port (own_process.cpp 90-91) and in the tool's copy
  in the boot tool (loader.cpp 447, boot_image.cpp 397). Each way is consistent with itself, but d3d12_xs.dll can see
  neither copy. That is why the plan's own note in d3d12_xs is needed (INFERENCE from the build lines).

## 4. Is the change at the source? Mostly yes, with gaps
- The thing that is wrong at the source is the weave's own rule "the program = code in no module". That rule only
  describes the boot tool. Replacing it with "the program = its own image" fixes that rule. It is not a patch on the
  refusal at slot 86, which stays as it is. Not stacked.
- The range is right in both ways:
  - Boot tool (MEASURED in code): one VirtualAlloc of SizeOfImage (loader.cpp 436-440), headers copied at offset 0
    (image.cpp 116-121), and only the protection changes per section (loader.cpp 184-206). So the allocation base is
    the image base.
  - Windows' own module (INFERENCE, Windows' documented behaviour, not measured here): one image view, so the
    allocation base is the module base and the headers are at it.
  - The weave already uses the allocation base of a caller as the image base (lighting_map, d3d12_xs.cpp 517-522).
- Risks:
  - (a) Thread safety: keep base and end as atomics, set at the top of D3D12XboxCreateDevice before g_device is handed
    out (12918).
  - (b) Slot 16 before the device: not possible. It sits only in g_device's table (12870-12878, the only reference).
    The guard can stay.
  - (c) The builder taken for the program: its calls come from 0x7FF8E545C4E4 (port line 156) and 0x7FF833A0C4E4
    (boot line 310), outside both program ranges (MEASURED), so it stays a library. That this is the builder is
    INFERENCE from INDEX/FINDINGS. The builder could only be taken for the program if it made the first
    D3D12XboxCreateDevice call. There is exactly one call per run (MEASURED), but who makes it is not logged.
  - (d) Shader store and vkd3d cache: not affected. The store keeps translations of single shaders, not this decision
    (6397-6413), and the port made no pipelines.
  - (e) Boot runs change only if the program made a root signature from code in no module outside its image. The game
    test check in section F catches that.

## 5. What the record says that the plan misses
- FINDINGS 2026-11-29 (line ~4290) already saw "a root signature not made by the program's own code" in a boot
  measuring run ("not read"). It is still there: 013142 lines 9621 and 9711, 5 pipelines and 4 shaders. The plan
  neither explains nor changes them. The game test should expect them unchanged.
- SEQUENCE.md beat 3 says of slot 86 "most are made", and the FINDINGS Current state says "about 49,500 made". Both
  are true only for the boot tool so far. AGENTS.md: change the SEQUENCE entry in the same commit as the code. The
  plan names no SEQUENCE or FINDINGS change. Nothing in SEQUENCE or INDEX contradicts the plan.

## Verdict
GO WITH CHANGES:
1. The new line at device creation names the image's base and size, the return address as image+offset, and the
   file Windows knows at that base (port: game_scarlett_master.exe; boot: none). Optional, for ExCorvus to decide:
   take the range only if the image carries the program's own mark __XMemAllocationHooks__. That is the same test
   xmem_start.cpp 105-108 uses to know the program. If the mark is missing, log it and take nothing.
2. Base and end as atomics, noted on the first call only. A second call is logged and does not replace them.
3. Rewrite the comment at d3d12_xs.cpp 7067-7070, and say that console.cpp's hosted base is the same knowledge held
   in another library.
4. FINDINGS entry for port 01:35 (store loaded, 0 of 32,768 made, the cause), and the Current state and SEQUENCE
   beat 3 entry fixed in the commits that change the code.
5. Game test expectations: the four lines; 49,560 made and 4,096 not in both runs; the 5 pipelines with the same
   reason in the measuring run unchanged; the new line at 0x140000000.
