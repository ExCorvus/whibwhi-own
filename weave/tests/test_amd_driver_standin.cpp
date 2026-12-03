// Tests for the weave's stand-in under the name of AMD's Direct3D 12 driver library (amdxc64.dll; no game data, no
// GPU, and the driver's own FSR library is not loaded: the test names a file that does not exist for it). The built
// library must offer the driver library's two entries by those exact names; asked for FSR's interface it gives an
// object whose one question, with no driver's library to hand it to, is answered "no such interface"; the two
// interfaces known only by their numbers are given; the Anti-Lag interface is asked of the device handed in; an
// interface it does not know is refused and nothing is written to the caller's place.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <unknwn.h>

#include <cstdio>
#include <string>

static int failures = 0;
#define CHECK(cond)                                                                                                    \
    do {                                                                                                               \
        if (!(cond)) {                                                                                                 \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                                                \
            ++failures;                                                                                                \
        }                                                                                                              \
    } while (0)

static const GUID kFfxApi = {0xb58d6601, 0x7401, 0x4234, {0x81, 0x80, 0x6f, 0xeb, 0xfc, 0x0e, 0x48, 0x4c}};
static const GUID kAntiLag = {0x44085fbe, 0xe839, 0x40c5, {0xbf, 0x38, 0x0e, 0xbc, 0x5a, 0xb4, 0xd0, 0xa6}};
static const GUID kFirstUnknown = {0x014937ec, 0x9288, 0x446f, {0xa9, 0xac, 0xd7, 0x5a, 0x8e, 0x3a, 0x98, 0x4f}};
static const GUID kSecondUnknown = {0xba019d53, 0xccab, 0x4cbd, {0xb5, 0x6a, 0x72, 0x30, 0xed, 0x43, 0x30, 0xad}};
static const GUID kNobody = {0x12345678, 0x1234, 0x1234, {1, 2, 3, 4, 5, 6, 7, 8}};

// A device that knows one interface, the Anti-Lag one, and counts how often it was asked.
struct Device : IUnknown {
    int asked = 0;
    HRESULT __stdcall QueryInterface(REFIID iid, void** out) override {
        ++asked;
        if (IsEqualGUID(iid, kAntiLag)) {
            *out = this;
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    ULONG __stdcall AddRef() override { return 2; }
    ULONG __stdcall Release() override { return 1; }
};

int main() {
    SetEnvironmentVariableW(L"WHIWHI_AMD_FFX_LIBRARY", L"Z:\\no-such-folder\\amdxcffx64.dll");
    wchar_t self[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    std::wstring file = self;
    file = file.substr(0, file.find_last_of(L"\\/") + 1) + L"amdxc64.dll";
    const HMODULE library = LoadLibraryW(file.c_str());
    CHECK(library != nullptr);
    if (!library) {
        return 1;
    }
    using Create = HRESULT(__cdecl*)(IUnknown*, REFIID, void**);
    using Module = HMODULE(__stdcall*)();
    const auto create = reinterpret_cast<Create>(GetProcAddress(library, "AmdExtD3DCreateInterface"));
    const auto module = reinterpret_cast<Module>(GetProcAddress(library, "AmdGetDxcModuleHandle"));
    CHECK(create != nullptr);
    CHECK(module != nullptr);
    if (!create || !module) {
        return 1;
    }
    CHECK(module() == GetModuleHandleW(nullptr));

    Device device;

    // FSR's interface: given; its one question has no driver's library here.
    void* ffx = nullptr;
    CHECK(create(&device, kFfxApi, &ffx) == S_OK);
    CHECK(ffx != nullptr);
    if (ffx) {
        using Update = HRESULT(__stdcall*)(void*, void*, unsigned int);
        using Release = ULONG(__stdcall*)(void*);
        void** methods = *static_cast<void***>(ffx);
        unsigned char block[64] = {};
        CHECK(reinterpret_cast<Update>(methods[3])(ffx, block, sizeof(block)) == E_NOINTERFACE);
        CHECK(reinterpret_cast<Release>(methods[2])(ffx) == 0);
    }

    // Anti-Lag: the device is asked, and its answer is the answer.
    void* lag = nullptr;
    const int before = device.asked;
    CHECK(create(&device, kAntiLag, &lag) == S_OK);
    CHECK(lag == &device);
    CHECK(device.asked == before + 1);

    // The two interfaces known only by their numbers.
    void* first = nullptr;
    CHECK(create(&device, kFirstUnknown, &first) == S_OK);
    CHECK(first != nullptr);
    if (first) {
        using QueryWith = HRESULT(__stdcall*)(void*, void*, REFIID, void**);
        void** methods = *static_cast<void***>(first);
        void* second = nullptr;
        CHECK(reinterpret_cast<QueryWith>(methods[3])(first, nullptr, kSecondUnknown, &second) == S_OK);
        CHECK(second != nullptr);
        if (second) {
            using Plain = void(__stdcall*)(void*);
            using Number = void(__stdcall*)(void*, unsigned int);
            using Release = ULONG(__stdcall*)(void*);
            void** its = *static_cast<void***>(second);
            reinterpret_cast<Plain>(its[3])(second);
            reinterpret_cast<Number>(its[4])(second, 7);
            reinterpret_cast<Plain>(its[5])(second);
            CHECK(reinterpret_cast<Release>(its[2])(second) == 0);
        }
        void* other = reinterpret_cast<void*>(1);
        CHECK(reinterpret_cast<QueryWith>(methods[3])(first, nullptr, kNobody, &other) == E_NOINTERFACE);
        CHECK(other == nullptr);
    }

    // An interface it does not know.
    void* nobody = reinterpret_cast<void*>(1);
    CHECK(create(&device, kNobody, &nobody) == E_NOINTERFACE);
    CHECK(nobody == nullptr);

    if (failures == 0) {
        std::printf("amd driver stand-in: all checks passed\n");
    }
    return failures == 0 ? 0 : 1;
}
