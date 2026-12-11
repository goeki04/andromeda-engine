#include "a_vulkan_logical_device.hpp"
#include <array>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>
#include "a_primitives.hpp"
namespace Andromeda {

    VkDevice createLogicalDevice(VkPhysicalDevice physicalDevice, const QueueFamilyIndices& queueFamilyIndices) {
        // graphics, present and compute are usually the same family; Vulkan forbids requesting one
        // family twice, so the set keeps each index only once.
        std::set<u32> uniqueQueueFamilies;
        uniqueQueueFamilies.insert(queueFamilyIndices.graphics.value());
        uniqueQueueFamilies.insert(queueFamilyIndices.present.value());
        uniqueQueueFamilies.insert(queueFamilyIndices.compute.value());

        // Outside the loop: pQueuePriorities must still point to it when vkCreateDevice() runs.
        const float queuePriority = 1.0f;
        std::vector<VkDeviceQueueCreateInfo> queueCreateInfos;
        for (u32 queueFamily : uniqueQueueFamilies) {
            VkDeviceQueueCreateInfo queueCreateInfo{};
            queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
            queueCreateInfo.queueFamilyIndex = queueFamily;
            queueCreateInfo.queueCount = 1;
            queueCreateInfo.pQueuePriorities = &queuePriority;
            queueCreateInfos.push_back(queueCreateInfo);
        }

        VkPhysicalDeviceVulkan13Features features13{};
        features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
        features13.dynamicRendering = VK_TRUE;
        features13.synchronization2 = VK_TRUE;

        VkPhysicalDeviceFeatures2 features2{};
        features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
        features2.pNext = &features13;

        const std::array<const char*, 1> deviceExtensions = {VK_KHR_SWAPCHAIN_EXTENSION_NAME};

        VkDeviceCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        createInfo.pNext = &features2;
        createInfo.queueCreateInfoCount = static_cast<u32>(queueCreateInfos.size());
        createInfo.pQueueCreateInfos = queueCreateInfos.data();
        createInfo.enabledExtensionCount = static_cast<u32>(deviceExtensions.size());
        createInfo.ppEnabledExtensionNames = deviceExtensions.data();
        createInfo.pEnabledFeatures = nullptr;

        VkDevice device = VK_NULL_HANDLE;
        const VkResult result = vkCreateDevice(physicalDevice, &createInfo, nullptr, &device);
        if (result != VK_SUCCESS) {
            throw std::runtime_error("vkCreateDevice failed (VkResult " + std::to_string(result) + ")");
        }
        return device;
    }
}
