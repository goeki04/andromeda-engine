#pragma once

#include "a_primitives.hpp"
#include "a_rhi_types.hpp"

namespace Andromeda {
        /**
     * @brief Maps a backend-agnostic @c BufferUsage to its raw OpenGL enum value.
     * @param usage The usage hint to translate.
     * @return The corresponding GL usage constant (defaults to GL_DYNAMIC_DRAW for unknown values).
     */
        [[nodiscard]] inline constexpr u32 BufferUsageToGL(BufferUsage usage) noexcept {
        switch (usage) {
        case BufferUsage::StreamDraw:
            return 0x88E0; // GL_STREAM_DRAW
        case BufferUsage::StreamRead:
            return 0x88E1; // GL_STREAM_READ
        case BufferUsage::StreamCopy:
            return 0x88E2; // GL_STREAM_COPY

        case BufferUsage::StaticDraw:
            return 0x88E4; // GL_STATIC_DRAW
        case BufferUsage::StaticRead:
            return 0x88E5; // GL_STATIC_READ
        case BufferUsage::StaticCopy:
            return 0x88E6; // GL_STATIC_COPY

        case BufferUsage::DynamicDraw:
            return 0x88E8; // GL_DYNAMIC_DRAW
        case BufferUsage::DynamicRead:
            return 0x88E9; // GL_DYNAMIC_READ
        case BufferUsage::DynamicCopy:
            return 0x88EA; // GL_DYNAMIC_COPY
        }
        return 0x88E8; // Fallback (GL_DYNAMIC_DRAW)
    }

}