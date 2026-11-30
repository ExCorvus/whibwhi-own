// Unit tests for the exe-owned per-thread storage block (tls_seat.cpp): the exe owns TLS index 0 (the slot the
// Windows console gives the program), claim fills the calling thread's block and rewrites the .tls template so new
// threads get the image's initial data, the image's callbacks get Windows' calls for each thread's start and end
// once the image was started (its first thread only its end), and release takes it back. No synthetic image, no
// game data.
#include "thread_block.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstdio>
#include <cstring>
#include <intrin.h>

static int failures = 0;
#define CHECK(cond)                                                                                                    \
    do {                                                                                                               \
        if (!(cond)) {                                                                                                 \
            char _b[256];                                                                                              \
            int _n = wsprintfA(_b, "FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);                                     \
            DWORD _w = 0;                                                                                              \
            WriteFile(GetStdHandle(STD_ERROR_HANDLE), _b, _n, &_w, nullptr);                                           \
            ++failures;                                                                                                \
        }                                                                                                              \
    } while (0)

static unsigned char initial[0x40];
extern __declspec(thread) unsigned char whiwhi_exe_block[];

// The image's callbacks, as the tool sees them: each call is written down with its reason and its thread.
struct Call {
    unsigned long reason;
    unsigned long thread;
    void* base;
};
static Call g_calls[64];
static volatile long g_call_count = 0;

static void __stdcall record_call(void* base, unsigned long reason, void*) {
    const long at = InterlockedIncrement(&g_call_count) - 1;
    if (at < 64) {
        g_calls[at] = Call{reason, GetCurrentThreadId(), base};
    }
}

// The calls written down for one thread from entry `from` on, as a number: each reason one decimal digit, in order
// (e.g. 23). Counting from an entry keeps a later thread that Windows gives an earlier id apart from the earlier one.
static unsigned long calls_of(unsigned long thread, long from) {
    unsigned long out = 0;
    const long n = g_call_count < 64 ? g_call_count : 64;
    for (long i = from; i < n; ++i) {
        if (g_calls[i].thread == thread) {
            out = out * 10 + g_calls[i].reason;
        }
    }
    return out;
}

static DWORD WINAPI idle(void*) {
    return 0;
}

// Runs a thread to its end; `first` names it as the image's first thread before it runs. Returns its id.
static unsigned long run_thread(bool first) {
    HANDLE t = CreateThread(nullptr, 0, &idle, nullptr, CREATE_SUSPENDED, nullptr);
    if (!t) {
        return 0;
    }
    const unsigned long id = GetThreadId(t);
    if (first) {
        whiwhi_thread_block_first_thread(id);
    }
    ResumeThread(t);
    WaitForSingleObject(t, 10000);
    CloseHandle(t);
    return id;
}

static DWORD WINAPI read_block(void* p) {
    auto* out = static_cast<unsigned long long*>(p);
    auto* b = static_cast<unsigned char*>(whiwhi_thread_block());
    // A thread started after claim gets the template (the image's initial data) copied by Windows.
    out[0] = b ? *reinterpret_cast<unsigned long long*>(b) : 0;
    out[1] = b ? *reinterpret_cast<unsigned long long*>(b + 0x13a8) : 0;
    return 0;
}

int main() {
    {
        const char s[] = "[t] main start\n";
        DWORD w = 0;
        WriteFile(GetStdHandle(STD_ERROR_HANDLE), s, (DWORD)sizeof(s) - 1, &w, nullptr);
    }
    for (int i = 0; i < 0x40; ++i) {
        initial[i] = static_cast<unsigned char>(i * 7 + 3);
    }
    // Put a recognizable qword at +0x13a8 too (the offset the game reads its pool pointer from).
    // initial is only 0x40 bytes; the template test below uses a larger buffer.
    static unsigned char big[0x2000];
    for (int i = 0; i < 0x2000; ++i) {
        big[i] = static_cast<unsigned char>(i * 5 + 1);
    }
    *reinterpret_cast<unsigned long long*>(big + 0x13a8) = 0x1122334455667788ull;

    CHECK(whiwhi_thread_block_index() == 0);
    CHECK(whiwhi_thread_block() != nullptr);
    void** blocks = reinterpret_cast<void**>(__readgsqword(0x58));
    {
        char _b[160];
        int _n = wsprintfA(_b, "[t] blocks0=%p array=%p\n", blocks[0], &whiwhi_exe_block);
        DWORD _w = 0;
        WriteFile(GetStdHandle(STD_ERROR_HANDLE), _b, _n, &_w, nullptr);
    }
    CHECK(blocks[0] == whiwhi_thread_block());

    WhiwhiThreadImage img{};
    img.initial_data = big;
    img.initial_bytes = 0x2000;
    img.image_base = nullptr;
    img.callbacks = nullptr;
    CHECK(whiwhi_thread_block_claim(&img) == 1);
    {
        const char s[] = "[t] claimed\n";
        DWORD w = 0;
        WriteFile(GetStdHandle(STD_ERROR_HANDLE), s, (DWORD)sizeof(s) - 1, &w, nullptr);
    }

    auto* b = static_cast<unsigned char*>(whiwhi_thread_block());
    CHECK(std::memcmp(b, big, 0x2000) == 0);
    CHECK(*reinterpret_cast<unsigned long long*>(b + 0x13a8) == 0x1122334455667788ull);
    // The rest of the block is zero.
    bool zero = true;
    for (int i = 0x2000; i < WHIWHI_THREAD_BLOCK_BYTES; ++i) {
        zero = zero && b[i] == 0;
    }
    CHECK(zero);

    // A second image cannot hold the block while the first does.
    WhiwhiThreadImage img2{};
    img2.initial_data = initial;
    img2.initial_bytes = 0x40;
    CHECK(whiwhi_thread_block_claim(&img2) == 0);

    // A thread started now gets the template (big) copied by Windows.
    unsigned long long got[2] = {0, 0};
    HANDLE t = CreateThread(nullptr, 0, &read_block, got, 0, nullptr);
    CHECK(t != nullptr);
    if (t) {
        WaitForSingleObject(t, 10000);
        CloseHandle(t);
    }
    CHECK(got[0] == *reinterpret_cast<unsigned long long*>(big));
    CHECK(got[1] == 0x1122334455667788ull);

    whiwhi_thread_block_release();
    // After release a new claim works again.
    CHECK(whiwhi_thread_block_claim(&img2) == 1);
    CHECK(std::memcmp(whiwhi_thread_block(), initial, 0x40) == 0);
    whiwhi_thread_block_release();

    // The image's callbacks get Windows' calls for each thread's start (2) and end (3) once the image was started,
    // handed on by the exe's own thread-storage callback; the image's first thread gets only its end.
    static WhiwhiThreadCallback list[] = {&record_call, nullptr};
    WhiwhiThreadImage img3{};
    img3.initial_data = initial;
    img3.initial_bytes = 0x40;
    img3.image_base = &img3;
    img3.callbacks = list;
    CHECK(whiwhi_thread_block_claim(&img3) == 1);
    CHECK(run_thread(false) != 0 && g_call_count == 0);  // held but not started: nothing handed on
    long from = g_call_count;
    whiwhi_thread_block_start();
    CHECK(calls_of(GetCurrentThreadId(), from) == 1);    // the process start, on the calling thread
    from = g_call_count;
    const unsigned long plain = run_thread(false);
    CHECK(plain != 0 && calls_of(plain, from) == 23);
    from = g_call_count;
    const unsigned long first = run_thread(true);
    CHECK(first != 0 && calls_of(first, from) == 3);
    from = g_call_count;
    const unsigned long after_first = run_thread(false);  // the first thread's id is forgotten after its end
    CHECK(after_first != 0 && calls_of(after_first, from) == 23);
    for (long i = 0; i < g_call_count && i < 64; ++i) {
        CHECK(g_calls[i].base == &img3);
    }
    whiwhi_thread_block_release();
    from = g_call_count;
    CHECK(run_thread(false) != 0 && g_call_count == from);  // given back: nothing handed on

    if (failures == 0) {
        const char ok[] = "all checks passed\n";
        DWORD w = 0;
        WriteFile(GetStdHandle(STD_ERROR_HANDLE), ok, (DWORD)sizeof(ok) - 1, &w, nullptr);
    }
    return failures ? 1 : 0;
}
