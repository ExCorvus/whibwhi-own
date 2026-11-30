# What is inside the exe - the programs it is made of (read-only survey, started 2026-11-28 night)

ExCorvus's task (2026-11-28): "measure the EXE do not only look for the things we need right now. there are like 4
different executions in the code and you are being thrown off. they are like their own small programs inside the
EXE. you need to extract what they do, write it down clearly and save it. you will look at our code and what is
missing and note every single weird function in the code."

Everything here is read from game_scarlett_master.exe (1.0.2.1) with measure/pe_image.py, read-only. Scripts and raw
outputs: this folder (s1..sN .py / .txt). M = measured, I = inferred from what was measured.

## 1. The exe as a file (M, s1)

- One image, 120 MB. Entry point 0x56a1ec8. Two TLS callbacks (run before the entry point and at every thread start):
  0x55dd4f4, 0x55e2ebc. One export: `__XMemAllocationHooks__` (data 0x6844380) - the console memory library looks
  this up to hand the program's own allocator hooks in.
- No second executable is embedded (no MZ/PE header inside). Embedded: 11 'DXBC' shader containers (10 in .data at
  0x688e13c.., 1 in .text), 2 PNG, 1 DDS header, 1 Bink signature.
- Special sections: `.retplne` (225 bytes, 'RetpolineV1' records - the list of indirect-call places the OS loader
  may rewrite for Spectre protection), `.voltbl` (1.8 KB, Microsoft compiler's volatile-access table), two `.xbld`
  (build records, below).
- 587 imported functions from 60 libraries (s2_imports.txt). Not imported: xgameruntime (loaded at run time through
  QueryApiImpl), no XInput, no DXGI, no audio library of Windows (sound goes through chad/xapu/AcpHal).

## 2. Four builds in one exe (M, s2 .xbld)

The `.xbld` sections carry the build stamp of every development kit whose code was linked in. There are four
distinct build stamps:

| # | kit | compiler | stamp |
|---|-----|----------|-------|
| 1 | April 2025 GRDK + GXDK Update 2 (10.0.26100.4061) | Rockstar's clang 19.1.7 "RSG-LLVM 0.0.55" | 0x65F40FDD |
| 2 | April 2026 GRDK Update 1 (10.0.26100.7839) | RSG-LLVM 0.0.105 | 0x65F41E9F |
| 3 | April 2026 GRDK + GXDK Update 5 (10.0.26100.7901), build type **profile** | RSG-LLVM 0.0.105 | 0x65F41EDD |
| 4 | October 2025 GRDK (10.0.26100.6151), in its own discardable .xbld | Microsoft C++ 19.29.30159 | 0x65F41807 |

So the exe is linked from parts that were compiled a year apart, with two different compilers. The GXDK part of the
newest kit says `clientbldtype=GXDK,profile`.

## 3. Which code comes from which compiler (M, s3, s10, s11)

- 298,742 functions (.pdata). Almost none use C++ exceptions: 219 use the handler of Microsoft's compiler
  (__CxxFrameHandler4), 161 the older one (__CxxFrameHandler3), 4 Windows' structured handler, 212 two own
  handlers (fn 0x5614b98, 0x55e9f88).
- Function-start fingerprint (Microsoft's compiler saves registers into the caller's home slots; clang pushes them):
  the Microsoft-built code is one block, **0x55db9c0 - 0x5648cf8** (600 of 1,147 functions there), plus small pieces at
  0x565e820, 0x56a18b0 (the entry point's start-up code) and 0x5f3c8d0 at the end of .text.
- That block holds (by the texts it uses): the **GDK runtime loader** (QueryApiImpl, InitializeApiImpl(Ex/Ex2),
  "XGameRuntime is missing required dependencies, run GamingRepair.exe", GetPackagesByPackageFamily), the **Xbox Live
  services library** (XblInitialize, achievements, privacy, presence, string verify, real-time activity, its own
  "FAULT INJECTION" test hooks, "%hs (hr=0x%08x)"), **Breakpad** (crash dumps: MiniDumpWriteDump, and an uploader
  over WinHTTP, source path c:\code\xbox\breakpad\...), and the C++ standard library pieces they use.
  -> build 4 (October 2025, Microsoft compiler) = the Microsoft libraries + Breakpad.
- Everything else (about 91 MB) is clang code. It is not in blocks: game code, the UI system and the libraries below
  are spread through the whole .text (the function order was rearranged by the build, I: profile-guided ordering).

## 4. The programs inside (M by texts; s4, s12)

1. **The game itself** (RAGE engine code: streaming, world, AI, vehicles, audio engine 'aud...', particles 'ptxu_',
   water, shaders by name, scripts' save blocks). Most of the code.
2. **Scaleform GFx with its own ActionScript 3 virtual machine** ('avmplus', 'flash.display.*', 'Error #1063',
   'http://adobe.com/AS3/2006/builtin', 'Failed to load SWF file', 'scaleform_shaders_cb_%08X', its own renderer
   'Scaleform::Render::HAL::...'). The UI is a program of its own: .gfx/.swf movies with AS3 bytecode, run by this VM.
   Many of its library methods answer "The method ... is not implemented / not supported because core dependencies
   have been removed". **The fault at image+0x161b994 is inside this program** (creating flash.display.Sprite).
3. **Microsoft's libraries** (block 0x55db9c0..): GDK runtime loader, Xbox Live services, Breakpad crash reporter.
4. **Network / security stack** (clang): an OpenSSL-style certificate/TLS library ('-----BEGIN CERTIFICATE...',
   'master secret', 'extended master secret'), Rockstar's online services ('%s.ros.rockstargames.com',
   'support.rockstargames.com/ingame-msg', 'ros.cloud.file.changed'), XStore/XUser/XNetworking callers.
5. Smaller: speech text in SSML ('<speak version="1.0"...'), Bink video interface, FidelityFX/FSR caller, the
   DirectStorage file device ('fiDeviceDirectStorage').
- Platform name lists at 0x5fc6b78 / 0x60d4c48 / 0x614f708 ('XboxOne', 'Scarlett', 'Win32', 'PlayStation', ...)
  belong to the Xbox Live services (friends/multiplayer platform names), not to a hardware switch.

## 5. Threads (M, s5, s6)

- CreateThread is called from two places only: fn 0x1ad0fd0 (the program's thread starter; every thread starts in
  the trampoline fn 0x2215ea0, created paused, flag 4) and fn 0x55e86a0 (Microsoft block, 64 KB stack, start
  0x55e8b00, I: Breakpad's or the runtime loader's own thread).
- fn 0x1ad0fd0 is reached from 27 places (the wrapper fn 0x1ad0ef0 and 5 direct). Thread names are hashes (e.g.
  0xec9fe6d3), one plain name: 'aiNavThread'. Start functions and stack sizes are in s6_thread_list.txt. The hang
  watchdog (fn 0x2215a60, 40 KB stack, priority 15) is one of them.
- Four thread start functions have no .pdata entry (0x5b94c00, 0x2592c40, 0x5c60800, 0x43adc30) - see weird list.

## 6. Static call map (M, s8, s9)

- 825,066 direct call/jump edges, 62,311 function addresses taken in code, 160,671 function addresses stored in data
  (53,210 different functions - method tables).
- From the entry point, the TLS callbacks and the 28 thread starts, direct calls + taken addresses + method tables
  reached by address reach only 1,919 functions (0.7 MB). The rest (91.7 MB) is reached only through tables filled at
  run time. I: the program is assembled at run time - start-up code registers its parts into tables, and the parts
  run from there. A static map from the start points cannot show the separate programs; following run-time tables
  would be needed.

## 7. Places where the program picks its own path (M, s19-s22)

- **The one version gate** (fn 0x2478440, the window and graphics start): it asks the game runtime for the system
  information (fn 0x55dea0c, a 0x90-byte answer = the shape of XSystemGetAnalyticsInfo: system version, host system
  version at +8, family, form), and if a setting byte (0xa9438f4) is 1 and the **host system version is at least
  10.0.26100.9628**, it calls the graphics device's method +0x188 (slot 49) with (0x11f, 1) and sets the flag
  0x765a6d9. ExCorvus's Windows is 10.0.26300.9974 (26H2), newer than the gate. The weave has no slot 49 in its device
  table and would log "method slot 49 called - not provided"; that line is in no run -> the path is not taken in our
  runs. Which condition stops it (the setting byte or the version answer from Windows) is not measured.
- The runtime loader (fn 0x55e2a70) initialises the game runtime with the kit version 26100.7901 (April 2026 Update 5)
  and 25398.10002 (fn 0x56a2070, three variants by flags). Windows' runtime answers 0 (runs).
- No other packed 10.0.x.y version is compared anywhere in the code (s22). The platform name lists are Xbox Live's.

## 8. Unusual code, function by function (M, s13, s14)

- **fn 0x4fb0ad0 - waits for the graphics chip with AMD's MONITORX/MWAITX** (the only use in the exe). Asks an object
  (method +0x60) for the address of a counter, then sleeps on that memory until the low 56 bits reach the wanted value
  (all ones = device lost). Called through fn 0x4fb0a90 from 15 places (fn 0x9796d0, 0x2474740 - next to the fatal
  stop -, 0x4fb0910, 11x fn 0x5eb2a00). This is the fence's value address: the weave answers it (fence slot 12,
  d3d12_xs.cpp "fences"), kept up to date by a Windows thread-pool wait at each value the program asks the queue to
  signal. Our own comment names the gap: a fence value written any other way (I: by the GPU from a command list) is
  not followed.
- **CPU feature checks** (CPUID/XGETBV): fn 0x21a2911 (6 callers in fn 0x21a27b4), fn 0x21af720 (game part), fn
  0x55e9d74 (Microsoft start-up code). Not read further.
- **Fast fail** (int 0x29, stop at once): fn 0x55e9bcc, 0x56004c0, 0x5600570 (Microsoft block).
- **Thread starts without a .pdata entry**: 0x5b94c00, 0x2592c40, 0x5c60800, 0x43adc30 - each is a single jump to the
  real thread function (0x1da8740, 0x2592c50, 0x1e95040, 0x43adc40). Harmless, but invisible to a .pdata-only search.
- **lfence** in the hang watchdog fn 0x2215a60 (twice) and 6 other functions; **mfence** in 22 functions.
- Not present anywhere: system calls (syscall/sysenter/int 0x2e), reading the CPU clock (rdtsc/rdtscp), performance
  counters, privileged instructions, fs/gs base writes, transactional memory. The program reaches the system only
  through its imports and the runtime.
- Normal but large: ~42,000 thread-local reads through gs:[0x58] (needs the loader's TLS set-up), ~2,600 spin-wait
  pauses in ~2,000 functions.

## 9. Bytecode machines inside (M, s15-s18; names not read)

- Switch readers that take their case number as a byte from a stepping pointer (bytecode interpreters):
  fn 0x1055e90 (11.5 KB, 97 cases, reached from fn 0x1055530), fn 0x4e80070 (36.5 KB, two readers of 96 cases,
  reached from fn 0x4e7f410). fn 0x61d090 (23.5 KB, 167 cases, reached from fn 0x5348a60 next to the UI value
  function fn 0x5349570) - I: part of the UI's ActionScript machine. Which machine each one is was not read (ExCorvus:
  no deep logic dives). No 'threaded' interpreter (no function with 8+ jumps through one table).
- Other big switches (fn 0x5cc3120 576/561/420 cases, fn 0x45e4960 241, fn 0x1e34880 123) do not read a byte from a
  stepping pointer - I: data-format readers, not machines.

## 10. What the weave answers and what it does not (M, run 2026-11-28 01:43)

- All 587 imports are answered (calls.tsv: 587 provided).
- Not answered: device slots 57, 61, 67; command list slots 44, 47, 48, 70, 71, 72, 74, 75, 126, 131, 132, 142, 146;
  slot 62 for the program's own compute shaders (2,689 asks); the storage queue's +0x30; the texture computer's +0x50.
- Pipelines (slot 86): 2,925 made; the refusals are the translator's open instructions and the sampler-table gap
  (45,900 asks on 'a sampler taken from a table at a place computed at run time'), all in wants.txt of the run.
- Not in our code at all: device slot 49 (behind the version gate above).