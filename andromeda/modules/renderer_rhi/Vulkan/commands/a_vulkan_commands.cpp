#include "a_vulkan_commands.hpp"
#include <stdexcept>
#include <string>
namespace Andromeda {

    VkCommandPool createCommandPool(VkDevice device, u32 queueFamilyIndex) {
        VkCommandPool cmdPool = VK_NULL_HANDLE;
        VkCommandPoolCreateInfo info {
            .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
            // The command buffers are recorded anew every frame, which needs a per-buffer reset.
            .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
            .queueFamilyIndex = queueFamilyIndex
        };

        VkResult result = vkCreateCommandPool(device,&info,nullptr,&cmdPool);

        if (result != VK_SUCCESS) {
            throw std::runtime_error("Failed to create Command pool " + std::to_string(result));
        }

        return cmdPool;
    }

    std::vector<VkCommandBuffer> allocateCommandBuffers(VkDevice device, VkCommandPool pool, u32 count) {
        std::vector<VkCommandBuffer> cmdBuffers(count);
        VkCommandBufferAllocateInfo info{
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
            .commandPool = pool,
            .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
            .commandBufferCount = count,
        };
        VkResult result = vkAllocateCommandBuffers(device, &info,cmdBuffers.data());

        if (result != VK_SUCCESS) {
            throw std::runtime_error("Failed to allocate command buffers " + std::to_string(result));
        }

        return cmdBuffers;
    }
} // namespace Andromeda
