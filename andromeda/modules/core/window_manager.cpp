#include "window_manager.hpp"
#include "stb_image.h"
#include <cstring>
#include <stdexcept>
#include "a_primitives.hpp"
#include "a_IGraphicsContext.hpp"
#include <iostream>
namespace Andromeda::Window {
    // Defined here, where IGraphicsContext is complete, so the unique_ptr can delete it.
    WindowManager::WindowManager() = default;
    WindowManager::~WindowManager() = default;

    SDL_Surface* WindowManager::CreateSDLSurface(const char* path)
    {
        i32 w, h, channels;
        unsigned char* pixels = stbi_load(path, &w, &h, &channels, 4);
        if (!pixels) {
            SDL_Log("Failed to load image: %s", stbi_failure_reason());
            return nullptr;
        }

        SDL_Surface* surface = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32);
        if (!surface) {
            stbi_image_free(pixels);
            SDL_Log("Failed to create surface: %s", SDL_GetError());
            return nullptr;
        }
        SDL_LockSurface(surface);
        std::memcpy(surface->pixels, pixels, (size_t)w * (size_t)h * 4);
        SDL_UnlockSurface(surface);

        stbi_image_free(pixels);
        return surface;
    }
    void WindowManager::start() {

        // SDL_WindowFlags is a Uint64 in SDL3 - an i16 silently truncates every flag >= 0x8000.
        SDL_WindowFlags windowFlags = 0;
        SDL_Surface* surface = CreateSDLSurface(ASSET_PATH "logo.png");

        windowFlags |= SDL_WINDOW_MAXIMIZED;
        windowFlags |= SDL_WINDOW_RESIZABLE;
        // Without this the window is created at logical size on a scaled display, so the whole
        // UI is rendered below native resolution and looks soft / pixelated.
        windowFlags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;

        if (!m_GraphicsContext) {
            m_OwnedContext = createGraphicsContext();
            m_GraphicsContext = m_OwnedContext.get();
        }
        // The backend adds what its API needs (SDL_WINDOW_OPENGL, SDL_WINDOW_VULKAN, ...).
        windowFlags |= static_cast<SDL_WindowFlags>(m_GraphicsContext->prepareWindowCreation());
        g_Window = SDL_CreateWindow("Andromeda", NULL, NULL, windowFlags);
        if (!g_Window) {
            throw std::runtime_error("Failed to call SDL_CreateWindow!");
        }

        SDL_GetWindowSizeInPixels(g_Window, &g_WindowWidth, &g_WindowHeight);
        SDL_SetWindowMinimumSize(g_Window, g_WindowWidth, g_WindowHeight);
        SDL_SetWindowIcon(g_Window, surface);
        m_GraphicsContext->attachWindow(g_Window);
    }

    void WindowManager::destroy() {
        m_GraphicsContext->detachWindow(g_Window);
        SDL_DestroyWindow(g_Window);
        SDL_Quit();
    }
}