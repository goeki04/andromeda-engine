#pragma once
#include <vulkan/vulkan.h>
#include <vk_mem_alloc.h> // Declarations only; the implementation is compiled once in a_vulkan_allocator.cpp.
namespace Andromeda {
    /** @brief Logs every memory type of @p device with its heap index and property flags. */
    void logAllMemoryTypes(VkPhysicalDevice device);

    /**
     * @brief Creates the VMA allocator that hands out GPU memory for buffers and images.
     * @details Uses kVulkanApiVersion, the same version the instance was created with.
     *          Destroy it with vmaDestroyAllocator() before the device, after every buffer and
     *          image allocated from it is gone.
     * @throws std::runtime_error If vmaCreateAllocator() fails.
     */
    VmaAllocator createVmaAllocator(VkInstance instance, VkPhysicalDevice physical, VkDevice device);
}
