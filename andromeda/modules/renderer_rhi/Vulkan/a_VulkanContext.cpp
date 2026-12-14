#include "a_VulkanContext.hpp"
#include "a_logger.hpp"
#include "a_CubemapData.hpp"
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "device/a_vulkan_device_info.hpp"
#include "device/a_vulkan_logical_device.hpp"
#include "device/a_vulkan_allocator.hpp"
/**
 * @brief Marks a method that has no Vulkan implementation yet.
 * @details Logs once per method, not every call - most of these run every frame.
 */
#define ANDROMEDA_VK_TODO()                                                                  \
    do {                                                                                     \
        static bool warned = false;                                                          \
        if (!warned) {                                                                       \
            warned = true;                                                                   \
            A_WARN("VulkanContext::{} is not implemented yet", __func__);                    \
        }                                                                                    \
    } while (false)

namespace Andromeda {

    std::unique_ptr<IGraphicsContext> createGraphicsContext()
    {
        return std::make_unique<VulkanContext>();
    }

    // --- Window and device ---------------------------------------------------------------------

    u64 VulkanContext::prepareWindowCreation()
    {
        // SDL loads the Vulkan loader for a window with this flag; SDL_Vulkan_* needs it later.
        return SDL_WINDOW_VULKAN;
    }

    void VulkanContext::attachWindow(SDL_Window* window)
    {
        m_Instance = createVulkanInstance();
        m_DebugMessenger = createDebugMessenger(m_Instance);

        if (!SDL_Vulkan_CreateSurface(window,m_Instance,nullptr,&m_Surface)) {
            throw std::runtime_error(std::string("SDL_Vulkan_CreateSurface failed: ") + SDL_GetError());
        }

        m_PhysicalDevice = getBestRatedPhysicalDevice(m_Instance, m_Surface);
        m_QueueFamilyIndices = findQueueFamilies(m_PhysicalDevice, m_Surface);
        m_DeviceInfo = enumerateDeviceInfo(m_PhysicalDevice);
        A_INFO("Vulkan device: {} ({})", m_DeviceInfo.deviceName, m_DeviceInfo.driverVersion);

        m_LogicalDevice = createLogicalDevice(m_PhysicalDevice, m_QueueFamilyIndices);
        
        vkGetDeviceQueue(m_LogicalDevice, m_QueueFamilyIndices.graphics.value(), 0, &m_GraphicsQueue);
        vkGetDeviceQueue(m_LogicalDevice, m_QueueFamilyIndices.present.value(), 0, &m_PresentQueue);
        A_INFO("Vulkan logical device created (graphics family {}, present family {}, compute family {})",
               m_QueueFamilyIndices.graphics.value(), m_QueueFamilyIndices.present.value(),
               m_QueueFamilyIndices.compute.value());
        logAllMemoryTypes(m_PhysicalDevice);

        m_Allocator = createVmaAllocator(m_Instance, m_PhysicalDevice, m_LogicalDevice);
        A_INFO("VMA allocator created");

        // Pixel size, not SDL_GetWindowSize(): with SDL_WINDOW_HIGH_PIXEL_DENSITY the logical
        // size is smaller than the real pixels on a scaled display.
        int pixelWidth = 0;
        int pixelHeight = 0;
        SDL_GetWindowSizeInPixels(window, &pixelWidth, &pixelHeight);

        const SwapchainContext swapchainContext{
            .pixelWidth = static_cast<u32>(pixelWidth),
            .pixelHeight = static_cast<u32>(pixelHeight),
            .physicalDevice = m_PhysicalDevice,
            .device = m_LogicalDevice,
            .surface = m_Surface,
            .indices = m_QueueFamilyIndices,
        };
        m_Swapchain = createSwapchain(swapchainContext);
        A_INFO("Vulkan swapchain created ({}x{}, format {})", m_Swapchain.extent.width,
               m_Swapchain.extent.height, static_cast<i32>(m_Swapchain.imageFormat));

        m_CommandPool = createCommandPool(m_LogicalDevice, m_QueueFamilyIndices.graphics.value());
        m_CommandBuffers = allocateCommandBuffers(m_LogicalDevice, m_CommandPool, kMaxFramesInFlight);
        A_INFO("Vulkan command pool created ({} command buffers)", m_CommandBuffers.size());
    }

    void VulkanContext::detachWindow(SDL_Window* window) {
       // The swapchain presents into the surface, so it has to go first.
       if (m_Swapchain.handle != VK_NULL_HANDLE) {
           vkDeviceWaitIdle(m_LogicalDevice); // No image may still be in use.
           destroySwapchain(m_LogicalDevice,m_Swapchain);
       }
       if (m_Surface != VK_NULL_HANDLE) {
           SDL_Vulkan_DestroySurface(m_Instance, m_Surface, nullptr);
           m_Surface = VK_NULL_HANDLE;
       }
    }

    void VulkanContext::present(SDL_Window*) { ANDROMEDA_VK_TODO(); }

    // --- GUI -----------------------------------------------------------------------------------

    void VulkanContext::initGui(SDL_Window* window)
    {
        // The platform side is needed already: Editor::updateEvent() feeds every SDL event to
        // ImGui_ImplSDL3_ProcessEvent(), which crashes without an initialized SDL3 backend.
        ImGui_ImplSDL3_InitForVulkan(window);

        // Placeholder until ImGui_ImplVulkan_Init() runs (it sets this flag itself - remove the line
        // then). Without a renderer backend that declares it, ImGui 1.92 never builds the font
        // atlas, and the first NewFrame() dereferences atlas->Builder == nullptr in Release builds.
        // With the flag, ImGui builds the atlas itself; its textures simply wait to be uploaded.
        ImGui::GetIO().BackendFlags |= ImGuiBackendFlags_RendererHasTextures;

        // Next: ImGui_ImplVulkan_Init() once device, queue and swapchain exist.
        ANDROMEDA_VK_TODO();
    }

    void VulkanContext::shutdownGui()
    {
        ImGui::GetIO().BackendFlags &= ~ImGuiBackendFlags_RendererHasTextures;
        ImGui_ImplSDL3_Shutdown();
    }

    void VulkanContext::beginGuiFrame() { ANDROMEDA_VK_TODO(); }
    void VulkanContext::renderGui(ImDrawData*) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::renderGuiPlatformWindows() { ANDROMEDA_VK_TODO(); }

    // --- Shaders and compute -------------------------------------------------------------------

    ShaderProgramHandle VulkanContext::createShaderProgram(const std::string&, const std::string&)
    {
        ANDROMEDA_VK_TODO();
        return {};
    }

    ShaderProgramHandle VulkanContext::createComputeProgram(const std::string&)
    {
        ANDROMEDA_VK_TODO();
        return {};
    }

    ShaderProgramHandle VulkanContext::createComputeProgram(const std::string&, const char*, const char*)
    {
        ANDROMEDA_VK_TODO();
        return {};
    }

    void VulkanContext::destroyShaderProgram(ShaderProgramHandle) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::bindShaderProgram(ShaderProgramHandle) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::dispatchCompute(ShaderProgramHandle, u32, u32, u32) { ANDROMEDA_VK_TODO(); }

    // --- Pipeline state and drawing ------------------------------------------------------------

    void VulkanContext::setRenderPassSpecs(const RenderPassSpecs&) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::drawIndexed(VertexInputHandle, u32, u32) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::drawArrays(VertexInputHandle, u32) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::drawInstanced(DrawMode, u32, u32, u32) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::setViewport(i32, i32, u32, u32) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::clear(ClearFlags, const vec4&) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::clear(ClearFlags) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::initRenderContext() { ANDROMEDA_VK_TODO(); }

    // --- Uniforms and bindings -----------------------------------------------------------------

    void VulkanContext::bindTextures(std::span<const TextureBinding>) { ANDROMEDA_VK_TODO(); }

    std::vector<ReflectedUniform> VulkanContext::getProgramUniforms(ShaderProgramHandle)
    {
        ANDROMEDA_VK_TODO();
        return {};
    }

    void VulkanContext::submitUniforms(std::span<const UniformData>) { ANDROMEDA_VK_TODO(); }

    i32 VulkanContext::getUniformLocation(ShaderProgramHandle, const std::string&)
    {
        ANDROMEDA_VK_TODO();
        return -1;
    }

    std::shared_ptr<RHIConstantBuffer> VulkanContext::createConstantBuffer(const u32 size)
    {
        // A real (stub) object, not nullptr: Material::setUBOData() calls setData() on it right away.
        auto buffer = std::make_shared<RHIConstantBuffer>();
        buffer->initialize(static_cast<i32>(size));
        return buffer;
    }

    void VulkanContext::setParameter(ShaderProgramHandle, const std::string&, const mat4&) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::setParameter(ShaderProgramHandle, const std::string&, const vec3&) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::setParameter(ShaderProgramHandle, const std::string&, i32) { ANDROMEDA_VK_TODO(); }

    // --- Framebuffers --------------------------------------------------------------------------

    std::unique_ptr<RHIFramebuffer> VulkanContext::createFramebuffer(const FramebufferSpecification& specs)
    {
        // A real (stub) object, not nullptr: the renderer resizes and queries its framebuffers.
        return std::make_unique<RHIFramebuffer>(specs);
    }

    void VulkanContext::bindFramebuffer(const RHIFramebuffer*) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::unbindFramebuffer() { ANDROMEDA_VK_TODO(); }
    void VulkanContext::blitFramebuffer(const RHIFramebuffer*, const RHIFramebuffer*, bool) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::readFramebufferPixels(const RHIFramebuffer*, u32, u32, u32, u32, void*) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::attachCubemapFace(u32, u32) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::framebufferTexture2D(u32, const CubemapData&, u32) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::framebufferTexture2D(const Texture&, u32) { ANDROMEDA_VK_TODO(); }

    // --- Meshes --------------------------------------------------------------------------------

    VertexInputHandle VulkanContext::createEmptyVAO()
    {
        ANDROMEDA_VK_TODO();
        return {};
    }

    void VulkanContext::deleteVertexArrays(VertexInputHandle) { ANDROMEDA_VK_TODO(); }

    MeshGPUHandle VulkanContext::createMesh(const Mesh&)
    {
        ANDROMEDA_VK_TODO();
        return {};
    }

    void VulkanContext::destroyMesh(MeshGPUHandle& mesh)
    {
        mesh = {};
    }

    // --- Textures, cubemaps and samplers -------------------------------------------------------

    Texture VulkanContext::generateTexture(const u32 width, const u32 height, SamplerState& sampler, const TextureFormat format)
    {
        // CPU-side description only, the same for every backend.
        Texture texture;
        texture.width = width;
        texture.height = height;
        texture.sampler = sampler;
        texture.internalFormat = format;
        return texture;
    }

    void VulkanContext::allocateTexture(Texture&) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::uploadTexture(Texture&, const void*, bool) { ANDROMEDA_VK_TODO(); }

    void VulkanContext::destroyTexture(Texture& texture)
    {
        texture.textureID = 0;
    }

    void VulkanContext::generateMipmap(TextureType) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::bindShaderTexture(u32, const Texture&) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::bindToTarget(const Texture&) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::unbindTexture() { ANDROMEDA_VK_TODO(); }
    void VulkanContext::bindSamplerState(u32, const SamplerState&) { ANDROMEDA_VK_TODO(); }
    void VulkanContext::bindTextureCube(u32, const CubemapData&) { ANDROMEDA_VK_TODO(); }

    void VulkanContext::uploadCubemap(CubemapData& data)
    {
        ANDROMEDA_VK_TODO();
        // The interface promises to free the CPU pixels; without that every cubemap stays in RAM.
        data.freePixelData();
        data.pixelData.fill(nullptr);
    }

    void VulkanContext::allocateCubemap(CubemapData&, const SamplerState&, bool) { ANDROMEDA_VK_TODO(); }

    GuiTextureHandle VulkanContext::getGuiTextureHandle(const Texture&) const
    {
        // Will be the VkDescriptorSet from ImGui_ImplVulkan_AddTexture(); 0 = nothing to show.
        return 0;
    }
}
