// card_memory: which of the memory library's kinds of memory Windows' own Direct3D 12 opens for the graphics card, and
// whether the card then reads and writes the very bytes the program sees there (FINDINGS 2026-12-04, "which of the
// program's memory Windows' own Direct3D 12 opens for the card"). Outside the program: nothing of the game is loaded
// or read.
//
// The kinds are made the way weave/xmem.cpp makes them for the program: committed memory (read-write, write-combined,
// no-cache) from VirtualAlloc2 below 1 TiB; the physical pages' 256 MiB pagefile-backed sections; a range for pages (a
// placeholder whose 64 KiB steps are replaced by views of single pages), with read-write views and with no-access views
// (the form of the program's view for the graphics side only). Each is opened with Windows' own calls:
// OpenExistingHeapFromAddress1 (an address and a size; where it refuses, also OpenExistingHeapFromAddress, which takes
// the whole region) and, for a section, OpenExistingHeapFromFileMapping. Windows' debug layer is on (ExCorvus,
// 2026-12-04: "the debug layer is a good idea anyways"), and what it says about each call is printed with it.
// On a heap Windows opens, a buffer is placed at its start: the card copies out the bytes the processor wrote there, and
// copies other bytes in, which the processor then reads at the program's address and, where there is one, through a
// second view of the same memory.
//
//   card_memory.exe
//
// The folder D3D12 beside the program holds the Agility SDK's runtime (D3D12Core.dll) and its debug layer
// (d3d12SDKLayers.dll), both from the package Microsoft.Direct3D.D3D12 1.621.0 (docs/BUILD-AND-RUN.md). Needs the PC's
// graphics card and developer mode. Prints Windows' answers, which belong to the PC and its driver.
//
// Build (Visual Studio command prompt for x64): cl /std:c++17 /EHsc /O2 /W4 card_memory.cpp onecore.lib dxgi.lib
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <d3d12.h>
#include <d3d12sdklayers.h>
#include <dxgi1_6.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {

constexpr UINT kAgilityVersion = 621;
const GUID kD3D12SDKConfiguration = {0x7cda6aca, 0xa03e, 0x49c8, {0x94, 0x58, 0x03, 0x34, 0xd2, 0x0e, 0x07, 0xce}};
const GUID kD3D12Debug = {0xf2352aeb, 0xdd84, 0x49fe, {0xb9, 0x7b, 0xa9, 0xdc, 0xfd, 0xcc, 0x1b, 0x4f}};

constexpr std::uint64_t kPage = 0x10000;               // the program's page: 64 KiB
constexpr std::uint64_t kBytes = 4ull << 20;           // each kind of committed memory: 4 MiB
constexpr std::uint64_t kSlabBytes = 2ull << 30;       // the memory library's section of physical pages (2 GiB)
constexpr std::uint64_t kRangeSteps = 16;              // a range for pages: 16 steps of 64 KiB
constexpr std::uint64_t kLowest = 1ull << 32;          // the memory library's line: above 4 GiB ...
constexpr std::uint64_t kHighest = (1ull << 40) - 1;   // ... and below 1 TiB

ID3D12Device* g_device = nullptr;
ID3D12Device3* g_device3 = nullptr;
ID3D12Device13* g_device13 = nullptr;
ID3D12InfoQueue* g_info = nullptr;
ID3D12CommandQueue* g_queue = nullptr;
ID3D12CommandAllocator* g_allocator = nullptr;
ID3D12GraphicsCommandList* g_list = nullptr;
ID3D12Fence* g_fence = nullptr;
UINT64 g_fence_value = 0;
HANDLE g_event = nullptr;
ID3D12Resource* g_upload = nullptr;    // bytes the card copies in
ID3D12Resource* g_readback = nullptr;  // where the card copies bytes out to
bool g_lost = false;

void* below_the_line(std::uint64_t bytes, ULONG type, ULONG protect) {
    MEM_ADDRESS_REQUIREMENTS requirements{};
    requirements.LowestStartingAddress = reinterpret_cast<void*>(kLowest);
    requirements.HighestEndingAddress = reinterpret_cast<void*>(kHighest);
    MEM_EXTENDED_PARAMETER parameter{};
    parameter.Type = MemExtendedParameterAddressRequirements;
    parameter.Pointer = &requirements;
    return VirtualAlloc2(GetCurrentProcess(), nullptr, static_cast<SIZE_T>(bytes), type, protect, &parameter, 1);
}

const char* severity_name(D3D12_MESSAGE_SEVERITY severity) {
    switch (severity) {
    case D3D12_MESSAGE_SEVERITY_CORRUPTION: return "corruption";
    case D3D12_MESSAGE_SEVERITY_ERROR: return "error";
    case D3D12_MESSAGE_SEVERITY_WARNING: return "warning";
    case D3D12_MESSAGE_SEVERITY_INFO: return "info";
    default: return "message";
    }
}

// What the debug layer said since the last time, one line each.
void say_debug_layer() {
    if (!g_info) {
        return;
    }
    const UINT64 count = g_info->GetNumStoredMessages();
    for (UINT64 i = 0; i < count; ++i) {
        SIZE_T length = 0;
        if (g_info->GetMessage(i, nullptr, &length) != S_FALSE && length == 0) {
            continue;
        }
        std::vector<unsigned char> bytes(length);
        auto* message = reinterpret_cast<D3D12_MESSAGE*>(bytes.data());
        if (SUCCEEDED(g_info->GetMessage(i, message, &length))) {
            std::printf("      the debug layer (%s, id %d): %s\n", severity_name(message->Severity),
                        static_cast<int>(message->ID), message->pDescription);
        }
    }
    g_info->ClearStoredMessages();
}

bool wait_for_card() {
    ++g_fence_value;
    if (FAILED(g_queue->Signal(g_fence, g_fence_value))) {
        return false;
    }
    if (g_fence->GetCompletedValue() < g_fence_value) {
        g_fence->SetEventOnCompletion(g_fence_value, g_event);
        if (WaitForSingleObject(g_event, 20000) != WAIT_OBJECT_0) {
            return false;
        }
    }
    const HRESULT removed = g_device->GetDeviceRemovedReason();
    if (removed != S_OK) {
        std::printf("      THE DEVICE WAS LOST (0x%08lx)\n", static_cast<unsigned long>(removed));
        g_lost = true;
        return false;
    }
    return true;
}

bool copy_on_card(ID3D12Resource* to, ID3D12Resource* from, UINT64 bytes) {
    if (g_lost || FAILED(g_allocator->Reset()) || FAILED(g_list->Reset(g_allocator, nullptr))) {
        return false;
    }
    g_list->CopyBufferRegion(to, 0, from, 0, bytes);
    if (FAILED(g_list->Close())) {
        say_debug_layer();
        return false;
    }
    ID3D12CommandList* lists[] = {g_list};
    g_queue->ExecuteCommandLists(1, lists);
    const bool done = wait_for_card();
    say_debug_layer();
    return done;
}

ID3D12Resource* committed_buffer(D3D12_HEAP_TYPE type, UINT64 bytes, D3D12_RESOURCE_STATES state) {
    D3D12_HEAP_PROPERTIES heap{};
    heap.Type = type;
    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = bytes;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ID3D12Resource* buffer = nullptr;
    const HRESULT hr =
        g_device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr, IID_PPV_ARGS(&buffer));
    return SUCCEEDED(hr) ? buffer : nullptr;
}

std::uint32_t pattern(std::uint64_t i, std::uint32_t seed) {
    return static_cast<std::uint32_t>(i * 2654435761u) ^ seed;
}

void fill(void* at, std::uint64_t bytes, std::uint32_t seed) {
    auto* words = static_cast<std::uint32_t*>(at);
    for (std::uint64_t i = 0; i < bytes / 4; ++i) {
        words[i] = pattern(i, seed);
    }
}

std::uint64_t differing(const void* at, std::uint64_t bytes, std::uint32_t seed) {
    const auto* words = static_cast<const std::uint32_t*>(at);
    std::uint64_t count = 0;
    for (std::uint64_t i = 0; i < bytes / 4; ++i) {
        count += words[i] != pattern(i, seed) ? 1 : 0;
    }
    return count;
}

const char* pool_name(D3D12_MEMORY_POOL pool) {
    return pool == D3D12_MEMORY_POOL_L0 ? "L0 (system memory)" : pool == D3D12_MEMORY_POOL_L1 ? "L1 (the card's own)" : "unknown";
}

const char* page_property_name(D3D12_CPU_PAGE_PROPERTY property) {
    switch (property) {
    case D3D12_CPU_PAGE_PROPERTY_NOT_AVAILABLE: return "not available";
    case D3D12_CPU_PAGE_PROPERTY_WRITE_COMBINE: return "write-combine";
    case D3D12_CPU_PAGE_PROPERTY_WRITE_BACK: return "write-back";
    default: return "unknown";
    }
}

void exercise(ID3D12Resource* placed, std::uint64_t bytes, unsigned char* cpu, const unsigned char* second);

// On a heap Windows opened: a buffer at `place` in it, the card reads what the processor wrote at `cpu` (null: the
// processor has no access there) and writes bytes the processor reads at `cpu` and through `second` (or null).
void use_heap(ID3D12Heap* heap, std::uint64_t bytes, unsigned char* cpu, const unsigned char* second,
              std::uint64_t place = 0) {
    const D3D12_HEAP_DESC hd = heap->GetDesc();
    std::printf("      the heap: %llu bytes, type %d, processor pages %s, memory %s, flags 0x%x\n",
                static_cast<unsigned long long>(hd.SizeInBytes), static_cast<int>(hd.Properties.Type),
                page_property_name(hd.Properties.CPUPageProperty), pool_name(hd.Properties.MemoryPoolPreference),
                static_cast<unsigned>(hd.Flags));
    D3D12_RESOURCE_DESC desc{};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = bytes;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    if (hd.Flags & D3D12_HEAP_FLAG_SHARED_CROSS_ADAPTER) {
        desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_CROSS_ADAPTER;
    }
    ID3D12Resource* placed = nullptr;
    const HRESULT hr =
        g_device->CreatePlacedResource(heap, place, &desc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&placed));
    std::printf("      a buffer of %llu bytes placed at byte %llu of the heap: 0x%08lx\n",
                static_cast<unsigned long long>(bytes), static_cast<unsigned long long>(place),
                static_cast<unsigned long>(hr));
    say_debug_layer();
    if (FAILED(hr)) {
        return;
    }
    exercise(placed, bytes, cpu, second);
    placed->Release();
}

// The card reads what the processor wrote at `cpu` (null: the processor has no access there) out of `resource`, and
// writes bytes into it that the processor reads at `cpu` and through `second` (or null).
void exercise(ID3D12Resource* placed, std::uint64_t bytes, unsigned char* cpu, const unsigned char* second) {
    void* out = nullptr;
    void* in = nullptr;
    g_readback->Map(0, nullptr, &out);
    const D3D12_RANGE nothing_read{0, 0};
    g_upload->Map(0, &nothing_read, &in);
    if (cpu) {
        fill(cpu, bytes, 0xA5A5A5A5u);
        std::memset(out, 0, static_cast<size_t>(bytes));
        if (copy_on_card(g_readback, placed, bytes)) {
            const std::uint64_t wrong = differing(out, bytes, 0xA5A5A5A5u);
            std::printf("      the card reads what the processor wrote at the program's address: %s (%llu of %llu words "
                        "differ)\n",
                        wrong == 0 ? "yes" : "NO", static_cast<unsigned long long>(wrong),
                        static_cast<unsigned long long>(bytes / 4));
        } else {
            std::printf("      the card's copy out of the heap did not finish\n");
        }
    }
    fill(in, bytes, 0x3C3C3C3Cu);
    if (copy_on_card(placed, g_upload, bytes)) {
        if (cpu) {
            const std::uint64_t wrong = differing(cpu, bytes, 0x3C3C3C3Cu);
            std::printf("      the processor reads what the card wrote, at the program's address: %s (%llu words differ)\n",
                        wrong == 0 ? "yes" : "NO", static_cast<unsigned long long>(wrong));
        } else {
            std::memset(out, 0, static_cast<size_t>(bytes));
            if (copy_on_card(g_readback, placed, bytes)) {
                const std::uint64_t wrong = differing(out, bytes, 0x3C3C3C3Cu);
                std::printf("      the card reads back what it wrote (the processor has no access there): %s (%llu words "
                            "differ)\n",
                            wrong == 0 ? "yes" : "NO", static_cast<unsigned long long>(wrong));
            }
        }
        if (second) {
            const std::uint64_t wrong = differing(second, bytes, 0x3C3C3C3Cu);
            std::printf("      ... and through a second view of the same memory: %s (%llu words differ)\n",
                        wrong == 0 ? "yes" : "NO", static_cast<unsigned long long>(wrong));
        }
    } else {
        std::printf("      the card's copy into the heap did not finish\n");
    }
    const D3D12_RANGE nothing_written{0, 0};
    g_upload->Unmap(0, nullptr);
    g_readback->Unmap(0, &nothing_written);
}

// Opens [at, at + bytes) with OpenExistingHeapFromAddress1; where Windows refuses, asks OpenExistingHeapFromAddress
// (the whole region) too. The heap, or null.
ID3D12Heap* open_by_address(void* at, std::uint64_t bytes) {
    ID3D12Heap* heap = nullptr;
    HRESULT hr = g_device13->OpenExistingHeapFromAddress1(at, static_cast<SIZE_T>(bytes), IID_PPV_ARGS(&heap));
    std::printf("      OpenExistingHeapFromAddress1(%p, %llu bytes): 0x%08lx%s\n", at,
                static_cast<unsigned long long>(bytes), static_cast<unsigned long>(hr),
                SUCCEEDED(hr) ? " - opened" : " - refused");
    say_debug_layer();
    if (SUCCEEDED(hr)) {
        return heap;
    }
    hr = g_device3->OpenExistingHeapFromAddress(at, IID_PPV_ARGS(&heap));
    std::printf("      OpenExistingHeapFromAddress(%p), the whole region: 0x%08lx%s\n", at,
                static_cast<unsigned long>(hr), SUCCEEDED(hr) ? " - opened" : " - refused");
    say_debug_layer();
    return SUCCEEDED(hr) ? heap : nullptr;
}

void committed(const char* name, DWORD protect, std::uint64_t offset, std::uint64_t allocation_bytes) {
    std::printf("\n  %s\n", name);
    auto* base = static_cast<unsigned char*>(below_the_line(allocation_bytes, MEM_RESERVE | MEM_COMMIT, protect));
    if (!base) {
        std::printf("      Windows gave no such memory (error %lu)\n", GetLastError());
        return;
    }
    std::printf("      made at %p (%llu bytes, protection 0x%lx)\n", static_cast<void*>(base),
                static_cast<unsigned long long>(allocation_bytes), protect);
    if (ID3D12Heap* heap = open_by_address(base + offset, kBytes)) {
        use_heap(heap, kBytes, base + offset, nullptr);
        heap->Release();
    }
    VirtualFree(base, 0, MEM_RELEASE);
}

// A range for pages as the memory library makes one: a placeholder split into 64 KiB placeholders, each replaced by a
// view of one page of the section (page first + i at step i, or first + 15 - i when `reverse`) with the given access;
// `mapped` false leaves the placeholders.
unsigned char* range_for_pages(HANDLE section, DWORD access, bool mapped, std::uint64_t first = 0,
                               bool reverse = false) {
    auto* base = static_cast<unsigned char*>(
        below_the_line(kRangeSteps * kPage, MEM_RESERVE | MEM_RESERVE_PLACEHOLDER, PAGE_NOACCESS));
    if (!base) {
        std::printf("      Windows gave no placeholder (error %lu)\n", GetLastError());
        return nullptr;
    }
    if (!mapped) {
        return base;
    }
    for (std::uint64_t step = 0; step + 1 < kRangeSteps; ++step) {
        if (!VirtualFree(base + step * kPage, kPage, MEM_RELEASE | MEM_PRESERVE_PLACEHOLDER)) {
            std::printf("      the placeholder could not be split at step %llu (error %lu)\n",
                        static_cast<unsigned long long>(step), GetLastError());
            return nullptr;
        }
    }
    for (std::uint64_t step = 0; step < kRangeSteps; ++step) {
        const std::uint64_t page = first + (reverse ? kRangeSteps - 1 - step : step);
        if (!MapViewOfFile3(section, GetCurrentProcess(), base + step * kPage, page * kPage, kPage,
                            MEM_REPLACE_PLACEHOLDER, access, nullptr, 0)) {
            std::printf("      page %llu could not be mapped (error %lu)\n", static_cast<unsigned long long>(step),
                        GetLastError());
            return nullptr;
        }
    }
    return base;
}

void release_range(unsigned char* base, bool mapped) {
    if (!base) {
        return;
    }
    if (mapped) {
        for (std::uint64_t step = 0; step < kRangeSteps; ++step) {
            UnmapViewOfFile2(GetCurrentProcess(), base + step * kPage, 0);
        }
    } else {
        VirtualFree(base, 0, MEM_RELEASE);
    }
}

HANDLE new_section() {
    return CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, static_cast<DWORD>(kSlabBytes >> 32),
                              static_cast<DWORD>(kSlabBytes), nullptr);
}

bool start_device() {
    const HMODULE d3d12 = LoadLibraryExA("d3d12.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!d3d12) {
        std::printf("Windows' d3d12.dll was not loaded\n");
        return false;
    }
    auto get_interface = reinterpret_cast<PFN_D3D12_GET_INTERFACE>(GetProcAddress(d3d12, "D3D12GetInterface"));
    auto get_debug = reinterpret_cast<PFN_D3D12_GET_DEBUG_INTERFACE>(GetProcAddress(d3d12, "D3D12GetDebugInterface"));
    auto create_device = reinterpret_cast<PFN_D3D12_CREATE_DEVICE>(GetProcAddress(d3d12, "D3D12CreateDevice"));
    if (!get_interface || !get_debug || !create_device) {
        std::printf("Windows' d3d12.dll lacks a function this check needs\n");
        return false;
    }
    ID3D12SDKConfiguration* configuration = nullptr;
    HRESULT hr = get_interface(kD3D12SDKConfiguration, IID_PPV_ARGS(&configuration));
    if (SUCCEEDED(hr)) {
        hr = configuration->SetSDKVersion(kAgilityVersion, ".\\D3D12\\");
        configuration->Release();
    }
    std::printf("Windows' Direct3D 12, the Agility SDK's runtime %u in .\\D3D12\\: 0x%08lx\n", kAgilityVersion,
                static_cast<unsigned long>(hr));
    ID3D12Debug* debug = nullptr;
    hr = get_debug(IID_PPV_ARGS(&debug));
    std::printf("Windows' debug layer (D3D12GetDebugInterface): 0x%08lx\n", static_cast<unsigned long>(hr));
    if (FAILED(hr)) {
        hr = get_interface(kD3D12Debug, IID_PPV_ARGS(&debug));
        std::printf("Windows' debug layer (D3D12GetInterface, CLSID_D3D12Debug): 0x%08lx\n",
                    static_cast<unsigned long>(hr));
    }
    // Where Windows' global ways say a component is missing, the Agility SDK's own device factory, which ties the debug
    // layer and the device to the runtime in .\D3D12\.
    ID3D12DeviceFactory* device_factory = nullptr;
    if (FAILED(hr)) {
        ID3D12SDKConfiguration1* configuration1 = nullptr;
        HRESULT made = get_interface(kD3D12SDKConfiguration, IID_PPV_ARGS(&configuration1));
        if (SUCCEEDED(made)) {
            made = configuration1->CreateDeviceFactory(kAgilityVersion, ".\\D3D12\\", IID_PPV_ARGS(&device_factory));
            configuration1->Release();
        }
        std::printf("the Agility SDK's device factory for the runtime in .\\D3D12\\: 0x%08lx\n",
                    static_cast<unsigned long>(made));
        if (device_factory) {
            hr = device_factory->GetConfigurationInterface(kD3D12Debug, IID_PPV_ARGS(&debug));
            std::printf("Windows' debug layer (the device factory): 0x%08lx\n", static_cast<unsigned long>(hr));
        }
    }
    if (SUCCEEDED(hr)) {
        debug->EnableDebugLayer();
        debug->Release();
        std::printf("Windows' debug layer: on\n");
    }
    hr = device_factory ? device_factory->CreateDevice(nullptr, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&g_device))
                        : create_device(nullptr, D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&g_device));
    std::printf("the device%s: 0x%08lx\n", device_factory ? " (from the device factory)" : "",
                static_cast<unsigned long>(hr));
    if (FAILED(hr)) {
        return false;
    }
    // Which runtime Windows took: the one named above, or its own.
    wchar_t core[MAX_PATH] = L"(none loaded)";
    if (const HMODULE loaded = GetModuleHandleW(L"D3D12Core.dll")) {
        GetModuleFileNameW(loaded, core, MAX_PATH);
    }
    std::printf("the runtime in this process: %ls\n", core);
    g_device->QueryInterface(IID_PPV_ARGS(&g_info));
    g_device->QueryInterface(IID_PPV_ARGS(&g_device3));
    g_device->QueryInterface(IID_PPV_ARGS(&g_device13));
    if (!g_device3 || !g_device13) {
        std::printf("the device gives no ID3D12Device3 or ID3D12Device13\n");
        return false;
    }
    IDXGIFactory4* factory = nullptr;
    if (SUCCEEDED(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory)))) {
        IDXGIAdapter1* adapter = nullptr;
        if (SUCCEEDED(factory->EnumAdapterByLuid(g_device->GetAdapterLuid(), IID_PPV_ARGS(&adapter)))) {
            DXGI_ADAPTER_DESC1 desc{};
            adapter->GetDesc1(&desc);
            std::printf("the card: %ls\n", desc.Description);
            adapter->Release();
        }
        factory->Release();
    }

    D3D12_FEATURE_DATA_EXISTING_HEAPS existing{};
    hr = g_device->CheckFeatureSupport(D3D12_FEATURE_EXISTING_HEAPS, &existing, sizeof(existing));
    std::printf("heaps from existing memory (D3D12_FEATURE_EXISTING_HEAPS): %s (0x%08lx)\n",
                existing.Supported ? "yes" : "no", static_cast<unsigned long>(hr));
    D3D12_FEATURE_DATA_D3D12_OPTIONS16 options16{};
    hr = g_device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS16, &options16, sizeof(options16));
    std::printf("the card's own memory open to the processor (GPU upload heaps, AMD's Smart Access Memory): %s "
                "(0x%08lx)\n",
                options16.GPUUploadHeapSupported ? "yes" : "no", static_cast<unsigned long>(hr));
    D3D12_FEATURE_DATA_ARCHITECTURE1 architecture{};
    hr = g_device->CheckFeatureSupport(D3D12_FEATURE_ARCHITECTURE1, &architecture, sizeof(architecture));
    std::printf("one memory for processor and card (UMA): %s, cache-coherent: %s (0x%08lx)\n",
                architecture.UMA ? "yes" : "no", architecture.CacheCoherentUMA ? "yes" : "no",
                static_cast<unsigned long>(hr));
    say_debug_layer();

    D3D12_COMMAND_QUEUE_DESC queue{};
    queue.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    if (FAILED(g_device->CreateCommandQueue(&queue, IID_PPV_ARGS(&g_queue))) ||
        FAILED(g_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&g_allocator))) ||
        FAILED(g_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_allocator, nullptr,
                                           IID_PPV_ARGS(&g_list))) ||
        FAILED(g_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g_fence)))) {
        std::printf("the queue, list or fence was not made\n");
        say_debug_layer();
        return false;
    }
    g_list->Close();
    g_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    g_upload = committed_buffer(D3D12_HEAP_TYPE_UPLOAD, kBytes, D3D12_RESOURCE_STATE_GENERIC_READ);
    g_readback = committed_buffer(D3D12_HEAP_TYPE_READBACK, kBytes, D3D12_RESOURCE_STATE_COPY_DEST);
    say_debug_layer();
    return g_event && g_upload && g_readback;
}

}  // namespace

int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (!start_device()) {
        return 1;
    }

    std::printf("\nCommitted memory, as the memory library gives the program's committed regions:");
    committed("committed, read-write (0x4)", PAGE_READWRITE, 0, kBytes);
    if (!g_lost) committed("committed, read-write, write-combined (0x404)", PAGE_READWRITE | PAGE_WRITECOMBINE, 0, kBytes);
    if (!g_lost) committed("committed, read-write, no-cache (0x204)", PAGE_READWRITE | PAGE_NOCACHE, 0, kBytes);
    if (!g_lost) committed("a part inside committed memory (1 MiB in, of 8 MiB)", PAGE_READWRITE, 1ull << 20, 8ull << 20);

    std::printf("\nThe physical pages' section (2 GiB, pagefile-backed), as the memory library makes it:");
    HANDLE section = new_section();
    unsigned char* window = section ? static_cast<unsigned char*>(MapViewOfFile(section, FILE_MAP_WRITE, 0, 0, 0)) : nullptr;
    if (!section || !window) {
        std::printf("\n      the section or its view was not made (error %lu)\n", GetLastError());
        return 1;
    }
    if (!g_lost) {
        std::printf("\n  the section by its handle\n");
        auto* first_view = static_cast<unsigned char*>(MapViewOfFile(section, FILE_MAP_WRITE, 0, 0, 0));
        ID3D12Heap* heap = nullptr;
        const HRESULT hr = g_device3->OpenExistingHeapFromFileMapping(section, IID_PPV_ARGS(&heap));
        std::printf("      OpenExistingHeapFromFileMapping: 0x%08lx%s\n", static_cast<unsigned long>(hr),
                    SUCCEEDED(hr) ? " - opened" : " - refused");
        say_debug_layer();
        if (SUCCEEDED(hr)) {
            use_heap(heap, kBytes, first_view, window);
            if (!g_lost) {
                std::printf("      ... and at the section's end:\n");
                const std::uint64_t end_place = kSlabBytes - kBytes;
                use_heap(heap, kBytes, first_view + end_place, window + end_place, end_place);
            }
            heap->Release();
        }
        if (first_view) UnmapViewOfFile(first_view);
    }
    if (!g_lost) {
        std::printf("\n  the section's whole view, by address\n");
        auto* view = static_cast<unsigned char*>(MapViewOfFile(section, FILE_MAP_WRITE, 0, 0, 0));
        if (view) {
            if (ID3D12Heap* heap = open_by_address(view, kSlabBytes)) {
                use_heap(heap, kBytes, view, window);
                heap->Release();
            }
            UnmapViewOfFile(view);
        }
    }

    std::printf("\nA range for pages (16 steps of 64 KiB, each step its own view of one page of the section):");
    if (!g_lost) {
        std::printf("\n  the range, read-write views (the program's view for the processor)\n");
        unsigned char* range = range_for_pages(section, PAGE_READWRITE, true);
        if (range) {
            if (ID3D12Heap* heap = open_by_address(range, kRangeSteps * kPage)) {
                use_heap(heap, kRangeSteps * kPage, range, window);
                heap->Release();
            }
            if (!g_lost) {
                std::printf("\n  one step of that range (64 KiB, one view)\n");
                if (ID3D12Heap* heap = open_by_address(range, kPage)) {
                    use_heap(heap, kPage, range, window);
                    heap->Release();
                }
            }
        }
        release_range(range, true);
    }
    if (!g_lost) {
        // The weave's way on Windows' own runtime (weave/d3d12_xs.cpp, span_heap and device slot 74): the program's bytes
        // in a range for pages through the section that holds their pages, opened by its handle, at their place there.
        constexpr std::uint64_t kFirst = 100;
        std::printf("\n  the range (pages %llu to %llu of the section, in order), through the section that holds them, "
                    "opened by its handle\n",
                    static_cast<unsigned long long>(kFirst), static_cast<unsigned long long>(kFirst + kRangeSteps - 1));
        unsigned char* range = range_for_pages(section, PAGE_READWRITE, true, kFirst);
        if (range) {
            ID3D12Heap* heap = nullptr;
            const HRESULT hr = g_device3->OpenExistingHeapFromFileMapping(section, IID_PPV_ARGS(&heap));
            std::printf("      OpenExistingHeapFromFileMapping: 0x%08lx%s\n", static_cast<unsigned long>(hr),
                        SUCCEEDED(hr) ? " - opened" : " - refused");
            say_debug_layer();
            if (SUCCEEDED(hr)) {
                use_heap(heap, kRangeSteps * kPage, range, window + kFirst * kPage, kFirst * kPage);
                heap->Release();
            }
        }
        release_range(range, true);
    }
    // The weave's way for one buffer over pages that lie in the section in another order than at the program's
    // addresses (weave/d3d12_xs.cpp, device slot 133): a reserved buffer, each 64 KiB tile set to the page that holds it
    // (UpdateTileMappings onto the section's heap), asked with and without the cross-adapter flag.
    // With the flag first: without it, Windows' runtime removes the device at the tile mapping (0x887A0001, an invalid
    // call; FINDINGS 2026-12-04).
    for (const bool cross_adapter : {true, false}) {
        if (g_lost) {
            break;
        }
        constexpr std::uint64_t kFirst = 200;
        std::printf("\n  the range (pages %llu to %llu of the section, in reverse order), one reserved buffer over it with "
                    "its tiles set to the section's pages%s\n",
                    static_cast<unsigned long long>(kFirst), static_cast<unsigned long long>(kFirst + kRangeSteps - 1),
                    cross_adapter ? " (asked with the cross-adapter flag)" : "");
        unsigned char* range = range_for_pages(section, PAGE_READWRITE, true, kFirst, true);
        ID3D12Heap* heap = nullptr;
        if (range && SUCCEEDED(g_device3->OpenExistingHeapFromFileMapping(section, IID_PPV_ARGS(&heap)))) {
            D3D12_RESOURCE_DESC desc{};
            desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
            desc.Width = kRangeSteps * kPage;
            desc.Height = 1;
            desc.DepthOrArraySize = 1;
            desc.MipLevels = 1;
            desc.SampleDesc.Count = 1;
            desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
            desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS |
                         (cross_adapter ? D3D12_RESOURCE_FLAG_ALLOW_CROSS_ADAPTER : D3D12_RESOURCE_FLAG_NONE);
            ID3D12Resource* reserved = nullptr;
            const HRESULT hr =
                g_device->CreateReservedResource(&desc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&reserved));
            std::printf("      CreateReservedResource (%llu bytes): 0x%08lx\n",
                        static_cast<unsigned long long>(desc.Width), static_cast<unsigned long>(hr));
            say_debug_layer();
            if (SUCCEEDED(hr)) {
                D3D12_TILED_RESOURCE_COORDINATE where[kRangeSteps] = {};
                D3D12_TILE_REGION_SIZE sizes[kRangeSteps] = {};
                D3D12_TILE_RANGE_FLAGS flags[kRangeSteps] = {};
                UINT starts[kRangeSteps] = {};
                UINT counts[kRangeSteps] = {};
                for (std::uint64_t i = 0; i < kRangeSteps; ++i) {
                    where[i].X = static_cast<UINT>(i);
                    sizes[i].NumTiles = 1;
                    flags[i] = D3D12_TILE_RANGE_FLAG_NONE;
                    starts[i] = static_cast<UINT>(kFirst + kRangeSteps - 1 - i);
                    counts[i] = 1;
                }
                g_queue->UpdateTileMappings(reserved, static_cast<UINT>(kRangeSteps), where, sizes, heap,
                                            static_cast<UINT>(kRangeSteps), flags, starts, counts,
                                            D3D12_TILE_MAPPING_FLAG_NONE);
                const bool set = wait_for_card();
                std::printf("      its %llu tiles set to the section's pages in the program's order: %s\n",
                            static_cast<unsigned long long>(kRangeSteps), set ? "done" : "NOT done");
                say_debug_layer();
                if (set) {
                    exercise(reserved, kRangeSteps * kPage, range, nullptr);
                }
                reserved->Release();
            }
            heap->Release();
        }
        release_range(range, true);
    }
    if (!g_lost) {
        std::printf("\n  the range, no-access views (the form of the program's view for the graphics side only)\n");
        unsigned char* range = range_for_pages(section, PAGE_NOACCESS, true);
        if (range) {
            if (ID3D12Heap* heap = open_by_address(range, kRangeSteps * kPage)) {
                use_heap(heap, kRangeSteps * kPage, nullptr, window);
                heap->Release();
            }
        }
        release_range(range, true);
    }
    if (!g_lost) {
        std::printf("\n  a range for pages with no page mapped yet (only the placeholder)\n");
        unsigned char* range = range_for_pages(section, PAGE_READWRITE, false);
        if (range) {
            if (ID3D12Heap* heap = open_by_address(range, kRangeSteps * kPage)) {
                use_heap(heap, kRangeSteps * kPage, nullptr, nullptr);
                heap->Release();
            }
        }
        release_range(range, false);
    }

    UnmapViewOfFile(window);
    CloseHandle(section);
    std::printf("\n%s\n", g_lost ? "the check ended early: the device was lost" : "the check ran to its end");
    return g_lost ? 2 : 0;
}
