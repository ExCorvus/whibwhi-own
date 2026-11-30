// Probe of AMD's public address library (MIT), built separately on this PC. No game data: it only asks the library
// where the elements of a texture of a given size lie for a swizzle mode, on two chip settings.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "addrinterface.h"
#include "amdgpu_asic_addr.h"

static VOID* ADDR_API alloc_sys(const ADDR_ALLOCSYSMEM_INPUT* in) { return std::malloc(in->sizeInBytes); }
static ADDR_E_RETURNCODE ADDR_API free_sys(const ADDR_FREESYSMEM_INPUT* in) {
    std::free(in->pVirtAddr);
    return ADDR_OK;
}

static ADDR_HANDLE create(unsigned revision, unsigned gb_addr_config) {
    ADDR_CREATE_INPUT in = {};
    ADDR_CREATE_OUTPUT out = {};
    in.size = sizeof(in);
    out.size = sizeof(out);
    in.chipEngine = 0x0000000D; // CIASICIDGFXENGINE_ARCTICISLAND
    in.chipFamily = 0x8F; // FAMILY_NV in the library's own list
    in.chipRevision = revision;
    in.callbacks.allocSysMem = alloc_sys;
    in.callbacks.freeSysMem = free_sys;
    in.regValue.gbAddrConfig = gb_addr_config;
    const ADDR_E_RETURNCODE r = AddrCreate(&in, &out);
    if (r != ADDR_OK) {
        std::printf("  AddrCreate(revision 0x%x, config 0x%x) -> %d\n", revision, gb_addr_config, static_cast<int>(r));
        return nullptr;
    }
    return out.hLib;
}

static uint64_t fnv(const std::vector<uint64_t>& v) {
    uint64_t h = 1469598103934665603ull;
    for (uint64_t x : v) {
        for (int i = 0; i < 8; ++i) {
            h ^= (x >> (8 * i)) & 0xff;
            h *= 1099511628211ull;
        }
    }
    return h;
}

// Elements, not pixels: a block-compressed texture is a surface of its blocks.
static void one(ADDR_HANDLE lib, unsigned mode, unsigned bpp, unsigned width, unsigned height, unsigned mips) {
    ADDR2_COMPUTE_SURFACE_INFO_INPUT in = {};
    ADDR2_COMPUTE_SURFACE_INFO_OUTPUT out = {};
    std::vector<ADDR2_MIP_INFO> mip(mips);
    in.size = sizeof(in);
    out.size = sizeof(out);
    out.pMipInfo = mip.data();
    in.flags.texture = 1;
    in.swizzleMode = static_cast<AddrSwizzleMode>(mode);
    in.resourceType = ADDR_RSRC_TEX_2D;
    in.format = ADDR_FMT_INVALID;
    in.bpp = bpp;
    in.width = width;
    in.height = height;
    in.numSlices = 1;
    in.numMipLevels = mips;
    in.numSamples = 1;
    in.numFrags = 1;
    const ADDR_E_RETURNCODE r = Addr2ComputeSurfaceInfo(lib, &in, &out);
    if (r != ADDR_OK) {
        std::printf("  mode %u, %u bits, %u x %u, %u levels: ComputeSurfaceInfo -> %d\n", mode, bpp, width, height, mips,
                    static_cast<int>(r));
        return;
    }
    std::printf("  mode %u, %u bits, %u x %u, %u levels: whole size 0x%llx, alignment 0x%x, block %u x %u, "
                "levels in the tail from %u (%s)\n",
                mode, bpp, width, height, mips, static_cast<unsigned long long>(out.surfSize), out.baseAlign,
                out.blockWidth, out.blockHeight, out.firstMipIdInTail, out.mipChainInTail ? "all in tail" : "not all");
    for (unsigned m = 0; m < mips; ++m) {
        // Where each element of this level lies.
        const unsigned w = (width >> m) ? (width >> m) : 1, h = (height >> m) ? (height >> m) : 1;
        std::vector<uint64_t> place;
        place.reserve(static_cast<size_t>(w) * h);
        bool rows = true;
        for (unsigned y = 0; y < h; ++y) {
            for (unsigned x = 0; x < w; ++x) {
                ADDR2_COMPUTE_SURFACE_ADDRFROMCOORD_INPUT ci = {};
                ADDR2_COMPUTE_SURFACE_ADDRFROMCOORD_OUTPUT co = {};
                ci.size = sizeof(ci);
                co.size = sizeof(co);
                ci.x = x;
                ci.y = y;
                ci.mipId = m;
                ci.swizzleMode = in.swizzleMode;
                ci.flags = in.flags;
                ci.resourceType = in.resourceType;
                ci.bpp = bpp;
                ci.unalignedWidth = width;
                ci.unalignedHeight = height;
                ci.numSlices = 1;
                ci.numMipLevels = mips;
                ci.numSamples = 1;
                ci.numFrags = 1;
                if (Addr2ComputeSurfaceAddrFromCoord(lib, &ci, &co) != ADDR_OK) {
                    std::printf("    level %u: AddrFromCoord failed at %u,%u\n", m, x, y);
                    return;
                }
                place.push_back(co.addr);
            }
        }
        const uint64_t first = place.empty() ? 0 : place[0];
        for (size_t i = 0; i < place.size() && rows; ++i) {
            const unsigned x = static_cast<unsigned>(i % w), y = static_cast<unsigned>(i / w);
            rows = place[i] == first + (static_cast<uint64_t>(y) * mip[m].pitch + x) * (bpp / 8);
        }
        std::printf("    level %u (%u x %u): offset 0x%llx, pitch %u, height %u, first element at 0x%llx, "
                    "elements 1..4 at +0x%llx +0x%llx +0x%llx +0x%llx, %s, order hash %016llx\n",
                    m, w, h, static_cast<unsigned long long>(mip[m].offset), mip[m].pitch, mip[m].height,
                    static_cast<unsigned long long>(first),
                    static_cast<unsigned long long>(place.size() > 1 ? place[1] - first : 0),
                    static_cast<unsigned long long>(place.size() > 2 ? place[2] - first : 0),
                    static_cast<unsigned long long>(place.size() > 3 ? place[3] - first : 0),
                    static_cast<unsigned long long>(place.size() > 4 ? place[4] - first : 0),
                    rows ? "in rows" : "not in rows", static_cast<unsigned long long>(fnv(place)));
    }
}

int main() {
    const struct {
        const char* name;
        unsigned revision;
    } chips[] = {{"Navi 10 (first generation)", 0x01}, {"Navi 21 (second generation)", 0x28}};
    const unsigned configs[] = {0x0, 0x44, 0x245};
    for (const auto& chip : chips) {
        for (unsigned config : configs) {
            std::printf("%s, address config 0x%x\n", chip.name, config);
            ADDR_HANDLE lib = create(chip.revision, config);
            if (!lib) continue;
            one(lib, 5, 64, 128, 128, 8);   // a 512 x 512 texture of 8-byte blocks, 8 levels
            one(lib, 5, 128, 128, 128, 8);  // the same of 16-byte blocks
            one(lib, 0, 64, 128, 128, 8);   // linear, for comparison
            AddrDestroy(lib);
        }
    }
    return 0;
}
