#include "a_vulkan_allocator.hpp"
#include "a_primitives.hpp"
#include <string>
#include "a_logger.hpp"
#define VMA_IMPLEMENTATION
#include <vk_mem_alloc.h>
#include "../instance/a_vulkan_instance.hpp"
#include <stdexcept>
namespace Andromeda {

    namespace {
        void convertMemoryTypeToString(VkMemoryPropertyFlags flags, std::string& out) {
            out.clear();
            if (flags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) {
                out += "DEVICE_LOCAL ";
            }
            if (flags & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT) {
                out += "HOST_VISIBLE ";
            }
            if (flags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) {
                out += "HOST_COHERENT ";
            }
            if (flags & VK_MEMORY_PROPERTY_HOST_CACHED_BIT) {
                out += "HOST_CACHED ";
            }
            if (flags & VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT) {
                out += "LAZILY_ALLOCATED ";
            }
        }
    }

    VmaAllocator createVmaAllocator(VkInstance instance, VkPhysicalDevice physical, VkDevice device) {
        VmaAllocatorCreateInfo allocatorInfo {
            .physicalDevice = physical, 
            .device = device,
            .instance = instance,
            .vulkanApiVersion = kVulkanApiVersion,
        };
        VmaAllocator allocator = VK_NULL_HANDLE;
        const VkResult result = vmaCreateAllocator(&allocatorInfo, &allocator);
        if (result != VK_SUCCESS) {
            throw std::runtime_error("vmaCreateAllocator failed (VkResult " + std::to_string(result) + ")");
        }
        return allocator;
    }

    void logAllMemoryTypes(VkPhysicalDevice device) {
        VkPhysicalDeviceMemoryProperties2 memoryProperties2{.sType =
                                                                VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PROPERTIES_2};
        vkGetPhysicalDeviceMemoryProperties2(device, &memoryProperties2);
        const auto& memProps = memoryProperties2.memoryProperties;
        std::string typeString;
        for (u32 i = 0; i < memProps.memoryTypeCount; i++) {
            convertMemoryTypeToString(memProps.memoryTypes[i].propertyFlags, typeString);
            A_INFO("Memory type {}: heapIndex {}, flags: {}", i, memProps.memoryTypes[i].heapIndex, typeString);
        }
    }
} // namespace Andromeda