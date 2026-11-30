// Does the driver on this PC take memory someone else chose as the memory of a descriptor heap?
// Steps: plain CPU memory (VirtualAlloc, 64 KB aligned like the program's heaps); the driver writes a sampler
// descriptor straight into it (vkWriteSamplerDescriptorsEXT); the driver is asked to import that memory
// (VK_EXT_external_memory_host) as the memory of a buffer with descriptor-heap usage, and for its GPU address.
// No capture/replay feature is enabled. Nothing is drawn or dispatched.
#include <windows.h>
#include <vulkan/vulkan.h>
#include <cstdio>
#include <vector>

int main(int argc, char** argv) {
    FILE* out = std::fopen(argc > 1 ? argv[1] : "heap_probe.txt", "w");
    auto say = [&](const char* f, auto... a) { std::fprintf(out, f, a...); std::fflush(out); };
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance inst;
    if (vkCreateInstance(&ici, nullptr, &inst) != VK_SUCCESS) { say("no instance\n"); return 1; }
    uint32_t n = 0;
    vkEnumeratePhysicalDevices(inst, &n, nullptr);
    std::vector<VkPhysicalDevice> pds(n);
    vkEnumeratePhysicalDevices(inst, &n, pds.data());
    VkPhysicalDevice pd = VK_NULL_HANDLE;
    for (auto p : pds) {
        VkPhysicalDeviceProperties pr; vkGetPhysicalDeviceProperties(p, &pr);
        if (pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU && !pd) { pd = p; say("device: %s\n", pr.deviceName); }
    }
    if (!pd) { say("no discrete GPU\n"); return 1; }

    VkPhysicalDeviceDescriptorHeapFeaturesEXT heapf{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_FEATURES_EXT};
    heapf.descriptorHeap = VK_TRUE;
    VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &heapf};
    v12.bufferDeviceAddress = VK_TRUE;
    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueCount = 1; qci.pQueuePriorities = &prio;
    const char* ext[] = {"VK_EXT_descriptor_heap", "VK_EXT_external_memory_host", "VK_KHR_maintenance5"};
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &v12};
    dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = 3; dci.ppEnabledExtensionNames = ext;
    VkDevice dev;
    VkResult r = vkCreateDevice(pd, &dci, nullptr, &dev);
    say("device with descriptor heap + host memory import: %d\n", r);
    if (r != VK_SUCCESS) return 1;
    auto writeSamplers = (PFN_vkWriteSamplerDescriptorsEXT)vkGetDeviceProcAddr(dev, "vkWriteSamplerDescriptorsEXT");
    auto hostProps = (PFN_vkGetMemoryHostPointerPropertiesEXT)vkGetDeviceProcAddr(dev, "vkGetMemoryHostPointerPropertiesEXT");

    const size_t bytes = 1u << 20;
    unsigned char* mem = static_cast<unsigned char*>(VirtualAlloc(nullptr, bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    say("CPU memory: %p (%zu bytes, from VirtualAlloc)\n", (void*)mem, bytes);

    // 1. The driver writes a sampler descriptor straight into that memory, slot 3 (16 bytes a slot).
    VkSamplerCreateInfo s{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    s.magFilter = s.minFilter = VK_FILTER_LINEAR;
    s.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    s.addressModeU = s.addressModeV = s.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    s.maxLod = 12.0f;
    VkHostAddressRangeEXT slot{mem + 3 * 16, 16};
    r = writeSamplers(dev, 1, &s, &slot);
    say("1. driver writes a sampler into slot 3 of that memory: %d; slot 3 now:", r);
    for (int k = 0; k < 4; ++k) say(" %08x", reinterpret_cast<unsigned*>(mem + 48)[k]);
    say("\n");

    // 2. The driver imports that memory and makes it the memory of a descriptor-heap buffer.
    VkMemoryHostPointerPropertiesEXT hp{VK_STRUCTURE_TYPE_MEMORY_HOST_POINTER_PROPERTIES_EXT};
    r = hostProps(dev, VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT, mem, &hp);
    say("2a. memory types the driver can import this memory as: %d, bits 0x%x\n", r, hp.memoryTypeBits);
    VkExternalMemoryBufferCreateInfo ext_buf{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO};
    ext_buf.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT;
    VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, &ext_buf};
    bci.size = bytes;
    bci.usage = VK_BUFFER_USAGE_DESCRIPTOR_HEAP_BIT_EXT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
    VkBuffer buf;
    r = vkCreateBuffer(dev, &bci, nullptr, &buf);
    say("2b. buffer with descriptor-heap usage, for imported memory: %d\n", r);
    if (r != VK_SUCCESS) return 1;
    VkMemoryRequirements req;
    vkGetBufferMemoryRequirements(dev, buf, &req);
    say("2c. the buffer accepts memory types 0x%x, alignment %llu; both: 0x%x\n", req.memoryTypeBits,
        (unsigned long long)req.alignment, req.memoryTypeBits & hp.memoryTypeBits);
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(pd, &mp);
    uint32_t type = UINT32_MAX;
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i) {
        if ((req.memoryTypeBits & hp.memoryTypeBits) & (1u << i)) {
            say("    memory type %u: flags 0x%x, heap %u\n", i, mp.memoryTypes[i].propertyFlags, mp.memoryTypes[i].heapIndex);
            if (type == UINT32_MAX) type = i;
        }
    }
    if (type == UINT32_MAX) { say("2d. no memory type fits both\n"); return 0; }
    VkMemoryAllocateFlagsInfo flags{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};
    flags.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
    VkImportMemoryHostPointerInfoEXT imp{VK_STRUCTURE_TYPE_IMPORT_MEMORY_HOST_POINTER_INFO_EXT, &flags};
    imp.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT;
    imp.pHostPointer = mem;
    VkMemoryAllocateInfo mai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &imp};
    mai.allocationSize = bytes;
    mai.memoryTypeIndex = type;
    VkDeviceMemory dm;
    r = vkAllocateMemory(dev, &mai, nullptr, &dm);
    say("2d. driver imports the memory as type %u: %d\n", type, r);
    if (r != VK_SUCCESS) return 0;
    r = vkBindBufferMemory(dev, buf, dm, 0);
    say("2e. buffer bound to it: %d\n", r);
    VkBufferDeviceAddressInfo ai{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
    ai.buffer = buf;
    VkDeviceAddress va = vkGetBufferDeviceAddress(dev, &ai);
    say("2f. its GPU address: 0x%llx\n", (unsigned long long)va);
    say("    slot 3 after import:");
    for (int k = 0; k < 4; ++k) say(" %08x", reinterpret_cast<unsigned*>(mem + 48)[k]);
    say("\n");
    vkDestroyBuffer(dev, buf, nullptr);
    vkFreeMemory(dev, dm, nullptr);
    vkDestroyDevice(dev, nullptr);
    vkDestroyInstance(inst, nullptr);
    VirtualFree(mem, 0, MEM_RELEASE);
    say("done\n");
    std::fclose(out);
    return 0;
}
