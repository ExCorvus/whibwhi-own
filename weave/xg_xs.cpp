// Our xg_xs.dll. See xg_xs.h and docs/console-libs/xg-xs.md.
//
// XGCreateTextureComputer answers with an object of ours whose layout is the one the description's layout number
// names (xg_xs.h):
// - a block mode (0x101 to 0x11f): the Windows console's own arrangement, from AMD's public address library
//   (whiwhi_addr.dll beside this library). ExCorvus, 2026-11-30: the number the weave answers is what tells the
//   program what it runs on; the program's textures streamed in 64 KiB tiles (layout 0x10a) asked this library
//   for their tiles (method +0x50) and got nothing, and their loading stopped at the program's own check.
// - rows (0 or 0x100): the image's own arithmetic for untiled data (read in the image: a mip's width and height
//   are the texture's shifted right by the mip number, at least 1, rounded up to a multiple of 4 for
//   block-compressed formats; bytes = width x height x depth x bits per pixel / 8; mips follow each other with no
//   padding; slices follow each other at the sum of the mips).
// The bits per pixel come from the public DXGI format list, not from the image.
//
// Every distinct description is written to stderr once ("[xg_xs]"), with the address the call returns to.
#include "xg_xs.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <intrin.h>

#include <atomic>
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>

#include "addr_bridge.h"

static_assert(sizeof(WhiwhiXgDescription) == 0x38, "the description is 0x38 bytes");
static_assert(offsetof(WhiwhiXgDescription, width) == 0x10 && offsetof(WhiwhiXgDescription, mips) == 0x1e &&
                  offsetof(WhiwhiXgDescription, format) == 0x20 && offsetof(WhiwhiXgDescription, flags) == 0x30,
              "the description's fields sit where the image writes them");

namespace {

constexpr long kOk = 0;
constexpr long kNotImplemented = static_cast<long>(0x80004001L);
constexpr long kInvalidArgument = static_cast<long>(0x80070057L);
constexpr long kPointer = static_cast<long>(0x80004003L);
constexpr long kFail = static_cast<long>(0x80004005L);
constexpr int kMaxLogged = 96;
constexpr int kMethodSlots = 16;
constexpr std::size_t kStartBytes = 0x38;
constexpr std::size_t kRecordBytes = 0x70;
constexpr unsigned long long kLargestSide = 16384;  // 15 mips

std::atomic<unsigned long long> g_creates{0};
std::atomic<unsigned long long> g_suggestions{0};
std::atomic<int> g_copy_lines{0};
std::atomic<int> g_refusal_lines{0};
std::atomic<int> g_tiling_lines{0};

SRWLOCK g_lock = SRWLOCK_INIT;
WhiwhiXgDescription g_seen[kMaxLogged];
int g_seen_count = 0;
unsigned g_seen_slots = 0;  // bit per method slot already reported as not provided

void note(const char* format, ...) {
    char text[512];
    va_list ap;
    va_start(ap, format);
    std::vsnprintf(text, sizeof(text), format, ap);
    va_end(ap);
    std::fprintf(stderr, "[xg_xs] %s\n", text);
    std::fflush(stderr);
}

// The public DXGI format list. Formats whose bytes are not a whole number per pixel, or that are packed or
// planar video formats, are left out.
unsigned bits_per_pixel(unsigned format) {
    if (format >= 1 && format <= 4) return 128;    // R32G32B32A32
    if (format >= 5 && format <= 8) return 96;     // R32G32B32
    if (format >= 9 && format <= 14) return 64;    // R16G16B16A16
    if (format >= 15 && format <= 18) return 64;   // R32G32
    if (format >= 19 && format <= 22) return 64;   // R32G8X24 and its views
    if (format >= 23 && format <= 26) return 32;   // R10G10B10A2, R11G11B10
    if (format >= 27 && format <= 32) return 32;   // R8G8B8A8
    if (format >= 33 && format <= 38) return 32;   // R16G16
    if (format >= 39 && format <= 43) return 32;   // R32, D32
    if (format >= 44 && format <= 47) return 32;   // R24G8 and its views
    if (format >= 48 && format <= 52) return 16;   // R8G8
    if (format >= 53 && format <= 59) return 16;   // R16, D16
    if (format >= 60 && format <= 65) return 8;    // R8, A8
    if (format == 67) return 32;                   // R9G9B9E5
    if (format >= 70 && format <= 72) return 4;    // BC1
    if (format >= 73 && format <= 78) return 8;    // BC2, BC3
    if (format >= 79 && format <= 81) return 4;    // BC4
    if (format >= 82 && format <= 84) return 8;    // BC5
    if (format == 85 || format == 86) return 16;   // B5G6R5, B5G5R5A1
    if (format >= 87 && format <= 93) return 32;   // B8G8R8A8, B8G8R8X8, R10G10B10 XR bias
    if (format >= 94 && format <= 99) return 8;    // BC6H, BC7
    // The console's own format numbers, from the program's own table of bits per pixel (fn 0x4d9f3c0, table at
    // 0x61ed5b8; measure/texture_formats.py). 118 is asked for as a depth-stencil texture (FINDINGS 2026-11-27).
    // 121 to 124 and 127 are in that table too but left out: whether they are block formats is not measured.
    if (format >= 118 && format <= 120) return 16;
    // 115 (public B4G4R4A4) is 16 in the same table; the program asks for it at the screen's size.
    if (format == 115) return 16;
    return 0;
}

bool is_block_format(unsigned format) {
    return (format >= 70 && format <= 84) || (format >= 94 && format <= 99);
}

// Depth with stencil, 32-bit depth (R32G8X24 and its views, 19 to 22): on AMD's GPUs, the Windows console's among them,
// depth and stencil are two planes, each in its own arrangement - the depth plane of 32-bit elements, then the stencil
// plane of 8-bit elements (AMD's public address library lays a depth surface and its stencil surface apart). The
// 64 bits a pixel of the public format are its view, not its memory (ExCorvus, 2026-12-01: "let's go"; FINDINGS
// "the depth pictures answered as one 64-bit picture"). Until then the weave laid such a texture as one plane of
// 64-bit elements, about 60 % larger than the two planes.
bool is_depth_stencil_planes(unsigned format) {
    return format >= 19 && format <= 22;
}

// The bits of one element of plane 0: the depth plane for depth with stencil, else the format's own.
unsigned plane0_bits(unsigned format) {
    return is_depth_stencil_planes(format) ? 32 : bits_per_pixel(format);
}

struct Mip {
    unsigned long long bytes;        // the whole mip of one slice
    unsigned long long offset;       // inside a slice
    unsigned long long slice_bytes;  // one two-dimensional slice of the mip
    unsigned row_bytes;              // one row (of blocks, for block formats)
    unsigned depth;                  // two-dimensional slices in the mip (more than 1 only for a volume)
};

struct Plan {
    unsigned mips = 0;
    unsigned slices = 0;                // array slices
    unsigned long long slice_stride = 0;  // bytes of one array slice
    unsigned long long total = 0;       // every mip of every array slice
    unsigned long long alignment = 0;   // 0: none of the layout's own
    Mip mip[WHIWHI_XG_MAX_MIPS] = {};
    // A block mode: the arrangement as AMD's library lays it.
    bool tiled = false;
    bool block = false;                 // an element is a 4 x 4 block of pixels
    unsigned element_bytes = 0;
    unsigned depth = 1;                 // of a volume's level 0, in slices
    WhiwhiAddrSurface surface{};
    WhiwhiAddrTiling tiling{};
    WhiwhiAddrLevel level[WHIWHI_XG_MAX_MIPS] = {};
    const char* not_tiled = nullptr;    // a block mode laid in rows after all: why
};

unsigned long long mip_side(unsigned long long side, unsigned mip, bool block) {
    unsigned long long value = side >> mip;
    if (value == 0) {
        value = 1;
    }
    return block ? (value + 3) & ~3ull : value;
}

// ---- the Windows console's arrangement: AMD's public address library ---------------------------------------
namespace address_library {

WhiwhiAddrTilingFn g_tiling = nullptr;
WhiwhiAddrRowsFn g_rows = nullptr;
WhiwhiAddrPutRowsFn g_put_rows = nullptr;
WhiwhiAddrChooseFn g_choose = nullptr;  // since 2026-11-30; an older whiwhi_addr.dll has none
WhiwhiAddrPlaceFn g_place = nullptr;    // since 2026-12-01; an older whiwhi_addr.dll has none

// whiwhi_addr.dll beside this library (the graphics library loads the same file the same way).
bool there() {
    static const bool loaded = [] {
        HMODULE self = nullptr;
        wchar_t file[MAX_PATH] = {};
        if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                reinterpret_cast<LPCWSTR>(&there), &self) ||
            !GetModuleFileNameW(self, file, MAX_PATH)) {
            return false;
        }
        std::wstring path = file;
        path = path.substr(0, path.find_last_of(L"\\/") + 1) + L"whiwhi_addr.dll";
        const HMODULE library = LoadLibraryExW(path.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (!library) {
            return false;
        }
        g_tiling = reinterpret_cast<WhiwhiAddrTilingFn>(GetProcAddress(library, "whiwhi_addr_tiling"));
        g_rows = reinterpret_cast<WhiwhiAddrRowsFn>(GetProcAddress(library, "whiwhi_addr_rows"));
        g_put_rows = reinterpret_cast<WhiwhiAddrPutRowsFn>(GetProcAddress(library, "whiwhi_addr_put_rows"));
        g_choose = reinterpret_cast<WhiwhiAddrChooseFn>(GetProcAddress(library, "whiwhi_addr_choose"));
        g_place = reinterpret_cast<WhiwhiAddrPlaceFn>(GetProcAddress(library, "whiwhi_addr_place"));
        return g_tiling && g_rows && g_put_rows;
    }();
    return loaded;
}

}  // namespace address_library

bool is_block_mode(unsigned layout) {
    return layout > 0x100 && layout < 0x120;
}

unsigned long long align_up(unsigned long long value, unsigned long long to) {
    return to ? (value + to - 1) / to * to : value;
}

// A block mode's plan. `why` says what could not be laid.
bool make_tiled_plan(const WhiwhiXgDescription& d, unsigned bits, Plan& plan, const char** why) {
    const bool block = is_block_format(d.format);
    const unsigned element_bits = block ? bits * 16 : bits;
    if (element_bits != 8 && element_bits != 16 && element_bits != 32 && element_bits != 64 && element_bits != 128) {
        *why = "the format's element is not 1, 2, 4, 8 or 16 bytes, so it does not lie in blocks";
        return false;
    }
    if (d.samples > 1) {
        *why = "a texture of more than one sample per pixel in a block mode (not asked of the address library)";
        return false;
    }
    if (!address_library::there()) {
        *why = "the address library is not beside the weave (whiwhi_addr.dll, scripts\\setup_addrlib.ps1)";
        return false;
    }
    const unsigned long long width = d.width;
    const unsigned long long height = d.type == 2 ? 1 : d.height;
    plan.tiled = true;
    plan.block = block;
    plan.element_bytes = element_bits / 8;
    plan.depth = d.type == 4 ? d.depth_or_array : 1;
    plan.surface.mode = d.layout - 0x100;
    plan.surface.kind = d.type - 2;
    plan.surface.element_bits = element_bits;
    plan.surface.width = static_cast<std::uint32_t>(block ? (width + 3) / 4 : width);
    plan.surface.height = static_cast<std::uint32_t>(block ? (height + 3) / 4 : height);
    plan.surface.slices = d.type == 4 ? d.depth_or_array : plan.slices;
    plan.surface.levels = plan.mips;
    if (address_library::g_tiling(&plan.surface, &plan.tiling, plan.level) != 0 || !plan.tiling.whole_bytes ||
        !plan.tiling.slice_bytes) {
        *why = "the address library gave no arrangement for it";
        return false;
    }
    // A volume has one "array slice": all of it (AMD's slice of a volume is one of its two-dimensional layers).
    plan.slice_stride = d.type == 4 ? plan.tiling.whole_bytes : plan.tiling.slice_bytes;
    plan.total = plan.tiling.whole_bytes;
    plan.alignment = plan.tiling.alignment;
    for (unsigned m = 0; m < plan.mips; ++m) {
        Mip& mip = plan.mip[m];
        const WhiwhiAddrLevel& level = plan.level[m];
        const unsigned long long layers =
            d.type == 4 ? align_up(mip_side(plan.depth, m, false), plan.tiling.block_depth) : 1;
        mip.row_bytes = level.pitch * plan.element_bytes;
        mip.slice_bytes = static_cast<unsigned long long>(level.pitch) * level.height * plan.element_bytes;
        mip.depth = static_cast<unsigned>(layers);
        mip.bytes = mip.slice_bytes * layers;
        mip.offset = level.offset;
    }
    return true;
}

// One plane's plan, with `bits` an element (see make_plan).
bool make_plane_plan(const WhiwhiXgDescription& d, unsigned bits, Plan& plan, const char** why) {
    *why = "a format, shape or size this library has no layout for";
    if (bits == 0 || d.type < 2 || d.type > 4 || d.mips == 0 || d.mips > WHIWHI_XG_MAX_MIPS) {
        return false;
    }
    const unsigned long long width = d.width;
    const unsigned long long height = d.type == 2 ? 1 : d.height;
    const unsigned long long depth = d.type == 4 ? d.depth_or_array : 1;
    if (width == 0 || height == 0 || depth == 0 || width > kLargestSide || height > kLargestSide ||
        depth > kLargestSide) {
        return false;
    }
    const bool block = is_block_format(d.format);
    plan.mips = d.mips;
    plan.slices = d.type == 4 ? 1 : (d.depth_or_array ? d.depth_or_array : 1);
    if (is_block_mode(d.layout)) {
        Plan tiled = plan;
        if (make_tiled_plan(d, bits, tiled, why)) {
            plan = tiled;
            return true;
        }
        // What the address library does not lay keeps the rows it had before 2026-11-30; said in the log.
        plan.not_tiled = *why;
    }
    unsigned long long offset = 0;
    for (unsigned m = 0; m < plan.mips; ++m) {
        const unsigned long long w = mip_side(width, m, block);
        const unsigned long long h = mip_side(height, m, block);
        const unsigned long long layers = mip_side(depth, m, false);
        Mip& mip = plan.mip[m];
        mip.row_bytes = static_cast<unsigned>((w * bits / 8) << (block ? 2 : 0));
        mip.slice_bytes = w * h * bits / 8;
        mip.depth = static_cast<unsigned>(layers);
        mip.bytes = mip.slice_bytes * layers;
        mip.offset = offset;
        offset += mip.bytes;
    }
    plan.slice_stride = offset;
    plan.total = offset * plan.slices;
    return true;
}

// The plan of a texture: plane 0 (its mips and offsets, what the program can name); for depth with stencil the
// stencil plane follows it, in its own arrangement of the same kind, and counts in the total and the alignment.
bool make_plan(const WhiwhiXgDescription& d, Plan& plan, const char** why = nullptr) {
    const char* unused = nullptr;
    if (!why) {
        why = &unused;
    }
    if (!make_plane_plan(d, plane0_bits(d.format), plan, why)) {
        return false;
    }
    if (is_depth_stencil_planes(d.format)) {
        Plan stencil;
        if (!make_plane_plan(d, 8, stencil, why)) {
            return false;
        }
        const unsigned long long align = stencil.alignment > plan.alignment ? stencil.alignment : plan.alignment;
        plan.total = align_up(plan.total, stencil.alignment ? stencil.alignment : 1) + stencil.total;
        plan.alignment = align;
    }
    return true;
}

void put64(unsigned char* at, unsigned long long value) {
    std::memcpy(at, &value, sizeof(value));
}

void put32(unsigned char* at, unsigned value) {
    std::memcpy(at, &value, sizeof(value));
}

void fill_block(const Plan& plan, void* block) {
    auto* bytes = static_cast<unsigned char*>(block);
    std::memset(bytes, 0, WHIWHI_XG_LAYOUT_BYTES);
    put64(bytes + 0x10, plan.slice_stride);
    for (unsigned m = 0; m < plan.mips; ++m) {
        unsigned char* record = bytes + kStartBytes + m * kRecordBytes;
        const Mip& mip = plan.mip[m];
        put64(record + 0x00, mip.bytes);
        put64(record + 0x08, mip.offset);
        put64(record + 0x10, mip.slice_bytes);
        put32(record + 0x1c, mip.row_bytes);
        put64(record + 0x28, mip.slice_bytes);
        put32(record + 0x34, mip.row_bytes);
    }
}

// Whether every byte of [address, address + bytes) is committed memory that can be read (and written).
bool memory_is_usable(const void* address, unsigned long long bytes, bool to_write) {
    const auto begin = reinterpret_cast<std::uintptr_t>(address);
    const std::uintptr_t end = begin + bytes;
    if (begin == 0 || end < begin) {
        return false;
    }
    for (std::uintptr_t at = begin; at < end;) {
        MEMORY_BASIC_INFORMATION info{};
        if (VirtualQuery(reinterpret_cast<const void*>(at), &info, sizeof(info)) != sizeof(info) ||
            info.State != MEM_COMMIT || (info.Protect & (PAGE_GUARD | PAGE_NOACCESS))) {
            return false;
        }
        const unsigned long access = info.Protect & 0xff;
        const bool writable = access == PAGE_READWRITE || access == PAGE_WRITECOPY ||
                              access == PAGE_EXECUTE_READWRITE || access == PAGE_EXECUTE_WRITECOPY;
        if (to_write && !writable) {
            return false;
        }
        at = reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize;
    }
    return true;
}

// ---- the object -------------------------------------------------------------------------------------------

struct Computer {
    void** methods;                // first: the image calls through it
    unsigned char unused[0xf8];    // zero; nothing in the image was seen to look inside the object
    WhiwhiXgDescription description;
    Plan plan;
};

void refuse(const char* what, const Computer* self, const char* why, void* returns_to) {
    if (g_refusal_lines.fetch_add(1) < 32) {
        note("%s refused (returns to %p): %s [texture %llu x %u, format code %u, %u mips, %u slices]", what, returns_to,
             why, self->description.width, self->description.height, self->description.format, self->plan.mips,
             self->plan.slices);
    }
}

long method_release(Computer* self) {
    delete self;
    return kOk;
}

long method_layout(Computer* self, void* block) {
    if (!block) {
        return kPointer;
    }
    fill_block(self->plan, block);
    return kOk;
}

// Finds where a subresource lies in texture memory that starts at `base`, and checks the two sizes the caller
// names against this layout's.
bool locate(const Computer* self, const char* what, unsigned plane, unsigned subresource, unsigned row_bytes,
            unsigned slice_bytes, unsigned long long* offset, const Mip** mip, void* returns_to) {
    const Plan& plan = self->plan;
    if (plane != 0) {
        refuse(what, self, "a plane other than 0 was named", returns_to);
        return false;
    }
    if (subresource >= plan.mips * plan.slices) {
        refuse(what, self, "the subresource number is past the texture's last one", returns_to);
        return false;
    }
    const unsigned slice = subresource / plan.mips;
    const Mip& found = plan.mip[subresource % plan.mips];
    if (row_bytes != found.row_bytes || slice_bytes != found.slice_bytes) {
        char why[160];
        std::snprintf(why, sizeof(why),
                      "the caller's rows are %u bytes and its slice %u bytes; this layout has %u and %llu", row_bytes,
                      slice_bytes, found.row_bytes, found.slice_bytes);
        refuse(what, self, why, returns_to);
        return false;
    }
    *offset = slice * plan.slice_stride + found.offset;
    *mip = &found;
    return true;
}

// A block mode: one mip of one array slice between plain rows (the caller's own row and slice bytes, at least the
// mip's) and its places in the arrangement, by AMD's library. A volume's mip is all its two-dimensional slices.
long copy_tiled(Computer* self, bool into_texture, void* texture_memory, unsigned plane, unsigned subresource,
                void* rows, unsigned row_bytes, unsigned slice_bytes, void* returns_to) {
    const char* const what = into_texture ? "copy into the texture" : "copy out of the texture";
    const Plan& plan = self->plan;
    if (plane != 0) {
        refuse(what, self, "a plane other than 0 was named", returns_to);
        return kInvalidArgument;
    }
    if (subresource >= plan.mips * plan.slices) {
        refuse(what, self, "the subresource number is past the texture's last one", returns_to);
        return kInvalidArgument;
    }
    const unsigned mip = subresource % plan.mips;
    const unsigned array_slice = subresource / plan.mips;
    const WhiwhiAddrLevel& level = plan.level[mip];
    const unsigned long long wanted_row = static_cast<unsigned long long>(level.width_elements) * plan.element_bytes;
    const unsigned long long wanted_slice = static_cast<unsigned long long>(row_bytes) * level.height_elements;
    if (row_bytes < wanted_row || slice_bytes < wanted_slice) {
        char why[200];
        std::snprintf(why, sizeof(why),
                      "the caller's rows are %u bytes and its slice %u bytes; one row of this mip is %llu bytes and "
                      "it has %u rows",
                      row_bytes, slice_bytes, wanted_row, level.height_elements);
        refuse(what, self, why, returns_to);
        return kInvalidArgument;
    }
    const unsigned layers = self->description.type == 4 ? static_cast<unsigned>(mip_side(plan.depth, mip, false)) : 1;
    const unsigned long long rows_span = static_cast<unsigned long long>(slice_bytes) * (layers - 1) + wanted_slice;
    if (!texture_memory || !memory_is_usable(texture_memory, plan.total, into_texture)) {
        refuse(what, self, "the texture memory named is not memory that can be used", returns_to);
        return kFail;
    }
    if (!memory_is_usable(rows, rows_span, !into_texture)) {
        refuse(what, self, "the rows named are not memory that can be used", returns_to);
        return kFail;
    }
    for (unsigned z = 0; z < layers; ++z) {
        unsigned char* const at = static_cast<unsigned char*>(rows) + static_cast<unsigned long long>(z) * slice_bytes;
        const unsigned slice = self->description.type == 4 ? z : array_slice;
        const int done = into_texture
                             ? address_library::g_put_rows(&plan.surface, mip, slice, texture_memory, plan.total, at,
                                                           row_bytes)
                             : address_library::g_rows(&plan.surface, mip, slice, texture_memory, plan.total, at,
                                                       row_bytes);
        if (done != 0) {
            char why[120];
            std::snprintf(why, sizeof(why), "the address library did not copy (its answer %d)", done);
            refuse(what, self, why, returns_to);
            return kFail;
        }
    }
    if (g_copy_lines.fetch_add(1) < 12) {
        note("%s: subresource %u (mip %u, %u slice(s) of %u rows) %s texture memory %p in the Windows console's "
             "arrangement (mode %u) [texture %llu x %u, format code %u]",
             what, subresource, mip, layers, level.height_elements, into_texture ? "into" : "out of", texture_memory,
             plan.surface.mode, self->description.width, self->description.height, self->description.format);
    }
    return kOk;
}

long method_copy_in(Computer* self, void* texture_memory, unsigned plane, unsigned subresource, const void* rows,
                    unsigned row_bytes, unsigned slice_bytes) {
    void* const returns_to = _ReturnAddress();
    if (self->plan.tiled) {
        return copy_tiled(self, true, texture_memory, plane, subresource, const_cast<void*>(rows), row_bytes,
                          slice_bytes, returns_to);
    }
    unsigned long long offset = 0;
    const Mip* mip = nullptr;
    if (!locate(self, "copy into the texture", plane, subresource, row_bytes, slice_bytes, &offset, &mip,
                returns_to)) {
        return kInvalidArgument;
    }
    unsigned char* const destination = static_cast<unsigned char*>(texture_memory) + offset;
    if (!texture_memory || !memory_is_usable(destination, mip->bytes, true)) {
        refuse("copy into the texture", self, "the texture memory named is not memory that can be written",
               returns_to);
        return kFail;
    }
    if (!memory_is_usable(rows, mip->bytes, false)) {
        refuse("copy into the texture", self, "the rows named are not memory that can be read", returns_to);
        return kFail;
    }
    std::memcpy(destination, rows, static_cast<std::size_t>(mip->bytes));
    if (g_copy_lines.fetch_add(1) < 12) {
        note("copied subresource %u (%llu bytes) from %p into texture memory %p + 0x%llx [texture %llu x %u, format "
             "code %u]",
             subresource, mip->bytes, rows, texture_memory, offset, self->description.width,
             self->description.height, self->description.format);
    }
    return kOk;
}

long method_copy_out(Computer* self, void* rows, unsigned plane, unsigned subresource, unsigned fifth,
                     const void* texture_memory, unsigned row_bytes, unsigned slice_bytes) {
    void* const returns_to = _ReturnAddress();
    if (fifth != 0) {
        refuse("copy out of the texture", self, "the argument that is 0 at the image's call site was not 0",
               returns_to);
        return kNotImplemented;
    }
    if (self->plan.tiled) {
        return copy_tiled(self, false, const_cast<void*>(texture_memory), plane, subresource, rows, row_bytes,
                          slice_bytes, returns_to);
    }
    unsigned long long offset = 0;
    const Mip* mip = nullptr;
    if (!locate(self, "copy out of the texture", plane, subresource, row_bytes, slice_bytes, &offset, &mip,
                returns_to)) {
        return kInvalidArgument;
    }
    const unsigned char* const source = static_cast<const unsigned char*>(texture_memory) + offset;
    if (!texture_memory || !memory_is_usable(source, mip->bytes, false)) {
        refuse("copy out of the texture", self, "the texture memory named is not memory that can be read",
               returns_to);
        return kFail;
    }
    if (!memory_is_usable(rows, mip->bytes, true)) {
        refuse("copy out of the texture", self, "the place for the rows is not memory that can be written",
               returns_to);
        return kFail;
    }
    std::memcpy(rows, source, static_cast<std::size_t>(mip->bytes));
    if (g_copy_lines.fetch_add(1) < 12) {
        note("copied subresource %u (%llu bytes) out of texture memory %p + 0x%llx to %p", subresource, mip->bytes,
             texture_memory, offset, rows);
    }
    return kOk;
}

constexpr unsigned long long kTileBytes = 0x10000;
constexpr unsigned kPackedTile = 0xffffffffu;  // the public D3D12_PACKED_TILE

// +0x50: the texture's 64 KiB tiles. The image's one caller (fn 0x3441f0, for the textures it streams in tiles)
// passes exactly the seven arguments of the public ID3D12Device::GetResourceTiling without the resource: a place
// for the tiles in all (set to 0 first), a 12-byte packed-mip record (D3D12_PACKED_MIP_INFO), a 12-byte tile shape
// (D3D12_TILE_SHAPE), the number of records it has room for (16), the first subresource (0) and the records
// (D3D12_SUBRESOURCE_TILING, 12 bytes each). It then reads the tiles in all, the two mip counts of the packed-mip
// record and, for each level with tiles of its own, its width and height in tiles and its first tile; the tail's
// tiles it reckons itself as the slice's tiles minus those levels' (read in the image).
//
// The answer is the arrangement's own: on the console GPU's generation the tail is the first block of each slice
// and the levels with tiles of their own follow it, the smallest first (AMD's library, xg_xs.h).
long method_tiling(Computer* self, unsigned* tiles_in_all, unsigned char* packed, unsigned* tile_shape,
                   unsigned* records_room, unsigned first, unsigned char* records) {
    void* const returns_to = _ReturnAddress();
    const Plan& plan = self->plan;
    if (!plan.tiled || plan.tiling.block_bytes != kTileBytes) {
        refuse("the texture's tiles", self,
               plan.tiled ? "its arrangement's blocks are not 64 KiB tiles" : "it lies in rows, not in tiles",
               returns_to);
        return kNotImplemented;
    }
    const unsigned standard = plan.tiling.first_level_in_tail < plan.mips ? plan.tiling.first_level_in_tail : plan.mips;
    const unsigned in_tail = plan.mips - standard;
    const unsigned long long tail_tiles =
        in_tail ? (standard ? plan.level[standard - 1].offset : plan.slice_stride) / kTileBytes : 0;
    const unsigned long long all = plan.total / kTileBytes;
    const unsigned scale = plan.block ? 4 : 1;

    if (tiles_in_all && memory_is_usable(tiles_in_all, 4, true)) {
        *tiles_in_all = static_cast<unsigned>(all);
    }
    if (packed && memory_is_usable(packed, 12, true)) {
        std::memset(packed, 0, 12);
        packed[0] = static_cast<unsigned char>(standard);
        packed[1] = static_cast<unsigned char>(in_tail);
        put32(packed + 4, static_cast<unsigned>(tail_tiles));
        put32(packed + 8, 0);  // the tail starts the slice
    }
    if (tile_shape && memory_is_usable(tile_shape, 12, true)) {
        tile_shape[0] = plan.tiling.block_width * scale;
        tile_shape[1] = plan.tiling.block_height * scale;
        tile_shape[2] = plan.tiling.block_depth;
    }
    unsigned written = 0;
    if (records_room && memory_is_usable(records_room, 4, true)) {
        const unsigned room = *records_room;
        const unsigned subresources = plan.mips * plan.slices;
        if (records && room && memory_is_usable(records, static_cast<unsigned long long>(room) * 12, true)) {
            for (unsigned i = 0; i < room && first + i < subresources; ++i) {
                const unsigned s = first + i;
                const unsigned m = s % plan.mips;
                const unsigned slice = s / plan.mips;
                unsigned char* const record = records + static_cast<std::size_t>(i) * 12;
                std::memset(record, 0, 12);
                if (m < standard) {
                    const WhiwhiAddrLevel& level = plan.level[m];
                    const unsigned across = (level.width_elements + plan.tiling.block_width - 1) / plan.tiling.block_width;
                    const unsigned down = (level.height_elements + plan.tiling.block_height - 1) / plan.tiling.block_height;
                    const unsigned layers =
                        self->description.type == 4
                            ? static_cast<unsigned>((mip_side(plan.depth, m, false) + plan.tiling.block_depth - 1) /
                                                    plan.tiling.block_depth)
                            : 1;
                    const unsigned long long start = (slice * plan.slice_stride + level.offset) / kTileBytes;
                    put32(record, across);
                    const unsigned short down16 = static_cast<unsigned short>(down);
                    const unsigned short layers16 = static_cast<unsigned short>(layers);
                    std::memcpy(record + 4, &down16, 2);
                    std::memcpy(record + 6, &layers16, 2);
                    put32(record + 8, static_cast<unsigned>(start));
                } else {
                    put32(record + 8, kPackedTile);
                }
                ++written;
            }
        }
        *records_room = written;
    }
    if (g_tiling_lines.fetch_add(1) < 12) {
        const WhiwhiAddrLevel& top = plan.level[0];
        note("the texture's tiles (returns to %p): %llu tile(s) of 64 KiB in all, %u level(s) with tiles of their own, "
             "%u in the tail (%llu tile(s) per slice), level 0 %u x %u tiles from tile %llu, tile %u x %u x %u pixels; "
             "%u record(s) from subresource %u [texture %llu x %u, format code %u, mode %u]",
             returns_to, all, standard, in_tail, tail_tiles,
             standard ? (top.width_elements + plan.tiling.block_width - 1) / plan.tiling.block_width : 0,
             standard ? (top.height_elements + plan.tiling.block_height - 1) / plan.tiling.block_height : 0,
             standard ? top.offset / kTileBytes : 0, plan.tiling.block_width * scale,
             plan.tiling.block_height * scale, plan.tiling.block_depth, written, first, self->description.width,
             self->description.height, self->description.format, plan.surface.mode);
    }
    return kOk;
}

// +0x30: where one texel lies, in bytes from the start of the texture's memory (ExCorvus, 2026-12-01: "yes, let's
// build it, woohoo"). Read in the image: fn 0x5151c90 (the call at image+0x5151e7d) and fn 0x51df030 (at
// image+0x51df086) hand the object a plane (0), the level, x (a 64-bit register), y, the slice or a volume's layer,
// a sample (0) and a place for a bit position (none), and read a 16-bit value at the texture's address plus the
// answer: a table of curves of 128 x 4 texels of format 11, read by the processor, two minutes into the start of
// 14:55, when the program was in its first mission. Until then the slot answered "not implemented", and the program
// read at its address plus 0x80004001 and fell (image+0x51df08a). The answer is the place in the same layout the
// library gives the program for the texture: in rows the level's start, the slice's (or layer's) start, the row and
// the column; in one of AMD's block modes AMD's own library's place for the element. A block-compressed texel lies in
// its 4 x 4 block, the element named. A depth texture with stencil has its stencil plane (plane 1) after its depth
// plane (make_plan). Elements start on whole bytes: a bit position asked for is 0.
std::atomic<int> g_texel_lines{0};

unsigned long long method_texel(Computer* self, unsigned plane, unsigned mip, unsigned long long x, unsigned y,
                                unsigned z_or_slice, unsigned sample, unsigned* bit_offset) {
    void* const returns_to = _ReturnAddress();
    if (bit_offset && memory_is_usable(bit_offset, 4, true)) {
        *bit_offset = 0;
    }
    const WhiwhiXgDescription& d = self->description;
    Plan plane0;
    const Plan* plan = &self->plan;
    unsigned long long base = 0;
    unsigned bits = plane0_bits(d.format);
    const char* trouble = nullptr;
    if (plane == 1 && is_depth_stencil_planes(d.format)) {
        // The stencil plane follows the depth plane, aligned to its own alignment (make_plan).
        static thread_local Plan stencil;
        const char* why = nullptr;
        if (make_plane_plan(d, 32, plane0, &why) && make_plane_plan(d, 8, stencil, &why)) {
            base = align_up(plane0.total, stencil.alignment ? stencil.alignment : 1);
            plan = &stencil;
            bits = 8;
        } else {
            trouble = "the stencil plane is not laid";
        }
    } else if (plane != 0) {
        trouble = "a plane this texture does not have";
    }
    if (!trouble && mip >= plan->mips) {
        trouble = "a level the texture does not have";
    }
    unsigned long long offset = 0;
    if (!trouble) {
        const bool block = is_block_format(d.format);
        const unsigned long long ex = block ? x / 4 : x;
        const unsigned ey = block ? y / 4 : y;
        const bool volume = d.type == 4;
        if (plan->tiled) {
            std::uint64_t place = 0;
            const int r = address_library::g_place
                              ? address_library::g_place(&plan->surface, mip, static_cast<std::uint32_t>(ex), ey,
                                                         z_or_slice, &place)
                              : -1;
            if (r == 0) {
                offset = base + place;
            } else {
                trouble = address_library::g_place ? "AMD's library named no place for it"
                                                   : "the address library has no whiwhi_addr_place (an older "
                                                     "whiwhi_addr.dll)";
            }
        } else {
            const Mip& level = plan->mip[mip];
            const unsigned element = block ? bits * 16 / 8 : bits / 8;
            const unsigned long long slice_start =
                volume ? level.offset + static_cast<unsigned long long>(z_or_slice) * level.slice_bytes
                       : static_cast<unsigned long long>(z_or_slice) * plan->slice_stride + level.offset;
            offset = base + slice_start + static_cast<unsigned long long>(ey) * level.row_bytes + ex * element;
        }
    }
    const int line = g_texel_lines.fetch_add(1);
    if (trouble || line < 8) {
        char answer[160];
        if (trouble) {
            std::snprintf(answer, sizeof(answer), "answered 0, NOT a place: %s", trouble);
        } else {
            std::snprintf(answer, sizeof(answer), "answered byte %llu", offset);
        }
        note("the texture object's texel place (+0x30, returns to %p): plane %u, level %u, x %llu, y %u, slice %u, "
             "sample %u - %s [texture %llu x %u, format code %u, layout number 0x%x]",
             returns_to, plane, mip, x, y, z_or_slice, sample, answer, d.width, d.height, d.format, d.layout);
    }
    return offset;
}

template <int Slot>
long method_not_provided(Computer* self, void* a1, void* a2, void* a3) {
    bool first = false;
    AcquireSRWLockExclusive(&g_lock);
    if (!(g_seen_slots & (1u << Slot))) {
        g_seen_slots |= 1u << Slot;
        first = true;
    }
    ReleaseSRWLockExclusive(&g_lock);
    if (first) {
        note("the texture object's method at offset 0x%x was called (returns to %p; arguments %p %p %p) - not "
             "provided, answered not implemented [texture %llu x %u, format code %u]",
             Slot * 8, _ReturnAddress(), a1, a2, a3, self->description.width, self->description.height,
             self->description.format);
    }
    return kNotImplemented;
}

template <int... Slots>
void fill_not_provided(void** table, std::integer_sequence<int, Slots...>) {
    ((table[Slots] = reinterpret_cast<void*>(&method_not_provided<Slots>)), ...);
}

void** method_table() {
    static void* table[kMethodSlots];
    static std::atomic<bool> ready{false};
    AcquireSRWLockExclusive(&g_lock);
    if (!ready.load()) {
        fill_not_provided(table, std::make_integer_sequence<int, kMethodSlots>{});
        table[1] = reinterpret_cast<void*>(&method_release);   // +0x08
        table[2] = reinterpret_cast<void*>(&method_layout);    // +0x10
        table[6] = reinterpret_cast<void*>(&method_texel);     // +0x30
        table[8] = reinterpret_cast<void*>(&method_copy_in);   // +0x40
        table[9] = reinterpret_cast<void*>(&method_copy_out);  // +0x48
        table[10] = reinterpret_cast<void*>(&method_tiling);   // +0x50
        ready.store(true);
    }
    ReleaseSRWLockExclusive(&g_lock);
    return table;
}

// The fields the image writes, with the two it leaves alone cleared, so equal descriptions compare equal.
WhiwhiXgDescription written_fields(const WhiwhiXgDescription& d) {
    WhiwhiXgDescription w;
    std::memset(&w, 0, sizeof(w));
    w.type = d.type;
    w.alignment = d.alignment;
    w.width = d.width;
    w.height = d.height;
    w.depth_or_array = d.depth_or_array;
    w.mips = d.mips;
    w.format = d.format;
    w.samples = d.samples;
    w.sample_quality = d.sample_quality;
    w.layout = d.layout;
    w.flags = d.flags;
    return w;
}

void log_description(const char* function, const WhiwhiXgDescription* description, void* returns_to,
                     const char* outcome) {
    if (!description) {
        note("%s: no description given (returns to %p); refused", function, returns_to);
        return;
    }
    WhiwhiXgDescription d = written_fields(*description);
    d.not_written_04 = function[2] == 'S' ? 1u : 0u;  // each function logs a description once of its own
    bool is_new = false;
    AcquireSRWLockExclusive(&g_lock);
    int i = 0;
    for (; i < g_seen_count; ++i) {
        if (std::memcmp(&g_seen[i], &d, sizeof(d)) == 0) {
            break;
        }
    }
    if (i == g_seen_count && g_seen_count < kMaxLogged) {
        g_seen[g_seen_count++] = d;
        is_new = true;
    }
    ReleaseSRWLockExclusive(&g_lock);
    if (!is_new) {
        return;
    }
    note("%s (returns to %p): type %u, %llu x %u x %u, %u mips, format code %u, %u samples, layout number 0x%x, "
         "flags 0x%x - %s",
         function, returns_to, d.type, d.width, d.height, static_cast<unsigned>(d.depth_or_array),
         static_cast<unsigned>(d.mips), d.format, d.samples, d.layout, d.flags, outcome);
}

} // namespace

extern "C" {

long XGCreateTextureComputer(const WhiwhiXgDescription* description, void** object) {
    g_creates.fetch_add(1);
    if (object) {
        *object = nullptr;
    }
    void* const returns_to = _ReturnAddress();
    if (!description || !object) {
        log_description("XGCreateTextureComputer", description, returns_to, "refused, no place for the object");
        return description ? kPointer : kInvalidArgument;
    }
    Plan plan;
    const char* why = nullptr;
    if (!make_plan(*description, plan, &why)) {
        char outcome[200];
        std::snprintf(outcome, sizeof(outcome), "refused: %s", why);
        log_description("XGCreateTextureComputer", description, returns_to, outcome);
        return kNotImplemented;
    }
    auto* computer = new Computer{};
    computer->methods = method_table();
    computer->description = *description;
    computer->plan = plan;
    *object = computer;
    char outcome[240];
    if (plan.tiled) {
        std::snprintf(outcome, sizeof(outcome),
                      "answered with the Windows console's arrangement (AMD's mode %u): %llu bytes per slice, %u "
                      "slice(s), %llu in all, blocks of %u bytes, levels from %u in the tail",
                      plan.surface.mode, plan.slice_stride, plan.slices, plan.total, plan.tiling.block_bytes,
                      plan.tiling.first_level_in_tail);
    } else if (plan.not_tiled) {
        std::snprintf(outcome, sizeof(outcome),
                      "answered with the untiled layout: %llu bytes per slice, %u slice(s) - the Windows console's "
                      "arrangement was not laid: %s",
                      plan.slice_stride, plan.slices, plan.not_tiled);
    } else {
        std::snprintf(outcome, sizeof(outcome), "answered with the untiled layout: %llu bytes per slice, %u slice(s)",
                      plan.slice_stride, plan.slices);
    }
    log_description("XGCreateTextureComputer", description, returns_to, outcome);
    return kOk;
}

// "You choose the arrangement." Read in the image (2026-11-29): the image asks this whenever a texture's own
// record says "let the library choose" (its layout byte is 0xff) - nearly every texture it makes itself - and
// writes no number of its own when no answer comes: the description's field then keeps whatever lay in that
// memory before. The numbers are the image's own: 0x100 + the swizzle mode of AMD's public address library
// (measured on the archive textures, FINDINGS 2026-11-29), and 0x100 is what the image itself writes for a
// texture whose record says "no arrangement". This library lays a texture described with 0x100 in plain rows (see
// XGCreateTextureComputer), and the PC's graphics card takes rows. So the answer given here is 0x100.
long XGSuggestSwizzleMode(const WhiwhiXgDescription* description, unsigned second, unsigned* mode) {
    const unsigned long long nth = g_suggestions.fetch_add(1) + 1;
    (void)second;
    if (!description || !memory_is_usable(mode, sizeof(*mode), true)) {
        log_description("XGSuggestSwizzleMode", description, _ReturnAddress(), "refused: no place for the answer");
        return description ? kPointer : kInvalidArgument;
    }
    const unsigned before = *mode;
    *mode = 0x100;
    char outcome[120];
    std::snprintf(outcome, sizeof(outcome), "answered 0x100 (rows); the field held 0x%x before (call %llu)", before, nth);
    log_description("XGSuggestSwizzleMode", description, _ReturnAddress(), outcome);
    return kOk;
}

void whiwhi_xg_counts(unsigned long long* creates, unsigned long long* suggestions) {
    if (creates) {
        *creates = g_creates.load();
    }
    if (suggestions) {
        *suggestions = g_suggestions.load();
    }
}

unsigned whiwhi_xg_bits_per_pixel(unsigned format) {
    return bits_per_pixel(format);
}

int whiwhi_xg_layout(const WhiwhiXgDescription* description, void* block) {
    Plan plan;
    if (!description || !block || !make_plan(*description, plan)) {
        return 0;
    }
    fill_block(plan, block);
    return 1;
}

unsigned long long whiwhi_xg_total_bytes(const WhiwhiXgDescription* description) {
    Plan plan;
    if (!description || !make_plan(*description, plan)) {
        return 0;
    }
    const unsigned long long samples = description->samples ? description->samples : 1;
    return plan.total * samples;
}

unsigned long long whiwhi_xg_alignment(const WhiwhiXgDescription* description) {
    Plan plan;
    if (!description || !make_plan(*description, plan)) {
        return 0;
    }
    return plan.alignment;
}

unsigned whiwhi_xg_device_layout(const WhiwhiXgDescription* description) {
    if (!description || description->type < 2 || description->type > 4) {
        return 0;
    }
    const WhiwhiXgDescription& d = *description;
    const unsigned bits = plane0_bits(d.format);  // depth with stencil: the depth plane's arrangement is chosen
    if (bits == 96) {
        return 0x100;  // three 32-bit channels lie only in rows on this GPU generation (AMD's library allows no other)
    }
    const bool block = is_block_format(d.format);
    const unsigned element_bits = block ? bits * 16 : bits;
    if (bits == 0 || (d.samples > 1) || !address_library::there() || !address_library::g_choose) {
        return 0;
    }
    WhiwhiAddrChoice choice{};
    choice.kind = d.type - 2;
    choice.element_bits = element_bits;
    choice.compressed = block ? 1 : 0;
    choice.width = static_cast<std::uint32_t>(d.width);
    choice.height = d.type == 2 ? 1 : d.height;
    choice.slices = d.depth_or_array ? d.depth_or_array : 1;
    unsigned levels = d.mips;
    if (levels == 0) {
        // The public meaning of 0: every level down to one pixel.
        unsigned long long side = d.width;
        if (d.type != 2 && d.height > side) {
            side = d.height;
        }
        if (d.type == 4 && d.depth_or_array > side) {
            side = d.depth_or_array;
        }
        while (side) {
            ++levels;
            side >>= 1;
        }
    }
    choice.levels = levels;
    choice.samples = 1;
    choice.usage = d.flags & 0xFu;
    std::uint32_t mode = 0;
    if (address_library::g_choose(&choice, &mode) != 0 || mode >= 0x20) {
        return 0;
    }
    return 0x100u | mode;
}

} // extern "C"
