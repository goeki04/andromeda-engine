/**
 * @file a_vulkan_framebuffer.cpp
 * @brief Vulkan implementation of RHIFramebuffer - for now a stub, so the Vulkan build links.
 * @details Compiled in only when ANDROMEDA_GRAPHICS_API=Vulkan (see modules/renderer_rhi/CMakeLists.txt).
 *          Will hold the attachment images (VkImage + VkImageView via VMA); with dynamic rendering
 *          there is no VkFramebuffer object.
 */

#include "a_rhi_framebuffer.hpp"

namespace Andromeda {
	/**
	 * @brief Vulkan state of a framebuffer.
	 * @details Keeps the specification, because the renderer reads sizes and formats back from it,
	 *          and one empty texture, because getColorAttachmentTexture() returns a reference.
	 */
	class FramebufferImpl {
	public:
		explicit FramebufferImpl(const FramebufferSpecification& specs) : m_Specs(specs) {}

		FramebufferSpecification m_Specs; ///< Size, samples and attachment formats as requested.
		Texture m_EmptyAttachment;        ///< Returned for every color attachment until images exist.
	};

	RHIFramebuffer::RHIFramebuffer(const FramebufferSpecification& specs)
		: m_Impl(std::make_unique<FramebufferImpl>(specs)) {}
	RHIFramebuffer::~RHIFramebuffer() = default;

	RHIFramebuffer::RHIFramebuffer(RHIFramebuffer&& other) noexcept = default;
	RHIFramebuffer& RHIFramebuffer::operator=(RHIFramebuffer&& other) noexcept = default;

	void RHIFramebuffer::resize(const ivec2& newSize) {
		m_Impl->m_Specs.width = static_cast<u32>(newSize.x);
		m_Impl->m_Specs.height = static_cast<u32>(newSize.y);
	}

	const FramebufferSpecification& RHIFramebuffer::getSpecification() const { return m_Impl->m_Specs; }
	const Texture& RHIFramebuffer::getColorAttachmentTexture(i32) const { return m_Impl->m_EmptyAttachment; }
	u32 RHIFramebuffer::getFramebufferID() const { return 0; }
}
