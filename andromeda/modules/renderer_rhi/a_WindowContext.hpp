#pragma once
#include <SDL3/SDL_video.h>

/**
 * @brief The OS window the editor draws into.
 * @details API-specific handles (GL context, Vulkan surface, ...) live in the graphics backend,
 *          see IGraphicsContext::attachWindow().
 */
struct WindowContext
{
    /** @brief Pointer to the SDL window instance. */
    SDL_Window* window = nullptr;
};
