// Does the driver on this PC read a one-channel texture in rows that is bound at an offset INSIDE one large piece of
// host memory it has taken over (as the program's pool is taken over as one heap), and are they the same bytes the
// processor writes there? Steps: 64 MiB of plain memory (VirtualAlloc), taken over whole (VK_EXT_external_memory_host)
// for each memory type both that memory and a linear R8 image accept; a buffer over all of it at offset 0 (as vkd3d's
// heap has one); linear R8 images of 3840 x 2160 and 1920 x 1080 bound at 64 KiB page offsets inside it; the processor
// writes a pattern there; the GPU copies each image into the same memory further up; the processor compares.
// Nothing of the game. No sparse, no capture/replay. Local tool, not in the repository.
#include <windows.h>
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstring>
#include <vector>

static FILE* g_out;
#define SAY(...) do { std::fprintf(g_out, __VA_ARGS__); std::fflush(g_out); std::printf(__VA_ARGS__); } while (0)

int main(int argc, char** argv) {
    g_out = std::fopen(argc > 1 ? argv[1] : "heap_image_probe.txt", "w");
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance inst;
    if (vkCreateInstance(&ici, nullptr, &inst)) { SAY("no instance\n"); return 1; }
    uint32_t n = 0;
    vkEnumeratePhysicalDevices(inst, &n, nullptr);
    std::vector<VkPhysicalDevice> pds(n);
    vkEnumeratePhysicalDevices(inst, &n, pds.data());
    VkPhysicalDevice pd = VK_NULL_HANDLE;
    for (auto p : pds) {
        VkPhysicalDeviceProperties pr;
        vkGetPhysicalDeviceProperties(p, &pr);
        if (pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU && !pd) {
            pd = p;
            SAY("device: %s, driver version 0x%x\n", pr.deviceName, pr.driverVersion);
        }
    }
    if (!pd) { SAY("no discrete device\n"); return 1; }
    VkPhysicalDeviceMemoryProperties mp;
    vkGetPhysicalDeviceMemoryProperties(pd, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; ++i)
        SAY("memory type %u: flags 0x%x, heap %u\n", i, mp.memoryTypes[i].propertyFlags, mp.memoryTypes[i].heapIndex);
    uint32_t qn = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, nullptr);
    std::vector<VkQueueFamilyProperties> qf(qn);
    vkGetPhysicalDeviceQueueFamilyProperties(pd, &qn, qf.data());
    uint32_t family = 0;
    while (family < qn && !(qf[family].queueFlags & VK_QUEUE_GRAPHICS_BIT)) ++family;
    float prio = 1;
    VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    q.queueFamilyIndex = family;
    q.queueCount = 1;
    q.pQueuePriorities = &prio;
    const char* exts[] = {"VK_EXT_external_memory_host"};
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.queueCreateInfoCount = 1;
    dci.pQueueCreateInfos = &q;
    dci.enabledExtensionCount = 1;
    dci.ppEnabledExtensionNames = exts;
    VkDevice dev;
    if (vkCreateDevice(pd, &dci, nullptr, &dev)) { SAY("no device\n"); return 1; }
    VkQueue queue;
    vkGetDeviceQueue(dev, family, 0, &queue);
    auto hostProps = (PFN_vkGetMemoryHostPointerPropertiesEXT)vkGetDeviceProcAddr(dev, "vkGetMemoryHostPointerPropertiesEXT");
    VkCommandPoolCreateInfo cpi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    cpi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    cpi.queueFamilyIndex = family;
    VkCommandPool pool;
    vkCreateCommandPool(dev, &cpi, nullptr, &pool);
    VkCommandBufferAllocateInfo cbi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    cbi.commandPool = pool;
    cbi.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbi.commandBufferCount = 1;
    VkCommandBuffer cb;
    vkAllocateCommandBuffers(dev, &cbi, &cb);
    VkFenceCreateInfo fci{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
    VkFence fence;
    vkCreateFence(dev, &fci, nullptr, &fence);

    const VkDeviceSize total = 64ull << 20;
    unsigned char* host = static_cast<unsigned char*>(VirtualAlloc(nullptr, total, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    VkMemoryHostPointerPropertiesEXT hp{VK_STRUCTURE_TYPE_MEMORY_HOST_POINTER_PROPERTIES_EXT};
    VkResult r = hostProps(dev, VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT, host, &hp);
    SAY("64 MiB of plain memory at %p: host memory types 0x%x (%d)\n", host, hp.memoryTypeBits, r);

    struct Shape { uint32_t w, h; VkDeviceSize at, copy_to; };
    const Shape shapes[] = {{3840, 2160, 7ull << 16, 32ull << 20}, {1920, 1080, 140ull << 16, 48ull << 20}};

    auto make_image = [&](const Shape& s, VkImage& img) {
        VkExternalMemoryImageCreateInfo emi{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO};
        emi.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT;
        VkImageCreateInfo ic{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, &emi};
        ic.imageType = VK_IMAGE_TYPE_2D;
        ic.format = VK_FORMAT_R8_UNORM;
        ic.extent = {s.w, s.h, 1};
        ic.mipLevels = 1;
        ic.arrayLayers = 1;
        ic.samples = VK_SAMPLE_COUNT_1_BIT;
        ic.tiling = VK_IMAGE_TILING_LINEAR;
        ic.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        ic.initialLayout = VK_IMAGE_LAYOUT_PREINITIALIZED;
        return vkCreateImage(dev, &ic, nullptr, &img);
    };

    uint32_t image_bits = ~0u;
    for (const Shape& s : shapes) {
        VkImage img;
        if (make_image(s, img)) { SAY("%u x %u linear image refused\n", s.w, s.h); return 1; }
        VkMemoryRequirements mr;
        vkGetImageMemoryRequirements(dev, img, &mr);
        image_bits &= mr.memoryTypeBits;
        vkDestroyImage(dev, img, nullptr);
    }
    const uint32_t both = hp.memoryTypeBits & image_bits;
    SAY("image memory types 0x%x, both 0x%x\n", image_bits, both);

    for (uint32_t type = 0; type < 32; ++type) {
        if (!(both & (1u << type))) continue;
        SAY("--- memory type %u (flags 0x%x)\n", type, mp.memoryTypes[type].propertyFlags);
        VkImportMemoryHostPointerInfoEXT imp{VK_STRUCTURE_TYPE_IMPORT_MEMORY_HOST_POINTER_INFO_EXT};
        imp.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT;
        imp.pHostPointer = host;
        VkMemoryAllocateInfo ai{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &imp};
        ai.allocationSize = total;
        ai.memoryTypeIndex = type;
        VkDeviceMemory dm;
        r = vkAllocateMemory(dev, &ai, nullptr, &dm);
        SAY("the whole 64 MiB taken over: %d\n", r);
        if (r) continue;
        VkExternalMemoryBufferCreateInfo ebi{VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_BUFFER_CREATE_INFO};
        ebi.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_HOST_ALLOCATION_BIT_EXT;
        VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, &ebi};
        bi.size = total;
        bi.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
        VkBuffer buffer;
        r = vkCreateBuffer(dev, &bi, nullptr, &buffer);
        VkMemoryRequirements br;
        vkGetBufferMemoryRequirements(dev, buffer, &br);
        r = (br.memoryTypeBits & (1u << type)) ? vkBindBufferMemory(dev, buffer, dm, 0) : VK_ERROR_UNKNOWN;
        SAY("a buffer over all of it at 0: %d (buffer types 0x%x)\n", r, br.memoryTypeBits);
        if (r) { vkDestroyBuffer(dev, buffer, nullptr); vkFreeMemory(dev, dm, nullptr); continue; }
        for (const Shape& s : shapes) {
            VkImage img;
            r = make_image(s, img);
            VkImageSubresource sr{VK_IMAGE_ASPECT_COLOR_BIT, 0, 0};
            VkSubresourceLayout lay;
            vkGetImageSubresourceLayout(dev, img, &sr, &lay);
            VkMemoryDedicatedRequirements ded{VK_STRUCTURE_TYPE_MEMORY_DEDICATED_REQUIREMENTS};
            VkMemoryRequirements2 mr2{VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2, &ded};
            VkImageMemoryRequirementsInfo2 ri{VK_STRUCTURE_TYPE_IMAGE_MEMORY_REQUIREMENTS_INFO_2};
            ri.image = img;
            vkGetImageMemoryRequirements2(dev, &ri, &mr2);
            SAY("%u x %u: rows of %llu bytes from %llu; needs %llu bytes, alignment %llu, types 0x%x, own memory %u/%u\n",
                s.w, s.h, lay.rowPitch, lay.offset, mr2.memoryRequirements.size, mr2.memoryRequirements.alignment,
                mr2.memoryRequirements.memoryTypeBits, ded.prefersDedicatedAllocation, ded.requiresDedicatedAllocation);
            VkBindImageMemoryInfo bind{VK_STRUCTURE_TYPE_BIND_IMAGE_MEMORY_INFO};
            bind.image = img;
            bind.memory = dm;
            bind.memoryOffset = s.at;
            r = vkBindImageMemory2(dev, 1, &bind);
            SAY("  bound inside the taken-over memory at offset 0x%llx (page %llu): %d\n", s.at, s.at >> 16, r);
            if (r) { vkDestroyImage(dev, img, nullptr); continue; }
            unsigned char* rows = host + s.at;
            for (uint32_t y = 0; y < s.h; ++y)
                for (uint32_t x = 0; x < s.w; ++x)
                    rows[static_cast<size_t>(y) * lay.rowPitch + x] = static_cast<unsigned char>(x * 7 + y * 13 + s.w);
            std::memset(host + s.copy_to, 0xCD, static_cast<size_t>(s.w) * s.h);
            vkResetCommandBuffer(cb, 0);
            VkCommandBufferBeginInfo bgi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            bgi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
            vkBeginCommandBuffer(cb, &bgi);
            VkImageMemoryBarrier ib{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
            ib.srcAccessMask = VK_ACCESS_HOST_WRITE_BIT;
            ib.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
            ib.oldLayout = VK_IMAGE_LAYOUT_PREINITIALIZED;
            ib.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
            ib.srcQueueFamilyIndex = ib.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            ib.image = img;
            ib.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
            vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_HOST_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr,
                                 1, &ib);
            VkBufferImageCopy region{};
            region.bufferOffset = s.copy_to;
            region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
            region.imageExtent = {s.w, s.h, 1};
            vkCmdCopyImageToBuffer(cb, img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buffer, 1, &region);
            VkBufferMemoryBarrier bb{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
            bb.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            bb.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
            bb.srcQueueFamilyIndex = bb.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            bb.buffer = buffer;
            bb.offset = s.copy_to;
            bb.size = static_cast<VkDeviceSize>(s.w) * s.h;
            vkCmdPipelineBarrier(cb, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 0, nullptr, 1, &bb, 0,
                                 nullptr);
            vkEndCommandBuffer(cb);
            VkSubmitInfo si{VK_STRUCTURE_TYPE_SUBMIT_INFO};
            si.commandBufferCount = 1;
            si.pCommandBuffers = &cb;
            vkResetFences(dev, 1, &fence);
            r = vkQueueSubmit(queue, 1, &si, fence);
            const VkResult w = r ? r : vkWaitForFences(dev, 1, &fence, VK_TRUE, 5000000000ull);
            size_t wrong = 0, first_wrong = ~size_t(0);
            const unsigned char* got = host + s.copy_to;
            for (uint32_t y = 0; y < s.h; ++y)
                for (uint32_t x = 0; x < s.w; ++x) {
                    const size_t i = static_cast<size_t>(y) * s.w + x;
                    if (got[i] != static_cast<unsigned char>(x * 7 + y * 13 + s.w)) {
                        if (first_wrong == ~size_t(0)) first_wrong = i;
                        ++wrong;
                    }
                }
            SAY("  the GPU copied the image into the same memory at 0x%llx: submit %d, wait %d; %zu of %zu bytes differ "
                "from what the processor wrote%s\n",
                s.copy_to, r, w, wrong, static_cast<size_t>(s.w) * s.h, wrong ? " (first differing byte noted)" : "");
            if (wrong) SAY("  first differing byte at %zu: 0x%02x\n", first_wrong, got[first_wrong]);
            vkDestroyImage(dev, img, nullptr);
        }
        vkDestroyBuffer(dev, buffer, nullptr);
        vkFreeMemory(dev, dm, nullptr);
    }
    vkDestroyFence(dev, fence, nullptr);
    vkDestroyCommandPool(dev, pool, nullptr);
    vkDestroyDevice(dev, nullptr);
    vkDestroyInstance(inst, nullptr);
    SAY("done\n");
    return 0;
}
