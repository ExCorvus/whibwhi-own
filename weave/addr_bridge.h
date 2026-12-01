// The interface of whiwhi_addr.dll: where the elements of a texture lie in memory for one of the console GPU's
// arrangements ("swizzle modes"), and which arrangement the device chooses when a description leaves it open, asked
// of AMD's public address library.
//
// The program's archive textures lie in its memory in the console GPU's block arrangement (layout number 0x105 and
// others, FINDINGS.md 2026-11-28). AMD publishes the rule for these arrangements as its address library (MIT licence,
// part of its open-source driver). That library is not part of this repository (AGENTS.md rule 8): the user gets its
// source, scripts\setup_addrlib.ps1 builds it together with weave\addr_bridge.cpp into whiwhi_addr.dll beside the
// weave. This header is the weave's own description of that DLL's functions; nothing of AMD's is in it.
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
// place the library names for every single element, and rows put in by whiwhi_addr_put_rows are read back; then
// the same comparison for volumes (thick and thin modes) and stacks. 0 when all agree.
typedef int (*WhiwhiAddrSelfCheckFn)();

// The arrangement as a whole, for one of the block modes (not mode 0, rows). On the console GPU's generation a
// slice of a texture with several levels starts with one block that holds all its small levels (the "tail"), and
// the larger levels follow it, the smallest first and level 0 last; the slices of an array follow each other.
struct WhiwhiAddrTiling {
    std::uint64_t whole_bytes;          // every level of every slice
    std::uint64_t slice_bytes;          // one array slice with all its levels (for a volume: the whole texture)
    std::uint32_t alignment;            // where the texture has to start
    std::uint32_t block_bytes;          // one block of the arrangement: 65536, 4096 or 256
    std::uint32_t block_width;          // elements across one block
    std::uint32_t block_height;         // rows of elements in one block
    std::uint32_t block_depth;          // slices of a volume in one block (1 for a two-dimensional texture)
    std::uint32_t first_level_in_tail;  // the first level that lies in the tail; the number of levels when none does
};

// whiwhi_addr_tiling: the arrangement as a whole, and one record per level as whiwhi_addr_layout gives it (the
// offset is from the start of the slice). Returns as whiwhi_addr_layout does.
typedef int (*WhiwhiAddrTilingFn)(const WhiwhiAddrSurface* surface, WhiwhiAddrTiling* tiling,
                                  WhiwhiAddrLevel* levels);

// whiwhi_addr_put_rows: the other way round from whiwhi_addr_rows - puts plain rows into their places in the
// texture's memory for one level of one slice.
typedef int (*WhiwhiAddrPutRowsFn)(const WhiwhiAddrSurface* surface, std::uint32_t level, std::uint32_t slice,
                                   void* memory, std::uint64_t memory_bytes, const void* rows,
                                   std::uint64_t row_bytes);

// A texture whose description leaves the arrangement to the graphics device (the public "layout unknown"), as
// the device's own chooser is asked about it: AMD's public address library chooses with its
// Addr2GetPreferredSurfaceSetting, the same library that lays the arrangements above.
struct WhiwhiAddrChoice {
    std::uint32_t kind;          // 0 one-dimensional, 1 two-dimensional, 2 three-dimensional
    std::uint32_t element_bits;  // one element: one pixel, or one 4 x 4 block of a block-compressed format
    std::uint32_t compressed;    // 1 when an element is a 4 x 4 block of pixels
    std::uint32_t width;         // of level 0, in pixels
    std::uint32_t height;
    std::uint32_t slices;        // array slices, or the depth of a three-dimensional texture
    std::uint32_t levels;
    std::uint32_t samples;
    std::uint32_t usage;         // the public resource flags: 1 render target, 2 depth-stencil, 4 unordered access,
                                 // 8 never read by a shader
};

// whiwhi_addr_choose: the swizzle mode the library's chooser picks (0 is plain rows). Returns as whiwhi_addr_layout
// does.
typedef int (*WhiwhiAddrChooseFn)(const WhiwhiAddrChoice* choice, std::uint32_t* mode);

// whiwhi_addr_place: where the element at x, y (in elements) of a level lies, in an array slice or a volume's layer,
// in bytes from the start of the texture's memory. Returns as whiwhi_addr_layout does.
typedef int (*WhiwhiAddrPlaceFn)(const WhiwhiAddrSurface* surface, std::uint32_t level, std::uint32_t x,
                                 std::uint32_t y, std::uint32_t slice, std::uint64_t* offset);

}  // extern "C"
