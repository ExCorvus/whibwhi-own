// Asks the graphics driver on this PC for its own machine code of a few small compute shaders
// (VK_AMD_shader_info), to compare the GPU's own instruction words with the program's. Read only; compiles, runs nothing.
#include <vulkan/vulkan.h>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

static std::vector<uint32_t> read_spv(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::vector<char> b((std::istreambuf_iterator<char>(f)), {});
    std::vector<uint32_t> w(b.size() / 4);
    std::memcpy(w.data(), b.data(), w.size() * 4);
    return w;
}

int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "gpu_probe <out.txt> <shader.spv>...\n"); return 2; }
    FILE* out = std::fopen(argv[1], "w");
    VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    app.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    ici.pApplicationInfo = &app;
    VkInstance inst;
    if (vkCreateInstance(&ici, nullptr, &inst) != VK_SUCCESS) { std::fprintf(out, "no instance\n"); return 1; }
    uint32_t n = 0;
    vkEnumeratePhysicalDevices(inst, &n, nullptr);
    std::vector<VkPhysicalDevice> pds(n);
    vkEnumeratePhysicalDevices(inst, &n, pds.data());
    VkPhysicalDevice pd = VK_NULL_HANDLE;
    for (auto p : pds) {
        VkPhysicalDeviceProperties pr; vkGetPhysicalDeviceProperties(p, &pr);
        std::fprintf(out, "device: %s (type %d, vendor 0x%x, id 0x%x)\n", pr.deviceName, pr.deviceType, pr.vendorID, pr.deviceID);
        if (pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU && pd == VK_NULL_HANDLE) pd = p;
    }
    if (!pd) { std::fprintf(out, "no discrete GPU\n"); return 1; }
    VkPhysicalDeviceDriverProperties drv{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES};
    VkPhysicalDeviceProperties2 p2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &drv};
    vkGetPhysicalDeviceProperties2(pd, &p2);
    std::fprintf(out, "used: %s, driver %s %s\n", p2.properties.deviceName, drv.driverName, drv.driverInfo);

    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
    qci.queueCount = 1; qci.pQueuePriorities = &prio; qci.queueFamilyIndex = 0;
    const char* ext[] = {"VK_AMD_shader_info"};
    VkDeviceCreateInfo dci{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
    dci.queueCreateInfoCount = 1; dci.pQueueCreateInfos = &qci;
    dci.enabledExtensionCount = 1; dci.ppEnabledExtensionNames = ext;
    VkDevice dev;
    VkResult r = vkCreateDevice(pd, &dci, nullptr, &dev);
    if (r != VK_SUCCESS) { std::fprintf(out, "device with VK_AMD_shader_info: %d\n", r); return 1; }
    auto getinfo = (PFN_vkGetShaderInfoAMD)vkGetDeviceProcAddr(dev, "vkGetShaderInfoAMD");

    VkDescriptorSetLayoutBinding b{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT};
    VkDescriptorSetLayoutCreateInfo dl{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    dl.bindingCount = 1; dl.pBindings = &b;
    VkDescriptorSetLayout dsl; vkCreateDescriptorSetLayout(dev, &dl, nullptr, &dsl);
    VkPipelineLayoutCreateInfo pl{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    pl.setLayoutCount = 1; pl.pSetLayouts = &dsl;
    VkPipelineLayout layout; vkCreatePipelineLayout(dev, &pl, nullptr, &layout);

    for (int i = 2; i < argc; ++i) {
        auto spv = read_spv(argv[i]);
        VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        sm.codeSize = spv.size() * 4; sm.pCode = spv.data();
        VkShaderModule mod; vkCreateShaderModule(dev, &sm, nullptr, &mod);
        VkComputePipelineCreateInfo cp{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        cp.stage = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_COMPUTE_BIT, mod, "main"};
        cp.layout = layout;
        VkPipeline pipe;
        r = vkCreateComputePipelines(dev, VK_NULL_HANDLE, 1, &cp, nullptr, &pipe);
        std::fprintf(out, "\n==== %s: pipeline %d\n", argv[i], r);
        if (r != VK_SUCCESS) continue;
        size_t sz = 0;
        r = getinfo(dev, pipe, VK_SHADER_STAGE_COMPUTE_BIT, VK_SHADER_INFO_TYPE_DISASSEMBLY_AMD, &sz, nullptr);
        std::string dis(sz, '\0');
        if (r == VK_SUCCESS) getinfo(dev, pipe, VK_SHADER_STAGE_COMPUTE_BIT, VK_SHADER_INFO_TYPE_DISASSEMBLY_AMD, &sz, dis.data());
        std::fprintf(out, "-- disassembly (%zu bytes, result %d):\n%s\n", sz, r, dis.c_str());
        sz = 0;
        r = getinfo(dev, pipe, VK_SHADER_STAGE_COMPUTE_BIT, VK_SHADER_INFO_TYPE_BINARY_AMD, &sz, nullptr);
        std::vector<uint8_t> bin(sz);
        if (r == VK_SUCCESS) getinfo(dev, pipe, VK_SHADER_STAGE_COMPUTE_BIT, VK_SHADER_INFO_TYPE_BINARY_AMD, &sz, bin.data());
        std::fprintf(out, "-- binary: %zu bytes, result %d, first bytes:", sz, r);
        for (size_t k = 0; k < sz && k < 16; ++k) std::fprintf(out, " %02x", bin[k]);
        std::fprintf(out, "\n");
        std::string binpath = std::string(argv[i]) + ".bin";
        if (FILE* bf = std::fopen(binpath.c_str(), "wb")) { std::fwrite(bin.data(), 1, sz, bf); std::fclose(bf); }
        vkDestroyPipeline(dev, pipe, nullptr);
        vkDestroyShaderModule(dev, mod, nullptr);
    }
    vkDestroyPipelineLayout(dev, layout, nullptr);
    vkDestroyDescriptorSetLayout(dev, dsl, nullptr);
    vkDestroyDevice(dev, nullptr);
    vkDestroyInstance(inst, nullptr);
    std::fclose(out);
    return 0;
}
