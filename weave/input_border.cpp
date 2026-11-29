// The input border implementation. See input_border.hpp.
#include "input_border.hpp"

#include <atomic>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

namespace whiwhi::weave {
namespace {

// One line, one write: lines of other libraries cannot cut it.
void say(const char* format, ...) {
    char line[900];
    va_list args;
    va_start(args, format);
    int n = std::vsnprintf(line, sizeof(line) - 2, format, args);
    va_end(args);
    if (n < 0) {
        return;
    }
    if (n > static_cast<int>(sizeof(line)) - 2) {
        n = static_cast<int>(sizeof(line)) - 2;
    }
    line[n++] = '\n';
    DWORD written = 0;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), line, static_cast<DWORD>(n), &written, nullptr);
}

double process_seconds() {
    FILETIME created, exited, kernel, user, now;
    if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) {
        return 0.0;
    }
    GetSystemTimeAsFileTime(&now);
    const unsigned long long a = (static_cast<unsigned long long>(created.dwHighDateTime) << 32) | created.dwLowDateTime;
    const unsigned long long b = (static_cast<unsigned long long>(now.dwHighDateTime) << 32) | now.dwLowDateTime;
    return static_cast<double>(b - a) / 1e7;
}

bool readable(const void* address, std::size_t bytes) {
    MEMORY_BASIC_INFORMATION info;
    if (!address || !VirtualQuery(address, &info, sizeof(info))) {
        return false;
    }
    if (info.State != MEM_COMMIT || (info.Protect & (PAGE_NOACCESS | PAGE_GUARD))) {
        return false;
    }
    const auto end = reinterpret_cast<std::uintptr_t>(info.BaseAddress) + info.RegionSize;
    return reinterpret_cast<std::uintptr_t>(address) + bytes <= end;
}

// ---- the object in front of Windows' object -----------------------------------------------------------

constexpr int kMethods = 64;

struct Front {
    void** methods;  // first word, as in every object of this kind
    void* windows;   // Windows' own object
};

volatile LONG64 g_calls[kMethods] = {};
void* g_methods[kMethods] = {};

void* windows_method(void* windows, int place) {
    return (*reinterpret_cast<void***>(windows))[place / 8];
}

// A method whose shape was not read in the image: count it, put Windows' object in the place of this one and jump
// to Windows' method at the same place. No other argument is touched.
//   mov rax, &count ; lock inc qword [rax] ; mov rcx, [rcx+8] ; mov rax, [rcx] ; jmp [rax + place]
void write_pass_on(unsigned char* at, int index) {
    const auto count = reinterpret_cast<std::uint64_t>(&g_calls[index]);
    const std::uint32_t place = static_cast<std::uint32_t>(index * 8);
    unsigned char* p = at;
    *p++ = 0x48; *p++ = 0xB8; std::memcpy(p, &count, 8); p += 8;
    *p++ = 0xF0; *p++ = 0x48; *p++ = 0xFF; *p++ = 0x00;
    *p++ = 0x48; *p++ = 0x8B; *p++ = 0x49; *p++ = 0x08;
    *p++ = 0x48; *p++ = 0x8B; *p++ = 0x01;
    *p++ = 0xFF; *p++ = 0xA0; std::memcpy(p, &place, 4); p += 4;
}

// ---- the three methods whose shape was read in the image ---------------------------------------------

struct Seen {
    std::uint32_t kind;
    long answer;
    bool given;
    LONG64 count;
};
constexpr int kSeen = 24;
Seen g_readings[kSeen] = {};
volatile LONG g_readings_used = 0;
SRWLOCK g_lock = SRWLOCK_INIT;

// What a reading of the gamepad kind (0x40000) holds when the image looks at it: are buttons held? The image itself
// asks a reading for its gamepad state through the reading's method at +0xb0, with room for the state (read in the
// image's binder fn 0x6aece0, at 0x6aeda4; the first 32 bits are the buttons, A is 0x4 in the public list). The look
// asks the same reading the same question once more and only writes the answer down.
constexpr std::uint32_t kGamepadKind = 0x40000;
std::atomic<LONG64> g_pad_looks{0};
std::atomic<LONG64> g_pad_held{0};
std::atomic<std::uint32_t> g_pad_last{0xffffffffu};
std::atomic<LONG> g_pad_lines{0};

void note_gamepad_look(void* reading) {
    std::uint32_t buttons = 0;
    bool got = false;
    if (readable(reading, 8)) {
        void** table = *reinterpret_cast<void***>(reading);
        if (readable(table, 0xb8)) {
            unsigned char state[64] = {};
            using State = bool (*)(void*, void*);
            got = reinterpret_cast<State>(table[0xb0 / 8])(reading, state);
            std::memcpy(&buttons, state, 4);
        }
    }
    const LONG64 n = ++g_pad_looks;
    if (got && buttons) {
        ++g_pad_held;
    }
    const std::uint32_t now = got ? buttons : 0xfffffffeu;
    if (g_pad_last.exchange(now) == now || g_pad_lines.fetch_add(1) >= 160) {
        return;
    }
    if (!got) {
        say("[input] %.2f s of the process: the image looks at the controller (%lld. look): its state could not be read",
            process_seconds(), n);
    } else if (buttons) {
        say("[input] %.2f s of the process: the image looks at the controller (%lld. look): BUTTONS HELD 0x%x (A is 0x4)",
            process_seconds(), n, buttons);
    } else {
        say("[input] %.2f s of the process: the image looks at the controller (%lld. look): no button held",
            process_seconds(), n);
    }
}

// +0x20: the current reading of a kind, for a device or for any (read in the image at 0x2211b9f).
long current_reading(Front* self, std::uint32_t kind, void* device, void** reading) {
    InterlockedIncrement64(&g_calls[0x20 / 8]);
    using Fn = long (*)(void*, std::uint32_t, void*, void**);
    const long answer = reinterpret_cast<Fn>(windows_method(self->windows, 0x20))(self->windows, kind, device, reading);
    const bool given = reading && *reading;
    if (given && answer >= 0 && (kind & kGamepadKind)) {
        note_gamepad_look(*reading);
    }
    AcquireSRWLockExclusive(&g_lock);
    int found = -1;
    for (int i = 0; i < g_readings_used; ++i) {
        if (g_readings[i].kind == kind && g_readings[i].answer == answer && g_readings[i].given == given) {
            found = i;
            break;
        }
    }
    bool is_new = false;
    if (found < 0 && g_readings_used < kSeen) {
        found = g_readings_used;
        g_readings[found] = {kind, answer, given, 0};
        g_readings_used = found + 1;
        is_new = true;
    }
    const LONG64 count = found >= 0 ? ++g_readings[found].count : 0;
    ReleaseSRWLockExclusive(&g_lock);
    if (is_new) {
        say("[input] %.1f s of the process: the image asks for the current reading of kind 0x%x%s - Windows said 0x%08lx "
            "and %s (the first time with this answer)",
            process_seconds(), kind, device ? ", of one device" : ", of any device", static_cast<unsigned long>(answer),
            given ? "gave a reading" : "gave no reading");
    } else if (count > 0 && (count & (count - 1)) == 0 && count >= 256) {
        say("[input] %.1f s of the process: current reading of kind 0x%x, Windows 0x%08lx, %s: %lld times so far",
            process_seconds(), kind, static_cast<unsigned long>(answer), given ? "a reading" : "no reading", count);
    }
    return answer;
}

// +0x80: a device by its id (read in the image at 0x22127b6).
long find_device(Front* self, const void* id, void** device) {
    const LONG64 n = InterlockedIncrement64(&g_calls[0x80 / 8]);
    using Fn = long (*)(void*, const void*, void**);
    const long answer = reinterpret_cast<Fn>(windows_method(self->windows, 0x80))(self->windows, id, device);
    if (n <= 8) {
        say("[input] %.1f s of the process: the image asks for a device by its id (%lld. time) - Windows said 0x%08lx and %s",
            process_seconds(), n, static_cast<unsigned long>(answer), device && *device ? "gave a device" : "gave no device");
    }
    return answer;
}

// ---- the image's own player table, only read -----------------------------------------------------------
//
// Read in the image (2026-11-29): the context the image hands with its registration for gamepads is its player
// table itself, a global at image+0x9ab3020 whose first word is its method table image+0x6187bb0 (fn 0x59257e0
// stores `this` as the context). In it: four live player slots of 0xa0 bytes from +0x28 and four copies of them
// from +0x2a8; in a slot the user handle at +0x08 (0 = no user) and the number of its controllers at +0x24; the
// number of controllers that belong to nobody at +0x564; three bytes at +0x660..+0x662. The image's own life state
// is the byte at image+0x71b9048 (2 = full). The image ties a controller to a player itself (fn 0x6aeb00): a
// controller nobody owns on which a button is held. This look only reads, and without the table's lock, so that
// the image's timing stays as it is; a slot can be caught halfway through a change.
constexpr std::uintptr_t kTablePlace = 0x9ab3020;
constexpr std::uintptr_t kTableMethods = 0x6187bb0;
constexpr std::uintptr_t kLifePlace = 0x71b9048;
// One of the roads to the image's looks at the controller (and, by another branch, to opening a video as a texture)
// goes through a loop that makes one pass per tick of the image's own tick while bit 0 of the byte at
// image+0x7453ed4 is set; the tick it waits to pass is kept at image+0x7453ecc (fn 0x2257700, read in the image).
// Read here: the bit, and how often that mark was seen with a new value.
constexpr std::uintptr_t kLoopOnPlace = 0x7453ed4;
constexpr std::uintptr_t kLoopMarkPlace = 0x7453ecc;
std::atomic<unsigned char*> g_table{nullptr};

struct Players {
    std::uint32_t controllers[8];
    std::uint32_t nobody;
    std::uint8_t user[8];
    std::uint8_t flags[3];
    std::uint8_t life;
    std::uint8_t loop_on;
    std::uint8_t unused[3];
};

bool look_at_players(Players& p) {
    unsigned char* table = g_table.load();
    if (!table || !readable(table, 0x668)) {
        return false;
    }
    for (int i = 0; i < 8; ++i) {
        const unsigned char* slot = table + (i < 4 ? 0x28 : 0x2a8) + (i % 4) * 0xa0;
        std::uint64_t user = 0;
        std::memcpy(&user, slot + 0x08, 8);
        p.user[i] = user != 0;
        std::memcpy(&p.controllers[i], slot + 0x24, 4);
    }
    std::memcpy(&p.nobody, table + 0x564, 4);
    std::memcpy(p.flags, table + 0x660, 3);
    const unsigned char* life = table - kTablePlace + kLifePlace;
    p.life = readable(life, 1) ? *life : 0xff;
    const unsigned char* loop_on = table - kTablePlace + kLoopOnPlace;
    p.loop_on = readable(loop_on, 1) ? static_cast<std::uint8_t>(*loop_on & 1) : 0xff;
    return true;
}

DWORD WINAPI players_poller(void*) {
    Players last;
    std::memset(&last, 0xee, sizeof(last));
    int lines = 0;
    std::uint32_t mark_before = 0;
    long long mark_moves = 0;
    long long looks = 0;
    for (;;) {
        Sleep(20);
        Players now;
        std::memset(&now, 0, sizeof(now));
        if (!look_at_players(now)) {
            continue;
        }
        ++looks;
        const unsigned char* mark_at = g_table.load() - kTablePlace + kLoopMarkPlace;
        if (readable(mark_at, 4)) {
            std::uint32_t mark = 0;
            std::memcpy(&mark, mark_at, 4);
            if (mark != mark_before) {
                mark_before = mark;
                ++mark_moves;
            }
        }
        if (!std::memcmp(&now, &last, sizeof(now)) && (looks % 500) != 0) {
            continue;
        }
        last = now;
        if (++lines > 400) {
            continue;
        }
        char text[700];
        int used = 0;
        for (int i = 0; i < 8 && used < static_cast<int>(sizeof(text)) - 60; ++i) {
            if (i == 4) {
                used += std::snprintf(text + used, sizeof(text) - used, " | its copies:");
            }
            used += std::snprintf(text + used, sizeof(text) - used, " slot %d %s, %u controller(s);", i % 4,
                                  now.user[i] ? "A USER" : "no user", now.controllers[i]);
        }
        say("[players] %.2f s of the process, the image's own player table (read only):%s | controllers that belong to "
            "nobody: %u | bytes +0x660 %u, +0x661 %u, +0x662 %u | the image's life state 0x%x | the image has looked at "
            "the controller %lld times, %lld with a button held | the per-tick loop: %s, its mark seen with a new value "
            "%lld times in %lld looks of this reader (50 a second)",
            process_seconds(), text, now.nobody, now.flags[0], now.flags[1], now.flags[2], now.life,
            g_pad_looks.load(), g_pad_held.load(),
            now.loop_on == 1 ? "ON" : now.loop_on == 0 ? "off" : "not readable", mark_moves, looks);
    }
}

void note_gamepad_registration(void* context) {
    auto* table = static_cast<unsigned char*>(context);
    if (!table || !readable(table, 0x668)) {
        say("[players] the context of the gamepad registration cannot be read as the player table: not looked at");
        return;
    }
    std::uintptr_t first = 0;
    std::memcpy(&first, table, sizeof(first));
    const std::uintptr_t base = reinterpret_cast<std::uintptr_t>(table) - kTablePlace;
    if (first - base != kTableMethods) {
        say("[players] the context of the gamepad registration is NOT the player table read in the image (its first "
            "word is not the table's method table): not looked at");
        return;
    }
    if (!g_table.exchange(table)) {
        say("[players] %.2f s of the process: the context of the gamepad registration is the image's player table (its "
            "first word is the table's own method table); it is looked at fifty times a second from now on, read only",
            process_seconds());
        CloseHandle(CreateThread(nullptr, 0, &players_poller, nullptr, 0, nullptr));
    }
}

// The image's device callback, with the listener in front of it.
struct Registered {
    void* image_callback;
    void* image_context;
    std::uint32_t kind;
    volatile LONG64 calls;
};

void describe_device(void* device, char* text, std::size_t room) {
    text[0] = 0;
    if (!device || !readable(device, 8)) {
        return;
    }
    // The device object's first method after the three every object has gives its description (public interface).
    using Info = const unsigned char* (*)(void*);
    const unsigned char* info = reinterpret_cast<Info>((*reinterpret_cast<void***>(device))[3])(device);
    if (!info || !readable(info, 112)) {
        std::snprintf(text, room, "; its description could not be read");
        return;
    }
    std::uint32_t size, family, capabilities, supported;
    std::uint16_t vendor, product;
    std::memcpy(&size, info, 4);
    std::memcpy(&vendor, info + 4, 2);
    std::memcpy(&product, info + 6, 2);
    // By the layout of the public header (taken from it, not measured here): family, capabilities, supported kinds.
    std::memcpy(&family, info + 96, 4);
    std::memcpy(&capabilities, info + 100, 4);
    std::memcpy(&supported, info + 104, 4);
    std::snprintf(text, room,
                  "; its description (%u bytes): maker 0x%04x, product 0x%04x; by the public layout: family %u, "
                  "capabilities 0x%x, kinds of input it supports 0x%x",
                  size, vendor, product, family, capabilities, supported);
}

void device_callback(std::uint64_t token, void* context, void* device, std::uint64_t timestamp, std::uint32_t now,
                     std::uint32_t before) {
    auto* registered = static_cast<Registered*>(context);
    const LONG64 n = InterlockedIncrement64(&registered->calls);
    if (n <= 12) {
        char description[400];
        describe_device(device, description, sizeof(description));
        say("[input] %.1f s of the process: Windows reports a device to the image (registration for kind 0x%x, %lld. "
            "report): status now 0x%x, before 0x%x%s",
            process_seconds(), registered->kind, n, now, before, description);
    }
    using Fn = void (*)(std::uint64_t, void*, void*, std::uint64_t, std::uint32_t, std::uint32_t);
    reinterpret_cast<Fn>(registered->image_callback)(token, registered->image_context, device, timestamp, now, before);
}

// +0x48: register for devices (read in the image at 0x43a109f and 0x592586a).
long register_device_callback(Front* self, void* device, std::uint32_t kind, std::uint32_t status_filter,
                              std::uint32_t enumeration, void* context, void* callback, std::uint64_t* token) {
    InterlockedIncrement64(&g_calls[0x48 / 8]);
    using Fn = long (*)(void*, void*, std::uint32_t, std::uint32_t, std::uint32_t, void*, void*, std::uint64_t*);
    const auto windows = reinterpret_cast<Fn>(windows_method(self->windows, 0x48));
    if (!callback) {
        return windows(self->windows, device, kind, status_filter, enumeration, context, callback, token);
    }
    auto* registered = new Registered{callback, context, kind, 0};  // kept for the life of the process
    if (kind == kGamepadKind) {
        note_gamepad_registration(context);
    }
    say("[input] %.1f s of the process: the image registers for devices of kind 0x%x (status filter 0x%x, enumeration "
        "kind %u%s)",
        process_seconds(), kind, status_filter, enumeration, device ? ", one device" : "");
    const long answer = windows(self->windows, device, kind, status_filter, enumeration, registered,
                                reinterpret_cast<void*>(&device_callback), token);
    say("[input] %.1f s of the process: registration for kind 0x%x - Windows said 0x%08lx; devices reported before it "
        "returned: %lld",
        process_seconds(), kind, static_cast<unsigned long>(answer), registered->calls);
    return answer;
}

DWORD WINAPI poller(void*) {
    LONG64 last[kMethods] = {};
    for (;;) {
        Sleep(5000);
        bool changed = false;
        for (int i = 0; i < kMethods; ++i) {
            if (g_calls[i] != last[i]) {
                changed = true;
            }
        }
        if (!changed) {
            continue;
        }
        char text[700];
        int used = 0;
        for (int i = 0; i < kMethods && used < static_cast<int>(sizeof(text)) - 40; ++i) {
            last[i] = g_calls[i];
            if (last[i]) {
                used += std::snprintf(text + used, sizeof(text) - used, " +0x%x: %lld", i * 8, last[i]);
            }
        }
        say("[input] %.1f s of the process, calls of the image on the input object so far, by method place:%s | looks at "
            "the controller: %lld, with a button held: %lld",
            process_seconds(), text, g_pad_looks.load(), g_pad_held.load());
    }
}

Front* front_of(void* windows) {
    static Front* front = nullptr;
    static void* front_for = nullptr;
    if (front && front_for == windows) {
        return front;
    }
    auto* page = static_cast<unsigned char*>(VirtualAlloc(nullptr, kMethods * 32, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!page) {
        return nullptr;
    }
    for (int i = 0; i < kMethods; ++i) {
        write_pass_on(page + i * 32, i);
        g_methods[i] = page + i * 32;
    }
    DWORD old = 0;
    VirtualProtect(page, kMethods * 32, PAGE_EXECUTE_READ, &old);
    FlushInstructionCache(GetCurrentProcess(), page, kMethods * 32);
    g_methods[0x20 / 8] = reinterpret_cast<void*>(&current_reading);
    g_methods[0x48 / 8] = reinterpret_cast<void*>(&register_device_callback);
    g_methods[0x80 / 8] = reinterpret_cast<void*>(&find_device);
    front = new Front{g_methods, windows};
    front_for = windows;
    CloseHandle(CreateThread(nullptr, 0, &poller, nullptr, 0, nullptr));
    return front;
}

using Create = long(__stdcall*)(void**);
Create g_windows_create = nullptr;

long __stdcall listening_create(void** out) {
    const long answer = g_windows_create(out);
    void* windows = out ? *out : nullptr;
    say("[input] %.1f s of the process: the image asks for the input object (GameInputCreate) - Windows said 0x%08lx and %s",
        process_seconds(), static_cast<unsigned long>(answer), windows ? "gave one" : "gave none");
    if (answer >= 0 && windows) {
        if (Front* front = front_of(windows)) {
            *out = front;
        }
    }
    return answer;
}

} // namespace

bool input_border_on() {
    static const bool on = [] {
        char value[8];
        const DWORD n = GetEnvironmentVariableA("WHIWHI_MEASURE", value, sizeof(value));
        return n == 1 && value[0] == '1';
    }();
    return on;
}

void* input_border_answer(void* real) {
    if (!real) {
        return real;
    }
    g_windows_create = reinterpret_cast<Create>(real);
    return reinterpret_cast<void*>(&listening_create);
}

} // namespace whiwhi::weave
