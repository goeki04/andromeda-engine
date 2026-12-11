#include "a_vulkan_debug.hpp"
#include "a_logger.hpp"
#include "a_primitives.hpp"

namespace Andromeda {

    namespace {
        /**
         * @brief Receives every message of the validation layer (and the loader) and writes it to the log.
         * @return Always VK_FALSE: VK_TRUE would make the Vulkan call that caused the message fail.
         */
        VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
            const VkDebugUtilsMessageSeverityFlagBitsEXT severity,
            VkDebugUtilsMessageTypeFlagsEXT,
            const VkDebugUtilsMessengerCallbackDataEXT* data,
            void*)
        {
            const char* message = (data && data->pMessage) ? data->pMessage : "(no message)";

            if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT) {
                A_ERROR("[Vulkan] {}", message);
            }
            else if (severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
                A_WARN("[Vulkan] {}", message);
            }
            else {
                A_INFO("[Vulkan] {}", message);
            }
            return VK_FALSE;
        }
    }

    VkDebugUtilsMessengerCreateInfoEXT makeDebugMessengerCreateInfo()
    {
        VkDebugUtilsMessengerCreateInfoEXT createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
        // Verbose and info are left out on purpose: they report every object creation and would
        // bury the messages that matter.
        createInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT
                                   | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT
                               | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT
                               | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        createInfo.pfnUserCallback = debugCallback;
        return createInfo;
    }

    VkDebugUtilsMessengerEXT createDebugMessenger(VkInstance instance)
    {
        // Extension functions are not exported by the loader; they are looked up at runtime.
        // Without VK_EXT_debug_utils on the instance the lookup returns nullptr.
        const auto create = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT"));
        if (!create) {
            A_WARN("vkCreateDebugUtilsMessengerEXT not available - no Vulkan validation messages in the log");
            return VK_NULL_HANDLE;
        }

        const VkDebugUtilsMessengerCreateInfoEXT createInfo = makeDebugMessengerCreateInfo();
        VkDebugUtilsMessengerEXT messenger = VK_NULL_HANDLE;
        const VkResult result = create(instance, &createInfo, nullptr, &messenger);
        if (result != VK_SUCCESS) {
            // Not fatal: the engine runs fine without it, only the validation output is missing.
            A_WARN("Failed to create the Vulkan debug messenger (VkResult {})", static_cast<i32>(result));
            return VK_NULL_HANDLE;
        }
        A_INFO("Vulkan debug messenger active");
        return messenger;
    }

    void destroyDebugMessenger(VkInstance instance, VkDebugUtilsMessengerEXT messenger)
    {
        if (messenger == VK_NULL_HANDLE) {
            return;
        }
        const auto destroy = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT"));
        if (destroy) {
            destroy(instance, messenger, nullptr);
        }
    }
}
