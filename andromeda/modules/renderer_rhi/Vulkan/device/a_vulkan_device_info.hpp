#pragma once
#include <vulkan/vulkan.h>
#include "a_rhi_types.hpp"
#include "a_vulkan_physical_device.hpp" // getDeviceType(), getVideoMemoryBytes()
#include <string>
namespace Andromeda {

    // Header-only, so every function is inline: without it, a second .cpp including this header
    // would define them twice and fail to link.

    /** @brief SPIR-V version a device with @p apiVersion accepts (Vulkan has no GLSL version string). */
    inline std::string getShadingLanguageVersion(u32 apiVersion) {
        const u32 major = VK_API_VERSION_MAJOR(apiVersion);
        const u32 minor = VK_API_VERSION_MINOR(apiVersion);
        std::string shadingLanguageVersion;
        if (major > 1 || minor >= 3)
            shadingLanguageVersion = "SPIR-V 1.6";
        else if (minor == 2)
            shadingLanguageVersion = "SPIR-V 1.5";
        else if (minor == 1)
            shadingLanguageVersion = "SPIR-V 1.3";
        else
            shadingLanguageVersion = "SPIR-V 1.0";
        return shadingLanguageVersion;
    }

    /** @brief Driver name and version text from VkPhysicalDeviceDriverProperties (Vulkan 1.2+). */
    inline std::string getDriverVersion(VkPhysicalDevice physicalDevice) {
        VkPhysicalDeviceDriverProperties driverProps{.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES};
        VkPhysicalDeviceProperties2 deviceProperties2{
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
            .pNext = &driverProps,
        };
        vkGetPhysicalDeviceProperties2(physicalDevice, &deviceProperties2);

        return std::string(driverProps.driverName) + " " + driverProps.driverInfo;
    }

	inline DeviceInfo enumerateDeviceInfo(VkPhysicalDevice physicalDevice) {
        VkPhysicalDeviceProperties2 deviceProperties2{};
        deviceProperties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
        vkGetPhysicalDeviceProperties2(physicalDevice, &deviceProperties2);
        auto& properties = deviceProperties2.properties;
        GraphicsDeviceType deviceType = getDeviceType(physicalDevice);
        DeviceInfo info{};

        info.api = "Vulkan";
        info.apiVersion = std::to_string(VK_VERSION_MAJOR(properties.apiVersion)) + "." +
                          std::to_string(VK_VERSION_MINOR(properties.apiVersion)) + "." +
                          std::to_string(VK_VERSION_PATCH(properties.apiVersion));
        info.vendor = std::to_string(properties.vendorID);
        info.deviceName = properties.deviceName;
        info.type = deviceType;
        info.shadingLanguage = getShadingLanguageVersion(properties.apiVersion);
        info.unifiedMemory = (deviceType == GraphicsDeviceType::Integrated);
        info.videoMemoryBytes = getVideoMemoryBytes(physicalDevice);
        info.driverVersion = getDriverVersion(physicalDevice);
		return info;
	}
}