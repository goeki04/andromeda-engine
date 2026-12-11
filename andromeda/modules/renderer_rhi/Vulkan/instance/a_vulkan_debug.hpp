#pragma once

#include <vulkan/vulkan.h>

namespace Andromeda {
    /**
     * @brief The create info of the debug messenger: warnings and errors of every message type go
     *        to the engine log (A_WARN / A_ERROR).
     * @details Used twice: in VkInstanceCreateInfo::pNext, so messages from vkCreateInstance and
     *          vkDestroyInstance themselves arrive too, and for the messenger in createDebugMessenger().
     */
    [[nodiscard]] VkDebugUtilsMessengerCreateInfoEXT makeDebugMessengerCreateInfo();

    /**
     * @brief Creates the debug messenger for @p instance.
     * @return VK_NULL_HANDLE (and a warning in the log) if VK_EXT_debug_utils is not enabled on the
     *         instance - Vulkan then runs without validation messages.
     */
    [[nodiscard]] VkDebugUtilsMessengerEXT createDebugMessenger(VkInstance instance);

    /**
     * @brief Destroys a messenger made by createDebugMessenger(). Does nothing for VK_NULL_HANDLE.
     * @note Must run before vkDestroyInstance().
     */
    void destroyDebugMessenger(VkInstance instance, VkDebugUtilsMessengerEXT messenger);
}
