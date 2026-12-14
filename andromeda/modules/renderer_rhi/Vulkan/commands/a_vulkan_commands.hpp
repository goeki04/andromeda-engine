#pragma once
#include "a_primitives.hpp"
#include <vulkan/vulkan.h>
#include <vector>
namespace Andromeda {
    /// Frames the CPU may record ahead while the GPU still works on earlier ones; one command
    /// buffer (and later one set of sync objects) per frame in flight. Independent of the number
    /// of swapchain images.
    constexpr u32 kMaxFramesInFlight = 2;

    /**
     * @brief Creates a command pool for @p queueFamilyIndex whose buffers can be reset one by one.
     * @details Destroying the pool frees all command buffers allocated from it.
     */
    [[nodiscard]] VkCommandPool createCommandPool(VkDevice device, u32 queueFamilyIndex);

    /// Allocates @p count primary command buffers from @p pool.
    [[nodiscard]] std::vector<VkCommandBuffer> allocateCommandBuffers(VkDevice device, VkCommandPool pool, u32 count);
}
