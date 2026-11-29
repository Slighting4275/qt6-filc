#include <vulkan/vulkan.h>

#include <stdio.h>

int main(void)
{
    uint32_t version = 0;
    VkResult result = vkEnumerateInstanceVersion(&version);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "vkEnumerateInstanceVersion returned %d\n", result);
        return 1;
    }

    uint32_t extension_count = 0;
    result = vkEnumerateInstanceExtensionProperties(NULL, &extension_count, NULL);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "vkEnumerateInstanceExtensionProperties returned %d\n", result);
        return 2;
    }

    printf("Vulkan loader API %u.%u.%u exposes %u instance extensions\n",
           VK_API_VERSION_MAJOR(version), VK_API_VERSION_MINOR(version),
           VK_API_VERSION_PATCH(version), extension_count);
    return version >= VK_API_VERSION_1_4 && extension_count > 0 ? 0 : 3;
}
