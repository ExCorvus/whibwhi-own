// Reads, outside the game, whether AMD's driver supports AMD Fluid Motion Frames on this PC and whether it is on,
// through AMD's settings library (ADLX, amdadlx64.dll, installed with AMD's driver). Only reads; switches nothing.
// The same layout as the weave's answer to device slot 49 (weave/d3d12_xs.cpp, driver_hints), declared here in our
// own words from AMD's public SDK (GPUOpen-LibrariesAndSDKs/ADLX); nothing of AMD's headers is used.
//
// Build in an MSVC x64 prompt:  cl /nologo /EHsc /std:c++17 scripts\fluid_motion_frames_state.cpp
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <cstdio>

using AdlxResult = int;  // ADLX_RESULT; ADLX_OK is 0

template <typename... A>
AdlxResult call(void* object, int place, A... args) {
    using Method = AdlxResult (*)(void*, A...);
    return (*reinterpret_cast<Method**>(object))[place](object, args...);
}

void release(void* object) {
    if (object) {
        using Release = long (*)(void*);
        (*reinterpret_cast<Release**>(object))[1](object);
    }
}

int main() {
    const HMODULE library = LoadLibraryExW(L"amdadlx64.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!library) {
        std::printf("amdadlx64.dll is not in System32 (error %lu)\n", GetLastError());
        return 1;
    }
    const auto query = reinterpret_cast<AdlxResult (*)(unsigned long long*)>(GetProcAddress(library, "ADLXQueryFullVersion"));
    const auto initialize =
        reinterpret_cast<AdlxResult (*)(unsigned long long, void**)>(GetProcAddress(library, "ADLXInitialize"));
    const auto terminate = reinterpret_cast<AdlxResult (*)()>(GetProcAddress(library, "ADLXTerminate"));
    if (!query || !initialize || !terminate) {
        std::printf("amdadlx64.dll lacks ADLXQueryFullVersion, ADLXInitialize or ADLXTerminate\n");
        return 1;
    }
    unsigned long long version = 0;
    void* system = nullptr;
    AdlxResult r = query(&version);
    if (r == 0) {
        r = initialize(version, &system);
    }
    std::printf("ADLX version 0x%llx, start: %d\n", version, r);
    if (r != 0 || !system) {
        return 1;
    }
    void* services = nullptr;
    void* services1 = nullptr;
    void* frames = nullptr;
    bool supported = false;
    bool enabled = false;
    r = call(system, 7, &services);                                         // IADLXSystem::Get3DSettingsServices
    if (r == 0 && services) {
        r = call(services, 2, L"IADLX3DSettingsServices1", &services1);     // QueryInterface
    }
    if (r == 0 && services1) {
        r = call(services1, 17, &frames);                                   // GetAMDFluidMotionFrames
    }
    if (r == 0 && frames) {
        r = call(frames, 3, &supported);                                    // IsSupported
    }
    if (r == 0 && frames) {
        r = call(frames, 4, &enabled);                                      // IsEnabled
    }
    std::printf("Fluid Motion Frames: answer %d, supported %s, on %s\n", r, supported ? "yes" : "no",
                enabled ? "yes" : "no");
    release(frames);
    release(services1);
    release(services);
    terminate();
    return r == 0 ? 0 : 1;
}
