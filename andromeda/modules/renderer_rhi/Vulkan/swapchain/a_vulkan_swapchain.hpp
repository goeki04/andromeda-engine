#pragma once
#include <vulkan/vulkan.h>
#include <vector>
#include "a_primitives.hpp"
#include <algorithm>
#include <limits>
#include "../device/a_vulkan_physical_device.hpp"
namespace Andromeda {

    /**
     * @struct SwapchainSupport
     * @brief What a physical device can present into a surface, as found by querySwapchainSupport().
     */
    struct SwapchainSupport {
        VkSurfaceCapabilitiesKHR capabilities{};       ///< Image count limits, extent limits, current transform.
        std::vector<VkSurfaceFormatKHR> formats;       ///< Pixel format + color space pairs.
        std::vector<VkPresentModeKHR> presentModes;    ///< How images are queued for display (FIFO, MAILBOX, ...).
    };

    struct Swapchain {
        VkSwapchainKHR handle = VK_NULL_HANDLE;      ///< VK_NULL_HANDLE until createSwapchain() succeeded.
        VkFormat imageFormat = VK_FORMAT_UNDEFINED;
        VkExtent2D extent{};
        std::vector<VkImage> images;
        std::vector<VkImageView> imageViews;
    };

    struct SwapchainContext {
        u32 pixelWidth;
        u32 pixelHeight;
        VkPhysicalDevice physicalDevice;
        VkDevice device;
        VkSurfaceKHR surface;
        QueueFamilyIndices indices;
    };

    /**
     * @brief Queries capabilities, surface formats and present modes of @p physicalDevice for @p surface.
     * @details Ask again whenever the swapchain is recreated: the capabilities (e.g. the current
     *          extent) change with the window.
     */
    SwapchainSupport querySwapchainSupport(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface);

    /**
     * @brief Picks B8G8R8A8_SRGB with the sRGB color space, else the first available format.
     * @param formats Must not be empty - rateDevice() only accepts devices with at least one format.
     */
    VkSurfaceFormatKHR chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats);

    VkPresentModeKHR choosePresentMode(const std::vector<VkPresentModeKHR>& modes);

    VkExtent2D chooseExtent(const VkSurfaceCapabilitiesKHR& capabilities, u32 pixelWidth, u32 pixelHeight);
    u32 getMinImageCount(const SwapchainSupport& support);
    Swapchain createSwapchain(SwapchainContext ctx);
    std::vector<VkImageView> createImageViews(VkDevice device,const std::vector<VkImage>& images, VkFormat imageFormat,
                                              VkImageSubresourceRange subresource);
    void createSwapchainImages(VkDevice device, Swapchain& swapchain);

    void destroySwapchain(VkDevice device, Swapchain& swapchain);
}
