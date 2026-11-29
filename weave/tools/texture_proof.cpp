// texture_proof: the helper of the texture arrangement proof (docs/BUILD-AND-RUN.md, "The texture proof").
//
// d3d12_xs (measuring run with WHIWHI_TEXTURE_PROOF=<file>) starts this process and sends it, through a pipe on
// standard input, a few of the program's archive textures as their bytes lie in its memory, with their
// descriptions. This process asks AMD's address library (whiwhi_addr.dll, built by scripts\setup_addrlib.ps1, see
// weave\addr_bridge.h) where the elements of such a texture lie, puts the largest level into plain rows, and
//   - writes to <file>, for every arrangement the library knows, how alike neighbouring elements are once the bytes
//     are read by it (a picture is smooth, a wrong reading is not): numbers only;
//   - shows each texture in a window twice: as its bytes lie, and rearranged by the rule of its layout number.
// The textures are held in memory only: nothing of them is written to disk.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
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

std::mutex g_lock;
std::vector<Shown> g_shown;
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
    unsigned number = 0;
    for (;;) {
        Header h{};
        if (!read_all(in, &h, sizeof(h)) || h.magic != 0x31505457u || h.bytes > (512u << 20)) {
            break;
        }
        std::vector<std::uint8_t> memory(h.bytes);
        if (!read_all(in, memory.data(), memory.size())) {
            break;
        }
        one(h, memory, ++number);
    }
    say("the pipe closed after %u texture(s)\n", number);
}

const int kCell = 380, kGap = 12, kText = 22;

void paint(HWND window) {
    PAINTSTRUCT ps;
    const HDC dc = BeginPaint(window, &ps);
    SetStretchBltMode(dc, HALFTONE);
    SetBkMode(dc, TRANSPARENT);
    std::lock_guard<std::mutex> hold(g_lock);
    if (g_shown.empty()) {
        const char* text = "waiting for textures from the program ...";
        TextOutA(dc, kGap, kGap, text, static_cast<int>(std::strlen(text)));
    }
    for (std::size_t i = 0; i < g_shown.size(); ++i) {
        const Shown& s = g_shown[i];
        const int x = kGap + static_cast<int>(i) * (kCell + kGap);
        TextOutA(dc, x, kGap, s.caption.c_str(), static_cast<int>(s.caption.size()));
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
        int y = kGap + kText;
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
    EndPaint(window, &ps);
}

LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_PAINT) {
        paint(window);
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
    g_window = CreateWindowExA(WS_EX_TOPMOST | WS_EX_NOACTIVATE, cls.lpszClassName,
                               "whiwhi texture proof - top: as the bytes lie, bottom: rearranged (close me when seen)",
                               WS_OVERLAPPEDWINDOW, x, y, 4 * (kCell + kGap) + kGap + 16,
                               2 * (kCell + kText + kGap) + 2 * kText + kGap + 40, nullptr, nullptr, cls.hInstance,
                               nullptr);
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
