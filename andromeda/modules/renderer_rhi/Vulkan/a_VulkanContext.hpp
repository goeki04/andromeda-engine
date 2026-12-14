#pragma once
#include "a_IGraphicsContext.hpp"
#include "a_primitives.hpp"
#include "instance/a_vulkan_instance.hpp"
#include "instance/a_vulkan_debug.hpp"
#include "device/a_vulkan_physical_device.hpp"
#include "device/a_vulkan_allocator.hpp"
#include "swapchain/a_vulkan_swapchain.hpp"
#include "commands/a_vulkan_commands.hpp"
namespace Andromeda {
    /**
     * @class VulkanContext
     * @brief The Vulkan backend of the RHI.
     * @details Skeleton for now: every method is a stub that does nothing (and logs once that it is
     *          not implemented), so the Vulkan build links and the editor starts with an empty
     *          viewport. Filled in step by step - first window/device/swapchain, ImGui and present,
     *          then drawing once IGraphicsContext has been reshaped for Vulkan.
     *          The method documentation lives on IGraphicsContext.
     */
    class VulkanContext : public IGraphicsContext {
    public:
        // --- Variables ---
        VkPhysicalDevice m_PhysicalDevice = VK_NULL_HANDLE; ///< VK_NULL_HANDLE without a physical device.
        VkDevice m_LogicalDevice = VK_NULL_HANDLE;          ///< VK_NULL_HANDLE without a logical device.
        VkQueue m_GraphicsQueue = VK_NULL_HANDLE; ///< Graphics + compute; owned by m_LogicalDevice, not destroyed separately.
        VkQueue m_PresentQueue = VK_NULL_HANDLE;  ///< Usually the same queue as m_GraphicsQueue.
        VkInstance m_Instance = VK_NULL_HANDLE;
        VkSurfaceKHR m_Surface = VK_NULL_HANDLE; ///< VK_NULL_HANDLE without SDL_Vulkan_CreateSurface().
        VkDebugUtilsMessengerEXT m_DebugMessenger = VK_NULL_HANDLE; ///< VK_NULL_HANDLE without VK_EXT_debug_utils.
        QueueFamilyIndices m_QueueFamilyIndices; ///< Filled in attachWindow() once the physical device is chosen.
        VmaAllocator m_Allocator = VK_NULL_HANDLE; ///< GPU memory for buffers and images; VK_NULL_HANDLE without a device.
        Swapchain m_Swapchain; ///< Images shown in the window; handle is VK_NULL_HANDLE outside attachWindow()/detachWindow().
        VkCommandPool m_CommandPool = VK_NULL_HANDLE; ///< Graphics family; owns m_CommandBuffers.
        std::vector<VkCommandBuffer> m_CommandBuffers; ///< One per frame in flight; freed with m_CommandPool.

        ~VulkanContext(){
            // Reverse creation order: the command pool, swapchain and allocator before the device
            // they belong to, the device before the instance it was created from, the messenger
            // before the instance it belongs to.
            if (m_LogicalDevice != VK_NULL_HANDLE) {
                vkDeviceWaitIdle(m_LogicalDevice); // The GPU must be done with everything first.
                // Also frees the command buffers; tied to the device, not the window.
                vkDestroyCommandPool(m_LogicalDevice, m_CommandPool, nullptr); // Accepts VK_NULL_HANDLE.
                m_CommandBuffers.clear();
                // Normally already gone in detachWindow(); this only catches a missing detach.
                destroySwapchain(m_LogicalDevice,m_Swapchain);
                vmaDestroyAllocator(m_Allocator);  // Accepts VK_NULL_HANDLE.
                vkDestroyDevice(m_LogicalDevice, nullptr);
            }
            destroyDebugMessenger(m_Instance, m_DebugMessenger);
            vkDestroyInstance(m_Instance, nullptr);
        }

        // --- Window and device ---
        u64 prepareWindowCreation() override;
        void attachWindow(SDL_Window* window) override;
        void detachWindow(SDL_Window* window) override;
        void present(SDL_Window* window) override;

        // --- GUI ---
        void initGui(SDL_Window* window) override;
        void shutdownGui() override;
        void beginGuiFrame() override;
        void renderGui(ImDrawData* drawData) override;
        void renderGuiPlatformWindows() override;

        // --- Shaders and compute ---
        ShaderProgramHandle createShaderProgram(const std::string& vertSrc, const std::string& fragSrc) override;
        ShaderProgramHandle createComputeProgram(const std::string& computeSrc) override;
        ShaderProgramHandle createComputeProgram(const std::string& computeSrc, const char* entryPoint, const char* stageName) override;
        void destroyShaderProgram(ShaderProgramHandle handle) override;
        void bindShaderProgram(ShaderProgramHandle handle) override;
        void dispatchCompute(ShaderProgramHandle handle, u32 groupCountX, u32 groupCountY, u32 groupCountZ) override;

        // --- Pipeline state and drawing ---
        void setRenderPassSpecs(const RenderPassSpecs& specs) override;
        void drawIndexed(VertexInputHandle vao, u32 indexCount, u32 indexOffset = 0) override;
        void drawArrays(VertexInputHandle vao, u32 vertexCount) override;
        void drawInstanced(DrawMode mode, u32 vertexCount, u32 instanceCount, u32 firstVertex) override;
        void setViewport(i32 vpPosX, i32 vpPosY, u32 vpWidth, u32 vpHeight) override;
        void clear(ClearFlags flags, const vec4& color) override;
        void clear(ClearFlags flags) override;
        void initRenderContext() override;

        // --- Uniforms and bindings ---
        void bindTextures(std::span<const TextureBinding> textures) override;
        std::vector<ReflectedUniform> getProgramUniforms(ShaderProgramHandle handle) override;
        void submitUniforms(std::span<const UniformData> uniforms) override;
        i32 getUniformLocation(ShaderProgramHandle shader, const std::string& name) override;
        std::shared_ptr<RHIConstantBuffer> createConstantBuffer(u32 size) override;
        void setParameter(ShaderProgramHandle shader, const std::string& name, const mat4& matrix) override;
        void setParameter(ShaderProgramHandle shader, const std::string& name, const vec3& vector) override;
        void setParameter(ShaderProgramHandle shader, const std::string& name, i32 value) override;

        // --- Framebuffers ---
        std::unique_ptr<RHIFramebuffer> createFramebuffer(const FramebufferSpecification& specs) override;
        void bindFramebuffer(const RHIFramebuffer* framebuffer) override;
        void unbindFramebuffer() override;
        void blitFramebuffer(const RHIFramebuffer* source, const RHIFramebuffer* target, bool copyDepth = false) override;
        void readFramebufferPixels(const RHIFramebuffer* fb, u32 x, u32 y, u32 width, u32 height, void* outPixels) override;
        void attachCubemapFace(u32 faceIndex, u32 cubemapTexID) override;
        void framebufferTexture2D(u32 faceIndex, const CubemapData& tex, u32 mip) override;
        void framebufferTexture2D(const Texture& tex, u32 mip) override;

        // --- Meshes ---
        VertexInputHandle createEmptyVAO() override;
        void deleteVertexArrays(VertexInputHandle vao) override;
        MeshGPUHandle createMesh(const Mesh& mesh) override;
        void destroyMesh(MeshGPUHandle& mesh) override;

        // --- Textures, cubemaps and samplers ---
        Texture generateTexture(u32 width, u32 height, SamplerState& sampler, TextureFormat format = TextureFormat::RGBA8_UNORM) override;
        void allocateTexture(Texture& texture) override;
        void uploadTexture(Texture& texture, const void* pixels, bool generateMipmaps) override;
        void destroyTexture(Texture& texture) override;
        void generateMipmap(TextureType type) override;
        void bindShaderTexture(u32 slot, const Texture& tex) override;
        void bindToTarget(const Texture& tex) override;
        void unbindTexture() override;
        void bindSamplerState(u32 textureID, const SamplerState& state) override;
        void bindTextureCube(u32 slot, const CubemapData& tex) override;
        void uploadCubemap(CubemapData& data) override;
        void allocateCubemap(CubemapData& data, const SamplerState& state, bool withMipmaps) override;
        [[nodiscard]] GuiTextureHandle getGuiTextureHandle(const Texture& tex) const override;
    };
}
