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
//   - the factory (014937ec-...): one method of its own, "create an interface" for a device.
//   - the card's own interface (f714e11a-...), asked of the factory: thirteen methods nobody is known to call and one
//     FSR calls, "which matrices can this card multiply". Until 2026-12-03 this was answered "no such interface".
//     It is the card's to answer: the stand-in asks the port's graphics library, which asks the Vulkan driver, and
//     passes the driver's list on (ExCorvus, 2026-12-03: "all you are supposed to do is give it what it needs").
//   - the shader abilities (ba019d53-...): "check support" for one numbered ability is answered by the graphics
//     device's own answer for that ability; "enable" has nothing to switch on the port's side and says so; "get
//     info" names a block whose layout no public description gives, and is answered "not implemented", in the log.
//     Until 2026-12-03 these three did nothing.
//   - anything else: no such interface.
// What the interfaces are is read in a public description of them (the OptiScaler project's header of AMD's driver
// interfaces, which says it is based on the debugging files AMD ships with its own kit); nothing is copied from it.
// How FSR uses the answers is FSR's own business and is not read.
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
// The factory, the shader abilities, and the card's own interface.
const GUID kFirstUnknown = {0x014937ec, 0x9288, 0x446f, {0xa9, 0xac, 0xd7, 0x5a, 0x8e, 0x3a, 0x98, 0x4f}};
const GUID kSecondUnknown = {0xba019d53, 0xccab, 0x4cbd, {0xb5, 0x6a, 0x72, 0x30, 0xed, 0x43, 0x30, 0xad}};
const GUID kCardInterface = {0xf714e11a, 0xb54e, 0x4e0f, {0xab, 0xc5, 0xdf, 0x58, 0xb1, 0x81, 0x33, 0xd1}};

// The device FSR works with, as it was last handed to this library's entry (a COM object for certain; what the
// factory's own method is handed in the device's place is used only where the entry was never given one).
std::atomic<IUnknown*> g_device{nullptr};
// {189819f1-1db6-4b57-be54-1821339b85f7}: Windows' ID3D12Device, the face the graphics library's entries take.
const GUID kD3D12Device = {0x189819f1, 0x1db6, 0x4b57, {0xbe, 0x54, 0x18, 0x21, 0x33, 0x9b, 0x85, 0xf7}};

// The graphics device to ask, as an ID3D12Device with one reference the caller gives back; nullptr when there is none.
IUnknown* device_to_ask(IUnknown* handed_to_factory) {
    IUnknown* const known = g_device.load() ? g_device.load() : handed_to_factory;
    void* face = nullptr;
    if (!known || known->QueryInterface(kD3D12Device, &face) != S_OK) {
        return nullptr;
    }
    return static_cast<IUnknown*>(face);
}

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

// The graphics library's own entries for the card's answers (d3d12core.dll of the port's fork).
void* graphics_entry(const char* name) {
    const HMODULE core = GetModuleHandleA("d3d12core.dll");
    return core ? reinterpret_cast<void*>(GetProcAddress(core, name)) : nullptr;
}

// One kind of matrix as the graphics library gives it, and as FSR's question expects it (three sizes, four number
// types, whether the adding saturates; 48 bytes).
struct CardMatrix {
    unsigned long long m, n, k;
    int a_type, b_type, c_type, result_type;
    unsigned int saturating;
};
struct AskedMatrix {
    unsigned long long m, n, k;
    int a_type, b_type, c_type, result_type;
    bool saturating;
};
static_assert(sizeof(AskedMatrix) == 48, "the layout of one matrix kind");

// The shader abilities. Three methods: get info, check support, enable.
struct SecondUnknown {
    struct Methods {
        HRESULT(__stdcall* query)(SecondUnknown*, REFIID, void**);
        ULONG(__stdcall* add)(SecondUnknown*);
        ULONG(__stdcall* release)(SecondUnknown*);
        HRESULT(__stdcall* info)(SecondUnknown*, void*);
        HRESULT(__stdcall* check)(SecondUnknown*, int);
        HRESULT(__stdcall* enable)(SecondUnknown*);
    };
    const Methods* methods;
    std::atomic<long> references{1};
    IUnknown* device = nullptr;
};

HRESULT __stdcall second_query(SecondUnknown* self, REFIID iid, void** out) {
    if (!out) {
        return E_POINTER;
    }
    if (IsEqualGUID(iid, kSecondUnknown) || IsEqualGUID(iid, IID_IUnknown)) {
        self->references.fetch_add(1);
        *out = self;
        return S_OK;
    }
    *out = nullptr;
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

HRESULT __stdcall second_info(SecondUnknown*, void* block) {
    static std::atomic<bool> said{false};
    if (once(said)) {
        say("[amd stand-in] the shader abilities, 'get info' (a block at %p): its layout is in no public description; "
            "answered not implemented, nothing written into the block\n",
            block);
    }
    return E_NOTIMPL;
}

// The numbered ability -> the graphics device's own number for it (its "AGS extension"); -1 where it has none.
int device_number_of(int ability) {
    if (ability >= 0x1 && ability <= 0x8) return 0;   // the first lane functions
    if (ability == 0x9 || ability == 0xA) return 1;   // wave reduce, wave scan
    if (ability == 0xE || ability == 0xF) return 5;   // draw index, 64-bit atomics
    if (ability == 0x11) return 6;                    // base vertex
    if (ability == 0x10) return 7;                    // base instance
    if (ability == 0x13) return 8;                    // wave size
    if (ability == 0x12) return 9;                    // float conversion
    if (ability == 0x14) return 10;                   // read lane at
    if (ability == 0x15) return 11;                   // ray hit token
    if (ability == 0x1F) return 100;                  // wave matrix
    if (ability == 0x20) return 101;                  // 8-bit float conversion, native
    return -1;
}

HRESULT __stdcall second_check(SecondUnknown* self, int ability) {
    using Supports = BOOL(__stdcall*)(IUnknown*, unsigned int);
    const auto supports = reinterpret_cast<Supports>(graphics_entry("vkd3d_xbox_supports_ags_extension"));
    IUnknown* const device = device_to_ask(self->device);
    const int number = device_number_of(ability);
    const bool asked = supports && device && number >= 0;
    const bool has = asked && supports(device, static_cast<unsigned int>(number));
    if (device) {
        device->Release();
    }
    static std::atomic<int> said{0};
    if (said.fetch_add(1) < 12) {
        say("[amd stand-in] the shader abilities, 'check support' for ability 0x%x: %s\n", ability,
            has ? "the graphics device has it"
            : asked ? "the graphics device does not have it switched on"
            : number < 0 ? "the graphics device has no number for it; answered not implemented"
                         : "the graphics library was not there to ask; answered not implemented");
    }
    return has ? S_OK : E_NOTIMPL;
}

HRESULT __stdcall second_enable(SecondUnknown*) {
    static std::atomic<bool> said{false};
    if (once(said)) {
        say("[amd stand-in] the shader abilities, 'enable': the port's graphics library reads these abilities in a "
            "shader without a switch; answered success, nothing to switch\n");
    }
    return S_OK;
}

const SecondUnknown::Methods kSecondMethods = {&second_query, &second_add,   &second_release,
                                               &second_info,  &second_check, &second_enable};

// The card's own interface: thirteen methods nobody is known to call, then "which matrices can this card multiply".
struct CardInterface {
    struct Methods {
        HRESULT(__stdcall* query)(CardInterface*, REFIID, void**);
        ULONG(__stdcall* add)(CardInterface*);
        ULONG(__stdcall* release)(CardInterface*);
        HRESULT(__stdcall* unused[13])(CardInterface*);
        HRESULT(__stdcall* matrices)(CardInterface*, unsigned long long*, AskedMatrix*);
    };
    const Methods* methods;
    std::atomic<long> references{1};
    IUnknown* device = nullptr;
};

HRESULT __stdcall card_query(CardInterface* self, REFIID iid, void** out) {
    if (!out) {
        return E_POINTER;
    }
    if (IsEqualGUID(iid, kCardInterface) || IsEqualGUID(iid, IID_IUnknown)) {
        self->references.fetch_add(1);
        *out = self;
        return S_OK;
    }
    *out = nullptr;
    return E_NOINTERFACE;
}

ULONG __stdcall card_add(CardInterface* self) {
    return static_cast<ULONG>(self->references.fetch_add(1) + 1);
}

ULONG __stdcall card_release(CardInterface* self) {
    const long left = self->references.fetch_sub(1) - 1;
    if (left == 0) {
        delete self;
    }
    return static_cast<ULONG>(left);
}

template <int N>
HRESULT __stdcall card_unused(CardInterface*) {
    static std::atomic<bool> said{false};
    if (once(said)) {
        say("[amd stand-in] the card's interface, method %d of its thirteen that no description names: what it asks "
            "is not known; answered not implemented\n",
            N);
    }
    return E_NOTIMPL;
}

// "Which matrices can this card multiply": the Vulkan driver's own list, through the port's graphics library. With no
// place for the list, the count is given; with one, as many as it has room for.
HRESULT __stdcall card_matrices(CardInterface* self, unsigned long long* count, AskedMatrix* list) {
    using Kinds = HRESULT(__stdcall*)(IUnknown*, unsigned int*, CardMatrix*);
    const auto kinds = reinterpret_cast<Kinds>(graphics_entry("vkd3d_xbox_wave_matrix_properties"));
    if (!count) {
        return E_POINTER;
    }
    IUnknown* const device = device_to_ask(self->device);
    unsigned int have = 0;
    HRESULT answer = kinds && device ? kinds(device, &have, nullptr) : E_NOTIMPL;
    unsigned long long written = 0;
    if (answer == S_OK && list && have) {
        const unsigned long long room = *count;
        CardMatrix* const card = new CardMatrix[have]();
        unsigned int got = have;
        answer = kinds(device, &got, card);
        static std::atomic<bool> listed{false};
        if (answer == S_OK && once(listed)) {
            // The driver's list, written once: each kind's three sizes, its four number types and whether the adding
            // saturates, and whether it found room.
            for (unsigned int i = 0; i < got; ++i) {
                say("[amd stand-in] the driver's list, kind %u of %u: %llu x %llu x %llu, types %d %d %d -> %d, saturating "
                    "%u; %s\n",
                    i + 1, got, card[i].m, card[i].n, card[i].k, card[i].a_type, card[i].b_type, card[i].c_type,
                    card[i].result_type, card[i].saturating, i < room ? "written" : "no room for it");
            }
        }
        for (unsigned int i = 0; answer == S_OK && i < got && written < room; ++i, ++written) {
            list[written].m = card[i].m;
            list[written].n = card[i].n;
            list[written].k = card[i].k;
            list[written].a_type = card[i].a_type;
            list[written].b_type = card[i].b_type;
            list[written].c_type = card[i].c_type;
            list[written].result_type = card[i].result_type;
            list[written].saturating = card[i].saturating != 0;
        }
        delete[] card;
    }
    static std::atomic<int> said{0};
    if (said.fetch_add(1) < 4) {
        say("[amd stand-in] the card's interface, 'which matrices can this card multiply' (room for %llu, a place for "
            "the list: %s): the graphics library gave the driver's list, %u kind(s), 0x%08lx; %llu written\n",
            *count, list ? "yes" : "no", have, static_cast<unsigned long>(answer), written);
    }
    if (answer == S_OK) {
        *count = list ? written : have;
    }
    if (device) {
        device->Release();
    }
    return answer;
}

const CardInterface::Methods kCardMethods = {
    &card_query, &card_add, &card_release,
    {&card_unused<1>, &card_unused<2>, &card_unused<3>, &card_unused<4>, &card_unused<5>, &card_unused<6>,
     &card_unused<7>, &card_unused<8>, &card_unused<9>, &card_unused<10>, &card_unused<11>, &card_unused<12>,
     &card_unused<13>},
    &card_matrices};

struct FirstUnknown {
    struct Methods {
        HRESULT(__stdcall* query)(FirstUnknown*, REFIID, void**);
        ULONG(__stdcall* add)(FirstUnknown*);
        ULONG(__stdcall* release)(FirstUnknown*);
        HRESULT(__stdcall* query_with)(FirstUnknown*, void*, REFIID, void**);
    };
    const Methods* methods;
};

HRESULT __stdcall first_query_with(FirstUnknown*, void* device, REFIID iid, void** out) {
    if (!out) {
        return E_POINTER;
    }
    *out = nullptr;
    if (IsEqualGUID(iid, kSecondUnknown)) {
        auto* made = new SecondUnknown;
        made->methods = &kSecondMethods;
        made->device = static_cast<IUnknown*>(device);
        *out = made;
        static std::atomic<bool> said{false};
        if (once(said)) {
            say("[amd stand-in] the factory was asked for the shader abilities (%s): given; each ability is answered "
                "by the graphics device's own answer\n",
                number_of(iid).c_str());
        }
        return S_OK;
    }
    if (IsEqualGUID(iid, kCardInterface)) {
        auto* made = new CardInterface;
        made->methods = &kCardMethods;
        made->device = static_cast<IUnknown*>(device);
        *out = made;
        static std::atomic<bool> said{false};
        if (once(said)) {
            say("[amd stand-in] the factory was asked for the card's own interface (%s): given; its question about "
                "matrices is answered with the driver's list\n",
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
    if (device) {
        g_device.store(device);
    }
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
            say("[amd stand-in] asked for the factory (%s): given; it hands out the card's own interface and the "
                "shader abilities\n",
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
