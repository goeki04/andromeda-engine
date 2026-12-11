#include "a_vulkan_instance.hpp"
#include "a_vulkan_debug.hpp"
#include "a_logger.hpp"
#include "a_primitives.hpp"
#include <SDL3/SDL_vulkan.h>
#include <vector>
#include <stdexcept>
#include <string>
#include <cstring>
#include <algorithm>
namespace Andromeda {


    std::vector<VkExtensionProperties> getAvailableExtensions() {
        u32 extensionCount = 0;
        vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, nullptr);
        std::vector<VkExtensionProperties> extensions(extensionCount);
        vkEnumerateInstanceExtensionProperties(nullptr, &extensionCount, extensions.data());

        return extensions;
    }

    bool isExtensionAvailable(const std::vector<VkExtensionProperties>& extensions, const char* extensionName) {
        for (auto& name : extensions) {
            if (std::strcmp(name.extensionName, extensionName) == 0) {
                return true;
            }
        }
        return false;
    }

    std::vector<const char*> getRequiredExtensions() {
        Uint32 sdlCount = 0;
        const char* const* sdlExtensions = SDL_Vulkan_GetInstanceExtensions(&sdlCount);
        if (!sdlExtensions) {
            // Without these there is no surface later, so stop here with the real reason.
            A_ERROR("Failed to get required Vulkan extensions from SDL: {}", SDL_GetError());
            throw std::runtime_error(std::string("SDL_Vulkan_GetInstanceExtensions failed: ") + SDL_GetError());
        }

        std::vector<const char*> extensions(sdlExtensions, sdlExtensions + sdlCount);

        if (isExtensionAvailable(getAvailableExtensions(), VK_EXT_DEBUG_UTILS_EXTENSION_NAME)) {
            extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        } else {
            A_WARN("Vulkan debug utils extension not found - running without validation messages in the log");
        }
        return extensions;
    }

    std::vector<const char*> getEnabledLayers() {
        u32 layerCount = 0;
        vkEnumerateInstanceLayerProperties(&layerCount, nullptr);
        std::vector<VkLayerProperties> layers(layerCount);
        vkEnumerateInstanceLayerProperties(&layerCount, layers.data());

        for (const auto& layer : layers) {
            if (std::strcmp(layer.layerName, kValidationLayer) == 0) {
                return {kValidationLayer};
            }
        }
        A_WARN("Vulkan validation layer not found - running without validation");
        return {};
    }

    VkInstance createVulkanInstance() {
        
        VkApplicationInfo appInfo{};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.pApplicationName = "Andromeda Engine";
        appInfo.applicationVersion = VK_MAKE_API_VERSION(0, 0, 1, 0);
        appInfo.pEngineName = "Andromeda Engine";
        appInfo.engineVersion = VK_MAKE_API_VERSION(0, 0, 1, 0);
        appInfo.apiVersion = kVulkanApiVersion;

        const std::vector<const char*> enabledLayers = getEnabledLayers();
        const std::vector<const char*> enabledExtensions = getRequiredExtensions();

        VkInstanceCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        createInfo.pApplicationInfo = &appInfo;
        createInfo.enabledExtensionCount = static_cast<u32>(enabledExtensions.size());
        createInfo.ppEnabledExtensionNames = enabledExtensions.data();
        createInfo.enabledLayerCount = static_cast<u32>(enabledLayers.size());
        createInfo.ppEnabledLayerNames = enabledLayers.data();
        createInfo.flags = 0; // No special flags for now

        // The messenger made in VulkanContext only exists once the instance does. Chaining the same
        // create info here also catches messages from vkCreateInstance/vkDestroyInstance themselves.
        // Only allowed when VK_EXT_debug_utils is actually enabled.
        const bool debugUtilsEnabled = std::any_of(enabledExtensions.begin(), enabledExtensions.end(),
            [](const char* name) { return std::strcmp(name, VK_EXT_DEBUG_UTILS_EXTENSION_NAME) == 0; });
        const VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo = makeDebugMessengerCreateInfo(); // must outlive vkCreateInstance
        createInfo.pNext = debugUtilsEnabled ? &debugCreateInfo : nullptr;

        VkInstance instance{};
        
        const VkResult result = vkCreateInstance(&createInfo, nullptr, &instance);
        if (result != VK_SUCCESS) {
            // An invalid instance would only crash later in some unrelated call.
            A_ERROR("Failed to create Vulkan instance (VkResult {})", static_cast<i32>(result));
            throw std::runtime_error("vkCreateInstance failed with VkResult " + std::to_string(static_cast<i32>(result)));
        }

        return instance;
    }
}