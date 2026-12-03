// Can the driver on this PC read a one-channel texture laid out in rows straight from memory someone else chose?
// Steps: ask whether a linear R8 image can live on imported host memory; make such an image of the two sizes the
// program's video layers have; read its row layout; import VirtualAlloc'd memory and bind the image to it.
// Nothing is drawn. Local tool, not in the repository.
#include <windows.h>
#include <vulkan/vulkan.h>
#include <cstdio>
#include <vector>
int main() {
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO}; app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ici.pApplicationInfo = &app;
    VkInstance inst; if (vkCreateInstance(&ici, nullptr, &inst)) { std::printf("no instance\n"); return 1; }
    uint32_t n = 0; vkEnumeratePhysicalDevices(inst, &n, nullptr); std::vector<VkPhysicalDevice> pds(n);
    vkEnumeratePhysicalDevices(inst, &n, pds.data()); VkPhysicalDevice pd = VK_NULL_HANDLE;
    for (auto p : pds) { VkPhysicalDeviceProperties pr; vkGetPhysicalDeviceProperties(p, &pr);
        if (pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU && !pd) { pd = p; std::printf("device: %s\n", pr.deviceName); } }
    VkFormatProperties fp; vkGetPhysicalDeviceFormatProperties(pd, VK_FORMAT_R8_UNORM, &fp);
    std::printf("R8_UNORM linear tiling features 0x%x (sampled %d)\n", fp.linearTilingFeatures, !!(fp.linearTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT));
    VkPhysicalDeviceExternalImageFormatInfo ext{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_IMAGE_FORMAT_INFO};
    ext.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT;
    VkPhysicalDeviceImageFormatInfo2 fi{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_FORMAT_INFO_2, &ext};
    fi.format = VK_FORMAT_R8_UNORM; fi.type = VK_IMAGE_TYPE_2D; fi.tiling = VK_IMAGE_TILING_LINEAR;
    fi.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    VkExternalImageFormatProperties ep{VK_STRUCTURE_TYPE_EXTERNAL_IMAGE_FORMAT_PROPERTIES};
    VkImageFormatProperties2 ip{VK_STRUCTURE_TYPE_IMAGE_FORMAT_PROPERTIES_2, &ep};
    VkResult r = vkGetPhysicalDeviceImageFormatProperties2(pd, &fi, &ip);
    std::printf("linear R8 image on imported host memory: %d, max %u x %u, import features 0x%x\n", r,
                ip.imageFormatProperties.maxExtent.width, ip.imageFormatProperties.maxExtent.height,
                ep.externalMemoryProperties.externalMemoryFeatures);
    float prio = 1; VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO}; q.queueCount = 1; q.pQueuePriorities = &prio;
    const char* exts[] = {"VK_EXT_external_memory_host"};
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO}; dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &q;
    dci.enabledExtensionCount = 1; dci.ppEnabledExtensionNames = exts;
    VkDevice dev; if (vkCreateDevice(pd, &dci, nullptr, &dev)) { std::printf("no device\n"); return 1; }
    auto hostProps = (PFN_vkGetMemoryHostPointerPropertiesEXT)vkGetDeviceProcAddr(dev, "vkGetMemoryHostPointerPropertiesEXT");
    for (uint32_t size : {2048u, 1024u}) {
        VkExternalMemoryImageCreateInfo emi{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO};
        emi.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT;
        VkImageCreateInfo ic{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, &emi};
        ic.imageType = VK_IMAGE_TYPE_2D; ic.format = VK_FORMAT_R8_UNORM; ic.extent = {size, size, 1};
        ic.mipLevels = 1; ic.arrayLayers = 1; ic.samples = VK_SAMPLE_COUNT_1_BIT; ic.tiling = VK_IMAGE_TILING_LINEAR;
        ic.usage = fi.usage; ic.initialLayout = VK_IMAGE_LAYOUT_PREINITIALIZED;
        VkImage img; r = vkCreateImage(dev, &ic, nullptr, &img);
        std::printf("%u x %u linear image: %d", size, size, r);
        if (r) { std::printf("\n"); continue; }
        VkImageSubresource sr{VK_IMAGE_ASPECT_COLOR_BIT, 0, 0}; VkSubresourceLayout lay;
        vkGetImageSubresourceLayout(dev, img, &sr, &lay);
        VkMemoryRequirements mr; vkGetImageMemoryRequirements(dev, img, &mr);
        std::printf(", rows of %llu bytes, offset %llu, size %llu; needs %llu bytes, alignment %llu, types 0x%x",
                    lay.rowPitch, lay.offset, lay.size, mr.size, mr.alignment, mr.memoryTypeBits);
        const size_t bytes = (mr.size + 0xffff) & ~size_t(0xffff);
        void* mem = VirtualAlloc(nullptr, bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        VkMemoryHostPointerPropertiesEXT hp{VK_STRUCTURE_TYPE_MEMORY_HOST_POINTER_PROPERTIES_EXT};
        hostProps(dev, VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT, mem, &hp);
        uint32_t both = hp.memoryTypeBits & mr.memoryTypeBits, type = 0; while (both && !(both & (1u << type))) ++type;
        std::printf("; host memory types 0x%x, both 0x%x", hp.memoryTypeBits, both);
        if (both) {
            VkImportMemoryHostPointerInfoEXT imp{VK_STRUCTURE_TYPE_IMPORT_MEMORY_HOST_POINTER_INFO_EXT};
            imp.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT; imp.pHostPointer = mem;
            VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &imp}; ai.allocationSize = bytes; ai.memoryTypeIndex = type;
            VkDeviceMemory dm; r = vkAllocateMemory(dev, &ai, nullptr, &dm);
            std::printf("; imported (type %u): %d", type, r);
            if (!r) { r = vkBindImageMemory(dev, img, dm, 0); std::printf("; image bound to it: %d", r); }
        }
        std::printf("\n");
    }
    return 0;
}
