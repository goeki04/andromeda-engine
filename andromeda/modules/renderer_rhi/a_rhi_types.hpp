#pragma once

/**
 * @file a_rhi_types.hpp
 * @brief Backend-agnostic enums and small POD types shared across the RHI (render hardware interface).
 */

#include "a_primitives.hpp"
#include <string>
namespace Andromeda {
    /**
    * @enum ShaderDataType
    * @brief Supported uniform and input data types for shader communication.
    */
    enum class ShaderDataType {
        Mat4, Mat3, Vec4, Vec3, Vec2, Float, Int, Texture2D, TextureCube
    };

    enum class GraphicsDeviceType {
        Integrated, Discrete, Virtual, Unknown
    };

    struct DeviceInfo {
        std::string api;
        std::string apiVersion;      
        std::string shadingLanguage;
        std::string deviceName;      
        std::string vendor;          
        u32 vendorId = 0;            
        GraphicsDeviceType type = GraphicsDeviceType::Unknown;
        std::string driverVersion;  
        u64 videoMemoryBytes = 0;   
        bool unifiedMemory = false;
    };

    /**
     * @enum CullMode
     * @brief Defines the polygon culling behavior for the rasterizer.
     */
    enum class CullMode {
        None, Back, Front
    };

    /**
	 * @enum FillMode
	 * @brief DrawMode is primarily used for instanced rendering to tell the GPU how to interpret the vertex data.
     */
	enum class DrawMode {
		Triangles, Lines, Points
	};

    /**
     * @enum BufferUsage
     * @brief Hints how a GPU buffer's data will be accessed, mirroring OpenGL's usage tokens.
     * @details The first word describes update frequency (Stream = once and used a few times,
     *          Static = set once and used many times, Dynamic = updated repeatedly), the second
     *          the access pattern (Draw = CPU writes/GPU reads, Read = GPU writes/CPU reads,
     *          Copy = GPU writes/GPU reads).
     */
    enum class BufferUsage {
        StreamDraw, StreamRead, StreamCopy,    ///< Data set once, used at most a few times.
        StaticDraw, StaticRead, StaticCopy,    ///< Data set once, used many times.
        DynamicDraw, DynamicRead, DynamicCopy  ///< Data updated frequently.
    };

    /**
     * @enum DepthFunc
     * @brief Defines the comparison function for the depth test.
     */
    enum class DepthFunc { Less, Equal, LEqual };

    /**
     * @enum BlendMode
     * @brief Defines the blending equation used for transparent objects.
     */
    enum class BlendMode { None, AlphaBlend };

    /**
     * @enum RasterizerMode
     * @brief Determines how polygons are rasterized (e.g., solid or wireframe).
     */
    enum class RasterizerMode { Fill, Wireframe };

    /**
     * @struct RenderPassSpecs
     * @brief Encapsulates the global state configuration for a render pass.
     * * Used by the IGraphicsContext to update pipeline state (culling, depth test, etc.)
     * before issuing draw commands.
     */
    struct RenderPassSpecs {
        RasterizerMode rasterizerMode = RasterizerMode::Fill; ///< Whether polygons are rasterized solid or as wireframe.
        CullMode cullMode = CullMode::Back;                   ///< Which polygon winding to discard, if any.
        bool depthTest = true;                                ///< Whether the depth test is enabled for this pass.
        DepthFunc depthFunction = DepthFunc::Less;             ///< Comparison function used by the depth test.
        BlendMode blendMode = BlendMode::None;                ///< Blending equation used for transparent geometry.
        bool depthWrite = true;
    };

    /**
     * @struct ShaderProgramHandle
     * @brief An opaque handle to an underlying GPU shader program.
     */
    struct ShaderProgramHandle {
        u32 apiID = 0; ///< Backend-specific program id (e.g. an OpenGL program object); 0 = not created.
    };

    /**
     * @struct VertexInputHandle
     * @brief An opaque handle to the vertex input state of a mesh (e.g. an OpenGL VAO).
     */
    struct VertexInputHandle {
        u32 apiID = 0; ///< Backend-specific vertex input id; 0 = not created.

        [[nodiscard]] bool isValid() const { return apiID != 0; }
    };

    /**
     * @struct MeshGPUHandle
     * @brief The GPU-side objects of an uploaded mesh, created by IGraphicsContext::createMesh().
     * @details The buffer ids are backend-specific (OpenGL: buffer object names); only the
     *          backend that created them interprets them.
     */
    struct MeshGPUHandle {
        VertexInputHandle vao{};  ///< Vertex input state the mesh is drawn with.
        u32 vertexBuffer = 0;     ///< Backend id of the vertex data buffer.
        u32 indexBuffer = 0;      ///< Backend id of the index data buffer.
        u32 indexCount = 0;       ///< Number of indices, for the draw call.
    };

    /**
     * @struct TextureBinding
     * @brief Associates a texture with a specific GPU binding slot.
     */
    struct TextureBinding {
        u32 apiID = 0; ///< Backend-specific texture id.
        u32 slot = 0;  ///< The sampler/binding slot the texture is bound to.
    };

    /**
     * @struct ReflectedUniform
     * @brief Metadata for a uniform variable discovered via shader reflection.
     */
    struct ReflectedUniform {
        std::string name;    ///< The uniform's name as declared in the shader source.
        u32 location;        ///< The GPU-assigned location of the uniform within its program.
        ShaderDataType type; ///< The uniform's platform-agnostic data type.
    };

    /**
     * @struct UniformData
     * @brief Encapsulates uniform data to be uploaded to the GPU.
     */
    struct UniformData {
        u32 location;        ///< The GPU-assigned location to upload this value to.
        u32 size;             ///< Size of the value pointed to by @c dataPtr, in bytes.
        const void* dataPtr; ///< Pointer to the raw bytes to upload; must stay valid for the duration of the upload call.
        ShaderDataType type; ///< The value's platform-agnostic data type.
    };

    /**
     * @brief Opaque texture handle for the GUI backend (ImTextureID).
     * @details OpenGL: GL texture name, Vulkan: VkDescriptorSet, D3D12: GPU descriptor handle.
     *          0 means "no texture".
     */
    using GuiTextureHandle = u64;
}