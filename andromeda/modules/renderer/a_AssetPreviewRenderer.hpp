#pragma once
#include <unordered_map>
#include "a_rhi_framebuffer.hpp"
#include "a_IGraphicsContext.hpp"
#include "resource_manager.h"
#include "a_FrameConstants.hpp"

namespace Andromeda
{

    struct PreviewPassSpecs
    {
        RenderPassSpecs scene;
        RenderPassSpecs postProcess;
    };

    class AssetPreviewRenderer
    {
    public:
        explicit AssetPreviewRenderer(IGraphicsContext* ctx, ResourceManager* rm, FrameConstants* frameConstant)
        {
            m_FrameConstants = frameConstant;
            m_RenderContext = ctx;
            m_ResourceManager = rm;
        }
        void renderFramebufferPreview(u32 meshID);
        void cachePreviewTextures();
        void initialize();
        void drawPreviewFramebuffer(u32 meshID, SamplerState& outputTex, const std::shared_ptr<Material>& postMaterial, const PreviewPassSpecs& specs);
        void drawPreviewMesh(u32 meshID, const Mesh& mesh, const mat4& modelData);
        void readTextureAtlas();
        void writeTextureAtlas();
        void refresh(const MeshReloaded& event);

        /**
         * @brief Releases the thumbnail textures while the graphics context is still alive.
         * @details Has to be called from the owner's destroy(), not from a destructor - by the
         *          time members are torn down the context may already be gone, and the GL
         *          handles would leak until the process exits.
         */
        void destroyRHIResources();
    private:
        IGraphicsContext* m_RenderContext;
        std::unique_ptr<RHIFramebuffer> m_PreviewFbo;
        std::unique_ptr<RHIFramebuffer> m_PreviewResolveFbo;
        std::unique_ptr<RHIFramebuffer> m_PreviewPostFbo;
        std::unordered_map<u32, Texture> m_PreviewTextures;
        VertexInputHandle m_FullscreenVao{};
        Texture m_TextureAtlas;
        ResourceManager* m_ResourceManager;
        FrameConstants* m_FrameConstants;
        PreviewPassSpecs m_RenderPassSpecs;
        std::shared_ptr<Material> m_PostProcessMaterial;
        void createFbo(IGraphicsContext* ctx);
        void uploadCameraAndLightData();
    };
}
