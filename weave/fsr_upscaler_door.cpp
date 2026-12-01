// The weave's thin file under the name AMD's D3D12 loader opens its upscaler by (amd_fidelityfx_upscaler_dx12.dll).
// ExCorvus, 2026-12-02: "our weave needs to translate from our loader into the game's fsr". The loader finds this file
// in the program's folder (AMD's ffx-api.md, "Effect DLL lookup") and calls the five public FidelityFX functions on it;
// each is handed to the graphics library (d3d12_xs.dll, whiwhi_up_*), which translates the call back into the Windows
// console's terms and hands it to the installation's own upscaler (amd_fidelityfx_upscaler_xbox.dll). No code of AMD's
// is in this file or behind it; only the public names are used.

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace {

template <typename F>
F graphics_fn(const char* name) {
    HMODULE graphics = GetModuleHandleA("d3d12_xs.dll");
    if (!graphics) {
        graphics = LoadLibraryA("d3d12_xs.dll");
    }
    return graphics ? reinterpret_cast<F>(GetProcAddress(graphics, name)) : nullptr;
}

}  // namespace

extern "C" __declspec(dllexport) unsigned int ffxCreateContext(void* context, void* desc, const void* callbacks) {
    using F = unsigned int (*)(void*, void*, const void*);
    static const F fn = graphics_fn<F>("whiwhi_up_ffxCreateContext");
    return fn ? fn(context, desc, callbacks) : 1u;
}

extern "C" __declspec(dllexport) unsigned int ffxDestroyContext(void* context, const void* callbacks) {
    using F = unsigned int (*)(void*, const void*);
    static const F fn = graphics_fn<F>("whiwhi_up_ffxDestroyContext");
    return fn ? fn(context, callbacks) : 1u;
}

extern "C" __declspec(dllexport) unsigned int ffxConfigure(void* context, const void* desc) {
    using F = unsigned int (*)(void*, const void*);
    static const F fn = graphics_fn<F>("whiwhi_up_ffxConfigure");
    return fn ? fn(context, desc) : 1u;
}

extern "C" __declspec(dllexport) unsigned int ffxQuery(void* context, void* desc) {
    using F = unsigned int (*)(void*, void*);
    static const F fn = graphics_fn<F>("whiwhi_up_ffxQuery");
    return fn ? fn(context, desc) : 1u;
}

extern "C" __declspec(dllexport) unsigned int ffxDispatch(void* context, const void* desc) {
    using F = unsigned int (*)(void*, const void*);
    static const F fn = graphics_fn<F>("whiwhi_up_ffxDispatch");
    return fn ? fn(context, desc) : 1u;
}
