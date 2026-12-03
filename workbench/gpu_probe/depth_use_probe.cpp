// Asks the driver only: which uses does it allow on depth formats? No image is made, nothing is drawn.
#include <windows.h>
#include <vulkan/vulkan.h>
#include <cstdio>
#include <vector>
int main() {
    VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO}; ai.apiVersion = VK_API_VERSION_1_3;
    VkInstanceCreateInfo ici{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO}; ici.pApplicationInfo = &ai;
    VkInstance inst; if (vkCreateInstance(&ici, nullptr, &inst)) { std::printf("no instance\n"); return 1; }
    uint32_t n = 0; vkEnumeratePhysicalDevices(inst, &n, nullptr); std::vector<VkPhysicalDevice> pds(n);
    vkEnumeratePhysicalDevices(inst, &n, pds.data()); VkPhysicalDevice pd = VK_NULL_HANDLE;
    for (auto p : pds) { VkPhysicalDeviceProperties pr; vkGetPhysicalDeviceProperties(p, &pr);
        if (pr.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU && !pd) { pd = p; std::printf("device: %s\n", pr.deviceName); } }
    if (!pd) { std::printf("no discrete device\n"); return 1; }
    struct F { VkFormat f; const char* name; } fs[] = {
        {VK_FORMAT_D16_UNORM, "D16_UNORM"}, {VK_FORMAT_D32_SFLOAT, "D32_SFLOAT"},
        {VK_FORMAT_D24_UNORM_S8_UINT, "D24_UNORM_S8_UINT"}, {VK_FORMAT_D32_SFLOAT_S8_UINT, "D32_SFLOAT_S8_UINT"},
        {VK_FORMAT_R16_UNORM, "R16_UNORM (colour, for comparison)"}};
    for (auto& f : fs) {
        VkFormatProperties fp{}; vkGetPhysicalDeviceFormatProperties(pd, f.f, &fp);
        std::printf("%s: listed features 0x%08x: depth target %s, sampled %s, storage image %s\n", f.name,
                    fp.optimalTilingFeatures,
                    (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) ? "yes" : "no",
                    (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT) ? "yes" : "no",
                    (fp.optimalTilingFeatures & VK_FORMAT_FEATURE_STORAGE_IMAGE_BIT) ? "yes" : "no");
        struct U { VkImageUsageFlags u; const char* name; } us[] = {
            {VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, "depth target + sampled"},
            {VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT,
             "depth target + sampled + storage"},
            {VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT, "sampled + storage"}};
        for (auto& u : us) {
            VkImageFormatProperties ip{};
            VkResult r = vkGetPhysicalDeviceImageFormatProperties(pd, f.f, VK_IMAGE_TYPE_2D, VK_IMAGE_TILING_OPTIMAL,
                                                                  u.u, VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT, &ip);
            std::printf("    a 2D picture with six faces, %s: %s (%d)\n", u.name, r == VK_SUCCESS ? "the driver says yes" : "the driver says NO", (int)r);
        }
    }
    vkDestroyInstance(inst, nullptr); return 0;
}
