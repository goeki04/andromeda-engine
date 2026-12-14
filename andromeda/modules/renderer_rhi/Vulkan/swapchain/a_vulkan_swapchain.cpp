#include "a_vulkan_swapchain.hpp"
#include "a_primitives.hpp"
#include <vector>
#include "a_logger.hpp"
#include <algorithm>
#include <array>
#include <stdexcept>
#include <string>
#include <limits>
namespace Andromeda {

    SwapchainSupport querySwapchainSupport(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface) {
        SwapchainSupport support;
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &support.capabilities);

        u32 formatCount = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, nullptr);
        support.formats.resize(formatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &formatCount, support.formats.data());

        u32 presentModeCount = 0;
        vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, nullptr);
        support.presentModes.resize(presentModeCount);
        vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, support.presentModes.data());

        return support;
    }

    VkSurfaceFormatKHR chooseSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& formats) {
        for (const auto& format : formats) {
            const bool rightColorSpace = format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
            const bool rightFormat = format.format == VK_FORMAT_B8G8R8A8_SRGB;
            if (rightColorSpace && rightFormat) {
                return format;
            }
        }
        // Safe: rateDevice() rejected every device without at least one surface format.
        A_WARN("B8G8R8A8_SRGB not supported, falling back to surface format {} (color space {})",
               static_cast<i32>(formats[0].format), static_cast<i32>(formats[0].colorSpace));
        return formats[0];
    }

    VkPresentModeKHR choosePresentMode(const std::vector<VkPresentModeKHR>& modes) {
        for (const auto& mode : modes) {
            if (mode == VK_PRESENT_MODE_MAILBOX_KHR) {
                return mode;
            }
        }
        A_INFO("VK_PRESENT_MODE_MAILBOX_KHR not supported, fallback to FIFO");
        //FIFO is specified by the api
        return VK_PRESENT_MODE_FIFO_KHR;
    }
    VkExtent2D chooseExtent(const VkSurfaceCapabilitiesKHR& capabilities, u32 pixelWidth, u32 pixelHeight) {
        if (capabilities.currentExtent.width != std::numeric_limits<u32>::max()) {
            return capabilities.currentExtent;
        }

        VkExtent2D extent{};
        extent.width = std::clamp(pixelWidth, capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
        extent.height = std::clamp(pixelHeight, capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
        return extent;
    }

    u32 getMinImageCount(const SwapchainSupport& support) {
        u32 minImageCount = support.capabilities.minImageCount + 1;
        const u32 maxImageCount = support.capabilities.maxImageCount;

        if (maxImageCount > 0 && minImageCount > maxImageCount) {
            minImageCount = maxImageCount;
        }
        return minImageCount;
    }

    Swapchain createSwapchain(SwapchainContext ctx) {
        const SwapchainSupport support = querySwapchainSupport(ctx.physicalDevice, ctx.surface);
        VkSurfaceFormatKHR format = chooseSurfaceFormat(support.formats);
        VkPresentModeKHR mode = choosePresentMode(support.presentModes);
        VkExtent2D extent = chooseExtent(support.capabilities, ctx.pixelWidth, ctx.pixelHeight);
        u32 minImageCount = getMinImageCount(support);
        Swapchain swapchain;
        VkSwapchainCreateInfoKHR createInfo{
            .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
            .surface = ctx.surface,
            .minImageCount = minImageCount,
            .imageFormat = format.format,
            .imageColorSpace = format.colorSpace,
            .imageExtent = extent,
            .imageArrayLayers = 1,
            .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
            .preTransform = support.capabilities.currentTransform,
            .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
            .presentMode = mode,
            .clipped = VK_TRUE,
            .oldSwapchain = VK_NULL_HANDLE
        };

        // Graphics renders into the images, present shows them. If those are two different
        // queue families, both must be allowed to access the images (CONCURRENT); otherwise
        // one family owns them exclusively, which is faster.
        const std::array<u32, 2> queueFamilies = {ctx.indices.graphics.value(), ctx.indices.present.value()};
        if (queueFamilies[0] != queueFamilies[1]) {
            createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
            createInfo.queueFamilyIndexCount = static_cast<u32>(queueFamilies.size());
            createInfo.pQueueFamilyIndices = queueFamilies.data();
        } else {
            createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        }
        VkResult result = vkCreateSwapchainKHR(ctx.device, &createInfo, nullptr, &swapchain.handle);
        if (result != VK_SUCCESS) {
            throw std::runtime_error("vkCreateSwapchainKHR failed: VkResult " + std::to_string(result));
        }
        swapchain.imageFormat = format.format;
        swapchain.extent = extent;
        createSwapchainImages(ctx.device, swapchain);
        return swapchain;
    }

    std::vector<VkImageView> createImageViews(VkDevice device,const std::vector<VkImage>& images, VkFormat imageFormat,
                                             VkImageSubresourceRange subresource) {
        std::vector<VkImageView> imageViews(images.size());
        
        for (size_t i = 0; i < images.size(); ++i) {
            VkImageView view;

            VkImageViewCreateInfo createInfo{.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
                                             .image = images[i],
                                             .viewType = VK_IMAGE_VIEW_TYPE_2D,
                                             .format = imageFormat,
                                             .components = {},
                                             .subresourceRange = subresource};
            VkResult result = vkCreateImageView(device, &createInfo, nullptr, &view);
            if (result != VK_SUCCESS) {
                throw std::runtime_error("Failed to create Image views:" + std::to_string(result));
            }
            imageViews[i] = view;
        }
        return imageViews;
    }

    void createSwapchainImages(VkDevice device, Swapchain& swapchain) {
        u32 imageCount = 0;
        vkGetSwapchainImagesKHR(device, swapchain.handle,&imageCount, nullptr);
        std::vector<VkImage> swapchainImages(imageCount);
        vkGetSwapchainImagesKHR(device, swapchain.handle, &imageCount, swapchainImages.data());


        VkImageSubresourceRange subresource{.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                                            .baseMipLevel = 0,
                                            .levelCount = 1,
                                            .baseArrayLayer = 0,
                                            .layerCount = 1};
        swapchain.images = swapchainImages;
        swapchain.imageViews = createImageViews(device,swapchainImages, swapchain.imageFormat, subresource);
    }

    void destroySwapchain(VkDevice device, Swapchain& swapchain) {
        for (size_t i = 0; i < swapchain.imageViews.size(); ++i) {
            vkDestroyImageView(device, swapchain.imageViews[i], nullptr);
        }
        vkDestroySwapchainKHR(device,swapchain.handle,nullptr);
        swapchain = {};
    }
}
