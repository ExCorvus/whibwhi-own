# NOTICE — origin and required credit

Copyright (C) 2026 ExCorvus.

**This project and its approach originated with [ExCorvus](https://github.com/ExCorvus).**

The reverse-engineering findings, the memory/rendering model, and the porting approach documented here
(`FINDINGS.md`, `ATTRIBUTION.md`) are her original work, developed with an AI coding agent
(see `ATTRIBUTION.md` for the split of ideas vs implementation).

## Microsoft's Direct3D 12 Agility SDK runtime (Microsoft's licence)

Since 2026-12-04 the weave answers the game's Direct3D 12 calls on a PC device made by Windows' own Direct3D 12, with
the runtime of **Microsoft's DirectX 12 Agility SDK** (`D3D12Core.dll` of the NuGet package Microsoft.Direct3D.D3D12,
signed by Microsoft) in a folder `D3D12` beside the game's program file. It is not vendored into this repository:
get the package from Microsoft (see `docs/BUILD-AND-RUN.md`); its licence comes with the package.

## Third-party library used at run time until 2026-12-04: vkd3d-proton (LGPL-2.1)

Until 2026-12-04 the weave answered the game's Direct3D 12 calls on a PC device made by **vkd3d-proton** (Direct3D 12
implemented on Vulkan); that road is cut (ExCorvus: "vulkan is not necessary anymore"). vkd3d-proton is copyright
its authors (Valve / Hans-Kristian Arntzen / contributors) and licensed under the **GNU Lesser General Public License
v2.1**; its source and license are at <https://github.com/HansKristian-Work/vkd3d-proton> (see its `LICENSE` and
`COPYING.LESSER`).
This project uses a fork of it, <https://github.com/ExCorvus/vkd3d-xbox>, under the same licence, whose shader
translator dxil-spirv (MIT, copyright its authors) comes from the fork <https://github.com/ExCorvus/dxil-spirv-xbox>:
the door, which writes the game's shaders in the graphics card's own words. The port is built from both forks'
branch `door-drawing` (`whibwhi-own` holds an earlier state); since 2026-12-03 their newest commits stay on the PC
(AGENTS.md, "Commits"). It is not vendored into this repository: build it separately (see `docs/BUILD-AND-RUN.md`)
and place the built `d3d12.dll` (as `d3d12_vk.dll`) and `d3d12core.dll` beside the game's program file. ExCorvus
approved reusing it with these notices on 2026-11-24. The LGPL requires that users can relink/replace it — that
holds here, since it is loaded by file name at run time, and Windows' own `d3d12.dll` is loaded when no
`d3d12_vk.dll` lies there.

## Third-party library used at run time: FFmpeg (LGPL-2.1)

The weave's sound chip (`weave/acp_chip.cpp`) decodes the program's XMA2 audio with **FFmpeg**'s XMA2 decoder
(libavcodec and libavutil). FFmpeg is copyright its authors and licensed under the **GNU Lesser General Public License
v2.1 or later** for the parts used here; its source and licence are at <https://ffmpeg.org> (see its `LICENSE.md` and
`COPYING.LGPLv2.1`). It is not vendored into this repository: `scripts/setup_ffmpeg.ps1` builds only its XMA1/XMA2
decoders from a source checkout you get yourself, and places `avcodec-*.dll` and `avutil-*.dll` beside the weave's
libraries. They are loaded by file name at run time, so they can be replaced with any compatible build.

## Third-party library used at run time: libopus (BSD 3-clause)

The weave's stream channel (`weave/xapu.cpp`) decodes the program's streamed sound packets with **libopus**, the Opus
decoder. It is copyright Xiph.Org, Skype Limited, Octasic, Jean-Marc Valin, Timothy B. Terriberry, CSIRO, Gregory
Maxwell, Mark Borgerding and Erik de Castro Lopo, and licensed under the **BSD 3-clause licence**; its source and
licence are at <https://github.com/xiph/opus> (see its `COPYING`). It is not vendored into this repository:
`scripts/setup_opus.ps1` builds the library alone from a source checkout you get yourself and places `opus.dll`
beside the weave's libraries, where it is loaded by file name at run time.

## Third-party library used at run time: AMD's address library (MIT)

The arrangement of a texture's elements in memory (which element lies where, level by level) is asked of **AMD's
address library** (addrlib), the public code AMD's own drivers use for it. It is copyright Advanced Micro Devices,
Inc. and licensed under the **MIT licence**; its source and licence are in AMD's Platform Abstraction Library,
<https://github.com/GPUOpen-Drivers/pal> (`src/core/imported/addrlib`, see `LICENSE.txt`). It is not vendored into
this repository: `scripts/setup_addrlib.ps1` builds it from a checkout you get yourself, together with the weave's
own small interface to it (`weave/addr_bridge.cpp`), into `whiwhi_addr.dll` beside the weave. The public source
builds as it is only with GNU-style compilers; the script makes the Windows compiler's choice of 64-bit integer
type in a copy of the source, as the library's own comments name it, and leaves the checkout untouched.

## Third-party library used at run time: AMD's FSR (AMD's binary licence)

The game asks for its upscaler through the installation's own `amd_fidelityfx_loader_xbox.dll`. The weave answers
those imports and redirects the game's FSR calls (create, configure, query, dispatch, destroy), with the PC objects
behind the ones they name, to **AMD's FSR for Direct3D 12**, which the port places beside the game's program file:
the signed `amd_fidelityfx_loader_dx12.dll` and `amd_fidelityfx_upscaler_dx12.dll` from AMD's FidelityFX SDK
(<https://github.com/GPUOpen-LibrariesAndSDKs/FidelityFX-SDK>, release v2.4.0, `Kits/FidelityFX/signedbin`). The
installation's own FSR files stay in their place. Behind AMD's Direct3D FSR answers the FSR 4 library of AMD's
graphics driver installed on the PC, through AMD's own driver library (`amdxc64.dll`). Until 2026-12-04, while the
device ran on Vulkan, the weave's own `amdxc64.dll` stood in under that library's name and passed FSR's request on
(credit for what it was read from in `ATTRIBUTION.md`). Between
2026-12-02 evening and 2026-12-03 the port placed AMD's Vulkan FSR (`amd_fidelityfx_loader_vk.dll`,
`amd_fidelityfx_upscaler_vk.dll`) instead.

AMD's binaries are copyright Advanced Micro Devices, Inc. and licensed under AMD's licence for those binaries
(`docs/license.md` of the SDK): installing, copying and distributing them in binary form is allowed, with AMD's
notice and disclaimers kept; reverse engineering, decompiling or disassembling them is not. The weave only calls
their public functions (`weave/d3d12_xs.cpp`, the FSR redirect) and reads nothing inside them; its use of FSR's
names and structures follows the SDK's public headers and its MIT-licensed source (`Kits/FidelityFX/api`). They are
not vendored into this repository: get the SDK release yourself (see `docs/BUILD-AND-RUN.md`) and place the loader
and the upscaler beside the game's program file.

## Third-party library used at run time: Microsoft's DirectStorage for Windows (Microsoft's licence terms)

The program's file reads are answered by **Microsoft's DirectStorage for Windows**: the weave's file-read library
(`weave/xcrdapi.cpp`) hands the program's requests to Microsoft's own factory, queues and status arrays. Its
`dstorage.dll` and `dstoragecore.dll` come from Microsoft's NuGet package `Microsoft.Direct3D.DirectStorage`
(version 1.4.0). They are copyright Microsoft Corporation and licensed under the Microsoft Software License Terms of
the DirectStorage SDK (`LICENSE.txt` in the package), whose list of distributable files names both of them. They are
not vendored into this repository: get the package yourself (see `docs/BUILD-AND-RUN.md`, "The program's reads") and
place both files beside the game's program file.

## Third-party library used at run time: bcpack-rs (MIT OR Apache-2.0)

Textures the program reads packed with BCPack (Microsoft's public `DSTORAGE_REQUEST_OPTIONS`, `BcpackMode`; on the
Windows console its hardware unpacks them while reading) are unpacked by **bcpack-rs**, Ahmet Dedeler's decoder
(<https://github.com/Ahmet-Dedeler/bcpack-rs>, commit `c23cf5cef7e4aa94f505734a76ebb25c42dc5621`), licensed **MIT OR
Apache-2.0**; its entropy layer comes from Microsoft's MIT-licensed `silicon-rans`
(<https://github.com/microsoft/silicon-rans>), and its credits name the projects its findings build on. The method is
described in Microsoft's patent US 11,234,023 B2 and its family (EP 3 991 303 B1 in Europe); this project uses it
privately, for interoperability with the user's own copy, not commercially. bcpack-rs is not vendored into this
repository and neither are its tables: you clone it yourself, and the weave's own small entry point
(`weave/bcpack_bridge`, MIT) is built with it into `whiwhi_bcpack.dll` beside the weave (see `docs/BUILD-AND-RUN.md`).

## Required credit (additional term under GNU GPL v3 §7(b)–(c))

This program is free software under the GNU General Public License v3 (or later). In addition, as permitted
by §7(b) and §7(c) of the GPL, the following attribution requirements apply to anyone who uses, builds on,
forks, or redistributes this code, its findings, or its approach:

1. **Keep this notice.** You must retain this `NOTICE.md` and the copyright/author attributions in any copy,
   fork, or substantial portion of the work, including modified versions.
2. **Credit the origin.** Any public use, fork, derivative, video, write-up, or redistribution that builds on
   this approach must give prominent credit to the original author:

   > Based on the GTA VI Xbox→PC porting approach originally created by **ExCorvus**.

3. **Mark changes.** If you modify the work, carry a prominent notice stating that you changed it, so the
   origin is not misrepresented.

These requirements are intended to be compatible with the GPL: they preserve author attribution and legal
notices and do not restrict the freedoms the GPL grants. If any part is held incompatible with the GPL, the
GPL terms prevail to the extent of the conflict, but the request to credit the origin remains.
