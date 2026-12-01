// The weave in the program's own process. See own_process.hpp.
#include "own_process.hpp"

#include "console.hpp"
#include "imports.hpp"
#include "own_log.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <string>

namespace whiwhi::weave {
namespace {

std::string lower(const char* text) {
    std::string out = text ? text : "";
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

void say(const std::string& line) {
    log_write(line.data(), line.size());
}

// GameInput (ExCorvus, 2026-11-27): the program names GameInput.dll (GameInputCreate). Windows' file of that name
// is the old in-box version; the current one, Microsoft GameInput 4.0 (GameInputRedist.dll, its service running),
// is the one that serves the controllers today and has the same function. The program's call goes to that one
// when it is installed, else to the one Windows connected.
using GameInputCreateFn = long(__stdcall*)(void**);
GameInputCreateFn g_windows_game_input = nullptr;

long __stdcall game_input_create(void** out) {
    static const GameInputCreateFn current = [] {
        const HMODULE redist = LoadLibraryExA("GameInputRedist.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        const auto fn = redist ? reinterpret_cast<GameInputCreateFn>(GetProcAddress(redist, "GameInputCreate")) : nullptr;
        char file[MAX_PATH * 2] = "?";
        if (redist) {
            GetModuleFileNameA(redist, file, sizeof(file));
        }
        say(fn ? std::string("[weave] GameInputCreate: answered by ") + file + "\n"
               : std::string("[weave] GameInputCreate: GameInputRedist.dll is not on this PC; Windows' own GameInput.dll "
                             "answers\n"));
        return fn ? fn : g_windows_game_input;
    }();
    return current ? current(out) : static_cast<long>(0x80004005L);
}

// FidelityFX (ExCorvus, 2026-12-01: "vulkan FSR"): the program's FidelityFX calls go to AMD's Vulkan FSR (its signed
// amd_fidelityfx_loader_vk.dll and amd_fidelityfx_upscaler_vk.dll from AMD's FSR SDK, beside the program), through the
// graphics library's border (d3d12_xs.dll, whiwhi_ffx_*), which hands FSR the Vulkan objects behind the PC's D3D12 ones
// in place of the Windows console's ones the program names. The driver's D3D12 FSR (amd_fidelityfx_dx12.dll in
// System32), the border's partner from 2026-12-01 morning, works only with AMD's own D3D12 driver and not with the
// port's device (FINDINGS 2026-12-01 "the driver's FSR and the port's device do not meet"). From 2026-12-01 night
// (ExCorvus: "the game and the weave both need to talk to the same FSR. think of it as their agent"; "the agent is our
// fsr"; "let's try") AMD's D3D12 FSR from the same kit (amd_fidelityfx_loader_dx12.dll and
// amd_fidelityfx_upscaler_dx12.dll) is the partner when it lies beside the program, before vkd3d. Only when one of
// the two loaders lies beside the program; otherwise the installation's own loader (amd_fidelityfx_loader_xbox.dll)
// answers, as Windows connected it.
void* fidelityfx_answer(const std::string& function) {
    if (function != "ffxCreateContext" && function != "ffxDestroyContext" && function != "ffxDispatch" &&
        function != "ffxQuery" && function != "ffxConfigure") {
        return nullptr;
    }
    char program[MAX_PATH] = {};
    const DWORD n = GetModuleFileNameA(nullptr, program, MAX_PATH);
    if (!n || n >= MAX_PATH) {
        return nullptr;
    }
    std::string folder(program, n);
    folder.erase(folder.find_last_of("\\/") + 1);
    if (GetFileAttributesA((folder + "amd_fidelityfx_loader_dx12.dll").c_str()) == INVALID_FILE_ATTRIBUTES &&
        GetFileAttributesA((folder + "amd_fidelityfx_loader_vk.dll").c_str()) == INVALID_FILE_ATTRIBUTES) {
        return nullptr;
    }
    const HMODULE graphics = GetModuleHandleA("d3d12_xs.dll");
    return graphics ? reinterpret_cast<void*>(GetProcAddress(graphics, ("whiwhi_ffx_" + function).c_str())) : nullptr;
}

void* answer_for(const std::string& library, const ImportedFunction& fn, void* connected_by_windows) {
    const std::string name = lower(library.c_str());
    if (name == "gameinput.dll" && (fn.by_ordinal ? fn.ordinal == 1 : fn.name == "GameInputCreate")) {
        g_windows_game_input = reinterpret_cast<GameInputCreateFn>(connected_by_windows);
        return reinterpret_cast<void*>(&game_input_create);
    }
    if (name == "amd_fidelityfx_loader_xbox.dll" && !fn.by_ordinal) {
        if (void* border = fidelityfx_answer(fn.name)) {
            return border;
        }
    }
    return weave_answer_in_own_process(library, fn);
}

} // namespace

void attach_to_own_program() {
    const HMODULE program = GetModuleHandleW(nullptr);
    auto* base = reinterpret_cast<std::uint8_t*>(program);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(
        base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);

    // The installation is where the program is. G:\ is answered from there, read-only (console.cpp).
    wchar_t self[MAX_PATH * 4] = {};
    const DWORD n = GetModuleFileNameW(program, self, static_cast<DWORD>(sizeof(self) / sizeof(self[0])));
    std::wstring folder(self, n);
    const std::size_t slash = folder.find_last_of(L"\\/");
    if (slash != std::wstring::npos) {
        folder.resize(slash);
    }
    set_hosted_image_base(program);
    set_package_root(folder);
    {
        char narrow[MAX_PATH * 4] = "?";
        WideCharToMultiByte(CP_UTF8, 0, folder.c_str(), -1, narrow, sizeof(narrow) - 1, nullptr, nullptr);
        say(std::string("[weave] the program is this process's own program; its package drive G:\\ is answered from ") +
            narrow + " (read-only)\n");
    }
    connect_allocation_hooks();

    // The screen in its own pixels. On the Windows console nothing stands between the program and the screen's
    // pixels; on a PC Windows scales for a process that has not said it counts in real pixels, and the program's
    // executable carries no such statement (it has no manifest). So the weave says it here, before any window
    // exists. (Measured 2026-11-29: without it the program's window over a 3840 x 2160 screen at 150 % scaling was
    // made 2560 x 1440. The boot tool says the same in its manifest.)
    if (SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) {
        say("[weave] Windows was told that this process counts in the screen's own pixels\n");
    } else {
        say("[weave] Windows did not take the statement about the screen's own pixels (error " +
            std::to_string(GetLastError()) + ")\n");
    }

    const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (!dir.VirtualAddress || !dir.Size) {
        say("[weave] the program has no import table; nothing attached\n");
        return;
    }
    std::size_t attached = 0;
    for (auto* d = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); d->Name; ++d) {
        const std::string library = reinterpret_cast<const char*>(base + d->Name);
        if (!d->OriginalFirstThunk) {
            say("[weave] " + library + ": its names are not kept in the table; left to Windows\n");
            continue;
        }
        const auto* names = reinterpret_cast<const IMAGE_THUNK_DATA64*>(base + d->OriginalFirstThunk);
        auto* slots = reinterpret_cast<IMAGE_THUNK_DATA64*>(base + d->FirstThunk);
        std::string line;
        std::size_t here = 0;
        for (std::size_t i = 0; names[i].u1.AddressOfData; ++i) {
            ImportedFunction fn;
            if (IMAGE_SNAP_BY_ORDINAL64(names[i].u1.Ordinal)) {
                fn.by_ordinal = true;
                fn.ordinal = static_cast<std::uint16_t>(IMAGE_ORDINAL64(names[i].u1.Ordinal));
            } else {
                fn.name = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names[i].u1.AddressOfData)->Name;
            }
            fn.slot_rva = static_cast<std::uint32_t>(reinterpret_cast<std::uint8_t*>(&slots[i]) - base);
            void* answer = answer_for(library, fn, reinterpret_cast<void*>(slots[i].u1.Function));
            if (!answer) {
                continue;
            }
            // The import address table: the table Windows itself has just filled. Only this one entry is written.
            DWORD old = 0;
            if (!VirtualProtect(&slots[i], sizeof(slots[i]), PAGE_READWRITE, &old)) {
                say("[weave] " + library + ": an entry of the import table could not be opened for writing; left to "
                                           "Windows\n");
                continue;
            }
            slots[i].u1.Function = reinterpret_cast<ULONGLONG>(answer);
            VirtualProtect(&slots[i], sizeof(slots[i]), old, &old);
            line += here ? ", " : " ";
            line += fn.by_ordinal ? "#" + std::to_string(fn.ordinal) : fn.name;
            ++here;
        }
        if (here) {
            say("[weave] " + library + ": " + std::to_string(here) + " answered by the weave:" + line + "\n");
            attached += here;
        }
    }
    say("[weave] attached in the program's import table: " + std::to_string(attached) + " entries\n");
}

} // namespace whiwhi::weave
