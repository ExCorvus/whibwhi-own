// Stand-alone probe of Windows' input library, from the library's side. No program of the game is involved.
// It asks the library what the image asks, in the shape read in the image:
//   GameInputCreate (by number 1); method +0x48 (0, kind, 1, 2, context, callback, token); method +0x20 (kind, 0, out).
// Usage: input_probe.exe <library file name in System32> <result file>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

static FILE* g_out = nullptr;
static HMODULE g_library = nullptr;

static bool readable(const void* address, size_t bytes) {
    MEMORY_BASIC_INFORMATION info;
    if (!address || !VirtualQuery(address, &info, sizeof(info))) return false;
    if (info.State != MEM_COMMIT || (info.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return false;
    return reinterpret_cast<uintptr_t>(address) + bytes <= reinterpret_cast<uintptr_t>(info.BaseAddress) + info.RegionSize;
}

static void module_of(const void* address, char* name, size_t room, uintptr_t* offset) {
    name[0] = 0;
    *offset = 0;
    HMODULE module = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           static_cast<const char*>(address), &module) && module) {
        char path[MAX_PATH];
        GetModuleFileNameA(module, path, sizeof(path));
        const char* base = strrchr(path, '\\');
        snprintf(name, room, "%s", base ? base + 1 : path);
        *offset = reinterpret_cast<uintptr_t>(address) - reinterpret_cast<uintptr_t>(module);
    }
}

static int g_reports = 0;

static void describe(void* device) {
    if (!device || !readable(device, 8)) return;
    void** methods = *reinterpret_cast<void***>(device);
    char name[64];
    uintptr_t offset;
    module_of(methods, name, sizeof(name), &offset);
    fprintf(g_out, "    the device object's method table: %s+0x%llx\n", name, static_cast<unsigned long long>(offset));
    using Info = const unsigned char* (*)(void*);
    const unsigned char* info = nullptr;
    __try {
        info = reinterpret_cast<Info>(methods[3])(device);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        fprintf(g_out, "    asking the device for its description (+0x18) faulted: 0x%08lx\n", GetExceptionCode());
        return;
    }
    if (!info || !readable(info, 128)) {
        fprintf(g_out, "    its description (+0x18): not readable (%p)\n", info);
        return;
    }
    fprintf(g_out, "    its description, as 32-bit words:");
    for (int i = 0; i < 32; ++i) {
        uint32_t word;
        memcpy(&word, info + i * 4, 4);
        fprintf(g_out, "%s%08x", i % 8 == 0 ? "\n      " : " ", word);
    }
    uint32_t size;
    uint16_t vendor, product;
    memcpy(&size, info, 4);
    memcpy(&vendor, info + 4, 2);
    memcpy(&product, info + 6, 2);
    fprintf(g_out, "\n    read as the image reads it: first word (size) %u, maker 0x%04x, product 0x%04x\n", size, vendor, product);
}

static void device_callback(uint64_t token, void* context, void* device, uint64_t timestamp, uint32_t now, uint32_t before) {
    ++g_reports;
    fprintf(g_out, "  device report %d (registration for kind 0x%x): status now 0x%x, before 0x%x\n", g_reports,
            static_cast<unsigned>(reinterpret_cast<uintptr_t>(context)), now, before);
    describe(device);
    fflush(g_out);
}

static void ask_kind(void* object, uint32_t kind) {
    void** methods = *reinterpret_cast<void***>(object);
    using Register = long (*)(void*, void*, uint32_t, uint32_t, uint32_t, void*, void*, uint64_t*);
    using Reading = long (*)(void*, uint32_t, void*, void**);
    uint64_t token = 0;
    g_reports = 0;
    __try {
        const long answer = reinterpret_cast<Register>(methods[0x48 / 8])(
            object, nullptr, kind, 1, 2, reinterpret_cast<void*>(static_cast<uintptr_t>(kind)),
            reinterpret_cast<void*>(&device_callback), &token);
        fprintf(g_out, "  registering for devices of kind 0x%x (+0x48, as the image does): the library said 0x%08lx, token "
                       "0x%llx, devices reported before it returned: %d\n",
                kind, static_cast<unsigned long>(answer), static_cast<unsigned long long>(token), g_reports);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        fprintf(g_out, "  registering for devices of kind 0x%x (+0x48) FAULTED: 0x%08lx\n", kind, GetExceptionCode());
    }
    fflush(g_out);
    for (int round = 0; round < 3; ++round) {
        void* reading = nullptr;
        __try {
            const long answer = reinterpret_cast<Reading>(methods[0x20 / 8])(object, kind, nullptr, &reading);
            fprintf(g_out, "  current reading of kind 0x%x (+0x20), look %d: the library said 0x%08lx and gave %s\n", kind,
                    round + 1, static_cast<unsigned long>(answer), reading ? "a reading" : "no reading");
            if (reading && readable(reading, 8)) {
                using Release = unsigned long (*)(void*);
                reinterpret_cast<Release>((*reinterpret_cast<void***>(reading))[2])(reading);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            fprintf(g_out, "  current reading of kind 0x%x (+0x20) FAULTED: 0x%08lx\n", kind, GetExceptionCode());
            break;
        }
        fflush(g_out);
        Sleep(700);
    }
}

int main(int argc, char** argv) {
    if (argc < 3) return 2;
    g_out = fopen(argv[2], "w");
    if (!g_out) return 3;
    g_library = LoadLibraryExA(argv[1], nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!g_library) {
        fprintf(g_out, "%s: could not be loaded, error %lu\n", argv[1], GetLastError());
        return 1;
    }
    char path[MAX_PATH];
    GetModuleFileNameA(g_library, path, sizeof(path));
    fprintf(g_out, "library: %s\n", path);
    using Create = long(__stdcall*)(void**);
    const auto create = reinterpret_cast<Create>(GetProcAddress(g_library, MAKEINTRESOURCEA(1)));
    const auto by_name = GetProcAddress(g_library, "GameInputCreate");
    fprintf(g_out, "function number 1: %s; the function named GameInputCreate: %s; the same one: %s\n", create ? "there" : "not there",
            by_name ? "there" : "not there", (reinterpret_cast<void*>(create) == reinterpret_cast<void*>(by_name)) ? "yes" : "NO");
    fprintf(g_out, "a function named GameInputInitialize: %s\n", GetProcAddress(g_library, "GameInputInitialize") ? "there" : "not there");
    if (!create) return 1;
    void* object = nullptr;
    const long answer = create(&object);
    fprintf(g_out, "GameInputCreate: the library said 0x%08lx and gave %s\n", static_cast<unsigned long>(answer), object ? "an object" : "no object");
    if (answer < 0 || !object) return 1;
    void** methods = *reinterpret_cast<void***>(object);
    char name[64];
    uintptr_t offset;
    module_of(methods, name, sizeof(name), &offset);
    fprintf(g_out, "the object's method table: %s+0x%llx\n", name, static_cast<unsigned long long>(offset));
    // How many places in a row hold a function of one library (the table's length, as far as that shows it).
    MODULEINFO info = {};
    int count = 0;
    char first[64] = "";
    for (; count < 48 && readable(methods + count, 8); ++count) {
        char at[64];
        uintptr_t where;
        module_of(methods[count], at, sizeof(at), &where);
        if (!at[0]) break;
        if (!first[0]) snprintf(first, sizeof(first), "%s", at);
        if (strcmp(first, at) != 0) break;
        HMODULE module = nullptr;
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           static_cast<const char*>(methods[count]), &module);
        MEMORY_BASIC_INFORMATION page;
        if (!VirtualQuery(methods[count], &page, sizeof(page)) || !(page.Protect & (PAGE_EXECUTE_READ | PAGE_EXECUTE))) break;
    }
    fprintf(g_out, "places in a row that hold a function of %s: %d (the last at +0x%x)\n", first, count, (count - 1) * 8);
    fflush(g_out);
    fprintf(g_out, "\nkind 0x40000 (the image's second registration, in its user part):\n");
    ask_kind(object, 0x40000);
    fprintf(g_out, "\nkind 0x10 (the image's first registration):\n");
    ask_kind(object, 0x10);
    fprintf(g_out, "\ndone\n");
    fclose(g_out);
    return 0;
}
