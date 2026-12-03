// Asks Windows' own runtime for the two user interfaces the program asks for, and only that: no method of them is
// called, so no user is added or signed in. Local tool, not in the repository.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>

static const GUID kProvider = {0x01acd177, 0x91f9, 0x4763, {0xa3, 0x8e, 0xcc, 0xbb, 0x55, 0xce, 0x32, 0xe0}};
static const GUID kUser = {0x01acd177, 0x91f9, 0x4763, {0xa3, 0x8e, 0xcc, 0xbb, 0x55, 0xce, 0x32, 0xe0}};
static const GUID kBase = {0x073b7dcb, 0x1fcf, 0x4030, {0x94, 0xbe, 0xe3, 0xc9, 0xeb, 0x62, 0x34, 0x28}};
static const GUID kSecond = {0xcef4fac0, 0x7676, 0x4a94, {0xa1, 0x19, 0x4c, 0x43, 0xf9, 0xeb, 0x5b, 0x74}};

using Init = long(__stdcall*)(void*, void*);
using Query = long(__stdcall*)(const GUID*, const GUID*, void**);
using Uninit = long(__stdcall*)(void*);

static void ask(Query q, HMODULE m, const char* name, const GUID* iid) {
    void* obj = nullptr;
    const long hr = q(iid == &kBase ? &kBase : &kProvider, iid, &obj);
    std::printf("%s: QueryApiImpl answered 0x%08lx, object %s", name, static_cast<unsigned long>(hr),
                obj ? "given" : "none");
    if (obj) {
        void** vt = *static_cast<void***>(obj);
        HMODULE owner = nullptr;
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           static_cast<const char*>(vt[0]), &owner);
        std::printf(", its methods in %s", owner == m ? "Windows' xgameruntime.dll" : "another module");
        for (int i = 0; i < 160; ++i) {
            HMODULE o2 = nullptr;
            if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                    static_cast<const char*>(vt[i]), &o2) || o2 != m) {
                break;
            }
            std::printf("\n  vt +0x%02x = rva 0x%llx", i * 8,
                        static_cast<unsigned long long>(reinterpret_cast<char*>(vt[i]) - reinterpret_cast<char*>(m)));
        }
        std::printf("\n  vtable at rva 0x%llx",
                    static_cast<unsigned long long>(reinterpret_cast<char*>(vt) - reinterpret_cast<char*>(m)));
        using Release = unsigned long(__stdcall*)(void*);
        reinterpret_cast<Release>(vt[2])(obj);
        std::printf(", let go");
    }
    std::printf("\n");
}

int main() {
    HMODULE m = LoadLibraryExA("C:\\Windows\\System32\\xgameruntime.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!m) {
        std::printf("Windows' runtime does not load (error %lu)\n", GetLastError());
        return 1;
    }
    const auto init = reinterpret_cast<Init>(GetProcAddress(m, "InitializeApiImpl"));
    const auto query = reinterpret_cast<Query>(GetProcAddress(m, "QueryApiImpl"));
    const auto uninit = reinterpret_cast<Uninit>(GetProcAddress(m, "UninitializeApiImpl"));
    if (!init || !query) {
        std::printf("Windows' runtime lacks InitializeApiImpl or QueryApiImpl\n");
        return 1;
    }
    const long ih = init(reinterpret_cast<void*>(0x6336), reinterpret_cast<void*>(0x2712));
    std::printf("InitializeApiImpl(0x6336, 0x2712) answered 0x%08lx\n", static_cast<unsigned long>(ih));
    ask(query, m, "user interface {01acd177-...}", &kUser);
    ask(query, m, "second user interface {cef4fac0-...}", &kSecond);
    ask(query, m, "runtime base object {073b7dcb-...}", &kBase);
    std::fflush(stdout);
    Sleep(4000);  // time for the network check from outside
    if (uninit) {
        std::printf("UninitializeApiImpl answered 0x%08lx\n", static_cast<unsigned long>(uninit(nullptr)));
    }
    return 0;
}
