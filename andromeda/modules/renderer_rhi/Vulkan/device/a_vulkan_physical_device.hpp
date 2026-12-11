#pragma once
#include <vulkan/vulkan.h>
#include "a_rhi_types.hpp"
#include <optional>
#include "a_primitives.hpp"
namespace Andromeda {

    /**
     * @struct QueueFamilyIndices
     * @brief Queue families of the chosen physical device, found by findQueueFamilies().
     * @todo Async compute: for now all compute work (e.g. the particle simulation) runs on the
     *       graphics queue, which keeps synchronization to pipeline barriers inside one command
     *       buffer. A dedicated compute queue (@c compute != @c graphics) could later run compute
     *       in parallel with rendering, but needs semaphores between the queues and a queue family
     *       ownership transfer for every buffer both queues use.
     */
    struct QueueFamilyIndices {
        std::optional<u32> graphics; ///< Supports graphics AND compute - compute currently runs here.
        std::optional<u32> present;  ///< Can present to the window surface; usually == graphics.
        std::optional<u32> compute;  ///< Dedicated compute-only family if there is one, else == graphics. Not used yet (see @todo).

        [[nodiscard]] bool isComplete() const {
            return graphics.has_value() && present.has_value() && compute.has_value();
        }
    };

    /** @brief Whether @p device offers every device extension the engine needs (currently VK_KHR_swapchain). */
    bool supportsRequiredDeviceExtensions(VkPhysicalDevice device);

    /**
     * @brief Whether @p device supports the Vulkan 1.3 features the engine relies on.
     * @details dynamicRendering (no VkRenderPass/VkFramebuffer objects) and synchronization2
     *          (vkCmdPipelineBarrier2). The logical device enables exactly these.
     */
    bool supportsRequiredFeatures(VkPhysicalDevice device);

    /**
     * @brief Whether a swapchain for @p surface is possible at all.
     * @details Requires at least one surface format and one present mode. Only meaningful once
     *          supportsRequiredDeviceExtensions() passed (the query functions need VK_KHR_surface,
     *          which the instance enables).
     */
    bool supportsSwapchain(VkPhysicalDevice device, VkSurfaceKHR surface);

    /**
     * @brief Finds the graphics, present and compute queue families of @p device.
     * @details Graphics means graphics AND compute, so compute can run on the graphics queue.
     *          Compute prefers a dedicated compute-only family and falls back to the graphics one.
     *          Check QueueFamilyIndices::isComplete() for whether all were found.
     */
    QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device, VkSurfaceKHR surface);

    /** @brief Maps VkPhysicalDeviceType to the backend-neutral GraphicsDeviceType. */
    GraphicsDeviceType getDeviceType(VkPhysicalDevice device);

    /**
     * @brief Size of the largest DEVICE_LOCAL memory heap, in bytes.
     * @details The largest heap rather than the sum: some drivers expose an extra small
     *          (e.g. 256 MB) DEVICE_LOCAL heap for the CPU-visible BAR window, which would otherwise be
     *          counted twice. On integrated GPUs this is the share of system RAM the driver allows.
     */
    u64 getVideoMemoryBytes(VkPhysicalDevice device);

    /**
     * @brief Scores @p device for rendering into @p surface; 0 means unusable.
     * @details Unusable without complete queue families, the required extensions and features,
     *          or a possible swapchain. Usable devices score by type (discrete > integrated >
     *          virtual) plus one point per GiB of video memory, so two GPUs of the same type are
     *          told apart by their memory.
     */
    u32 rateDevice(VkPhysicalDevice device, VkSurfaceKHR surface);

    /**
     * @brief Picks the highest-rated physical device for @p surface.
     * @throws std::runtime_error If no device is usable (all score 0).
     */
    VkPhysicalDevice getBestRatedPhysicalDevice(VkInstance instance, VkSurfaceKHR surface);
}
