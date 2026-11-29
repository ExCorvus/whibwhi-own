// The interface of whiwhi_addr.dll: where the elements of a texture lie in memory for one of the console GPU's
// arrangements ("swizzle modes"), asked of AMD's public address library.
//
// The program's archive textures lie in its memory in the console GPU's block arrangement (layout number 0x105 and
// others, FINDINGS.md 2026-11-28). AMD publishes the rule for these arrangements as its address library (MIT licence,
// part of its open-source driver). That library is not part of this repository (AGENTS.md rule 8): the user gets its
// source, scripts\setup_addrlib.ps1 builds it together with weave\addr_bridge.cpp into whiwhi_addr.dll beside the
// weave. This header is the weave's own description of that DLL's three functions; nothing of AMD's is in it.
//
// Everything is counted in elements, not pixels: a block-compressed texture is a surface of its 4 x 4 blocks (8 or
// 16 bytes each).
#pragma once

#include <cstdint>

extern "C" {

struct WhiwhiAddrSurface {
    std::uint32_t mode;          // AMD's swizzle mode number (the program's layout number minus 0x100)
    std::uint32_t kind;          // 0 one-dimensional, 1 two-dimensional, 2 three-dimensional
    std::uint32_t element_bits;  // 8, 16, 32, 64 or 128
    std::uint32_t width;         // of level 0, in elements
    std::uint32_t height;
    std::uint32_t slices;        // array slices, or the depth of a three-dimensional texture
    std::uint32_t levels;
};

struct WhiwhiAddrLevel {
    std::uint64_t offset;  // where the level starts, in bytes from the start of the texture's memory
    std::uint32_t pitch;   // elements in one row of the level as it is laid out
    std::uint32_t height;  // rows of the level as it is laid out
    std::uint32_t width_elements;
    std::uint32_t height_elements;
};

// Both return 0 when done, AMD's own return code when the library refused, a negative number for the bridge's own
// refusals (-1 bad arguments, -2 the memory given is shorter than the texture).
//
// whiwhi_addr_layout: the size of the whole texture, its alignment, and one record per level (`levels` has room
// for surface->levels records).
typedef int (*WhiwhiAddrLayoutFn)(const WhiwhiAddrSurface* surface, std::uint64_t* whole_bytes,
                                  std::uint32_t* alignment, WhiwhiAddrLevel* levels);

// whiwhi_addr_rows: copies one level of one slice out of the texture's memory into plain rows (`row_bytes` from one
// row to the next, at least width_elements * element_bits / 8).
typedef int (*WhiwhiAddrRowsFn)(const WhiwhiAddrSurface* surface, std::uint32_t level, std::uint32_t slice,
                                const void* memory, std::uint64_t memory_bytes, void* rows, std::uint64_t row_bytes);

// whiwhi_addr_self_check: on a small made-up texture, the rows copied by whiwhi_addr_rows are compared with the
// place the library names for every single element. 0 when all agree.
typedef int (*WhiwhiAddrSelfCheckFn)();

}  // extern "C"
