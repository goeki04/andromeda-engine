#pragma once

/**
 * @file a_IGraphicsContext.hpp
 * @brief The render hardware interface (RHI): the abstract graphics backend the engine renders through.
 */

#include <string>
#include "a_primitives.hpp"
#include <span>
#include <vector>
#include "a_rhi_types.hpp"
#include <memory>
#include "a_rhi_framebuffer.hpp"
#include "a_clearFlags.hpp"
#include "a_rhi_constant_buffer.hpp"
#include "a_samplerState.hpp"
#include "a_texture.hpp"

struct SDL_Window;
struct ImDrawData;

namespace Andromeda {
	struct CubemapData;
	struct Mesh;

	/**
	 * @class IGraphicsContext
	 * @brief Abstract interface over a graphics backend (shaders, compute, buffers, textures, framebuffers, draw calls).
	 *
	 * @details All renderer code issues GPU commands through this interface rather than calling a
	 *          specific API directly, so that backends (currently @c OpenGLContext) can be swapped
	 *          without touching the renderer. Methods come in groups: window/device setup, GUI,
	 *          shader/compute program management, drawing and pipeline state, framebuffers,
	 *          meshes, textures/samplers and uniform/parameter upload.
	 */
	class IGraphicsContext {
    protected:
        DeviceInfo m_DeviceInfo; ///< Filled once by the backend in attachWindow(); empty before that.
	public:
		virtual ~IGraphicsContext() = default;
        u32 m_FrameCount = 0;

        /**
         * @brief Name, vendor, versions and memory of the active device.
         * @details Queried once in attachWindow(), so calling this every frame costs nothing.
         *          Before attachWindow() (or without it, e.g. a shared GL test context) all fields
         *          are empty.
         */
        [[nodiscard]] const DeviceInfo& getDeviceInfo() const { return m_DeviceInfo; }
		/**
		 * @brief Prepares SDL for a window this backend can render into.
		 * @details Runs before SDL_CreateWindow(); sets whatever SDL needs to know up front
		 *          (e.g. OpenGL context attributes).
		 * @return SDL_WindowFlags the window must be created with (e.g. SDL_WINDOW_OPENGL).
		 */
		virtual u64 prepareWindowCreation() = 0;

		/**
		 * @brief Creates the API device/context for a freshly created window.
		 * @param window The window to render into.
		 * @throws std::runtime_error If the device cannot be created or lacks required features.
		 */
		virtual void attachWindow(SDL_Window* window) = 0;

		virtual void detachWindow(SDL_Window* window) = 0;

		/** @brief Shows the finished frame in the window (swap/present). */
		virtual void present(SDL_Window* window) = 0;
		/** @} */

		/** @name GUI (Dear ImGui renderer backend)
		 *  The ImGui context itself is created by the GuiRenderer; these calls connect it to the API.
		 *  @{ */

		/** @brief Initializes the ImGui platform and renderer backends for @p window. */
		virtual void initGui(SDL_Window* window) = 0;

		/** @brief Shuts down what initGui() set up. */
		virtual void shutdownGui() = 0;

		/** @brief Starts a GUI frame on the renderer side; call before ImGui::NewFrame(). */
		virtual void beginGuiFrame() = 0;

		/** @brief Records the GUI draw data of the main viewport. */
		virtual void renderGui(ImDrawData* drawData) = 0;

		/** @brief Updates and renders ImGui's extra platform windows (multi-viewport). */
		virtual void renderGuiPlatformWindows() = 0;
		/** @} */

		/**
		 * @brief Creates a shader program from a vertex and a fragment shader.
		 * @details The paths name the GLSL sources. How a backend turns them into a program is
		 *          its own business: OpenGL compiles the text at runtime, a Vulkan backend would
		 *          load the SPIR-V the build compiles from them (glslangValidator -V).
		 * @param vertSrc Path of the vertex shader source.
		 * @param fragSrc Path of the fragment shader source.
		 * @return A handle to the created program.
		 */
		virtual ShaderProgramHandle createShaderProgram(const std::string& vertSrc, const std::string& fragSrc) = 0;

		/**
		 * @brief Compiles and links a compute shader into a standalone program.
		 * @param computeSrc Path to (or source of) the compute shader.
		 * @return A handle to the created compute program.
		 */
		virtual ShaderProgramHandle createComputeProgram(const std::string& computeSrc) = 0;
		virtual ShaderProgramHandle createComputeProgram(const std::string& computeSrc, const char* entryPoint, const char* stageName) = 0;

		/** @brief Destroys a shader program and frees its GPU resources. */
		virtual void destroyShaderProgram(ShaderProgramHandle handle) = 0;

		/** @brief Makes the given shader program active for subsequent draw/dispatch calls. */
		virtual void bindShaderProgram(ShaderProgramHandle handle) = 0;

		/**
		 * @brief Dispatches a compute shader over a 3D grid of work groups.
		 * @param handle The compute program to run.
		 * @param groupCountX Number of work groups in X.
		 * @param groupCountY Number of work groups in Y.
		 * @param groupCountZ Number of work groups in Z.
		 * @note A memory barrier is required between writing a buffer here and reading it in a later pass.
		 */
		virtual void dispatchCompute(ShaderProgramHandle handle, u32 groupCountX, u32 groupCountY, u32 groupCountZ) = 0;

		/** @brief Applies pipeline state (culling, depth test, blend, raster mode) for the next draws. */
		virtual void setRenderPassSpecs(const RenderPassSpecs& specs) = 0;


		/**
		 * @brief Issues an indexed draw call.
		 * @param vaoID The vertex array to draw from.
		 * @param indexCount Number of indices to render.
		 */
		/** @param indexOffset First index to draw, for rendering one Submesh out of a shared index buffer. */
		virtual void drawIndexed(VertexInputHandle vao, u32 indexCount, u32 indexOffset = 0) = 0;

		/**
		 * @brief Issues a non-indexed draw call.
		 * @param vao The vertex array to draw from.
		 * @param vertexCount Number of vertices to render.
		 */
		virtual void drawArrays(VertexInputHandle vao, u32 vertexCount) = 0;

		/** @brief Binds a set of textures to their target slots for the active shader. */
		virtual void bindTextures(std::span<const TextureBinding> texture) = 0;
		/**
		 * @brief Reflects the active uniforms of a shader program.
		 * @param handle The program to inspect.
		 * @return Metadata for each discovered uniform.
		 */
		virtual std::vector<ReflectedUniform> getProgramUniforms(ShaderProgramHandle handle) = 0;

		/** @brief Uploads a batch of uniform values to the active program in one call. */
		virtual void submitUniforms(std::span<const UniformData> uniforms) = 0;

		/** @brief Binds a framebuffer as the active render target. */
		virtual void bindFramebuffer(const RHIFramebuffer* framebuffer) = 0;

		/** @brief Unbinds the current framebuffer, restoring the default (window) target. */
		virtual void unbindFramebuffer() = 0;

		/**
		 * @brief Copies the contents of one framebuffer into another.
		 * @param source Source framebuffer.
		 * @param target Destination framebuffer (nullptr targets the default framebuffer).
		 * @param copyDepth Whether to also blit the depth buffer.
		 */
		virtual void blitFramebuffer(const RHIFramebuffer* source, const RHIFramebuffer* target, bool copyDepth = false) = 0;

		/**
		 * @brief Reads a rectangle of a framebuffer's first color attachment back into CPU memory.
		 *
		 * @details Used where the CPU has to see what was rendered rather than just display it, for
		 *          example to persist baked images (the asset preview atlas) to disk.
		 *
		 * @param fb The framebuffer to read from; nullptr reads the default (window) framebuffer.
		 * @param x Left edge of the rectangle, in pixels measured from the attachment's bottom-left.
		 * @param y Bottom edge of the rectangle.
		 * @param width Width of the rectangle in pixels.
		 * @param height Height of the rectangle in pixels.
		 * @param outPixels Destination buffer, owned by the caller, which must hold at least
		 *                  @p width * @p height RGBA8 pixels.
		 *
		 * @note Rows arrive bottom-up, because that is the order a framebuffer stores them. Image
		 *       files are top-down, so writing the result out needs a vertical flip.
		 * @note Only valid for a single-sample framebuffer. Reading a multisampled one fails;
		 *       resolve it with @c blitFramebuffer() first and read the resolve target.
		 * @note Synchronous: this waits until the GPU has finished rendering into @p fb, so it
		 *       stalls the pipeline and does not belong in a per-frame path.
		 */
		virtual void readFramebufferPixels(const RHIFramebuffer* fb, u32 x, u32 y, u32 width, u32 height, void* outPixels) = 0;

		/** @brief Creates a framebuffer matching the given specification. */
		virtual std::unique_ptr<RHIFramebuffer> createFramebuffer(const FramebufferSpecification& specs) = 0;
		/** @brief Creates an empty vertex array object (e.g. for attribute-less / SSBO-driven draws). */
		virtual VertexInputHandle createEmptyVAO() = 0;

		/** @brief Clears the selected buffers to a specific color. */
		virtual void clear(ClearFlags flags, const vec4& color) = 0;

		/** @brief Clears the selected buffers using the current clear state. */
		virtual void clear(ClearFlags flags) = 0;

		/**
		 * @brief Sets the active viewport rectangle.
		 * @param vpPosX X offset in pixels.
		 * @param vpPosY Y offset in pixels.
		 * @param vpWidth Width in pixels.
		 * @param vpHeight Height in pixels.
		 */
		virtual void setViewport(i32 vpPosX, i32 vpPosY, u32 vpWidth, u32 vpHeight) = 0;

		/** @brief Deletes a vertex array object. */
		virtual void deleteVertexArrays(VertexInputHandle vao) = 0;

		/**
		 * @brief Uploads a mesh's vertex and index data and sets up its vertex input state.
		 * @param mesh The CPU-side mesh (layout: position, normal, uv, color).
		 * @return The GPU handles; draw with drawIndexed(handle.vao, ...).
		 */
		virtual MeshGPUHandle createMesh(const Mesh& mesh) = 0;

		/** @brief Releases what createMesh() created and resets @p mesh. */
		virtual void destroyMesh(MeshGPUHandle& mesh) = 0;

		/** @brief Looks up the location of a named uniform within a shader program. */
		virtual i32 getUniformLocation(ShaderProgramHandle shader, const std::string& name) = 0;

		/**
		 * @brief Creates a constant/uniform buffer of the given size.
		 * @param size Buffer size in bytes.
		 * @return A shared pointer to the created buffer.
		 */
		virtual std::shared_ptr<RHIConstantBuffer> createConstantBuffer(u32 size) = 0;

		/** @brief Binds a 2D texture to a shader sampler slot. */
		virtual void bindShaderTexture(u32 slot, const Texture& tex) = 0;

		/** @brief Binds a texture as the active operation target (e.g. for parameter changes). */
		virtual void bindToTarget(const Texture& tex) = 0;

		/** @brief Unbinds the currently bound texture. */
		virtual void unbindTexture() = 0;

		/** @brief Attaches a single cubemap face to the bound framebuffer (used during cubemap baking). */
		virtual void attachCubemapFace(u32 faceIndex, u32 cubemapTexID) = 0;

		/** @brief Binds a cubemap texture to a shader sampler slot. */
		virtual void bindTextureCube(u32 slot,const CubemapData& tex) = 0;

		/**
		 * @brief Uploads a loaded cubemap source and frees its CPU pixel buffers afterwards.
		 * @details HDR sources (@c isHDR) are an equirectangular panorama and become a float 2D
		 *          texture - the input of the cubemap bake. LDR sources become a six-face cubemap.
		 * @param data The loaded source; receives the texture id in @c textureID.
		 */
		virtual void uploadCubemap(CubemapData& data) = 0;

		/**
		 * @brief Creates an empty float (RGB16F) cubemap to render into, e.g. during IBL baking.
		 * @param data Provides the face size (@c width x @c height); receives the texture id.
		 * @param state Sampler to apply; must have @c TextureType::Cubemap or nothing is created.
		 * @param withMipmaps Whether to allocate the full mip chain (needed when rendering into mips).
		 */
		virtual void allocateCubemap(CubemapData& data, const SamplerState& state, bool withMipmaps) = 0;

		/** @brief Attaches a specific cubemap face + mip level to the bound framebuffer. */
		virtual void framebufferTexture2D(u32 faceIndex,const CubemapData& tex, u32 mip) = 0;

		/** @brief Attaches a 2D texture mip level to the bound framebuffer. */
		virtual void framebufferTexture2D(const Texture& tex, u32 mip) = 0;

		/** @brief Applies a sampler state (filtering/wrapping) to a texture. */
		virtual void bindSamplerState(u32 textureID, const SamplerState& state) = 0;

		/** @brief Initializes the render context and global backend state. */
		virtual void initRenderContext() = 0;

		/** @brief Allocates GPU memory for a pre-configured texture (must run on the render thread). */
		virtual void allocateTexture(Texture& texture) = 0;

		/**
		 * @brief Creates a 2D texture and fills it with pixel data in one step.
		 * @param texture Pre-configured texture (size, format, sampler); receives the backend handle.
		 * @param pixels Tightly packed rows matching @c texture.internalFormat, first row first.
		 * @param generateMipmaps Whether to build the full mip chain after the upload. Needed for
		 *                        min filters that sample mips (Billinear/Trillinear).
		 */
		virtual void uploadTexture(Texture& texture, const void* pixels, bool generateMipmaps) = 0;

		virtual void destroyTexture(Texture& texture) = 0;
		/**
		 * @brief Creates and allocates a new texture of the given size, sampler and format.
		 * @param width Texture width in pixels.
		 * @param height Texture height in pixels.
		 * @param sampler Sampling configuration.
		 * @param format Storage format (defaults to RGBA8_UNORM).
		 * @return The created texture.
		 */
		virtual Texture generateTexture(u32 width, u32 height, SamplerState& sampler, TextureFormat format = TextureFormat::RGBA8_UNORM) = 0;

		/** @brief Generates the mipmap chain for the currently bound texture of the given type. */
		virtual void generateMipmap(TextureType type) = 0;

		/**
		 * @brief Turns a texture into a handle the GUI backend can draw (ImGui::Image / AddImage).
		 * @param tex The texture to show.
		 * @return The backend-specific GUI handle, or 0 if the texture has not been allocated.
		 */
		[[nodiscard]] virtual GuiTextureHandle getGuiTextureHandle(const Texture& tex) const = 0;
		/// <summary>
		/// This should be optimized in future and is DEFINITELY not the way to go. Instead of storing uniform locations we should use SPIRV-Reflect.
		/// </summary>

		/** @brief Sets a mat4 uniform by name on the given shader program. */
		virtual void setParameter(ShaderProgramHandle shader, const std::string& name, const mat4& matrix) = 0;

		/** @brief Sets a vec3 uniform by name on the given shader program. */
		virtual void setParameter(ShaderProgramHandle shader, const std::string& name, const vec3& vector) = 0;

		/** @brief Sets an int uniform by name on the given shader program. */
		virtual void setParameter(ShaderProgramHandle shader, const std::string& name, i32 value) = 0;

		/** @brief Draws multiple instances of a mesh using instancing. */
		virtual void drawInstanced(DrawMode mode, u32 vertexCount, u32 instanceCount, u32 firstVertex) = 0;
	};

	/**
	 * @brief Creates the graphics context of the backend compiled into this build.
	 * @details Defined once per backend (currently OpenGL/a_OpenGLContext.cpp); CMake picks the
	 *          backend via ANDROMEDA_GRAPHICS_API, so exactly one definition is ever linked. This is
	 *          the only place that names the concrete context type - callers see IGraphicsContext.
	 * @note Only creates the object. initRenderContext() still has to run once the window's native
	 *       context exists.
	 */
	[[nodiscard]] std::unique_ptr<IGraphicsContext> createGraphicsContext();
}