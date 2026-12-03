// The weave's stand-in under the name of AMD's Direct3D 12 driver library (amdxc64.dll).
//
// ExCorvus, 2026-12-03: "the game itself is DX12, it only becomes vulkan after it passed vkd3d, so we need to use the
// correct one" / "ok next step". The game speaks Direct3D 12 to FSR, so the FSR that fits its words is AMD's Direct3D
// one. That FSR looks for a library of this name in the process and asks it one thing; the real library of this name
// is AMD's driver, which expects AMD's own device behind every question and stops when the device is the port's
// (FINDINGS 2026-12-01, "the driver's FSR and the port's device do not meet"; the upstream graphics project's own
// comment: it "will only crash"). This file is what answers instead.
//
// What FSR asks is read in the stand-in others built for the same purpose, not copied from it
// (docs/readings/2026-12-03-what-fsr-asks-of-the-driver-library.md; credit in ATTRIBUTION.md):
//   - the entry AmdExtD3DCreateInterface(the device, which interface, where to put it);
//   - for FSR one interface with one method of its own, UpdateFfxApiProvider(a block, its size). The driver answers
//     it by handing the block to its own FSR 4 library (amdxcffx64.dll) through that library's entry of the same
//     name. So does this file: what the driver has, the driver answers (AGENTS.md rule 1). Nothing of the block is
//     read here.
//   - the Anti-Lag interface: the graphics device answers that itself, and is asked.
//   - two more interfaces known only by their numbers. What they are for is not known. They are given an object
//     whose methods do nothing, as the stand-in others built gives; each such answer is written to the log once, so
//     that it is never taken for work done.
//   - anything else: no such interface.
// The log lines state what happened; none is an instruction (AGENTS.md rule 14).

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <unknwn.h>

#include <atomic>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>

namespace {

// {b58d6601-7401-4234-8180-6febfc0e484c}: the interface FSR asks for.
const GUID kFfxApi = {0xb58d6601, 0x7401, 0x4234, {0x81, 0x80, 0x6f, 0xeb, 0xfc, 0x0e, 0x48, 0x4c}};
// {44085fbe-e839-40c5-bf38-0ebc5ab4d0a6}: Anti-Lag, answered by the graphics device.
const GUID kAntiLag = {0x44085fbe, 0xe839, 0x40c5, {0xbf, 0x38, 0x0e, 0xbc, 0x5a, 0xb4, 0xd0, 0xa6}};
// Two interfaces known only by their numbers.
const GUID kFirstUnknown = {0x014937ec, 0x9288, 0x446f, {0xa9, 0xac, 0xd7, 0x5a, 0x8e, 0x3a, 0x98, 0x4f}};
const GUID kSecondUnknown = {0xba019d53, 0xccab, 0x4cbd, {0xb5, 0x6a, 0x72, 0x30, 0xed, 0x43, 0x30, 0xad}};

void say(const char* format, ...) {
    char text[700];
    va_list ap;
    va_start(ap, format);
    const int n = std::vsnprintf(text, sizeof(text), format, ap);
    va_end(ap);
    const HANDLE out = GetStdHandle(STD_ERROR_HANDLE);
    if (n > 0 && out && out != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        WriteFile(out, text, static_cast<DWORD>(n < static_cast<int>(sizeof(text)) ? n : sizeof(text) - 1), &written,
                  nullptr);
    }
}

bool once(std::atomic<bool>& said) {
    return !said.exchange(true);
}

std::string number_of(REFIID iid) {
    char text[64];
    std::snprintf(text, sizeof(text), "%08lx-%04x-%04x-%02x%02x-%02x%02x%02x%02x%02x%02x", iid.Data1, iid.Data2,
                  iid.Data3, iid.Data4[0], iid.Data4[1], iid.Data4[2], iid.Data4[3], iid.Data4[4], iid.Data4[5],
                  iid.Data4[6], iid.Data4[7]);
    return text;
}

HMODULE this_library() {
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&this_library), &self);
    return self;
}

// Where the driver's own FSR 4 library lies. A file named by WHIWHI_AMD_FFX_LIBRARY, when that is set (and then only
// that); else the newest amdxcffx64.dll in the driver's own folders, where Windows keeps a graphics driver's files.
std::wstring drivers_fsr_library() {
    wchar_t named[MAX_PATH] = {};
    const DWORD n = GetEnvironmentVariableW(L"WHIWHI_AMD_FFX_LIBRARY", named, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        return named;
    }
    wchar_t windows[MAX_PATH] = {};
    const UINT w = GetSystemDirectoryW(windows, MAX_PATH);
    if (!w || w >= MAX_PATH) {
        return std::wstring();
    }
    const std::wstring store = std::wstring(windows) + L"\\DriverStore\\FileRepository\\";
    std::wstring newest;
    FILETIME newest_time{};
    WIN32_FIND_DATAW package{};
    const HANDLE packages = FindFirstFileW((store + L"u*.inf_amd64_*").c_str(), &package);
    if (packages == INVALID_HANDLE_VALUE) {
        return std::wstring();
    }
    do {
        if (!(package.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            continue;
        }
        const std::wstring folder = store + package.cFileName + L"\\";
        WIN32_FIND_DATAW part{};
        const HANDLE parts = FindFirstFileW((folder + L"B*").c_str(), &part);
        if (parts == INVALID_HANDLE_VALUE) {
            continue;
        }
        do {
            if (!(part.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                continue;
            }
            const std::wstring file = folder + part.cFileName + L"\\amdxcffx64.dll";
            WIN32_FILE_ATTRIBUTE_DATA there{};
            if (GetFileAttributesExW(file.c_str(), GetFileExInfoStandard, &there) &&
                (newest.empty() || CompareFileTime(&there.ftLastWriteTime, &newest_time) > 0)) {
                newest = file;
                newest_time = there.ftLastWriteTime;
            }
        } while (FindNextFileW(parts, &part));
        FindClose(parts);
    } while (FindNextFileW(packages, &package));
    FindClose(packages);
    return newest;
}

using UpdateProvider = HRESULT(__stdcall*)(void*, unsigned int);

UpdateProvider drivers_answer() {
    static const UpdateProvider answer = [] {
        const std::wstring file = drivers_fsr_library();
        if (file.empty()) {
            say("[amd stand-in] the driver's own FSR 4 library (amdxcffx64.dll) was not found among the driver's "
                "files\n");
            return static_cast<UpdateProvider>(nullptr);
        }
        const HMODULE library = LoadLibraryExW(file.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        const auto entry =
            library ? reinterpret_cast<UpdateProvider>(GetProcAddress(library, "UpdateFfxApiProvider")) : nullptr;
        say("[amd stand-in] the driver's own FSR 4 library %ls: %s\n", file.c_str(),
            !library ? "Windows did not load it" : entry ? "loaded, its entry found" : "loaded, without the entry");
        return entry;
    }();
    return answer;
}

// The interface FSR asks for: IUnknown's three methods, then the one question.
struct FfxApi {
    struct Methods {
        HRESULT(__stdcall* query)(FfxApi*, REFIID, void**);
        ULONG(__stdcall* add)(FfxApi*);
        ULONG(__stdcall* release)(FfxApi*);
        HRESULT(__stdcall* update)(FfxApi*, void*, unsigned int);
    };
    const Methods* methods;
    std::atomic<long> references{1};
};

HRESULT __stdcall ffx_query(FfxApi* self, REFIID iid, void** out) {
    if (!out) {
        return E_POINTER;
    }
    if (IsEqualGUID(iid, kFfxApi) || IsEqualGUID(iid, IID_IUnknown)) {
        self->references.fetch_add(1);
        *out = self;
        return S_OK;
    }
    *out = nullptr;
    return E_NOINTERFACE;
}

ULONG __stdcall ffx_add(FfxApi* self) {
    return static_cast<ULONG>(self->references.fetch_add(1) + 1);
}

ULONG __stdcall ffx_release(FfxApi* self) {
    const long left = self->references.fetch_sub(1) - 1;
    if (left == 0) {
        delete self;
    }
    return static_cast<ULONG>(left);
}

HRESULT __stdcall ffx_update(FfxApi*, void* block, unsigned int bytes) {
    const UpdateProvider driver = drivers_answer();
    const HRESULT answer = driver ? driver(block, bytes) : E_NOINTERFACE;
    static std::atomic<bool> said{false};
    if (once(said)) {
        say("[amd stand-in] FSR's question to the driver library (a block of %u bytes): %s, 0x%08lx\n", bytes,
            driver ? "handed to the driver's own FSR 4 library, which answered" : "no driver's library to hand it to; "
                                                                                 "answered no such interface",
            static_cast<unsigned long>(answer));
    }
    return answer;
}

const FfxApi::Methods kFfxMethods = {&ffx_query, &ffx_add, &ffx_release, &ffx_update};

// The two interfaces known only by their numbers. The first has IUnknown's three methods and a fourth that takes one
// more argument and hands out the second; the second has three methods that return nothing.
struct SecondUnknown {
    struct Methods {
        HRESULT(__stdcall* query)(SecondUnknown*, REFIID, void**);
        ULONG(__stdcall* add)(SecondUnknown*);
        ULONG(__stdcall* release)(SecondUnknown*);
        void(__stdcall* first)(SecondUnknown*);
        void(__stdcall* second)(SecondUnknown*, unsigned int);
        void(__stdcall* third)(SecondUnknown*);
    };
    const Methods* methods;
    std::atomic<long> references{1};
};

void nothing_done(const char* which) {
    static std::atomic<int> said{0};
    if (said.fetch_add(1) < 6) {
        say("[amd stand-in] a method of an interface known only by its number was called (%s): nothing is done for "
            "it; what it is for is not known\n",
            which);
    }
}

HRESULT __stdcall second_query(SecondUnknown*, REFIID, void** out) {
    if (out) {
        *out = nullptr;
    }
    return E_NOINTERFACE;
}

ULONG __stdcall second_add(SecondUnknown* self) {
    return static_cast<ULONG>(self->references.fetch_add(1) + 1);
}

ULONG __stdcall second_release(SecondUnknown* self) {
    const long left = self->references.fetch_sub(1) - 1;
    if (left == 0) {
        delete self;
    }
    return static_cast<ULONG>(left);
}

void __stdcall second_first(SecondUnknown*) {
    nothing_done("the second interface, its first method");
}

void __stdcall second_second(SecondUnknown*, unsigned int) {
    nothing_done("the second interface, its second method");
}

void __stdcall second_third(SecondUnknown*) {
    nothing_done("the second interface, its third method");
}

const SecondUnknown::Methods kSecondMethods = {&second_query,  &second_add,    &second_release,
                                               &second_first,  &second_second, &second_third};

struct FirstUnknown {
    struct Methods {
        HRESULT(__stdcall* query)(FirstUnknown*, REFIID, void**);
        ULONG(__stdcall* add)(FirstUnknown*);
        ULONG(__stdcall* release)(FirstUnknown*);
        HRESULT(__stdcall* query_with)(FirstUnknown*, void*, REFIID, void**);
    };
    const Methods* methods;
};

HRESULT __stdcall first_query_with(FirstUnknown*, void*, REFIID iid, void** out) {
    if (!out) {
        return E_POINTER;
    }
    *out = nullptr;
    if (IsEqualGUID(iid, kSecondUnknown)) {
        auto* made = new SecondUnknown;
        made->methods = &kSecondMethods;
        *out = made;
        static std::atomic<bool> said{false};
        if (once(said)) {
            say("[amd stand-in] asked for the second interface known only by its number (%s): given an object whose "
                "methods do nothing\n",
                number_of(iid).c_str());
        }
        return S_OK;
    }
    say("[amd stand-in] the first interface was asked for one this file does not know (%s): no such interface\n",
        number_of(iid).c_str());
    return E_NOINTERFACE;
}

HRESULT __stdcall first_query(FirstUnknown* self, REFIID iid, void** out) {
    return first_query_with(self, nullptr, iid, out);
}

ULONG __stdcall first_add(FirstUnknown*) {
    return 2;  // one object for the whole process, never let go
}

ULONG __stdcall first_release(FirstUnknown*) {
    return 1;
}

const FirstUnknown::Methods kFirstMethods = {&first_query, &first_add, &first_release, &first_query_with};
FirstUnknown g_first = {&kFirstMethods};

}  // namespace

extern "C" __declspec(dllexport) HRESULT __cdecl AmdExtD3DCreateInterface(IUnknown* device, REFIID iid, void** out) {
    if (!out) {
        return E_POINTER;
    }
    *out = nullptr;
    if (IsEqualGUID(iid, kFfxApi)) {
        auto* made = new FfxApi;
        made->methods = &kFfxMethods;
        *out = made;
        static std::atomic<bool> said{false};
        if (once(said)) {
            say("[amd stand-in] FSR asked the driver library for its interface; given the weave's, which hands FSR's "
                "question to the driver's own FSR 4 library\n");
        }
        return S_OK;
    }
    if (IsEqualGUID(iid, kAntiLag)) {
        return device ? device->QueryInterface(iid, out) : E_NOINTERFACE;
    }
    if (IsEqualGUID(iid, kFirstUnknown)) {
        *out = &g_first;
        static std::atomic<bool> said{false};
        if (once(said)) {
            say("[amd stand-in] asked for the first interface known only by its number (%s): given an object that "
                "hands out the second and does nothing else\n",
                number_of(iid).c_str());
        }
        return S_OK;
    }
    static std::atomic<int> said{0};
    if (said.fetch_add(1) < 8) {
        say("[amd stand-in] asked for an interface this file does not know (%s): no such interface\n",
            number_of(iid).c_str());
    }
    return E_NOINTERFACE;
}

// The real library's second entry. The stand-in others built answers it with the program's own module; so does this.
extern "C" __declspec(dllexport) HMODULE __stdcall AmdGetDxcModuleHandle() {
    return GetModuleHandleW(nullptr);
}

BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        wchar_t path[MAX_PATH] = {};
        GetModuleFileNameW(this_library(), path, MAX_PATH);
        say("[amd stand-in] the weave's stand-in under the driver library's name is in the process (%ls)\n", path);
    }
    return TRUE;
}
