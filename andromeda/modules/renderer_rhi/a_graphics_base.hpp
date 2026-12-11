#pragma once

/**
 * @file a_graphics_base.hpp
 * @brief Common include hub for the windowing/UI stack: SDL3, Dear ImGui and its SDL3 platform backend.
 *
 * @details Deliberately API-free: the graphics API headers (GL/glew.h, ...) and ImGui's renderer
 *          backend are only included inside the graphics backend (modules/renderer_rhi/<API>/).
 */

#include <SDL3/SDL.h>

#include "imgui.h"
#include "imgui_impl_sdl3.h"