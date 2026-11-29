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
    const std::uint32_t height = (surface->height >> level) ? (surface->height >> level) : 1;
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
    in.size = sizeof(in);
    in.swizzleMode = static_cast<AddrSwizzleMode>(surface->mode);
    in.format = ADDR_FMT_INVALID;
    in.flags.texture = 1;
    in.resourceType = static_cast<AddrResourceType>(surface->kind);
    in.bpp = surface->element_bits;
    in.unAlignedDims.width = surface->width;
    in.unAlignedDims.height = surface->height;
    in.unAlignedDims.depth = surface->slices;
    in.numMipLevels = surface->levels;
    in.numSamples = 1;
    in.pMappedSurface = const_cast<void*>(memory);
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
    return static_cast<int>(Addr2CopySurfaceToMem(library(), &in, &region, 1));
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
    return wrong;
}
