// texture_proof: the helper of the texture arrangement proof (docs/BUILD-AND-RUN.md, "The texture proof").
//
// d3d12_xs (measuring run with WHIWHI_TEXTURE_PROOF=<file>) starts this process and sends it, through a pipe on
// standard input, a few of the program's archive textures as their bytes lie in its memory, with their
// descriptions. This process asks AMD's address library (whiwhi_addr.dll, built by scripts\setup_addrlib.ps1, see
// weave\addr_bridge.h) where the elements of such a texture lie, puts the largest level into plain rows, and
//   - writes to <file>, for every arrangement the library knows, how alike neighbouring elements are once the bytes
//     are read by it (a picture is smooth, a wrong reading is not): numbers only;
//   - shows each texture in a window twice: as its bytes lie, and rearranged by the rule of its layout number.
// The lens: d3d12_xs also sends every picture it has in rows (archive textures after AMD's rule, textures the
// program made itself, textures the program writes in its own memory) with a line saying what it is; each is shown
// as a tile, and its numbers (size, format, how much is not zero, smallest and largest value) go to <file>.
// The textures are held in memory only: nothing of them is written to disk.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "../addr_bridge.h"

namespace {

FILE* g_out = nullptr;

void say(const char* format, ...) {
    va_list ap;
    va_start(ap, format);
    if (g_out) {
        std::vfprintf(g_out, format, ap);
        std::fflush(g_out);
    }
    va_end(ap);
}

WhiwhiAddrLayoutFn g_layout = nullptr;
WhiwhiAddrRowsFn g_rows = nullptr;

struct Shown {
    std::string caption;
    unsigned width = 0, height = 0;
    std::vector<std::uint32_t> as_it_lies, rearranged;  // BGRA, width x height
};

// The lens (ExCorvus, 2026-11-29: "what this texture proof is only a decoder - i think it reveals what these idiots
// lie about"): any picture the weave has in rows - an archive texture after AMD's rule, a texture the program made
// itself, bytes the program writes into a texture in its own memory - shown as a tile with what the weave says about
// it. What a thing looks like tells what it is, whatever its description says.
struct Tile {
    std::string first, second;
    unsigned width = 0, height = 0;     // of the picture kept (made smaller when it is large)
    std::vector<std::uint32_t> pixels;  // BGRA
};

std::mutex g_lock;
std::vector<Shown> g_shown;
std::vector<Tile> g_tiles;
std::vector<RECT> g_tile_places;  // where each tile was last painted
unsigned g_tiles_left_out = 0;
int g_scroll = 0;   // rows of tiles scrolled away (mouse wheel)
int g_large = -1;   // the tile shown large (a click), or -1
HWND g_window = nullptr;

// The block-compressed formats by their public DXGI numbers: bytes of one 4 x 4 block, and which decoder.
enum class Kind { None, Bc1, Bc2, Bc3, Bc4, Bc5, NotDecoded };

Kind kind_of(unsigned format, unsigned& block_bytes) {
    block_bytes = 16;
    if (format >= 70 && format <= 72) {
        block_bytes = 8;
        return Kind::Bc1;
    }
    if (format >= 73 && format <= 75) return Kind::Bc2;
    if (format >= 76 && format <= 78) return Kind::Bc3;
    if (format >= 79 && format <= 81) {
        block_bytes = 8;
        return Kind::Bc4;
    }
    if (format >= 82 && format <= 84) return Kind::Bc5;
    if (format >= 94 && format <= 99) return Kind::NotDecoded;  // BC6H, BC7: each block shown as one colour
    return Kind::None;
}

void colours_bc1(const std::uint8_t* b, std::uint32_t out[16], bool four_always) {
    const unsigned c0 = b[0] | (b[1] << 8), c1 = b[2] | (b[3] << 8);
    unsigned r[4], g[4], bl[4];
    const auto split = [](unsigned c, unsigned& rr, unsigned& gg, unsigned& bb) {
        rr = ((c >> 11) & 31) * 255 / 31;
        gg = ((c >> 5) & 63) * 255 / 63;
        bb = (c & 31) * 255 / 31;
    };
    split(c0, r[0], g[0], bl[0]);
    split(c1, r[1], g[1], bl[1]);
    if (c0 > c1 || four_always) {
        r[2] = (2 * r[0] + r[1]) / 3, g[2] = (2 * g[0] + g[1]) / 3, bl[2] = (2 * bl[0] + bl[1]) / 3;
        r[3] = (r[0] + 2 * r[1]) / 3, g[3] = (g[0] + 2 * g[1]) / 3, bl[3] = (bl[0] + 2 * bl[1]) / 3;
    } else {
        r[2] = (r[0] + r[1]) / 2, g[2] = (g[0] + g[1]) / 2, bl[2] = (bl[0] + bl[1]) / 2;
        r[3] = g[3] = bl[3] = 0;
    }
    const std::uint32_t bits = b[4] | (b[5] << 8) | (b[6] << 16) | (static_cast<std::uint32_t>(b[7]) << 24);
    for (int i = 0; i < 16; ++i) {
        const unsigned k = (bits >> (2 * i)) & 3;
        out[i] = 0xFF000000u | (r[k] << 16) | (g[k] << 8) | bl[k];
    }
}

void values_bc4(const std::uint8_t* b, std::uint8_t out[16]) {
    unsigned v[8];
    v[0] = b[0];
    v[1] = b[1];
    if (v[0] > v[1]) {
        for (int i = 1; i <= 6; ++i) v[1 + i] = ((7 - i) * v[0] + i * v[1]) / 7;
    } else {
        for (int i = 1; i <= 4; ++i) v[1 + i] = ((5 - i) * v[0] + i * v[1]) / 5;
        v[6] = 0;
        v[7] = 255;
    }
    std::uint64_t bits = 0;
    for (int i = 0; i < 6; ++i) bits |= static_cast<std::uint64_t>(b[2 + i]) << (8 * i);
    for (int i = 0; i < 16; ++i) out[i] = static_cast<std::uint8_t>(v[(bits >> (3 * i)) & 7]);
}

// Rows of blocks -> a picture of width x height pixels.
std::vector<std::uint32_t> picture(Kind kind, const std::vector<std::uint8_t>& blocks, unsigned block_bytes,
                                   unsigned blocks_wide, unsigned blocks_high) {
    const unsigned width = blocks_wide * 4, height = blocks_high * 4;
    std::vector<std::uint32_t> out(static_cast<std::size_t>(width) * height, 0xFF000000u);
    for (unsigned by = 0; by < blocks_high; ++by) {
        for (unsigned bx = 0; bx < blocks_wide; ++bx) {
            const std::uint8_t* b = &blocks[(static_cast<std::size_t>(by) * blocks_wide + bx) * block_bytes];
            std::uint32_t px[16];
            if (kind == Kind::Bc1) {
                colours_bc1(b, px, false);
            } else if (kind == Kind::Bc2 || kind == Kind::Bc3) {
                colours_bc1(b + 8, px, true);
            } else if (kind == Kind::Bc4) {
                std::uint8_t v[16];
                values_bc4(b, v);
                for (int i = 0; i < 16; ++i) px[i] = 0xFF000000u | (v[i] << 16) | (v[i] << 8) | v[i];
            } else if (kind == Kind::Bc5) {
                std::uint8_t r[16], g[16];
                values_bc4(b, r);
                values_bc4(b + 8, g);
                for (int i = 0; i < 16; ++i) px[i] = 0xFF000000u | (r[i] << 16) | (g[i] << 8) | 0xFF;
            } else {
                for (int i = 0; i < 16; ++i) px[i] = 0xFF000000u | (b[1] << 16) | (b[2] << 8) | b[3];
            }
            for (int i = 0; i < 16; ++i) {
                out[(static_cast<std::size_t>(by) * 4 + i / 4) * width + bx * 4 + i % 4] = px[i];
            }
        }
    }
    return out;
}

// How alike neighbouring elements are: the mean difference of their bytes, to the right and downwards. Lower is
// smoother.
double unlike(const std::vector<std::uint8_t>& rows, unsigned element_bytes, unsigned wide, unsigned high) {
    std::uint64_t sum = 0, count = 0;
    for (unsigned y = 0; y < high; ++y) {
        for (unsigned x = 0; x < wide; ++x) {
            const std::uint8_t* a = &rows[(static_cast<std::size_t>(y) * wide + x) * element_bytes];
            if (x + 1 < wide) {
                for (unsigned i = 0; i < element_bytes; ++i) sum += a[i] > a[element_bytes + i] ? a[i] - a[element_bytes + i] : a[element_bytes + i] - a[i];
                count += element_bytes;
            }
            if (y + 1 < high) {
                const std::uint8_t* d = a + static_cast<std::size_t>(wide) * element_bytes;
                for (unsigned i = 0; i < element_bytes; ++i) sum += a[i] > d[i] ? a[i] - d[i] : d[i] - a[i];
                count += element_bytes;
            }
        }
    }
    return count ? static_cast<double>(sum) / static_cast<double>(count) : 0.0;
}

struct Header {
    std::uint32_t magic, width, height, levels, format, layout_number, slices, bytes;
    std::uint64_t address;
};

void one(const Header& h, const std::vector<std::uint8_t>& memory, unsigned number) {
    unsigned block_bytes = 0;
    const Kind kind = kind_of(h.format, block_bytes);
    say("texture %u: %u x %u, %u level(s), %u slice(s), format %u, layout number 0x%x; %zu bytes of its memory "
        "received\n",
        number, h.width, h.height, h.levels, h.slices, h.format, h.layout_number, memory.size());
    if (kind == Kind::None) {
        say("  not a block-compressed format this helper reads - left\n");
        return;
    }
    std::size_t not_zero = 0;
    for (std::uint8_t b : memory) not_zero += b != 0;
    say("  bytes not zero: %zu of %zu\n", not_zero, memory.size());
    const unsigned wide = (h.width + 3) / 4, high = (h.height + 3) / 4;
    const unsigned own_mode = h.layout_number - 0x100;
    std::vector<std::uint8_t> own_rows, lies;
    double best = -1.0;
    unsigned best_mode = 0;
    for (unsigned mode = 0; mode <= 27; ++mode) {
        const WhiwhiAddrSurface surface = {mode, 1, block_bytes * 8, wide, high, h.slices ? h.slices : 1, h.levels};
        std::uint64_t whole = 0;
        std::uint32_t alignment = 0;
        WhiwhiAddrLevel levels[16] = {};
        const int known = g_layout(&surface, &whole, &alignment, levels);
        if (known != 0) {
            if (mode == own_mode) say("  mode %u (the texture's own): the library refuses the layout (%d)\n", mode, known);
            continue;
        }
        std::vector<std::uint8_t> rows(static_cast<std::size_t>(wide) * high * block_bytes);
        const int copied = g_rows(&surface, 0, 0, memory.data(), memory.size(), rows.data(),
                                  static_cast<std::uint64_t>(wide) * block_bytes);
        if (copied != 0) {
            say("  mode %2u: whole size 0x%llx, level 0 at 0x%llx - not read (%s)\n", mode,
                static_cast<unsigned long long>(whole), static_cast<unsigned long long>(levels[0].offset),
                copied == -2 ? "more bytes than were received" : "the library refused the copy");
            continue;
        }
        const double u = unlike(rows, block_bytes, wide, high);
        say("  mode %2u%s: whole size 0x%llx, alignment 0x%x, level 0 at 0x%llx; neighbouring elements differ by "
            "%.2f\n",
            mode, mode == own_mode ? " (the texture's own)" : "", static_cast<unsigned long long>(whole), alignment,
            static_cast<unsigned long long>(levels[0].offset), u);
        if (best < 0 || u < best) {
            best = u;
            best_mode = mode;
        }
        if (mode == own_mode) {
            own_rows = rows;
            // The same bytes, not rearranged: the run of bytes at the level's place read as plain rows.
            const std::uint64_t at = levels[0].offset;
            if (at + rows.size() <= memory.size()) {
                lies.assign(memory.begin() + static_cast<std::ptrdiff_t>(at),
                            memory.begin() + static_cast<std::ptrdiff_t>(at + rows.size()));
                say("  the same bytes read as they lie (rows from 0x%llx): neighbouring elements differ by %.2f\n",
                    static_cast<unsigned long long>(at), unlike(lies, block_bytes, wide, high));
            }
        }
    }
    if (best >= 0) {
        say("  smoothest reading: mode %u (%.2f)%s\n", best_mode, best,
            best_mode == own_mode ? " - the texture's own layout number" : " - NOT the texture's own layout number");
    }
    if (own_rows.empty()) {
        return;
    }
    Shown shown;
    char caption[160];
    std::snprintf(caption, sizeof(caption), "%u: %u x %u, format %u, layout 0x%x%s", number, h.width, h.height, h.format,
                  h.layout_number, kind == Kind::NotDecoded ? " (blocks as colours)" : "");
    shown.caption = caption;
    shown.width = wide * 4;
    shown.height = high * 4;
    shown.rearranged = picture(kind, own_rows, block_bytes, wide, high);
    if (!lies.empty()) {
        shown.as_it_lies = picture(kind, lies, block_bytes, wide, high);
    }
    {
        std::lock_guard<std::mutex> hold(g_lock);
        g_shown.push_back(std::move(shown));
    }
    if (g_window) {
        InvalidateRect(g_window, nullptr, TRUE);
    }
}

// A lens message: the same size as Header, with `bytes` at the same place. After it come `caption_bytes` of text
// (what the weave says the thing is) and the picture in rows of `row_bytes` (the last row may be shorter).
struct LensHeader {
    std::uint32_t magic, width, height, format, row_bytes, caption_bytes, element_bytes, bytes;
    std::uint64_t address;
};

float half_float(unsigned h) {
    const unsigned exponent = (h >> 10) & 31, mantissa = h & 1023;
    float value = 0;
    if (exponent == 0) {
        value = static_cast<float>(mantissa) / 1024.0f / 16384.0f;
    } else if (exponent == 31) {
        value = 65504.0f;
    } else {
        value = (1.0f + static_cast<float>(mantissa) / 1024.0f) *
                (exponent >= 15 ? static_cast<float>(1u << (exponent - 15)) : 1.0f / static_cast<float>(1u << (15 - exponent)));
    }
    return (h & 0x8000) ? -value : value;
}

// The small floats of the packed 11/11/10 format: `bits` wide with a 5-bit exponent, no sign.
float small_float(unsigned v, unsigned bits) {
    const unsigned mantissa_bits = bits - 5, exponent = v >> mantissa_bits, mantissa = v & ((1u << mantissa_bits) - 1);
    const float m = static_cast<float>(mantissa) / static_cast<float>(1u << mantissa_bits);
    if (exponent == 0) return m / 16384.0f;
    if (exponent == 31) return 65504.0f;
    return (1.0f + m) * (exponent >= 15 ? static_cast<float>(1u << (exponent - 15)) : 1.0f / static_cast<float>(1u << (15 - exponent)));
}

std::uint32_t colour(float r, float g, float b) {
    const auto to8 = [](float v) -> std::uint32_t {
        return v <= 0 ? 0u : v >= 1 ? 255u : static_cast<std::uint32_t>(v * 255.0f + 0.5f);
    };
    return 0xFF000000u | (to8(r) << 16) | (to8(g) << 8) | to8(b);
}

// A large picture is kept smaller: each kept pixel is the mean of a square of the original.
void keep(Tile& tile, std::vector<std::uint32_t>&& full, unsigned width, unsigned height) {
    const unsigned limit = 384, by = ((std::max)(width, height) + limit - 1) / limit;
    if (by <= 1) {
        tile.pixels = std::move(full);
        tile.width = width;
        tile.height = height;
        return;
    }
    tile.width = (std::max)(1u, width / by);
    tile.height = (std::max)(1u, height / by);
    tile.pixels.resize(static_cast<std::size_t>(tile.width) * tile.height);
    for (unsigned y = 0; y < tile.height; ++y) {
        for (unsigned x = 0; x < tile.width; ++x) {
            unsigned sum[3] = {}, count = 0;
            for (unsigned dy = 0; dy < by && y * by + dy < height; ++dy) {
                for (unsigned dx = 0; dx < by && x * by + dx < width; ++dx) {
                    const std::uint32_t p = full[static_cast<std::size_t>(y * by + dy) * width + x * by + dx];
                    sum[0] += p & 255, sum[1] += (p >> 8) & 255, sum[2] += (p >> 16) & 255;
                    ++count;
                }
            }
            tile.pixels[static_cast<std::size_t>(y) * tile.width + x] =
                0xFF000000u | ((sum[2] / count) << 16) | ((sum[1] / count) << 8) | (sum[0] / count);
        }
    }
}

void lens(const LensHeader& h, const std::vector<std::uint8_t>& memory, unsigned number) {
    if (h.caption_bytes > memory.size() || !h.width || !h.height || !h.row_bytes || h.width > 16384 || h.height > 16384) {
        say("lens %u: a message that cannot be read - left\n", number);
        return;
    }
    const std::string who(memory.begin(), memory.begin() + h.caption_bytes);
    const std::uint8_t* const rows = memory.data() + h.caption_bytes;
    const std::size_t have = memory.size() - h.caption_bytes;
    unsigned block_bytes = 0;
    const Kind kind = kind_of(h.format, block_bytes);
    const unsigned wide = kind == Kind::None ? h.width : (h.width + 3) / 4;
    const unsigned high = kind == Kind::None ? h.height : (h.height + 3) / 4;
    const unsigned element = kind == Kind::None ? (h.element_bytes ? h.element_bytes : 1) : block_bytes;
    const std::size_t used = static_cast<std::size_t>(wide) * element;
    if (used > h.row_bytes || static_cast<std::size_t>(high - 1) * h.row_bytes + used > have) {
        say("lens %u: %s | %u x %u, format %u: fewer bytes than its rows need (%zu) - left\n", number, who.c_str(),
            h.width, h.height, h.format, have);
        return;
    }
    const auto at = [&](unsigned x, unsigned y) { return rows + static_cast<std::size_t>(y) * h.row_bytes + static_cast<std::size_t>(x) * element; };

    // Numbers first: how much is not zero, and whether every element is the same.
    std::size_t not_zero = 0, all = 0;
    bool one_value = true;
    for (unsigned y = 0; y < high; ++y) {
        const std::uint8_t* row = at(0, y);
        for (std::size_t i = 0; i < used; ++i) not_zero += row[i] != 0;
        for (unsigned x = 0; x < wide && one_value; ++x) one_value = std::memcmp(at(x, y), rows, element) == 0;
        all += used;
    }

    std::vector<std::uint32_t> full;
    char range[320] = "";
    const unsigned f = h.format;
    if (kind != Kind::None) {
        std::vector<std::uint8_t> blocks(static_cast<std::size_t>(wide) * high * block_bytes);
        for (unsigned y = 0; y < high; ++y) std::memcpy(&blocks[static_cast<std::size_t>(y) * used], at(0, y), used);
        full = picture(kind, blocks, block_bytes, wide, high);
        if (kind == Kind::NotDecoded) std::snprintf(range, sizeof(range), "; each block shown as one colour");
    } else {
        full.assign(static_cast<std::size_t>(wide) * high, 0xFF000000u);
        const auto each = [&](const auto& pixel) {
            for (unsigned y = 0; y < high; ++y)
                for (unsigned x = 0; x < wide; ++x) full[static_cast<std::size_t>(y) * wide + x] = pixel(at(x, y));
        };
        const auto u16 = [](const std::uint8_t* e) { return static_cast<unsigned>(e[0] | (e[1] << 8)); };
        const auto u32 = [](const std::uint8_t* e) { std::uint32_t v; std::memcpy(&v, e, 4); return v; };
        const auto f32 = [](const std::uint8_t* e) { float v; std::memcpy(&v, e, 4); return v; };
        // One number per element, shown from dark (the smallest found) to bright (the largest found).
        const auto stretched = [&](const auto& value, const char* what) {
            double lowest = 0, highest = 0;
            bool any = false;
            for (unsigned y = 0; y < high; ++y) {
                for (unsigned x = 0; x < wide; ++x) {
                    const double v = value(at(x, y));
                    if (!(v == v) || v > 1e30 || v < -1e30) continue;
                    lowest = any ? (std::min)(lowest, v) : v;
                    highest = any ? (std::max)(highest, v) : v;
                    any = true;
                }
            }
            const double span = highest > lowest ? highest - lowest : 1.0;
            each([&](const std::uint8_t* e) {
                const float g = static_cast<float>((value(e) - lowest) / span);
                return colour(g, g, g);
            });
            std::snprintf(range, sizeof(range), "; %s from %g (dark) to %g (bright)", what, lowest, highest);
        };
        // Floating-point colours (ExCorvus, 2026-12-01: a volume the program's shader writes looked black): shown
        // stretched from the darkest to the brightest of their red, green and blue, so that values far below 1 or far
        // above it can be seen, and each channel's smallest and largest value goes to the numbers. Values that are
        // not numbers (infinite, or not a number) are left out of the ranges, counted, and shown as the darkest.
        const float not_a_number = std::numeric_limits<float>::quiet_NaN();
        const auto hf = [&](unsigned v) { return ((v >> 10) & 31) == 31 ? not_a_number : half_float(v); };
        const auto sf = [&](unsigned v, unsigned bits) { return (v >> (bits - 5)) == 31 ? not_a_number : small_float(v, bits); };
        unsigned float_channels = 0;
        if ((f == 10 && element == 8) || (f == 2 && element == 16)) float_channels = 4;
        else if (f == 26 && element == 4) float_channels = 3;
        else if ((f == 16 && element == 8) || (f == 34 && element == 4)) float_channels = 2;
        const auto floats = [&](const std::uint8_t* e, float* c) {
            c[0] = c[1] = c[2] = c[3] = 0;
            if (f == 10) for (int k = 0; k < 4; ++k) c[k] = hf(u16(e + 2 * k));
            else if (f == 2) for (int k = 0; k < 4; ++k) c[k] = f32(e + 4 * k);
            else if (f == 16) c[0] = f32(e), c[1] = f32(e + 4);
            else if (f == 34) c[0] = hf(u16(e)), c[1] = hf(u16(e + 2));
            else if (f == 26) {
                const std::uint32_t v = u32(e);
                c[0] = sf(v & 2047, 11), c[1] = sf((v >> 11) & 2047, 11), c[2] = sf(v >> 22, 10);
            }
            for (int k = 0; k < 4; ++k) {
                if (!(c[k] == c[k]) || c[k] > 1e30f || c[k] < -1e30f) c[k] = not_a_number;
            }
        };
        if (float_channels) {
            float lo[4] = {}, hi[4] = {};
            bool any[4] = {};
            std::size_t not_numbers = 0;
            for (unsigned y = 0; y < high; ++y) {
                for (unsigned x = 0; x < wide; ++x) {
                    float c[4];
                    floats(at(x, y), c);
                    for (unsigned k = 0; k < float_channels; ++k) {
                        if (!(c[k] == c[k])) {
                            ++not_numbers;
                            continue;
                        }
                        lo[k] = any[k] ? (std::min)(lo[k], c[k]) : c[k];
                        hi[k] = any[k] ? (std::max)(hi[k], c[k]) : c[k];
                        any[k] = true;
                    }
                }
            }
            float dark = 0, bright = 0;
            bool seen = false;
            for (unsigned k = 0; k < float_channels && k < 3; ++k) {
                if (!any[k]) continue;
                dark = seen ? (std::min)(dark, lo[k]) : lo[k];
                bright = seen ? (std::max)(bright, hi[k]) : hi[k];
                seen = true;
            }
            const float span = bright > dark ? bright - dark : 1.0f;
            each([&](const std::uint8_t* e) {
                float c[4];
                floats(e, c);
                float shown[3] = {0, 0, 0};
                for (unsigned k = 0; k < 3 && k < float_channels; ++k) shown[k] = c[k] == c[k] ? (c[k] - dark) / span : 0.0f;
                return colour(shown[0], shown[1], shown[2]);
            });
            static const char* const names[4] = {"red", "green", "blue", "alpha"};
            std::string text = "; shown stretched from " + std::to_string(dark) + " (dark) to " + std::to_string(bright) + " (bright)";
            for (unsigned k = 0; k < float_channels; ++k) {
                char one[80];
                if (any[k]) std::snprintf(one, sizeof(one), "; %s %g to %g", names[k], lo[k], hi[k]);
                else std::snprintf(one, sizeof(one), "; %s none", names[k]);
                text += one;
            }
            if (not_numbers) text += "; " + std::to_string(not_numbers) + " values not numbers";
            std::snprintf(range, sizeof(range), "%s", text.c_str());
        } else if (f >= 27 && f <= 32 && element == 4) {
            each([](const std::uint8_t* e) { return 0xFF000000u | (e[0] << 16) | (e[1] << 8) | e[2]; });
        } else if (f >= 87 && f <= 93 && f != 89 && element == 4) {
            each([](const std::uint8_t* e) { return 0xFF000000u | (e[2] << 16) | (e[1] << 8) | e[0]; });
        } else if (f >= 53 && f <= 59 && element == 2) {
            if (f == 54) stretched([&](const std::uint8_t* e) { return static_cast<double>(half_float(u16(e))); }, "numbers");
            else stretched([&](const std::uint8_t* e) { return static_cast<double>(u16(e)); }, "16-bit numbers");
        } else if (f >= 39 && f <= 41 && element == 4) {
            stretched([&](const std::uint8_t* e) { return static_cast<double>(f32(e)); }, "numbers");
        } else if ((f == 42 || f == 43) && element == 4) {
            stretched([&](const std::uint8_t* e) { return static_cast<double>(u32(e)); }, "32-bit numbers");
        } else if (f >= 60 && f <= 65 && element == 1) {
            each([](const std::uint8_t* e) { return 0xFF000000u | (e[0] << 16) | (e[0] << 8) | e[0]; });
        } else if (f >= 48 && f <= 52 && element == 2) {
            each([](const std::uint8_t* e) { return 0xFF000000u | (e[0] << 16) | (e[1] << 8); });
        } else if (f == 67 && element == 4) {  // three 9-bit numbers with one shared exponent
            each([&](const std::uint8_t* e) {
                const std::uint32_t v = u32(e);
                const int exponent = static_cast<int>(v >> 27) - 24;
                const float scale = exponent >= 0 ? static_cast<float>(1u << exponent) : 1.0f / static_cast<float>(1u << -exponent);
                return colour((v & 511) * scale, ((v >> 9) & 511) * scale, ((v >> 18) & 511) * scale);
            });
            std::snprintf(range, sizeof(range), "; bright colours cut at 1");
        } else if (f >= 9 && f <= 14 && element == 8) {
            if (f == 10) each([&](const std::uint8_t* e) { return colour(half_float(u16(e)), half_float(u16(e + 2)), half_float(u16(e + 4))); });
            else each([](const std::uint8_t* e) { return 0xFF000000u | (e[1] << 16) | (e[3] << 8) | e[5]; });
            if (f == 10) std::snprintf(range, sizeof(range), "; bright colours cut at 1");
        } else if (f >= 23 && f <= 25 && element == 4) {
            each([&](const std::uint8_t* e) {
                const std::uint32_t v = u32(e);
                return 0xFF000000u | (((v >> 2) & 255) << 16) | (((v >> 12) & 255) << 8) | ((v >> 22) & 255);
            });
        } else if (f == 26 && element == 4) {
            each([&](const std::uint8_t* e) {
                const std::uint32_t v = u32(e);
                return colour(small_float(v & 2047, 11), small_float((v >> 11) & 2047, 11), small_float(v >> 22, 10));
            });
            std::snprintf(range, sizeof(range), "; bright colours cut at 1");
        } else if (f >= 33 && f <= 38 && element == 4) {
            if (f == 34) each([&](const std::uint8_t* e) { return colour(half_float(u16(e)), half_float(u16(e + 2)), 0); });
            else each([](const std::uint8_t* e) { return 0xFF000000u | (e[1] << 16) | (e[3] << 8); });
        } else if (f == 2 && element == 16) {
            each([&](const std::uint8_t* e) { return colour(f32(e), f32(e + 4), f32(e + 8)); });
            std::snprintf(range, sizeof(range), "; bright colours cut at 1");
        } else if (element >= 3) {
            each([](const std::uint8_t* e) { return 0xFF000000u | (e[0] << 16) | (e[1] << 8) | e[2]; });
            std::snprintf(range, sizeof(range), "; a format this helper does not know: its first three bytes as a colour");
        } else {
            each([](const std::uint8_t* e) { return 0xFF000000u | (e[0] << 16) | (e[0] << 8) | e[0]; });
            std::snprintf(range, sizeof(range), "; a format this helper does not know: its first byte as grey");
        }
    }

    char second[520];
    if (!not_zero) {
        std::snprintf(second, sizeof(second), "%u x %u, format %u: ALL ZERO", h.width, h.height, f);
    } else if (one_value && static_cast<std::size_t>(wide) * high > 1) {
        char value[64] = "";
        for (unsigned i = 0; i < element && i < 16; ++i) std::snprintf(value + i * 3, 4, "%02x ", rows[i]);
        std::snprintf(second, sizeof(second), "%u x %u, format %u: ONE VALUE everywhere (%s)", h.width, h.height, f, value);
    } else {
        std::snprintf(second, sizeof(second), "%u x %u, format %u: %zu%% of its bytes not zero%s", h.width, h.height, f,
                      all ? not_zero * 100 / all : 0, range);
    }
    // A print of the bytes as they came (FNV-1a), so that the same picture is known again in another start.
    std::uint64_t print = 1469598103934665603ull;
    for (std::size_t i = 0; i < have; ++i) {
        print = (print ^ rows[i]) * 1099511628211ull;
    }
    say("lens %u: %s | %s | at 0x%llx | print %016llx\n", number, who.c_str(), second,
        static_cast<unsigned long long>(h.address), static_cast<unsigned long long>(print));

    Tile tile;
    tile.first = who;
    tile.second = second;
    const unsigned picture_wide = kind == Kind::None ? wide : wide * 4, picture_high = kind == Kind::None ? high : high * 4;
    keep(tile, std::move(full), picture_wide, picture_high);
    {
        std::lock_guard<std::mutex> hold(g_lock);
        if (g_tiles.size() >= 1000) {  // as many as the weave sends in one run at most
            ++g_tiles_left_out;
            return;
        }
        g_tiles.push_back(std::move(tile));
    }
    if (g_window) {
        InvalidateRect(g_window, nullptr, TRUE);
    }
}

bool read_all(HANDLE in, void* to, std::size_t bytes) {
    auto* p = static_cast<std::uint8_t*>(to);
    while (bytes) {
        DWORD got = 0;
        if (!ReadFile(in, p, static_cast<DWORD>(std::min<std::size_t>(bytes, 1u << 20)), &got, nullptr) || !got) {
            return false;
        }
        p += got;
        bytes -= got;
    }
    return true;
}

void reader() {
    const HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    unsigned number = 0, seen = 0;
    for (;;) {
        Header h{};
        const bool proof = read_all(in, &h, sizeof(h)) && h.magic == 0x31505457u;  // 'WTP1'
        const bool through_lens = !proof && h.magic == 0x314C5457u;                // 'WTL1'
        if ((!proof && !through_lens) || h.bytes > (512u << 20)) {
            break;
        }
        std::vector<std::uint8_t> memory(h.bytes);
        if (!read_all(in, memory.data(), memory.size())) {
            break;
        }
        if (proof) {
            one(h, memory, ++number);
        } else {
            LensHeader l{};
            std::memcpy(&l, &h, sizeof(l));
            lens(l, memory, ++seen);
        }
    }
    say("the pipe closed after %u texture(s) of the proof and %u picture(s) through the lens (%u of them not shown: "
        "no room)\n",
        number, seen, g_tiles_left_out);
}

static_assert(sizeof(LensHeader) == sizeof(Header), "the two messages start alike");

const int kCell = 380, kGap = 12, kText = 22;
const int kTile = 176, kTileText = 34, kTileGap = 8;

// One tile's picture into the box (x, y, side x side), keeping its shape; a small picture is not smoothed, so that
// its single elements stay visible.
void draw_tile(HDC dc, const Tile& t, int x, int y, int side) {
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = static_cast<LONG>(t.width);
    info.bmiHeader.biHeight = -static_cast<LONG>(t.height);
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    int w = t.width >= t.height ? side : static_cast<int>(static_cast<long long>(side) * t.width / t.height);
    int h = t.height >= t.width ? side : static_cast<int>(static_cast<long long>(side) * t.height / t.width);
    w = (std::max)(w, 8);
    h = (std::max)(h, 8);
    SetStretchBltMode(dc, (static_cast<int>(t.width) < w || static_cast<int>(t.height) < h) ? COLORONCOLOR : HALFTONE);
    StretchDIBits(dc, x, y, w, h, 0, 0, static_cast<int>(t.width), static_cast<int>(t.height), t.pixels.data(), &info,
                  DIB_RGB_COLORS, SRCCOPY);
    SetStretchBltMode(dc, HALFTONE);
}

void paint(HWND window) {
    PAINTSTRUCT ps;
    const HDC dc = BeginPaint(window, &ps);
    SetStretchBltMode(dc, HALFTONE);
    SetBkMode(dc, TRANSPARENT);
    std::lock_guard<std::mutex> hold(g_lock);
    RECT client{};
    GetClientRect(window, &client);
    const int row_high = kTile + kTileText + kTileGap;
    const int oy = -g_scroll * row_high;  // everything moves with the wheel
    if (g_shown.empty() && g_tiles.empty()) {
        const char* text = "waiting for textures from the program ...";
        TextOutA(dc, kGap, kGap, text, static_cast<int>(std::strlen(text)));
    }
    // The tiles of the lens: a grid over the whole window, leaving out the place the proof's two rows take.
    const int proof_wide = g_shown.empty() ? 0 : kGap + static_cast<int>(g_shown.size()) * (kCell + kGap);
    const int proof_high = g_shown.empty() ? 0 : kGap + 3 * kText + 2 * kCell + 2 * kGap;
    const int columns = (std::max)(1, static_cast<int>(client.right - kGap) / (kTile + kTileGap));
    const HGDIOBJ font_before = SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
    g_tile_places.assign(g_tiles.size(), RECT{});
    int place = 0;
    for (std::size_t i = 0; i < g_tiles.size(); ++i) {
        int x = 0, y = 0;
        for (;;) {
            x = kGap + (place % columns) * (kTile + kTileGap);
            y = kGap + (place / columns) * row_high;
            ++place;
            if (!(x < proof_wide && y < proof_high)) {
                break;
            }
        }
        y += oy;
        g_tile_places[i] = RECT{x, y, x + kTile, y + row_high - kTileGap};
        if (y > client.bottom || y + row_high < 0) {
            continue;
        }
        const Tile& t = g_tiles[i];
        draw_tile(dc, t, x, y, kTile);
        RECT line{x, y + kTile + 2, x + kTile, y + kTile + 2 + kTileText / 2};
        DrawTextA(dc, t.first.c_str(), static_cast<int>(t.first.size()), &line, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        line.top += kTileText / 2;
        line.bottom += kTileText / 2;
        DrawTextA(dc, t.second.c_str(), static_cast<int>(t.second.size()), &line, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    }
    SelectObject(dc, font_before);
    for (std::size_t i = 0; i < g_shown.size(); ++i) {
        const Shown& s = g_shown[i];
        const int x = kGap + static_cast<int>(i) * (kCell + kGap);
        TextOutA(dc, x, kGap + oy, s.caption.c_str(), static_cast<int>(s.caption.size()));
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(info.bmiHeader);
        info.bmiHeader.biWidth = static_cast<LONG>(s.width);
        info.bmiHeader.biHeight = -static_cast<LONG>(s.height);
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        const int w = s.width >= s.height ? kCell : static_cast<int>(static_cast<long long>(kCell) * s.width / s.height);
        const int hh = s.height >= s.width ? kCell : static_cast<int>(static_cast<long long>(kCell) * s.height / s.width);
        const char* top = "as the bytes lie";
        const char* bottom = "rearranged by AMD's rule";
        int y = kGap + kText + oy;
        TextOutA(dc, x, y, top, static_cast<int>(std::strlen(top)));
        y += kText;
        if (!s.as_it_lies.empty()) {
            StretchDIBits(dc, x, y, w, hh, 0, 0, static_cast<int>(s.width), static_cast<int>(s.height),
                          s.as_it_lies.data(), &info, DIB_RGB_COLORS, SRCCOPY);
        }
        y += kCell + kGap;
        TextOutA(dc, x, y, bottom, static_cast<int>(std::strlen(bottom)));
        y += kText;
        StretchDIBits(dc, x, y, w, hh, 0, 0, static_cast<int>(s.width), static_cast<int>(s.height),
                      s.rearranged.data(), &info, DIB_RGB_COLORS, SRCCOPY);
    }
    // One tile large, over the rest (a click on a tile; a click anywhere takes it away again).
    if (g_large >= 0 && static_cast<std::size_t>(g_large) < g_tiles.size()) {
        const Tile& t = g_tiles[static_cast<std::size_t>(g_large)];
        const int side = (std::max)(64, static_cast<int>((std::min)(client.right, client.bottom)) - 120);
        const int x = (client.right - side) / 2, y = 40;
        RECT back{x - 12, y - 12, x + side + 12, y + side + 60};
        FillRect(dc, &back, reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
        FrameRect(dc, &back, reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
        draw_tile(dc, t, x, y, side);
        TextOutA(dc, x, y + side + 6, t.first.c_str(), static_cast<int>(t.first.size()));
        TextOutA(dc, x, y + side + 6 + kText, t.second.c_str(), static_cast<int>(t.second.size()));
    }
    EndPaint(window, &ps);
}

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_PAINT) {
        paint(window);
        return 0;
    }
    if (message == WM_MOUSEACTIVATE) {
        return MA_NOACTIVATE;  // looking at it never takes the program's window out of the front
    }
    if (message == WM_MOUSEWHEEL) {
        std::lock_guard<std::mutex> hold(g_lock);
        g_scroll = (std::max)(0, g_scroll - GET_WHEEL_DELTA_WPARAM(wparam) / WHEEL_DELTA);
        InvalidateRect(window, nullptr, TRUE);
        return 0;
    }
    if (message == WM_LBUTTONDOWN) {
        const POINT at{static_cast<short>(LOWORD(lparam)), static_cast<short>(HIWORD(lparam))};
        std::lock_guard<std::mutex> hold(g_lock);
        int hit = -1;
        for (std::size_t i = 0; g_large < 0 && i < g_tile_places.size(); ++i) {
            if (PtInRect(&g_tile_places[i], at)) {
                hit = static_cast<int>(i);
            }
        }
        g_large = hit;
        InvalidateRect(window, nullptr, TRUE);
        return 0;
    }
    if (message == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    if (message == WM_TIMER) {
        DestroyWindow(window);
        return 0;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

struct OtherScreen {
    RECT rect{};
    bool found = false;
};

BOOL CALLBACK each_monitor(HMONITOR monitor, HDC, LPRECT, LPARAM param) {
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    if (GetMonitorInfoA(monitor, &info) && !(info.dwFlags & MONITORINFOF_PRIMARY)) {
        auto* other = reinterpret_cast<OtherScreen*>(param);
        other->rect = info.rcWork;
        other->found = true;
    }
    return TRUE;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1) {
        g_out = std::fopen(argv[1], "w");
    }
    char self[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string library = self;
    library = library.substr(0, library.find_last_of("\\/") + 1) + "whiwhi_addr.dll";
    const HMODULE bridge = LoadLibraryA(library.c_str());
    if (bridge) {
        g_layout = reinterpret_cast<WhiwhiAddrLayoutFn>(GetProcAddress(bridge, "whiwhi_addr_layout"));
        g_rows = reinterpret_cast<WhiwhiAddrRowsFn>(GetProcAddress(bridge, "whiwhi_addr_rows"));
    }
    if (!g_layout || !g_rows) {
        say("whiwhi_addr.dll is not beside this helper (scripts\\setup_addrlib.ps1 builds it) - nothing read\n");
        return 1;
    }
    say("texture proof: the arrangements are asked of AMD's address library through %s\n", library.c_str());

    // The window: on the screen that is not the main one when there is one (the program's window covers the main
    // screen), always on top, never taking the focus. It closes itself after 15 minutes.
    WNDCLASSA cls{};
    cls.lpfnWndProc = window_proc;
    cls.hInstance = GetModuleHandleA(nullptr);
    cls.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    cls.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    cls.lpszClassName = "whiwhiTextureProof";
    RegisterClassA(&cls);
    OtherScreen other;
    EnumDisplayMonitors(nullptr, nullptr, each_monitor, reinterpret_cast<LPARAM>(&other));
    const int x = other.found ? other.rect.left + 40 : 40, y = other.found ? other.rect.top + 40 : 40;
    // On the other screen it takes nearly all of it (the lens shows many tiles); on the only screen it stays small.
    const int wide = other.found ? static_cast<int>(other.rect.right - other.rect.left) - 80 : 4 * (kCell + kGap) + kGap + 16;
    const int high = other.found ? static_cast<int>(other.rect.bottom - other.rect.top) - 80
                                 : 2 * (kCell + kText + kGap) + 2 * kText + kGap + 40;
    g_window = CreateWindowExA(WS_EX_TOPMOST | WS_EX_NOACTIVATE, cls.lpszClassName,
                               "whiwhi texture proof and lens - click a tile to see it large, wheel to move (close me "
                               "when seen)",
                               WS_OVERLAPPEDWINDOW, x, y, wide, high, nullptr, nullptr, cls.hInstance, nullptr);
    ShowWindow(g_window, SW_SHOWNOACTIVATE);
    SetTimer(g_window, 1, 15 * 60 * 1000, nullptr);
    std::thread(reader).detach();
    MSG message;
    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    if (g_out) {
        std::fclose(g_out);
    }
    return 0;
}
