// Which host memory the graphics driver takes over (VK_EXT_external_memory_host), by where it lies and how the range
// sits on Windows' allocations. Written after the port start of 2026-12-01 15:17, when the driver refused to take over
// the program's memory placed below 1 TiB (VK_ERROR_INVALID_EXTERNAL_HANDLE, ranges of 256 MiB + 64 KiB) and then timed
// out (FINDINGS "DRIVER TIMEOUT"); ExCorvus: "yes your recommendation".
//
// Only asks: each case allocates memory from Windows, asks the driver which memory types may take it
// (vkGetMemoryHostPointerPropertiesEXT) and whether it takes it over (vkAllocateMemory with the host pointer), and
// frees it again. Nothing is submitted to the graphics card. No game data, no weave library - a standalone tool.
// Usage: vkhost_import_probe
#include <vulkan/vulkan.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define NTDDI_VERSION 0x0A000007
#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace {

constexpr std::uint64_t kMiB = 1024ull * 1024;
constexpr std::uint64_t kPiece = 256 * kMiB;
constexpr std::uint64_t kStep = 64 * 1024;
constexpr std::uint64_t kLine = 1ull << 40;

VkDevice g_device = VK_NULL_HANDLE;
VkPhysicalDeviceMemoryProperties g_memory{};
PFN_vkGetMemoryHostPointerPropertiesEXT g_properties = nullptr;
std::uint32_t g_ok = 0, g_refused = 0;

void* allocate(std::uint64_t bytes, bool below, void* at = nullptr) {
    if (at) {
        return VirtualAlloc(at, static_cast<SIZE_T>(bytes), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    }
    if (!below) {
        return VirtualAlloc(nullptr, static_cast<SIZE_T>(bytes), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    }
    MEM_ADDRESS_REQUIREMENTS requirements{};
    requirements.HighestEndingAddress = reinterpret_cast<void*>(kLine - 1);
    MEM_EXTENDED_PARAMETER parameter{};
    parameter.Type = MemExtendedParameterAddressRequirements;
    parameter.Pointer = &requirements;
    return VirtualAlloc2(GetCurrentProcess(), nullptr, static_cast<SIZE_T>(bytes), MEM_RESERVE | MEM_COMMIT,
                         PAGE_READWRITE, &parameter, 1);
}

// Asks the driver about [pointer, pointer + bytes): the memory types it names for the pointer, and for each of them
// whether it takes the range over.
void ask(const char* what, void* pointer, std::uint64_t bytes) {
    VkMemoryHostPointerPropertiesEXT properties{};
    properties.sType = VK_STRUCTURE_TYPE_MEMORY_HOST_POINTER_PROPERTIES_EXT;
    const VkResult named = g_properties(g_device, VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT, pointer,
                                        &properties);
    std::printf("%-62s at %p, %llu MiB + %llu KiB: types named 0x%x (%d)", what, pointer,
                static_cast<unsigned long long>(bytes / kMiB), static_cast<unsigned long long>((bytes % kMiB) / 1024),
                properties.memoryTypeBits, static_cast<int>(named));
    for (std::uint32_t type = 0; type < g_memory.memoryTypeCount; ++type) {
        if (!(properties.memoryTypeBits & (1u << type))) {
            continue;
        }
        VkImportMemoryHostPointerInfoEXT import{};
        import.sType = VK_STRUCTURE_TYPE_IMPORT_MEMORY_HOST_POINTER_INFO_EXT;
        import.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT;
        import.pHostPointer = pointer;
        VkMemoryAllocateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        info.pNext = &import;
        info.allocationSize = bytes;
        info.memoryTypeIndex = type;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        const VkResult r = vkAllocateMemory(g_device, &info, nullptr, &memory);
        std::printf("; type %u %s (%d)", type, r == VK_SUCCESS ? "TAKEN" : "refused", static_cast<int>(r));
        if (r == VK_SUCCESS) {
            ++g_ok;
            vkFreeMemory(g_device, memory, nullptr);
        } else {
            ++g_refused;
        }
    }
    std::printf("\n");
}

// The second round (ExCorvus: "yes"): the refused ranges of 15:17 lay inside one committed allocation of over a GiB,
// write-combined (protect 0x404), 64 KiB apart and overlapping. So: write-combined memory taken over alone, and two
// overlapping ranges taken over one after the other (the first kept), in write-combined and in plain memory.
void* allocate_protected(std::uint64_t bytes, bool below, ULONG protect) {
    MEM_ADDRESS_REQUIREMENTS requirements{};
    requirements.HighestEndingAddress = reinterpret_cast<void*>(kLine - 1);
    MEM_EXTENDED_PARAMETER parameter{};
    parameter.Type = MemExtendedParameterAddressRequirements;
    parameter.Pointer = &requirements;
    return VirtualAlloc2(GetCurrentProcess(), nullptr, static_cast<SIZE_T>(bytes), MEM_RESERVE | MEM_COMMIT, protect,
                         below ? &parameter : nullptr, below ? 1 : 0);
}

// Takes the range over with the first memory type the driver names for it; the memory, or none.
VkDeviceMemory take(void* pointer, std::uint64_t bytes, VkResult& r) {
    VkMemoryHostPointerPropertiesEXT properties{};
    properties.sType = VK_STRUCTURE_TYPE_MEMORY_HOST_POINTER_PROPERTIES_EXT;
    g_properties(g_device, VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT, pointer, &properties);
    r = VK_ERROR_UNKNOWN;
    for (std::uint32_t type = 0; type < g_memory.memoryTypeCount; ++type) {
        if (!(properties.memoryTypeBits & (1u << type))) {
            continue;
        }
        VkImportMemoryHostPointerInfoEXT import{};
        import.sType = VK_STRUCTURE_TYPE_IMPORT_MEMORY_HOST_POINTER_INFO_EXT;
        import.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT;
        import.pHostPointer = pointer;
        VkMemoryAllocateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        info.pNext = &import;
        info.allocationSize = bytes;
        info.memoryTypeIndex = type;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        r = vkAllocateMemory(g_device, &info, nullptr, &memory);
        if (r == VK_SUCCESS) {
            ++g_ok;
            return memory;
        }
        ++g_refused;
    }
    return VK_NULL_HANDLE;
}

void second_round(bool below) {
    const char* where = below ? "below 1 TiB" : "where Windows places it";
    constexpr std::uint64_t kWhole = 1280 * kMiB;
    constexpr std::uint64_t kAt = 0x1BB70000;  // where in its allocation the first refused range of 15:17 lay
    for (const ULONG protect : {static_cast<ULONG>(PAGE_READWRITE | PAGE_WRITECOMBINE), static_cast<ULONG>(PAGE_READWRITE)}) {
        const char* kind = protect & PAGE_WRITECOMBINE ? "write-combined" : "plain";
        char* whole = static_cast<char*>(allocate_protected(kWhole, below, protect));
        if (!whole) {
            std::printf("%s, %s: Windows gave no memory (%lu)\n", where, kind, GetLastError());
            continue;
        }
        VkResult r = VK_SUCCESS;
        VkDeviceMemory one = take(whole + kAt, kPiece + kStep, r);
        std::printf("5. %-14s 256 MiB + 64 KiB from inside 1.25 GiB (%s) at %p: %s (%d)\n", kind, where, whole + kAt,
                    one ? "TAKEN" : "refused", static_cast<int>(r));
        VkResult r2 = VK_SUCCESS;
        VkDeviceMemory two = take(whole + kAt - kStep, kPiece + kStep, r2);
        std::printf("6. %-14s the same, 64 KiB earlier, the first still taken (%s): %s (%d)\n", kind, where,
                    two ? "TAKEN" : "refused", static_cast<int>(r2));
        if (one) vkFreeMemory(g_device, one, nullptr);
        if (two) vkFreeMemory(g_device, two, nullptr);
        VkResult r3 = VK_SUCCESS;
        VkDeviceMemory three = take(whole + kAt - kStep, kPiece + kStep, r3);
        std::printf("7. %-14s that second range again, alone (%s): %s (%d)\n", kind, where,
                    three ? "TAKEN" : "refused", static_cast<int>(r3));
        if (three) vkFreeMemory(g_device, three, nullptr);
        VirtualFree(whole, 0, MEM_RELEASE);
    }
}

// The third round (ExCorvus: "let's try it"): the pile-up of 15:17 - 64 ranges of 256 MiB + 64 KiB, each 64 KiB
// further along inside one write-combined allocation, each kept taken over. How many the driver takes before it
// refuses one, high and low.
void third_round(bool below) {
    const char* where = below ? "below 1 TiB" : "where Windows places it";
    constexpr std::uint64_t kWhole = 1280 * kMiB;
    constexpr std::uint64_t kAt = 0x1BB70000;
    constexpr int kRanges = 64;
    char* whole = static_cast<char*>(allocate_protected(kWhole, below, PAGE_READWRITE | PAGE_WRITECOMBINE));
    if (!whole) {
        std::printf("8. %s: Windows gave no memory (%lu)\n", where, GetLastError());
        return;
    }
    std::vector<VkDeviceMemory> kept;
    int first_refused = -1;
    VkResult refused_with = VK_SUCCESS;
    for (int i = 0; i < kRanges; ++i) {
        VkResult r = VK_SUCCESS;
        VkDeviceMemory memory = take(whole + kAt + static_cast<std::uint64_t>(i) * kStep, kPiece + kStep, r);
        if (memory) {
            kept.push_back(memory);
        } else if (first_refused < 0) {
            first_refused = i;
            refused_with = r;
        }
    }
    std::printf("8. 64 overlapping ranges of 256 MiB + 64 KiB, 64 KiB apart, kept (%s): %zu taken", where, kept.size());
    if (first_refused >= 0) {
        std::printf(", the first refused was number %d (%d)", first_refused + 1, static_cast<int>(refused_with));
    }
    std::printf("\n");
    for (VkDeviceMemory memory : kept) {
        vkFreeMemory(g_device, memory, nullptr);
    }
    VirtualFree(whole, 0, MEM_RELEASE);
}

void cases(bool below) {
    const char* where = below ? "below 1 TiB" : "where Windows places it";
    char what[96];
    // 1. one piece, exactly.
    void* one = allocate(kPiece, below);
    if (!one) {
        std::printf("%s: Windows gave no memory\n", where);
        return;
    }
    std::snprintf(what, sizeof(what), "1. one piece, exactly (%s)", where);
    ask(what, one, kPiece);
    // 2. the same piece and 64 KiB past its end.
    std::snprintf(what, sizeof(what), "2. one piece and 64 KiB past its end (%s)", where);
    ask(what, one, kPiece + kStep);
    VirtualFree(one, 0, MEM_RELEASE);
    // 3. two pieces side by side, a range from the middle of the first into the second.
    void* first = allocate(2 * kPiece, below);
    if (first) {
        VirtualFree(first, 0, MEM_RELEASE);  // a free place of two pieces; the two are made in it, side by side
        void* a = allocate(kPiece, below, first);
        void* b = a ? allocate(kPiece, below, static_cast<char*>(first) + kPiece) : nullptr;
        if (a && b) {
            std::snprintf(what, sizeof(what), "3. across two pieces side by side (%s)", where);
            ask(what, static_cast<char*>(a) + kPiece / 2, kPiece / 2 + kStep);
            std::snprintf(what, sizeof(what), "4. the second of them alone (%s)", where);
            ask(what, b, kPiece);
        } else {
            std::printf("%s: the two pieces could not be made side by side\n", where);
        }
        if (a) VirtualFree(a, 0, MEM_RELEASE);
        if (b) VirtualFree(b, 0, MEM_RELEASE);
    }
}

}  // namespace

int main() {
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.apiVersion = VK_API_VERSION_1_1;
    VkInstanceCreateInfo ici{};
    ici.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    ici.pApplicationInfo = &app;
    VkInstance instance = VK_NULL_HANDLE;
    if (vkCreateInstance(&ici, nullptr, &instance) != VK_SUCCESS) {
        std::printf("no Vulkan instance\n");
        return 1;
    }
    std::uint32_t count = 0;
    vkEnumeratePhysicalDevices(instance, &count, nullptr);
    std::vector<VkPhysicalDevice> gpus(count);
    vkEnumeratePhysicalDevices(instance, &count, gpus.data());
    if (!count) {
        std::printf("no Vulkan device\n");
        return 1;
    }
    VkPhysicalDevice gpu = gpus[0];
    VkPhysicalDeviceProperties props{};
    vkGetPhysicalDeviceProperties(gpu, &props);
    vkGetPhysicalDeviceMemoryProperties(gpu, &g_memory);
    VkPhysicalDeviceExternalMemoryHostPropertiesEXT host{};
    host.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_MEMORY_HOST_PROPERTIES_EXT;
    VkPhysicalDeviceProperties2 props2{};
    props2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
    props2.pNext = &host;
    vkGetPhysicalDeviceProperties2(gpu, &props2);
    std::printf("device: %s, driver version 0x%x; host pointers aligned to %llu bytes\n", props.deviceName,
                props.driverVersion, static_cast<unsigned long long>(host.minImportedHostPointerAlignment));

    const char* wanted[] = {VK_EXT_EXTERNAL_MEMORY_HOST_EXTENSION_NAME};
    float priority = 1.0f;
    VkDeviceQueueCreateInfo qci{};
    qci.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    qci.queueCount = 1;
    qci.pQueuePriorities = &priority;
    VkDeviceCreateInfo dci{};
    dci.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = 1;
    dci.ppEnabledExtensionNames = wanted;
    if (vkCreateDevice(gpu, &dci, nullptr, &g_device) != VK_SUCCESS) {
        std::printf("no device with VK_EXT_external_memory_host\n");
        return 1;
    }
    g_properties = reinterpret_cast<PFN_vkGetMemoryHostPointerPropertiesEXT>(
        vkGetDeviceProcAddr(g_device, "vkGetMemoryHostPointerPropertiesEXT"));
    if (!g_properties) {
        std::printf("no vkGetMemoryHostPointerPropertiesEXT\n");
        return 1;
    }
    cases(false);
    cases(true);
    second_round(false);
    second_round(true);
    third_round(false);
    third_round(true);
    std::printf("taken %u, refused %u\n", g_ok, g_refused);
    vkDestroyDevice(g_device, nullptr);
    vkDestroyInstance(instance, nullptr);
    return 0;
}
