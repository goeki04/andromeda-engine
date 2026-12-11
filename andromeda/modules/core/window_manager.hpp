#pragma once

/**
 * @file window_manager.hpp
 * @brief Subsystem that owns the application's SDL window.
 */

#include "a_ISubsystem.hpp"
#include <SDL3/SDL.h>
#include <memory>
#include <string_view>

namespace Andromeda { class IGraphicsContext; }

/**
 * @namespace Andromeda::Window
 * @brief Global window state and the subsystem that manages its lifetime.
 */
namespace Andromeda::Window {
	inline SDL_Window* g_Window = nullptr;        ///< The application's main SDL window (global handle).
	inline int g_WindowWidth = 0, g_WindowHeight = 0; ///< Current window dimensions in pixels.

	/**
	 * @class WindowManager
	 * @brief Creates and tears down the SDL window as an engine subsystem.
	 * @details Which window flags and API context the window needs is decided by the graphics
	 *          backend (IGraphicsContext::prepareWindowCreation() / attachWindow()), so this class
	 *          stays the same for OpenGL, Vulkan and Metal.
	 */
	class WindowManager : public ISubsystem {
	public:
		WindowManager();
		~WindowManager() override;

		/**
		 * @brief Hands the window manager the graphics context to create the window for. Call before start().
		 * @param context Non-owning. If none is set, start() creates and owns one via
		 *                createGraphicsContext() (used by the GL tests).
		 */
		void setGraphicsContext(IGraphicsContext* context) { m_GraphicsContext = context; }

		/** @brief Creates the SDL window and the backend's device/context for it, and sets the window icon. */
		void start() override;

		/** @brief Destroys the SDL window and shuts SDL down. */
		void destroy() override;

		/**
		 * @brief Gets the static compile-time string identifier of the subsystem.
		 * @return A string_view containing "WindowManager".
		 */
		static constexpr std::string_view GetStaticName() { return "WindowManager"; }

		/**
		 * @brief Gets the runtime string identifier of the subsystem.
		 * @return A C-string containing the subsystem's name.
		 */
		const char* getSubsystemName() const override {
			return GetStaticName().data();
		}
	private:
		/**
		 * @brief Loads an image from disk into an SDL surface (e.g. for the window icon).
		 * @param path Filesystem path to the image.
		 * @return A newly created SDL_Surface, or nullptr on failure.
		 */
		static SDL_Surface* CreateSDLSurface(const char* path);

		std::unique_ptr<IGraphicsContext> m_OwnedContext;  ///< Only set when nobody injected a context.
		IGraphicsContext* m_GraphicsContext = nullptr;     ///< The backend the window is created for.
	};
}