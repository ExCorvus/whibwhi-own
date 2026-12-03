// The weave's per-thread storage block, living in the EXE's own thread-local section.
//
// Windows gives the main module's thread-local storage index 0 - the same slot the Windows console gives the program.
// The game reads its storage both through its index variable and through hardcoded array entry 0 (measured:
// the pool object pointer is read from entry0+0x13a8). With the block in the exe, both hit the SAME block and
// kernelbase takes index 1 instead - no redirect, no clobbering of another module's slot.
//
// The template (the exe's .tls raw data) is rewritten with the image's initial data at claim time, so every
// thread Windows starts afterwards gets the image's initial data copied automatically; the calling thread's
// block is filled directly. Implements the thread_block.h interface.
//
// Windows' loader calls the thread-storage callbacks of the modules it loaded for every thread that starts or ends
// (public PE documentation, "TLS callback functions"). It does not know the image the weave placed, so the exe's own
// callback (seat_thread_callback below) hands those calls on to the image's callbacks. Measured in the program
// (2026-11-30): its first callback builds 15 per-thread objects when a thread starts (reason 2 only), its second
// runs their destructors when a thread or the process ends (reason 3 or 0); its own start code builds them for its
// first thread itself, after its global constructors. Until 2026-11-30 nothing handed these calls on (the first
// block library did, commit 7a4eed3; the move into the exe, f1f46af, lost it).
#include "thread_block.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstring>
#include <cstdio>
#include <intrin.h>

// The block. Plain thread-local (no allocate override, so the compiler accesses it per-thread). whiwhi_seat is
// linked first so its .tls comes first in the exe's thread-local section - our array at offset 0, the CRT's own
// thread-local vars after it. The game reads its data at slot0+0.
__declspec(thread) __declspec(align(WHIWHI_THREAD_BLOCK_ALIGNMENT))
unsigned char whiwhi_exe_block[WHIWHI_THREAD_BLOCK_BYTES] = {1};

namespace {

void seat_log(const char* msg) {
    DWORD wr = 0;
    WriteFile(GetStdHandle(STD_ERROR_HANDLE), msg, (DWORD)std::strlen(msg), &wr, nullptr);
}

WhiwhiThreadImage g_image{};
volatile long g_state = 0;  // 0 = free, 2 = held
volatile long g_started = 0;
// The image's first thread (whiwhi_thread_block_first_thread): its start is not handed on, its end is; 0 = none.
volatile long g_first_thread = 0;

unsigned char* current_block() {
    void** blocks = reinterpret_cast<void**>(__readgsqword(0x58));
    return static_cast<unsigned char*>(blocks[0]);
}

void fill_current() {
    unsigned char* b = current_block();
    for (unsigned long long i = 0; i < WHIWHI_THREAD_BLOCK_BYTES; ++i) {
        b[i] = 0;
    }
    if (g_image.initial_bytes) {
        std::memcpy(b, g_image.initial_data, static_cast<size_t>(g_image.initial_bytes));
    }
}

// The template address: our own exe's TLS directory (data directory 9), StartAddressOfRawData.
void write_template() {
    auto* base = reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
    const auto e_lfanew = *reinterpret_cast<const unsigned long*>(base + 0x3C);
    const auto* nt = base + e_lfanew;
    const unsigned short opt_size = *reinterpret_cast<const unsigned short*>(nt + 20);
    const auto* opt = nt + 24;
    const auto* dir = opt + 112 + 9 * 8;  // PE64: data directories start at optional header + 112
    const unsigned long tls_rva = *reinterpret_cast<const unsigned long*>(dir);
    if (!tls_rva || opt_size < 112 + 10 * 8) {
        return;
    }
    const auto* tls = reinterpret_cast<const IMAGE_TLS_DIRECTORY64*>(base + tls_rva);
    auto* tpl = reinterpret_cast<unsigned char*>(tls->StartAddressOfRawData);
    DWORD old = 0;
    if (VirtualProtect(tpl, WHIWHI_THREAD_BLOCK_BYTES, PAGE_READWRITE, &old)) {
        std::memset(tpl, 0, WHIWHI_THREAD_BLOCK_BYTES);
        if (g_image.initial_bytes) {
            std::memcpy(tpl, g_image.initial_data, static_cast<size_t>(g_image.initial_bytes));
        }
        VirtualProtect(tpl, WHIWHI_THREAD_BLOCK_BYTES, old, &old);
    }
}

void call_callbacks(unsigned long reason) {
    for (const WhiwhiThreadCallback* cb = g_image.callbacks; *cb; ++cb) {
        (*cb)(g_image.image_base, reason, nullptr);
    }
}

// The exe's own thread-storage callback: Windows' loader calls it for every thread that starts or ends, under its
// loader lock, as it calls a loaded module's. While an image holds the block and was started (g_started is set
// after g_image is filled), the same call is handed on to the image's callbacks. The image's first thread is a new
// thread here (the tool makes it for the entry point), but in a process Windows started it is the process's first
// thread, which Windows' loader gives only the process start: the image's own start code builds that thread's
// objects itself, after its global constructors. So that thread's start is not handed on; its end is, and then its
// id is forgotten, because Windows gives the same id to later threads. The process end (reason 0) is not handed on.
void NTAPI seat_thread_callback(PVOID, DWORD reason, PVOID) {
    if (reason != DLL_THREAD_ATTACH && reason != DLL_THREAD_DETACH) {
        return;
    }
    if (g_state != 2 || g_started != 1 || !g_image.callbacks) {
        return;
    }
    const long me = static_cast<long>(GetCurrentThreadId());
    if (me == g_first_thread) {
        if (reason == DLL_THREAD_DETACH) {
            call_callbacks(DLL_THREAD_DETACH);
            InterlockedCompareExchange(&g_first_thread, 0, me);
        }
        return;
    }
    call_callbacks(reason);
}

} // namespace

#pragma section(".CRT$XLB", long, read)
extern "C" __declspec(allocate(".CRT$XLB")) const PIMAGE_TLS_CALLBACK whiwhi_seat_thread_callback = seat_thread_callback;
#pragma comment(linker, "/INCLUDE:whiwhi_seat_thread_callback")

extern "C" {

unsigned long whiwhi_thread_block_index(void) {
    return 0;  // the main module's thread-local storage is always index 0
}

void* whiwhi_thread_block(void) {
    return current_block();
}

int whiwhi_thread_block_claim(const WhiwhiThreadImage* image) {
    if (!image || image->initial_bytes > WHIWHI_THREAD_BLOCK_BYTES ||
        (image->initial_bytes != 0 && !image->initial_data)) {
        return 0;
    }
    if (InterlockedCompareExchange(&g_state, 2, 0) != 0) {
        return 0;
    }
    g_image = *image;
    fill_current();
    write_template();
    return 1;
}

void whiwhi_thread_block_prepare(void) {
    if (g_state == 2) {
        fill_current();
    }
}

void whiwhi_thread_block_start(void) {
    if (g_state == 2 && InterlockedCompareExchange(&g_started, 1, 0) == 0 && g_image.callbacks) {
        call_callbacks(DLL_PROCESS_ATTACH);
    }
}

void whiwhi_thread_block_first_thread(unsigned long thread_id) {
    InterlockedExchange(&g_first_thread, static_cast<long>(thread_id));
}

void whiwhi_thread_block_release(void) {
    InterlockedExchange(&g_started, 0);
    InterlockedExchange(&g_first_thread, 0);
    InterlockedExchange(&g_state, 0);
}

void whiwhi_thread_block_set_redirect(int) {
    // Nothing to redirect: entry 0 IS the block.
}

} // extern "C"
