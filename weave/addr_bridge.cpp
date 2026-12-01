// whiwhi_addr.dll: the weave's bridge to AMD's public address library. See addr_bridge.h.
//
// This file is not built by weave\build.cmd: it needs AMD's headers and library, which are not in this repository.
// scripts\setup_addrlib.ps1 builds it on the user's PC.
#include "addr_bridge.h"

#include <cstdlib>
#include <cstring>
#include <mutex>
#include <vector>

#include "addrinterface.h"

namespace {

VOID* ADDR_API alloc_sys(const ADDR_ALLOCSYSMEM_INPUT* in) {
    return std::malloc(in->sizeInBytes);
}

ADDR_E_RETURNCODE ADDR_API free_sys(const ADDR_FREESYSMEM_INPUT* in) {
    std::free(in->pVirtAddr);
    return ADDR_OK;
}

std::mutex g_lock;
ADDR_HANDLE g_library = nullptr;

// Under g_lock. The library is set up for the second generation of AMD's "Navi" family (chip family 0x8F, revision
// 0x28 in the library's own list): the console GPU is of that generation. Measured with the library itself
// (FINDINGS.md 2026-11-29): for the arrangement the archive textures use (mode 5), the first generation (revision
// 0x01) and three different values of the address configuration register give the same place for every element.
ADDR_HANDLE library() {
    if (!g_library) {
        ADDR_CREATE_INPUT in = {};
        ADDR_CREATE_OUTPUT out = {};
        in.size = sizeof(in);
        out.size = sizeof(out);
        in.chipEngine = 0x0000000D;
        in.chipFamily = 0x8F;
        in.chipRevision = 0x28;
        in.callbacks.allocSysMem = alloc_sys;
        in.callbacks.freeSysMem = free_sys;
        if (AddrCreate(&in, &out) == ADDR_OK) {
            g_library = out.hLib;
        }
    }
    return g_library;
}

bool good(const WhiwhiAddrSurface* s) {
    return s && s->kind <= 2 && s->width && s->height && s->slices && s->levels && s->levels <= 16 &&
           (s->element_bits == 8 || s->element_bits == 16 || s->element_bits == 32 || s->element_bits == 64 ||
            s->element_bits == 128);
}

void fill(const WhiwhiAddrSurface* s, ADDR2_COMPUTE_SURFACE_INFO_INPUT& in) {
    in.size = sizeof(in);
    in.flags.texture = 1;
    in.swizzleMode = static_cast<AddrSwizzleMode>(s->mode);
    in.resourceType = static_cast<AddrResourceType>(s->kind);
    in.format = ADDR_FMT_INVALID;
    in.bpp = s->element_bits;
    in.width = s->width;
    in.height = s->height;
    in.numSlices = s->slices;
    in.numMipLevels = s->levels;
    in.numSamples = 1;
    in.numFrags = 1;
}

// Under g_lock.
int layout(const WhiwhiAddrSurface* s, std::uint64_t* whole, std::uint32_t* alignment, WhiwhiAddrLevel* levels) {
    ADDR_HANDLE lib = library();
    if (!lib) {
        return -1;
    }
    ADDR2_COMPUTE_SURFACE_INFO_INPUT in = {};
    ADDR2_COMPUTE_SURFACE_INFO_OUTPUT out = {};
    ADDR2_MIP_INFO mip[16] = {};
    fill(s, in);
    out.size = sizeof(out);
    out.pMipInfo = mip;
    const ADDR_E_RETURNCODE r = Addr2ComputeSurfaceInfo(lib, &in, &out);
    if (r != ADDR_OK) {
        return static_cast<int>(r);
    }
    if (whole) {
        *whole = out.surfSize;
    }
    if (alignment) {
        *alignment = out.baseAlign;
    }
    if (levels) {
        for (std::uint32_t m = 0; m < s->levels; ++m) {
            levels[m].offset = mip[m].offset;
            levels[m].pitch = mip[m].pitch;
            levels[m].height = mip[m].height;
            levels[m].width_elements = (s->width >> m) ? (s->width >> m) : 1;
            levels[m].height_elements = (s->height >> m) ? (s->height >> m) : 1;
        }
    }
    return 0;
}

// Under g_lock.
int tiling(const WhiwhiAddrSurface* s, WhiwhiAddrTiling* t, WhiwhiAddrLevel* levels) {
    ADDR_HANDLE lib = library();
    if (!lib) {
        return -1;
    }
    ADDR2_COMPUTE_SURFACE_INFO_INPUT in = {};
    ADDR2_COMPUTE_SURFACE_INFO_OUTPUT out = {};
    ADDR2_MIP_INFO mip[16] = {};
    fill(s, in);
    out.size = sizeof(out);
    out.pMipInfo = mip;
    const ADDR_E_RETURNCODE r = Addr2ComputeSurfaceInfo(lib, &in, &out);
    if (r != ADDR_OK) {
        return static_cast<int>(r);
    }
    t->whole_bytes = out.surfSize;
    t->slice_bytes = out.sliceSize;
    t->alignment = out.baseAlign;
    t->block_width = out.blockWidth;
    t->block_height = out.blockHeight;
    t->block_depth = out.blockSlices ? out.blockSlices : 1;
    t->block_bytes = static_cast<std::uint32_t>(static_cast<std::uint64_t>(out.blockWidth) * out.blockHeight *
                                                t->block_depth * (s->element_bits / 8));
    // With one level the library lays no tail at all (and leaves its field unwritten).
    t->first_level_in_tail = s->levels == 1 ? 1 : out.firstMipIdInTail;
    if (levels) {
        for (std::uint32_t m = 0; m < s->levels; ++m) {
            levels[m].offset = mip[m].offset;
            levels[m].pitch = mip[m].pitch;
            levels[m].height = mip[m].height;
            levels[m].width_elements = (s->width >> m) ? (s->width >> m) : 1;
            levels[m].height_elements = (s->height >> m) ? (s->height >> m) : 1;
        }
    }
    return 0;
}

void fill_copy(const WhiwhiAddrSurface* s, std::uint32_t level, std::uint32_t slice, void* memory, void* rows,
               std::uint64_t row_bytes, ADDR2_COPY_MEMSURFACE_INPUT& in, ADDR2_COPY_MEMSURFACE_REGION& region) {
    const std::uint32_t width = (s->width >> level) ? (s->width >> level) : 1;
    const std::uint32_t height = (s->height >> level) ? (s->height >> level) : 1;
    in.size = sizeof(in);
    in.swizzleMode = static_cast<AddrSwizzleMode>(s->mode);
    in.format = ADDR_FMT_INVALID;
    in.flags.texture = 1;
    in.resourceType = static_cast<AddrResourceType>(s->kind);
    in.bpp = s->element_bits;
    in.unAlignedDims.width = s->width;
    in.unAlignedDims.height = s->height;
    in.unAlignedDims.depth = s->slices;
    in.numMipLevels = s->levels;
    in.numSamples = 1;
    in.pMappedSurface = memory;
    in.singleSubres = FALSE;
    region.size = sizeof(region);
    region.slice = slice;
    region.mipId = level;
    region.copyDims.width = width;
    region.copyDims.height = height;
    region.copyDims.depth = 1;
    region.pMem = rows;
    region.memRowPitch = row_bytes;
    region.memSlicePitch = row_bytes * height;
}

}  // namespace

extern "C" __declspec(dllexport) int whiwhi_addr_layout(const WhiwhiAddrSurface* surface, std::uint64_t* whole_bytes,
                                                         std::uint32_t* alignment, WhiwhiAddrLevel* levels) {
    if (!good(surface)) {
        return -1;
    }
    std::lock_guard<std::mutex> hold(g_lock);
    return layout(surface, whole_bytes, alignment, levels);
}

extern "C" __declspec(dllexport) int whiwhi_addr_rows(const WhiwhiAddrSurface* surface, std::uint32_t level,
                                                       std::uint32_t slice, const void* memory,
                                                       std::uint64_t memory_bytes, void* rows,
                                                       std::uint64_t row_bytes) {
    if (!good(surface) || level >= surface->levels || !memory || !rows) {
        return -1;
    }
    const std::uint32_t width = (surface->width >> level) ? (surface->width >> level) : 1;
    if (row_bytes < static_cast<std::uint64_t>(width) * (surface->element_bits / 8)) {
        return -1;
    }
    std::lock_guard<std::mutex> hold(g_lock);
    std::uint64_t whole = 0;
    const int known = layout(surface, &whole, nullptr, nullptr);
    if (known != 0) {
        return known;
    }
    if (memory_bytes < whole) {
        return -2;
    }
    ADDR2_COPY_MEMSURFACE_INPUT in = {};
    ADDR2_COPY_MEMSURFACE_REGION region = {};
    fill_copy(surface, level, slice, const_cast<void*>(memory), rows, row_bytes, in, region);
    return static_cast<int>(Addr2CopySurfaceToMem(library(), &in, &region, 1));
}

extern "C" __declspec(dllexport) int whiwhi_addr_tiling(const WhiwhiAddrSurface* surface, WhiwhiAddrTiling* tiling_out,
                                                         WhiwhiAddrLevel* levels) {
    if (!good(surface) || !tiling_out || surface->mode == 0) {
        return -1;
    }
    std::lock_guard<std::mutex> hold(g_lock);
    return tiling(surface, tiling_out, levels);
}

extern "C" __declspec(dllexport) int whiwhi_addr_put_rows(const WhiwhiAddrSurface* surface, std::uint32_t level,
                                                           std::uint32_t slice, void* memory,
                                                           std::uint64_t memory_bytes, const void* rows,
                                                           std::uint64_t row_bytes) {
    if (!good(surface) || level >= surface->levels || !memory || !rows) {
        return -1;
    }
    const std::uint32_t width = (surface->width >> level) ? (surface->width >> level) : 1;
    if (row_bytes < static_cast<std::uint64_t>(width) * (surface->element_bits / 8)) {
        return -1;
    }
    std::lock_guard<std::mutex> hold(g_lock);
    std::uint64_t whole = 0;
    const int known = layout(surface, &whole, nullptr, nullptr);
    if (known != 0) {
        return known;
    }
    if (memory_bytes < whole) {
        return -2;
    }
    ADDR2_COPY_MEMSURFACE_INPUT in = {};
    ADDR2_COPY_MEMSURFACE_REGION region = {};
    fill_copy(surface, level, slice, memory, const_cast<void*>(rows), row_bytes, in, region);
    return static_cast<int>(Addr2CopyMemToSurface(library(), &in, &region, 1));
}

extern "C" __declspec(dllexport) int whiwhi_addr_choose(const WhiwhiAddrChoice* choice, std::uint32_t* mode) {
    if (!choice || !mode || choice->kind > 2 || !choice->width || !choice->height || !choice->slices ||
        !choice->levels || choice->levels > 16 ||
        (choice->compressed ? (choice->element_bits != 64 && choice->element_bits != 128)
                            : (choice->element_bits != 8 && choice->element_bits != 16 && choice->element_bits != 32 &&
                               choice->element_bits != 64 && choice->element_bits != 128))) {
        return -1;
    }
    std::lock_guard<std::mutex> hold(g_lock);
    ADDR_HANDLE lib = library();
    if (!lib) {
        return -1;
    }
    ADDR2_GET_PREFERRED_SURF_SETTING_INPUT in = {};
    ADDR2_GET_PREFERRED_SURF_SETTING_OUTPUT out = {};
    in.size = sizeof(in);
    out.size = sizeof(out);
    in.flags.texture = (choice->usage & 8) ? 0 : 1;
    in.flags.color = (choice->usage & 1) ? 1 : 0;
    in.flags.depth = (choice->usage & 2) ? 1 : 0;
    in.flags.unordered = (choice->usage & 4) ? 1 : 0;
    in.resourceType = static_cast<AddrResourceType>(choice->kind);
    // A block-compressed format is named to the library as one of the two block sizes, so that it counts the
    // texture in blocks and chooses as it does for such formats; every other format by its element's bits.
    in.format = choice->compressed ? (choice->element_bits == 64 ? ADDR_FMT_BC1 : ADDR_FMT_BC3) : ADDR_FMT_INVALID;
    in.bpp = choice->compressed ? 0 : choice->element_bits;
    in.width = choice->width;
    in.height = choice->height;
    in.numSlices = choice->slices;
    in.numMipLevels = choice->levels;
    in.numSamples = choice->samples ? choice->samples : 1;
    in.numFrags = in.numSamples;
    // The 256-byte blocks and the blocks of variable size are left out, as AMD's open driver for this GPU family
    // leaves them out when it asks the same chooser (Mesa, src/amd/common/ac_surface.c: "don't allow the 256B swizzle
    // modes", "don't allow the variable-sized swizzle modes"). The variable block's size depends on the GPU's number
    // of pipes, which is not known for the Windows console. Not measured on the Windows console itself.
    in.forbiddenBlock.micro = 1;
    in.forbiddenBlock.var = 1;
    // Plain rows are not offered for a flat texture or a volume (ExCorvus, 2026-12-01: "go ahead"). This chooser
    // answers "the device chooses the arrangement", which is a tiled arrangement: AMD's open driver asks it only "when
    // expecting a tiled layout" (Mesa, ac_surface.c), and AMD's driver core keeps a compressed texture in rows only as a
    // staging resource, never one shaders read (PAL, addrMgr2.cpp). The library itself drops rows only for a texture
    // taller than one row of elements (gfx10addrlib.cpp), so a compressed texture one block high (4 x 4, 256 x 4) came
    // out in rows: one 4 KiB page where the archive holds the console's arrangement in a larger piece, and the program
    // stopped itself at its check image+0x4ffd879 (port start 14:06). A one-dimensional texture lies only in rows on
    // this generation and keeps them.
    if (choice->kind != 0) {
        in.forbiddenBlock.linear = 1;
    }
    // AMD's driver core hands the chooser its tiling mode as flags; its default mode, Balanced (0 in PAL's
    // TilingOptMode, the default of AMD's Vulkan driver, settings_xgl.json ImageTilingOptMode), sets opt4space
    // (PAL, addrMgr2.cpp): a larger block is taken only while it wastes at most half again the smallest arrangement's
    // size. Shown by the archive itself (the program's piece table at its stop of 2026-12-01 14:47, image+0x4ffd879):
    // the texture's first level is one packed piece of 8 pages, 32 KiB, where the weave answered a 64 KiB block and the
    // program asked 64 KiB, ending inside a later packed piece. With opt4space a 256 x 256 BC1 texture of one level is
    // 32 KiB. Set once before (start 14:35) and taken out when the program fell right after the press-A prompt; that
    // fall came from the full save drive (the same fall at 14:42 without the flag, none at 14:47 with the drive
    // emptied). Set again (ExCorvus: "yes, let's try it").
    in.flags.opt4space = 1;
    const ADDR_E_RETURNCODE r = Addr2GetPreferredSurfaceSetting(lib, &in, &out);
    if (r != ADDR_OK) {
        return static_cast<int>(r);
    }
    *mode = static_cast<std::uint32_t>(out.swizzleMode);
    return 0;
}

// Where one element lies, in bytes from the start of the texture's memory: AMD's library's own answer for the element
// at x, y (in elements) of a level, in an array slice or a volume's layer - the same call the self-check below compares
// every copied element with.
extern "C" __declspec(dllexport) int whiwhi_addr_place(const WhiwhiAddrSurface* surface, std::uint32_t level,
                                                       std::uint32_t x, std::uint32_t y, std::uint32_t slice,
                                                       std::uint64_t* offset) {
    if (!good(surface) || !offset || level >= surface->levels) {
        return -1;
    }
    std::lock_guard<std::mutex> hold(g_lock);
    ADDR_HANDLE lib = library();
    if (!lib) {
        return -1;
    }
    ADDR2_COMPUTE_SURFACE_ADDRFROMCOORD_INPUT in = {};
    ADDR2_COMPUTE_SURFACE_ADDRFROMCOORD_OUTPUT out = {};
    in.size = sizeof(in);
    out.size = sizeof(out);
    in.x = x;
    in.y = y;
    in.slice = slice;
    in.mipId = level;
    in.swizzleMode = static_cast<AddrSwizzleMode>(surface->mode);
    in.flags.texture = 1;
    in.resourceType = static_cast<AddrResourceType>(surface->kind);
    in.bpp = surface->element_bits;
    in.unalignedWidth = surface->width;
    in.unalignedHeight = surface->height;
    in.numSlices = surface->slices;
    in.numMipLevels = surface->levels;
    in.numSamples = 1;
    in.numFrags = 1;
    const ADDR_E_RETURNCODE r = Addr2ComputeSurfaceAddrFromCoord(lib, &in, &out);
    if (r != ADDR_OK) {
        return static_cast<int>(r);
    }
    *offset = out.addr;
    return 0;
}

// A made-up texture of 32-bit elements in which every element of the memory holds its own number: each level of each
// slice (of a volume: each layer of the level's depth) is copied into rows, and every element of the rows must be the
// number of the place the library names for it one by one. The count of those that are not, or 1010 and up when a
// step was refused.
static int check_places(const WhiwhiAddrSurface& s) {
    std::uint64_t whole = 0;
    std::vector<WhiwhiAddrLevel> levels(s.levels);
    if (s.element_bits != 32 || whiwhi_addr_layout(&s, &whole, nullptr, levels.data()) != 0 || whole == 0 || whole % 4) {
        return 1010;
    }
    std::vector<std::uint32_t> memory(static_cast<std::size_t>(whole / 4));
    for (std::size_t i = 0; i < memory.size(); ++i) {
        memory[i] = static_cast<std::uint32_t>(i);
    }
    const bool volume = s.kind == 2;
    int wrong = 0;
    for (std::uint32_t m = 0; m < s.levels; ++m) {
        const std::uint32_t w = levels[m].width_elements, h = levels[m].height_elements;
        const std::uint32_t layers = volume ? ((s.slices >> m) ? (s.slices >> m) : 1) : s.slices;
        for (std::uint32_t z = 0; z < layers; ++z) {
            std::vector<std::uint32_t> rows(static_cast<std::size_t>(w) * h, ~0u);
            if (whiwhi_addr_rows(&s, m, z, memory.data(), whole, rows.data(), static_cast<std::uint64_t>(w) * 4) != 0) {
                return 1011;
            }
            std::lock_guard<std::mutex> hold(g_lock);
            for (std::uint32_t y = 0; y < h; ++y) {
                for (std::uint32_t x = 0; x < w; ++x) {
                    ADDR2_COMPUTE_SURFACE_ADDRFROMCOORD_INPUT in = {};
                    ADDR2_COMPUTE_SURFACE_ADDRFROMCOORD_OUTPUT out = {};
                    in.size = sizeof(in);
                    out.size = sizeof(out);
                    in.x = x;
                    in.y = y;
                    in.slice = z;
                    in.mipId = m;
                    in.swizzleMode = static_cast<AddrSwizzleMode>(s.mode);
                    in.flags.texture = 1;
                    in.resourceType = static_cast<AddrResourceType>(s.kind);
                    in.bpp = s.element_bits;
                    in.unalignedWidth = s.width;
                    in.unalignedHeight = s.height;
                    in.numSlices = s.slices;
                    in.numMipLevels = s.levels;
                    in.numSamples = 1;
                    in.numFrags = 1;
                    if (Addr2ComputeSurfaceAddrFromCoord(library(), &in, &out) != ADDR_OK) {
                        return 1012;
                    }
                    if (rows[static_cast<std::size_t>(y) * w + x] != out.addr / 4) {
                        ++wrong;
                    }
                }
            }
        }
    }
    return wrong;
}

extern "C" __declspec(dllexport) int whiwhi_addr_self_check() {
    // A made-up texture of 32 x 32 elements of 8 bytes with 3 levels, in mode 5: every element of its memory holds
    // its own number. Each level is copied into rows, and each element of the rows must be the number of the place
    // the library names for it one by one.
    const WhiwhiAddrSurface surface = {5, 1, 64, 32, 32, 1, 3};
    std::uint64_t whole = 0;
    WhiwhiAddrLevel levels[3] = {};
    if (whiwhi_addr_layout(&surface, &whole, nullptr, levels) != 0 || whole == 0 || whole % 8) {
        return 1000;
    }
    std::vector<std::uint64_t> memory(whole / 8);
    for (std::size_t i = 0; i < memory.size(); ++i) {
        memory[i] = i;
    }
    int wrong = 0;
    for (std::uint32_t m = 0; m < surface.levels; ++m) {
        const std::uint32_t w = levels[m].width_elements, h = levels[m].height_elements;
        std::vector<std::uint64_t> rows(static_cast<std::size_t>(w) * h, ~0ull);
        if (whiwhi_addr_rows(&surface, m, 0, memory.data(), whole, rows.data(), static_cast<std::uint64_t>(w) * 8) != 0) {
            return 1001;
        }
        std::lock_guard<std::mutex> hold(g_lock);
        for (std::uint32_t y = 0; y < h; ++y) {
            for (std::uint32_t x = 0; x < w; ++x) {
                ADDR2_COMPUTE_SURFACE_ADDRFROMCOORD_INPUT in = {};
                ADDR2_COMPUTE_SURFACE_ADDRFROMCOORD_OUTPUT out = {};
                in.size = sizeof(in);
                out.size = sizeof(out);
                in.x = x;
                in.y = y;
                in.mipId = m;
                in.swizzleMode = static_cast<AddrSwizzleMode>(surface.mode);
                in.flags.texture = 1;
                in.resourceType = ADDR_RSRC_TEX_2D;
                in.bpp = surface.element_bits;
                in.unalignedWidth = surface.width;
                in.unalignedHeight = surface.height;
                in.numSlices = 1;
                in.numMipLevels = surface.levels;
                in.numSamples = 1;
                in.numFrags = 1;
                if (Addr2ComputeSurfaceAddrFromCoord(library(), &in, &out) != ADDR_OK) {
                    return 1002;
                }
                if (rows[static_cast<std::size_t>(y) * w + x] != out.addr / 8) {
                    ++wrong;
                }
            }
        }
    }
    if (wrong) {
        return wrong;
    }

    // Rows put into a texture in a 64 KiB mode (10) and read out again are the same rows, for a level of its own
    // and for levels in the tail; the tail starts the slice and level 0 comes last.
    const WhiwhiAddrSurface tiled = {10, 1, 64, 128, 128, 2, 4};
    WhiwhiAddrTiling t = {};
    WhiwhiAddrLevel tiled_levels[4] = {};
    if (whiwhi_addr_tiling(&tiled, &t, tiled_levels) != 0 || t.block_bytes != 65536 || !t.slice_bytes ||
        t.whole_bytes != 2 * t.slice_bytes || t.first_level_in_tail == 0 || t.first_level_in_tail > 4 ||
        tiled_levels[0].offset + 65536 > t.slice_bytes) {
        return 1003;
    }
    std::vector<std::uint64_t> texture(t.whole_bytes / 8, 0);
    for (std::uint32_t slice = 0; slice < 2; ++slice) {
        for (std::uint32_t m = 0; m < tiled.levels; ++m) {
            const std::uint32_t w = tiled_levels[m].width_elements, h = tiled_levels[m].height_elements;
            std::vector<std::uint64_t> rows(static_cast<std::size_t>(w) * h);
            for (std::size_t i = 0; i < rows.size(); ++i) {
                rows[i] = (static_cast<std::uint64_t>(slice) << 40) | (static_cast<std::uint64_t>(m) << 32) | i;
            }
            if (whiwhi_addr_put_rows(&tiled, m, slice, texture.data(), t.whole_bytes, rows.data(),
                                     static_cast<std::uint64_t>(w) * 8) != 0) {
                return 1004;
            }
        }
    }
    for (std::uint32_t slice = 0; slice < 2; ++slice) {
        for (std::uint32_t m = 0; m < tiled.levels; ++m) {
            const std::uint32_t w = tiled_levels[m].width_elements, h = tiled_levels[m].height_elements;
            std::vector<std::uint64_t> rows(static_cast<std::size_t>(w) * h, ~0ull);
            if (whiwhi_addr_rows(&tiled, m, slice, texture.data(), t.whole_bytes, rows.data(),
                                 static_cast<std::uint64_t>(w) * 8) != 0) {
                return 1005;
            }
            for (std::size_t i = 0; i < rows.size(); ++i) {
                if (rows[i] != ((static_cast<std::uint64_t>(slice) << 40) | (static_cast<std::uint64_t>(m) << 32) | i)) {
                    ++wrong;
                }
            }
        }
    }
    if (wrong) {
        return wrong;
    }

    // Volumes and stacks, every element against the place the library names for it: a volume in a thick 64 KiB mode
    // (25), a thick 4 KiB mode (5) and a thin 64 KiB mode (24), the three kinds a volume may have on this GPU
    // generation; a stack of three slices in a 4 KiB mode (5) and in a 64 KiB mode (10). The answer tells the shape
    // (ten thousand times its place in this list) and the count of elements found elsewhere.
    const WhiwhiAddrSurface shapes[] = {
        {25, 2, 32, 40, 24, 20, 3}, {5, 2, 32, 40, 24, 20, 3}, {24, 2, 32, 40, 24, 20, 3},
        {5, 1, 32, 40, 24, 3, 3},   {10, 1, 32, 72, 40, 3, 2},
    };
    for (std::size_t i = 0; i < sizeof(shapes) / sizeof(shapes[0]); ++i) {
        const int off = check_places(shapes[i]);
        if (off) {
            return static_cast<int>(10000 * (i + 1)) + off;
        }
    }
    return 0;
}
