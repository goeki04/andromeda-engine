#pragma once

#include <vulkan/vulkan.h>
#include <vector>
#include "a_primitives.hpp"

namespace Andromeda {
    /** @brief The Vulkan version the engine targets; the instance and the VMA allocator both use it. */
    constexpr u32 kVulkanApiVersion = VK_API_VERSION_1_4;
    constexpr const char* kValidationLayer = "VK_LAYER_KHRONOS_validation";

    std::vector<VkExtensionProperties> getAvailableExtensions();

    bool isExtensionAvailable(const std::vector<VkExtensionProperties>& extensions, const char* extensionName);

    std::vector<const char*> getRequiredExtensions();

    std::vector<const char*> getEnabledLayers();

    VkInstance createVulkanInstance();
}