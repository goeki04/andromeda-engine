/**
 * @file a_vulkan_constant_buffer.cpp
 * @brief Vulkan implementation of RHIConstantBuffer - for now a stub, so the Vulkan build links.
 * @details Compiled in only when ANDROMEDA_GRAPHICS_API=Vulkan (see modules/renderer_rhi/CMakeLists.txt).
 *          Will become a VkBuffer (VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT) allocated through VMA.
 */

#include "a_rhi_constant_buffer.hpp"

namespace Andromeda {

	/** @brief Vulkan state of a constant buffer. Empty until the buffer is implemented. */
	class ConstantBufferImpl {};

	RHIConstantBuffer::RHIConstantBuffer() : m_Impl(std::make_unique<ConstantBufferImpl>()) {}
	RHIConstantBuffer::~RHIConstantBuffer() = default;

	RHIConstantBuffer::RHIConstantBuffer(RHIConstantBuffer&& other) noexcept = default;
	RHIConstantBuffer& RHIConstantBuffer::operator=(RHIConstantBuffer&& other) noexcept = default;

	void RHIConstantBuffer::initialize(i32) {}
	void RHIConstantBuffer::setData(const void*, i32) {}
	void RHIConstantBuffer::bind(u32) {}
}
