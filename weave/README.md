# weave

The runtime, the console libraries it provides, the tools and the tests. All of it is our own code.

## The core (static library `whiwhi_weave`)

- `image.hpp` / `image.cpp` — reads a 64-bit Windows executable image: headers, sections, data directories. Can
  lay the image out as it sits in memory.
- `imports.hpp` / `imports.cpp` — lists every library the image imports and, per function, its name or ordinal
  and the slot the loader fills.
- `loader.hpp` / `loader.cpp` — places the image at its preferred address (or elsewhere, applying its
  relocations), connects each import, gives the image thread-local storage, sets page protections and registers
  its exception table. An import nothing provides gets a stub that reports the call. In its in-memory copy only,
  the loader also replaces breakpoint bytes in stubs that the image's tables point at, and a breakpoint that
  directly follows an indirect call (`nop_loader_stubs`). The loader does not start the image.
- `thread_block.h` / `tls_seat.cpp` — the 64 KiB per-thread block lent to the loaded image. It lives in the
  thread-local section of the tool's own executable, so Windows gives it storage index 0, the index the game
  expects to own.
- `host_libraries.hpp` / `host_libraries.cpp` — connects an import to the library of the same name: the weave's
  own library beside the tool first, otherwise the PC's.
- `console.hpp` / `console.cpp` — the few imports that are not answered by the same-named library: `VirtualFree`
  goes to the memory library, `GetModuleHandleA/W(NULL)` answers with the loaded game image, and file calls on
  the drive letter the console mounts the game's package as are answered from the game folder, read-only. Also
  connects the allocation routines the game exports to the memory library. The game's network imports go to
  Windows and to the installation's own web library (since 2026-11-30).
- `offline.hpp` / `offline.cpp` - the old network boundary, not connected since 2026-11-30: a refusal for every
  imported function that would open a socket, resolve a name or make an HTTP request. Kept with its own test.
- `hosting.hpp` / `hosting.cpp` — address model for showing the game's memory to the GPU: one range,
  `device_address = heap_base + (game_va - flat_base)`. Not yet connected to a GPU.
- `shader_container.hpp` / `shader_container.cpp` — recognises the two headers the game's shader bytes arrive
  with; it names no instruction stream it cannot prove.
- `shader_isa.hpp` / `shader_isa.cpp` — reads the instruction words of a console shader. An instruction it cannot
  classify is reported, not guessed.
- `shader_translate.hpp` / `shader_translate.cpp` — translates a console shader to SPIR-V, kept in memory. Today
  it handles straight-line compute shaders of a handful of instructions and refuses everything else.
- `spirv.hpp` / `spirv.cpp` — our own small SPIR-V writer.

## The console libraries (one DLL each, named as the game imports them)

- `xmem.h` / `xmem.cpp` → `xmem.dll`. The console's memory library: 64 KiB physical pages, address ranges the
  pages are mapped into, committed memory. Keeps a record of every region with the flags the game asked for. Writes
  bytes into physical pages named by their entries, for the storage library (`whiwhi_xmem_write_pages`).
- `xmem_start.cpp` (in `xmem.dll`) — the memory library's start-up moment, which Windows runs before the program's
  first instruction when the program is the process's own program. For a program made for the Windows console (it
  exports its allocation routines) it attaches the fault report and the weave's own answers there; in the boot
  tool, a test or a helper it attaches nothing. When that process has no place for the weave's words (the program
  was started by itself), it gives the process a log file: `%LOCALAPPDATA%\whiwhi\port-logs\<time>.log`.
- `own_log.hpp` — one line of the log written with one write to the process's standard error handle, asked at each
  write; used by the files of the memory library, whose own C runtime started before the log file was there.
- `own_process.hpp` / `own_process.cpp` (in `xmem.dll`) — the weave in the program's own process, when Windows
  itself starts the executable with the weave's libraries beside it: the answers the weave gives itself (the list
  in `console.cpp`) are written into the program's import address table, the table Windows fills; the program's
  allocation routines go to the memory library; Windows is told that the process counts in the screen's own
  pixels. No instruction of the program is changed.
- `fault_report.hpp` / `fault_report.cpp` (in `xmem.dll` and in the boot tool) — what is written down when the
  program stops at an exception: where, the registers and what they point at, the calls that led there. Only
  writing. In a measuring run it also writes down the objects on the way to an access fault (what each calling
  function kept, and what those places hold), read only.
- `decoder_border.hpp` / `decoder_border.cpp` (measuring runs) — a listener at the border to the installation's
  video decoder: which file and memory functions the program hands it, how often the decoder calls them, what it
  opens through Windows itself, and the program's plain Windows file reads. Everything is passed on unchanged.
- `input_border.hpp` / `input_border.cpp` (measuring runs) — a listener in front of Windows' input object
  (GameInput): which methods the program calls, which devices Windows reports to it. Everything is passed on
  unchanged.
- `d3d12_xs.h` / `d3d12_xs.cpp` → `d3d12_xs.dll`. The console's graphics entry points. Creates a PC D3D12
  device and hands the game its own objects around the PC ones: functions the two share are forwarded, the
  console-only ones the game uses are written out as they are measured (queues and submission, command lists,
  fences, the frame clock, descriptor heaps, buffers over the game's own memory, textures, display surfaces,
  presentation to the game's window), and every other one logs its arguments once and answers "not
  implemented". Draws are held while no pipeline state exists.
- `xcrdapi.h` / `xcrdapi.cpp` → `XCRDAPI.dll`. The console's file-read library: our own factory, file, status
  array and queue. The queue holds its requests and status writes until the program's go (Submit, or past half its
  capacity, as Microsoft documents the console's queue); then it hands the reads to Windows' own I/O ring and returns
  without waiting. When the program next asks a status or enqueues, the bytes Windows has read go to their place: the
  address the game names, or the physical pages its page-table entries name (a read whose entry is still empty waits
  until the program names its page). A packed piece is unpacked as the console's hardware does it: zlib, then BCPack
  (through `whiwhi_bcpack.dll`). Each status is written when every entry before it is finished; a tally of the whole
  start counts every request by file, kind and reason.
- `inflate.hpp` / `inflate.cpp` — our own zlib decoder (written from the public format description), built into
  `XCRDAPI.dll`.
- `xgameruntime.h` / `xgameruntime.cpp` → `xgameruntime.dll`. The runtime library the game loads at start:
  its end and the interfaces measured with Windows' own runtime are passed to that runtime unchanged; at its
  start the program's word "this process is a packaged app" is kept by the weave, and Windows' own runtime is
  woken as an ordinary PC program, which is what the process is for Windows (woken as a package it refuses every
  part that hangs on one; `WHIWHI_START_AS_PACKAGED=1` hands the word on as given);
  the program's network part is the weave's own object in front of Windows' (what the connection is and the local
  port are Windows' answers; questions about a server stay with the weave and end as a request that could not
  connect; sending stays closed); the user is the local Windows user and the saves are kept on the PC, both answered
  by the weave's own objects; the title's own number is read from the installation's identity file and given by
  the weave, so that this question does not reach Windows' Xbox part; a pair not measured yet is refused and
  logged.
- `acp_hal.h` / `acp_hal.cpp` → `AcpHal.dll`. Console audio hardware library: the memory functions are real;
  `AcpHalCreate` hands out the sound chip of `acp_chip.hpp` / `acp_chip.cpp`, which decodes the program's XMA2
  voices into their rings through FFmpeg's XMA2 decoder (built by `scripts/setup_ffmpeg.ps1`, loaded at run time).
  The program mixes and plays the samples itself. Without FFmpeg the chip answers "not implemented".
- `xapu.h` / `xapu.cpp` → `xapu.dll`. The stream channel: connects and gives the program its sound area (memory
  from Windows, the size the program's descriptor names), answers open, close and reset with the results the
  program expects, and decodes submitted packets with libopus (loaded from beside it) when libopus reads them as
  exactly the samples asked for.
- `chad.h` / `chad.cpp` → `chad.dll`. A console audio library: a skeleton that logs and answers failure.
- `amd_driver_standin.cpp` → `amdxc64.dll`. The weave's stand-in under the name of AMD's Direct3D 12 driver
  library. AMD's Direct3D FSR looks for a library of that name and asks it one thing; the stand-in hands that
  question to the driver's own FSR 4 library and lets the graphics device answer the Anti-Lag one. Built and tested
  (`tests/test_amd_driver_standin.cpp`); in the port only together with AMD's Direct3D FSR.
- `fsr_upscaler_door.cpp` → `amd_fidelityfx_upscaler_dx12.dll`. The weave's thin file under the name AMD's D3D12 FSR
  loader opens its upscaler by: the loader's five public FidelityFX calls go to the graphics library
  (`whiwhi_up_*` in `d3d12_xs.cpp`), which translates them back into the Windows console's terms and hands them to
  the installation's own upscaler (`amd_fidelityfx_upscaler_xbox.dll`).
- `xg_xs.h` / `xg_xs.cpp` → `xg_xs.dll`. The texture layout library: for a description in one of AMD's block
  modes, the Windows console's own arrangement from AMD's address library (`whiwhi_addr.dll` beside it): sizes,
  places, the 64 KiB tiles the program asks for, and copies in and out through the arrangement; for rows, the
  untiled layout of the program's own arithmetic. Formats in the public format list; everything else is refused.
  When the program leaves the choice of a texture's arrangement to the library, it answers "rows" (the program's
  own number 0x100). The device's own choice for a description that leaves it open (`whiwhi_xg_device_layout`):
  AMD's chooser, asked through `whiwhi_addr.dll`; the graphics library answers "how much memory does this texture
  need" with that arrangement's size.
- Texture views in `d3d12_xs.cpp` (`file_textures`): a view of a texture from the archives (any block mode) is
  answered with the bytes found by the program's page record, put into rows by AMD's rule (`whiwhi_addr.dll`,
  which therefore has to stand beside the weave); a view of a texture the program made itself is answered with its
  rows as they lie, nothing rearranged. Both become a PC texture filled over a queue of the weave's own.

## Tools

- `list_imports <image file>` — the imported libraries and function counts.
- `describe_image <image file>` — what the image asks of a loader: base, sections, data directories,
  relocations, thread-local storage.
- `connect_imports <image file> [library folder] [--names]` — loads the image without starting it and reports
  which imports connect.
- `boot_image <image file> [library folder] [--seconds N] [--no-callbacks] [--same-thread]` — loads the image
  and starts its entry point; logs calls to imports nothing provides, and faults with a backtrace.
- `windows_check <result file>` — the helper of the "Windows accepts" game test: started by the graphics library
  when `WHIWHI_WINDOWS_CHECK` is set, it hands the copies it is sent to Windows' own Direct3D 12 and writes both
  answers side by side.
- `texture_proof <result file>` — the helper of the texture proof: started by the graphics library in a measuring
  run when `WHIWHI_TEXTURE_PROOF` is set, it is sent a few textures as they lie in the program's memory, asks
  AMD's address library (`whiwhi_addr.dll`) for their arrangement, and shows them in a window as the bytes lie and
  rearranged. Numbers go to the result file; no picture is written to disk. In the same run it is also the lens
  (ExCorvus, 2026-11-29: "what this texture proof is only a decoder"): every texture the graphics library answers
  a view of (archive textures after rearranging, textures the program made itself) and every texture the program
  writes in its own memory is shown as a tile with a line saying who made it and how, so that eyes can say what
  each one is. What the card holds for a texture the program draws into is not shown.
- `addr_bridge.h` / `addr_bridge.cpp` — `whiwhi_addr.dll`, the weave's own small interface to AMD's public address
  library (where each element of a texture lies in a given arrangement, the arrangement as a whole with its tail and
  blocks, a texture put into rows and rows put into a texture, and the arrangement the library's own chooser picks
  for a texture whose description leaves it open). Not built by
  `build.cmd`: `scripts\setup_addrlib.ps1` builds it together with AMD's library from a checkout you get yourself.
- `bcpack_bridge/` — `whiwhi_bcpack.dll`, the weave's own small entry point (Rust) to Ahmet Dedeler's bcpack-rs, which
  unpacks BCPack where the console's hardware does. Not built by `build.cmd`: `cargo build --release` builds it
  together with bcpack-rs from a clone you get yourself (docs/BUILD-AND-RUN.md, NOTICE.md).
- `vkhost_probe` — checks that the GPU can read ordinary host memory without a copy. Built only when the Vulkan
  SDK is installed.

## Tests

`tests/` holds 17 tests (hosting, image, imports, loader, thread_storage, console, xmem, d3d12_xs, shader,
shader_container, offline, acpxapu, chad, xcrdapi, inflate, xg, gfx_stubs). They use made-up inputs only: no
game files, no GPU.

## Build and test

```
build.cmd
```

MSVC with the CMake and Ninja that come with the Visual Studio Build Tools.
