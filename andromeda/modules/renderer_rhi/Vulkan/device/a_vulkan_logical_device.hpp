#pragma once
#include <vulkan/vulkan.h>
#include "a_vulkan_physical_device.hpp"
namespace Andromeda {

    /**
     * @brief Creates the logical device for @p physicalDevice.
     * @details One queue per unique family in @p queueFamilyIndices, plus VK_KHR_swapchain and the
     *          Vulkan 1.3 features dynamicRendering and synchronization2 - exactly what
     *          rateDevice() required, so creation cannot fail for lack of them.
     *          Fetch the queues afterwards with vkGetDeviceQueue(); destroy with vkDestroyDevice().
     * @throws std::runtime_error If vkCreateDevice() fails.
     */
    VkDevice createLogicalDevice(VkPhysicalDevice physicalDevice, const QueueFamilyIndices& queueFamilyIndices);
}
