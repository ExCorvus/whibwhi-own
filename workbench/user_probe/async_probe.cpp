// Checks which methods of Windows' runtime base object begin, complete and read an asynchronous call: begins one on a
// block of its own, completes it with 0x89245106 from the provider, and reads it back. No user, no title, nothing
// signed in. Local tool, not in the repository.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>

static const GUID kBase = {0x073b7dcb, 0x1fcf, 0x4030, {0x94, 0xbe, 0xe3, 0xc9, 0xeb, 0x62, 0x34, 0x28}};
struct AsyncBlock {
    void* queue;
    void* context;
    void(__stdcall* callback)(AsyncBlock*);
    unsigned char internal[sizeof(void*) * 4];
};
struct ProviderData {
    AsyncBlock* async;
    unsigned long long size;
    void* buffer;
    void* context;
};
using Init = long(__stdcall*)(void*, void*);
using Query = long(__stdcall*)(const GUID*, const GUID*, void**);
static void** g_vt;
static void* g_base;
static HANDLE g_done;
static DWORD g_callback_thread;
static int g_ops[8];
static const char kIdentity = 0;

using Complete = void(__stdcall*)(void*, AsyncBlock*, long, unsigned long long);
static long __stdcall provider(int op, const ProviderData* data) {
    if (op >= 0 && op < 8) ++g_ops[op];
    if (op == 0) reinterpret_cast<Complete>(g_vt[0x50 / 8])(g_base, data->async, static_cast<long>(0x89245106), 0);
    return 0;
}
static void __stdcall on_done(AsyncBlock*) {
    g_callback_thread = GetCurrentThreadId();
    SetEvent(g_done);
}

int main() {
    HMODULE m = LoadLibraryExA("C:\\Windows\\System32\\xgameruntime.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    const auto init = reinterpret_cast<Init>(GetProcAddress(m, "InitializeApiImpl"));
    const auto query = reinterpret_cast<Query>(GetProcAddress(m, "QueryApiImpl"));
    std::printf("init 0x%08lx\n", static_cast<unsigned long>(init(reinterpret_cast<void*>(0x6336), reinterpret_cast<void*>(0x2712))));
    std::printf("base 0x%08lx\n", static_cast<unsigned long>(query(&kBase, &kBase, &g_base)));
    if (!g_base) return 1;
    g_vt = *static_cast<void***>(g_base);
    g_done = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    AsyncBlock block = {};
    block.callback = on_done;
    using Begin = long(__stdcall*)(void*, AsyncBlock*, void*, const void*, const char*, void*);
    using Status = long(__stdcall*)(void*, AsyncBlock*, bool);
    using Result = long(__stdcall*)(void*, AsyncBlock*, const void*, unsigned long long, void*, unsigned long long*);
    const long bh = reinterpret_cast<Begin>(g_vt[0x38 / 8])(g_base, &block, nullptr, &kIdentity, "probe", reinterpret_cast<void*>(provider));
    std::printf("+0x38 begin 0x%08lx (main thread %lu)\n", static_cast<unsigned long>(bh), GetCurrentThreadId());
    const DWORD w = WaitForSingleObject(g_done, 5000);
    std::printf("callback %s on thread %lu\n", w == WAIT_OBJECT_0 ? "came" : "did NOT come", g_callback_thread);
    std::printf("+0x18 status 0x%08lx\n", static_cast<unsigned long>(reinterpret_cast<Status>(g_vt[0x18 / 8])(g_base, &block, false)));
    unsigned long long used = 0;
    std::printf("+0x58 result 0x%08lx\n", static_cast<unsigned long>(reinterpret_cast<Result>(g_vt[0x58 / 8])(g_base, &block, &kIdentity, 0, nullptr, &used)));
    std::printf("provider ops: begin %d, work %d, result %d, cancel %d, cleanup %d\n", g_ops[0], g_ops[1], g_ops[2], g_ops[3], g_ops[4]);
    return 0;
}
