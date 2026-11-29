// The video decoder's border implementation. See decoder_border.hpp.
#include "decoder_border.hpp"

#include <cstdarg>
#include <cstdint>
#include <cstdio>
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

// ---- the functions the image hands to the decoder ------------------------------------------------------
//
// Their signatures are not read, so a pass-through must not touch any argument: it adds one to its counter and
// jumps to the image's function. rax is the only register it uses (not an argument register, not preserved).

constexpr int kHanded = 6;  // four file functions, two memory functions
volatile LONG64 g_handed_calls[kHanded] = {};
void* g_handed_target[kHanded] = {};
unsigned char* g_thunk_page = nullptr;
constexpr int kThunkBytes = 32;

void* pass_through(int index, void* target) {
    if (!target || index < 0 || index >= kHanded) {
        return target;
    }
    // One page that stays writable and executable: a second set of functions may be handed over while the
    // decoder is already calling the first, so the page's protection is never changed after it is made.
    if (!g_thunk_page) {
        g_thunk_page = static_cast<unsigned char*>(
            VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
        if (!g_thunk_page) {
            return target;
        }
    }
    g_handed_target[index] = target;
    unsigned char* p = g_thunk_page + index * kThunkBytes;
    const std::uint64_t counter = reinterpret_cast<std::uint64_t>(&g_handed_calls[index]);
    const std::uint64_t to = reinterpret_cast<std::uint64_t>(target);
    int n = 0;
    p[n++] = 0x48; p[n++] = 0xB8;                               // mov rax, counter
    std::memcpy(p + n, &counter, 8); n += 8;
    p[n++] = 0xF0; p[n++] = 0x48; p[n++] = 0xFF; p[n++] = 0x00;   // lock inc qword ptr [rax]
    p[n++] = 0x48; p[n++] = 0xB8;                               // mov rax, target
    std::memcpy(p + n, &to, 8); n += 8;
    p[n++] = 0xFF; p[n++] = 0xE0;                               // jmp rax
    FlushInstructionCache(GetCurrentProcess(), p, kThunkBytes);
    return p;
}

// ---- the decoder's own door to Windows -----------------------------------------------------------------

using CreateFile2Fn = HANDLE(WINAPI*)(LPCWSTR, DWORD, DWORD, DWORD, LPCREATEFILE2_EXTENDED_PARAMETERS);
using ReadFileFn = BOOL(WINAPI*)(HANDLE, LPVOID, DWORD, LPDWORD, LPOVERLAPPED);

CreateFile2Fn g_decoder_create = nullptr;
ReadFileFn g_decoder_read = nullptr;
volatile LONG64 g_decoder_opens = 0;
volatile LONG64 g_decoder_opens_refused = 0;
volatile LONG64 g_decoder_reads = 0;
volatile LONG64 g_decoder_read_bytes = 0;

HANDLE WINAPI decoder_CreateFile2(LPCWSTR name, DWORD access, DWORD share, DWORD disposition,
                                  LPCREATEFILE2_EXTENDED_PARAMETERS more) {
    const HANDLE h = g_decoder_create(name, access, share, disposition, more);
    const DWORD error = GetLastError();
    const LONG64 count = InterlockedIncrement64(&g_decoder_opens);
    if (h == INVALID_HANDLE_VALUE) {
        InterlockedIncrement64(&g_decoder_opens_refused);
    }
    if (count <= 24) {
        char narrow[400] = "(null)";
        if (name) {
            WideCharToMultiByte(CP_UTF8, 0, name, -1, narrow, sizeof(narrow) - 1, nullptr, nullptr);
        }
        if (h == INVALID_HANDLE_VALUE) {
            say("[decoder] %.3f s of the process: the decoder itself asks Windows to open \"%s\" (access 0x%lx, "
                "disposition %lu): Windows refused, error %lu",
                process_seconds(), narrow, access, disposition, error);
        } else {
            say("[decoder] %.3f s of the process: the decoder itself asks Windows to open \"%s\" (access 0x%lx, "
                "disposition %lu): opened",
                process_seconds(), narrow, access, disposition);
        }
    }
    SetLastError(error);
    return h;
}

BOOL WINAPI decoder_ReadFile(HANDLE h, LPVOID to, DWORD bytes, LPDWORD got, LPOVERLAPPED overlapped) {
    InterlockedIncrement64(&g_decoder_reads);
    InterlockedAdd64(&g_decoder_read_bytes, bytes);
    return g_decoder_read(h, to, bytes, got, overlapped);
}

// The decoder library's import table is the list Windows fills when it loads the library. Two of its entries are
// pointed at the pass-throughs above; the entries' own values are kept and called.
void listen_at_decoder_imports(void* a_function_of_the_decoder) {
    static LONG done = 0;
    if (InterlockedExchange(&done, 1)) {
        return;
    }
    HMODULE module = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            static_cast<LPCSTR>(a_function_of_the_decoder), &module) ||
        !module) {
        say("[decoder] the decoder library was not found from its function; its own door to Windows is not listened to");
        return;
    }
    auto* base = reinterpret_cast<unsigned char*>(module);
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    int pointed = 0;
    if (dir.VirtualAddress) {
        for (auto* d = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); d->Name; ++d) {
            if (!d->OriginalFirstThunk) {
                continue;
            }
            auto* names = reinterpret_cast<IMAGE_THUNK_DATA64*>(base + d->OriginalFirstThunk);
            auto* slots = reinterpret_cast<IMAGE_THUNK_DATA64*>(base + d->FirstThunk);
            for (; names->u1.AddressOfData; ++names, ++slots) {
                if (IMAGE_SNAP_BY_ORDINAL64(names->u1.Ordinal)) {
                    continue;
                }
                const auto* by = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData);
                ULONGLONG mine = 0;
                if (std::strcmp(by->Name, "CreateFile2") == 0 && !g_decoder_create) {
                    g_decoder_create = reinterpret_cast<CreateFile2Fn>(slots->u1.Function);
                    mine = reinterpret_cast<ULONGLONG>(&decoder_CreateFile2);
                } else if (std::strcmp(by->Name, "ReadFile") == 0 && !g_decoder_read) {
                    g_decoder_read = reinterpret_cast<ReadFileFn>(slots->u1.Function);
                    mine = reinterpret_cast<ULONGLONG>(&decoder_ReadFile);
                }
                if (mine) {
                    DWORD old = 0;
                    if (VirtualProtect(&slots->u1.Function, sizeof(ULONGLONG), PAGE_READWRITE, &old)) {
                        slots->u1.Function = mine;
                        VirtualProtect(&slots->u1.Function, sizeof(ULONGLONG), old, &old);
                        ++pointed;
                    }
                }
            }
        }
    }
    say("[decoder] the decoder library's own door to Windows: %d of its import entries (CreateFile2, ReadFile) are "
        "listened to",
        pointed);
}

// ---- the image's own plain reads -----------------------------------------------------------------------

struct Opened {
    HANDLE handle;
    char name[72];
    volatile LONG64 reads;
    volatile LONG64 bytes;
    LONG64 said;
};
constexpr int kOpened = 96;
Opened g_opened[kOpened] = {};
volatile LONG g_opened_count = 0;
volatile LONG64 g_other_reads = 0;
volatile LONG64 g_other_bytes = 0;
LONG64 g_other_said = 0;

BOOL WINAPI image_ReadFile(HANDLE h, LPVOID to, DWORD bytes, LPDWORD got, LPOVERLAPPED overlapped) {
    const LONG count = g_opened_count < kOpened ? g_opened_count : kOpened;
    bool found = false;
    for (LONG i = count - 1; i >= 0; --i) {
        if (g_opened[i].handle == h) {
            InterlockedIncrement64(&g_opened[i].reads);
            InterlockedAdd64(&g_opened[i].bytes, bytes);
            found = true;
            break;
        }
    }
    if (!found) {
        InterlockedIncrement64(&g_other_reads);
        InterlockedAdd64(&g_other_bytes, bytes);
    }
    return ReadFile(h, to, bytes, got, overlapped);
}

// ---- the image's calls into the decoder that are listened to --------------------------------------------

using Set4Fn = std::uintptr_t (*)(void*, void*, void*, void*);
using Set2Fn = std::uintptr_t (*)(void*, void*);
using OpenFn = void* (*)(void*, void*, std::uintptr_t);

Set4Fn g_real_set_file = nullptr;
Set2Fn g_real_set_memory = nullptr;
OpenFn g_real_open = nullptr;
volatile LONG64 g_opens_asked = 0;
volatile LONG64 g_opens_given = 0;

// The start of what a pointer names, as text, when it is readable and printable; else nothing.
void text_at(const void* p, char* out, int room) {
    out[0] = 0;
    MEMORY_BASIC_INFORMATION m;
    if (!p || !VirtualQuery(p, &m, sizeof(m)) || m.State != MEM_COMMIT || (m.Protect & (PAGE_NOACCESS | PAGE_GUARD))) {
        return;
    }
    const auto* c = static_cast<const unsigned char*>(p);
    const auto* end = static_cast<const unsigned char*>(m.BaseAddress) + m.RegionSize;
    int n = 0;
    while (c + n < end && n < room - 1 && c[n] >= 0x20 && c[n] < 0x7f) {
        out[n] = static_cast<char>(c[n]);
        ++n;
    }
    out[(n >= 3 && c + n < end && c[n] == 0) ? n : 0] = 0;
}

DWORD WINAPI poller(void*);
void start_poller() {
    static LONG started = 0;
    if (!InterlockedExchange(&started, 1)) {
        if (HANDLE t = CreateThread(nullptr, 0, &poller, nullptr, 0, nullptr)) {
            CloseHandle(t);
        }
    }
}

std::uintptr_t listen_set_file(void* a, void* b, void* c, void* d) {
    void* given[4] = {a, b, c, d};
    void* handed[4];
    for (int i = 0; i < 4; ++i) {
        handed[i] = pass_through(i, given[i]);
    }
    say("[decoder] %.3f s of the process: the image hands the decoder four file functions (%p, %p, %p, %p); from here "
        "every call of the decoder into them is counted",
        process_seconds(), a, b, c, d);
    listen_at_decoder_imports(reinterpret_cast<void*>(g_real_set_file));
    start_poller();
    return g_real_set_file(handed[0], handed[1], handed[2], handed[3]);
}

std::uintptr_t listen_set_memory(void* a, void* b) {
    say("[decoder] %.3f s of the process: the image hands the decoder two memory functions (%p, %p); counted the "
        "same way",
        process_seconds(), a, b);
    start_poller();
    return g_real_set_memory(pass_through(4, a), pass_through(5, b));
}

void* listen_open(void* what, void* options, std::uintptr_t flags) {
    const LONG64 count = InterlockedIncrement64(&g_opens_asked);
    char name[200];
    text_at(what, name, sizeof(name));
    void* given = g_real_open(what, options, flags);
    if (given) {
        InterlockedIncrement64(&g_opens_given);
    }
    if (count <= 64) {
        say("[decoder] %.3f s of the process: the image asks the decoder to open a video (%lld. time): \"%s\" (first "
            "argument %p, flags 0x%llx): the decoder %s",
            process_seconds(), static_cast<long long>(count), name[0] ? name : "(not a text)", what,
            static_cast<unsigned long long>(flags), given ? "gave a video" : "gave nothing");
    }
    return given;
}

DWORD WINAPI poller(void*) {
    LONG64 said[kHanded] = {};
    LONG64 said_opens = 0, said_reads = 0, said_asked = 0;
    int lines = 0;
    for (;;) {
        Sleep(1000);
        bool changed = false;
        LONG64 now[kHanded];
        for (int i = 0; i < kHanded; ++i) {
            now[i] = g_handed_calls[i];
            changed = changed || now[i] != said[i];
        }
        const LONG64 opens = g_decoder_opens, reads = g_decoder_reads, asked = g_opens_asked;
        changed = changed || opens != said_opens || reads != said_reads || asked != said_asked;
        if (changed && lines < 240) {
            ++lines;
            say("[decoder] %.1f s of the process, so far: the decoder called the image's file functions %lld / %lld / "
                "%lld / %lld times (in the order handed over) and its memory functions %lld / %lld times; the decoder "
                "itself opened %lld file(s) through Windows (%lld refused) and read %lld time(s), %lld bytes; the image "
                "asked it to open a video %lld time(s), %lld given",
                process_seconds(), static_cast<long long>(now[0]), static_cast<long long>(now[1]),
                static_cast<long long>(now[2]), static_cast<long long>(now[3]), static_cast<long long>(now[4]),
                static_cast<long long>(now[5]), static_cast<long long>(opens),
                static_cast<long long>(g_decoder_opens_refused), static_cast<long long>(reads),
                static_cast<long long>(g_decoder_read_bytes), static_cast<long long>(asked),
                static_cast<long long>(g_opens_given));
            for (int i = 0; i < kHanded; ++i) {
                said[i] = now[i];
            }
            said_opens = opens;
            said_reads = reads;
            said_asked = asked;
        }
        // The image's own plain reads, per file: said when a file's count has doubled since it was last said.
        const LONG count = g_opened_count < kOpened ? g_opened_count : kOpened;
        for (LONG i = 0; i < count; ++i) {
            const LONG64 r = g_opened[i].reads;
            if (r > 0 && (g_opened[i].said == 0 || r >= g_opened[i].said * 2)) {
                g_opened[i].said = r;
                say("[plain reads] %.1f s of the process: \"%s\": %lld plain Windows read(s) by the image so far, %lld "
                    "bytes asked",
                    process_seconds(), g_opened[i].name, static_cast<long long>(r),
                    static_cast<long long>(g_opened[i].bytes));
            }
        }
        const LONG64 other = g_other_reads;
        if (other > 0 && (g_other_said == 0 || other >= g_other_said * 2)) {
            g_other_said = other;
            say("[plain reads] %.1f s of the process: files not opened through the package drive: %lld plain Windows "
                "read(s) by the image so far, %lld bytes asked",
                process_seconds(), static_cast<long long>(other), static_cast<long long>(g_other_bytes));
        }
    }
}

} // namespace

bool decoder_border_on() {
    static const bool on = [] {
        char value[8] = {};
        const DWORD n = GetEnvironmentVariableA("WHIWHI_MEASURE", value, sizeof(value));
        return n == 1 && value[0] == '1';
    }();
    return on;
}

void* decoder_border_answer(const std::string& function, void* real) {
    if (!real || !decoder_border_on()) {
        return nullptr;
    }
    if (function == "BinkSetOSFileCallbacks") {
        g_real_set_file = reinterpret_cast<Set4Fn>(real);
        return reinterpret_cast<void*>(&listen_set_file);
    }
    if (function == "BinkSetMemory") {
        g_real_set_memory = reinterpret_cast<Set2Fn>(real);
        return reinterpret_cast<void*>(&listen_set_memory);
    }
    if (function == "BinkOpenWithOptions") {
        g_real_open = reinterpret_cast<OpenFn>(real);
        return reinterpret_cast<void*>(&listen_open);
    }
    return nullptr;
}

void* decoder_border_read_file() {
    start_poller();
    return reinterpret_cast<void*>(&image_ReadFile);
}

void decoder_border_note_opened(void* handle, const wchar_t* path) {
    if (!handle || handle == INVALID_HANDLE_VALUE || !path) {
        return;
    }
    const LONG index = InterlockedIncrement(&g_opened_count) - 1;
    if (index >= kOpened) {
        return;
    }
    const wchar_t* tail = path;
    for (const wchar_t* p = path; *p; ++p) {
        if (*p == L'\\' || *p == L'/') {
            tail = p + 1;
        }
    }
    WideCharToMultiByte(CP_UTF8, 0, tail, -1, g_opened[index].name, sizeof(g_opened[index].name) - 1, nullptr, nullptr);
    g_opened[index].handle = handle;
}

} // namespace whiwhi::weave
