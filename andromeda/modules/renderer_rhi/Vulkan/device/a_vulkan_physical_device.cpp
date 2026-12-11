#include <algorithm>
#include <vector>
#include <vulkan/vulkan.h>
#include <stdexcept>
#include <cstring>
#include "a_vulkan_physical_device.hpp"
#include "a_logger.hpp"
namespace Andromeda {

    bool supportsRequiredDeviceExtensions(VkPhysicalDevice device) {
        u32 extensionCount = 0;

        vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);
        std::vector<VkExtensionProperties> availableExtensions(extensionCount);
        vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, availableExtensions.data());

        for (const auto& extension : availableExtensions) {
            if (std::strcmp(extension.extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0) {
                return true;
            }
        }
        return false;
    }

    bool supportsRequiredFeatures(VkPhysicalDevice device) {
        // A device below Vulkan 1.3 does not know VkPhysicalDeviceVulkan13Features at all.
        VkPhysicalDeviceProperties properties;
        vkGetPhysicalDeviceProperties(device, &properties);
        if (properties.apiVersion < VK_API_VERSION_1_3) {
            return false;
        }

        VkPhysicalDeviceVulkan13Features features13{ .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES };
        VkPhysicalDeviceFeatures2 features2{
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2,
            .pNext = &features13,
        };
        vkGetPhysicalDeviceFeatures2(device, &features2);
        return features13.dynamicRendering && features13.synchronization2;
    }

    bool supportsSwapchain(VkPhysicalDevice device, VkSurfaceKHR surface) {
        u32 formatCount = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);
        u32 presentModeCount = 0;
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, nullptr);
        return formatCount > 0 && presentModeCount > 0;
    }

    QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface) {
        u32 queueFamilyCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties2(device, &queueFamilyCount, nullptr);
        std::vector<VkQueueFamilyProperties2> queueFamilies(
            queueFamilyCount, {.sType = VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2});
        vkGetPhysicalDeviceQueueFamilyProperties2(device, &queueFamilyCount, queueFamilies.data());

        QueueFamilyIndices indices;

        for (u32 i = 0; i < queueFamilyCount; ++i) {
            const VkQueueFlags flags = queueFamilies[i].queueFamilyProperties.queueFlags;
            const bool graphics = (flags & VK_QUEUE_GRAPHICS_BIT) && (flags & VK_QUEUE_COMPUTE_BIT);
            const bool computeOnly = (flags & VK_QUEUE_COMPUTE_BIT) && !(flags & VK_QUEUE_GRAPHICS_BIT);

            VkBool32 present = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &present);

            if (graphics && !indices.graphics)
                indices.graphics = i;
            if (present && !indices.present)
                indices.present = i;
            if (computeOnly && !indices.compute)
                indices.compute = i;
        }
        if (!indices.compute)
            indices.compute = indices.graphics;
        return indices;
    }

    GraphicsDeviceType getDeviceType(VkPhysicalDevice device) {
        VkPhysicalDeviceProperties deviceProperties;
        vkGetPhysicalDeviceProperties(device, &deviceProperties);
        GraphicsDeviceType type = GraphicsDeviceType::Unknown;
        switch (deviceProperties.deviceType) {
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
            type = GraphicsDeviceType::Discrete;
            break;

        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
            type = GraphicsDeviceType::Integrated;
            break;

        case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
            type = GraphicsDeviceType::Virtual;
            break;

        default:
            break;
        }
        return type;
    }

    u64 getVideoMemoryBytes(VkPhysicalDevice device) {
        VkPhysicalDeviceMemoryProperties2 memoryProperties2{
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2
        };
        vkGetPhysicalDeviceMemoryProperties2(device, &memoryProperties2);
        u64 videoMemoryBytes = 0;
        const auto& memProps = memoryProperties2.memoryProperties;
        for (u32 i = 0; i < memProps.memoryHeapCount; i++) {
            if (memProps.memoryHeaps[i].flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) {
                videoMemoryBytes = std::max(videoMemoryBytes, memProps.memoryHeaps[i].size);
            }
        }
        return videoMemoryBytes;
    }

    u32 rateDevice(VkPhysicalDevice device, VkSurfaceKHR surface) {
        // Order matters: the swapchain queries are only valid once the swapchain extension exists.
        if (!supportsRequiredDeviceExtensions(device) || !supportsRequiredFeatures(device) ||
            !findQueueFamilies(device, surface).isComplete() || !supportsSwapchain(device, surface)) {
            return 0;
        }

        u32 score = 0;
        GraphicsDeviceType type = getDeviceType(device);
        if (type == GraphicsDeviceType::Integrated) {
            score += 100;
        } else if (type == GraphicsDeviceType::Discrete) {
            score += 1000;
        } else if (type == GraphicsDeviceType::Virtual) {
            score += 50;
        } else {
            score += 1; // Usable but unknown (e.g. a CPU implementation) - only if nothing else is.
        }

        // Tie-breaker between GPUs of the same type; stays below the type gaps up to ~50 GiB.
        constexpr u64 bytesPerGiB = 1024ull * 1024ull * 1024ull;
        score += static_cast<u32>(getVideoMemoryBytes(device) / bytesPerGiB);
        return score;
    }

    VkPhysicalDevice getBestRatedPhysicalDevice(VkInstance instance, VkSurfaceKHR surface) {
        u32 physicalDeviceCount = 0;
        vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, nullptr);
        std::vector<VkPhysicalDevice> devices(physicalDeviceCount);
        vkEnumeratePhysicalDevices(instance, &physicalDeviceCount, devices.data());
        VkPhysicalDevice bestDevice = VK_NULL_HANDLE;
        u32 bestScore = 0;
        for (u32 i = 0; i < physicalDeviceCount; ++i) {
            u32 score = rateDevice(devices[i], surface);
            VkPhysicalDeviceProperties properties;
            vkGetPhysicalDeviceProperties(devices[i], &properties);
            A_INFO("Vulkan GPU candidate: {} (score {})", properties.deviceName, score);
            if (score > bestScore) {
                bestScore = score;
                bestDevice = devices[i];
            }
        }

        if (bestDevice == VK_NULL_HANDLE) {
            throw std::runtime_error("No suitable physical device found (needs Vulkan 1.3 with dynamicRendering, "
                                     "synchronization2, VK_KHR_swapchain and a queue that can present to the window)");
        }

        return bestDevice;
    }

}
