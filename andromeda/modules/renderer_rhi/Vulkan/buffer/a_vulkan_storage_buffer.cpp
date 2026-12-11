/**
 * @file a_vulkan_storage_buffer.cpp
 * @brief Vulkan implementation of RHIStorageBuffer - for now a stub, so the Vulkan build links.
 * @details Compiled in only when ANDROMEDA_GRAPHICS_API=Vulkan (see modules/renderer_rhi/CMakeLists.txt).
 *          Will become a VkBuffer (VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) allocated through VMA.
 */

#include "a_rhi_storage_buffer.hpp"

namespace Andromeda {

	/** @brief Vulkan state of a storage buffer. Only remembers its size until the buffer is implemented. */
	class StorageBufferImpl {
	public:
		u32 m_Size = 0; ///< Size passed to create(), so getSize() answers like a real buffer would.
	};

	RHIStorageBuffer::RHIStorageBuffer() : m_Impl(std::make_unique<StorageBufferImpl>()) {}
	RHIStorageBuffer::~RHIStorageBuffer() = default;

	RHIStorageBuffer::RHIStorageBuffer(RHIStorageBuffer&& other) noexcept = default;
	RHIStorageBuffer& RHIStorageBuffer::operator=(RHIStorageBuffer&& other) noexcept = default;

	void RHIStorageBuffer::bind(u32) {}
	void RHIStorageBuffer::setData(const void*, u32, u32) {}
	void RHIStorageBuffer::create(BufferUsage, const u32 size, const void*) { m_Impl->m_Size = size; }
	void RHIStorageBuffer::clear() { m_Impl->m_Size = 0; }
	u32 RHIStorageBuffer::getSize() const { return m_Impl->m_Size; }
}
