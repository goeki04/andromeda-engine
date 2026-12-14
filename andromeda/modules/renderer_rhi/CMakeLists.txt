find_package(imgui REQUIRED)
find_package(glm REQUIRED)
find_package(SDL3 REQUIRED)

# Sources/dependencies for the currently selected ANDROMEDA_GRAPHICS_API backend (set in the
# top-level CMakeLists.txt). Every RHI wrapper (RHIConstantBuffer, RHIFramebuffer, ...) uses the
# Pimpl idiom: its public header is backend-agnostic, and exactly one backend's .cpp below
# provides the implementation, chosen at configure time - not at runtime. That's what lets those
# wrappers stay free of `virtual` without leaking GL/Vulkan/DirectX headers into consumers.
set(RENDERER_RHI_BACKEND_SOURCES "")
set(RENDERER_RHI_BACKEND_LIBRARIES "")
set(RENDERER_RHI_BACKEND_DEFINITIONS "")

if(ANDROMEDA_GRAPHICS_API STREQUAL "OpenGL")
    find_package(glew REQUIRED)

    set(RENDERER_RHI_BACKEND_SOURCES
        OpenGL/a_opengl_framebuffer.cpp
        OpenGL/a_opengl_upload.cpp
        OpenGL/a_OpenGLContext.cpp
        OpenGL/a_opengl_constant_buffer.cpp
        OpenGL/a_opengl_storage_buffer.cpp
        # ImGui's renderer backend belongs to the graphics backend; Vulkan/Metal bring their own.
        ${CMAKE_SOURCE_DIR}/bindings/imgui_impl_opengl3.cpp
    )
    set(RENDERER_RHI_BACKEND_LIBRARIES GLEW::GLEW)
    set(RENDERER_RHI_BACKEND_DEFINITIONS IMGUI_IMPL_OPENGL_LOADER_CUSTOM)

elseif(ANDROMEDA_GRAPHICS_API STREQUAL "Vulkan")
    find_package(VulkanHeaders REQUIRED)
    find_package(VulkanLoader REQUIRED)
    find_package(VulkanMemoryAllocator REQUIRED)

    set(RENDERER_RHI_BACKEND_SOURCES
        Vulkan/a_VulkanContext.cpp
        Vulkan/buffer/a_vulkan_constant_buffer.cpp
        Vulkan/buffer/a_vulkan_storage_buffer.cpp
        Vulkan/buffer/a_vulkan_framebuffer.cpp
        Vulkan/instance/a_vulkan_instance.cpp
        Vulkan/instance/a_vulkan_debug.cpp
        Vulkan/device/a_vulkan_logical_device.cpp
        Vulkan/device/a_vulkan_physical_device.cpp
        Vulkan/device/a_vulkan_allocator.cpp
        Vulkan/swapchain/a_vulkan_swapchain.cpp
        Vulkan/commands/a_vulkan_commands.cpp
        ${CMAKE_SOURCE_DIR}/bindings/imgui_impl_vulkan.cpp
    )

    set(RENDERER_RHI_BACKEND_LIBRARIES
        Vulkan::Headers
        Vulkan::Loader
        GPUOpen::VulkanMemoryAllocator
    )

elseif(ANDROMEDA_GRAPHICS_API STREQUAL "DirectX")
    message(FATAL_ERROR
        "ANDROMEDA_GRAPHICS_API=DirectX was selected, but modules/renderer_rhi has no DirectX "
        "backend yet (only modules/renderer_rhi/OpenGL/ is implemented). Add "
        "modules/renderer_rhi/DirectX/*.cpp implementing ConstantBufferImpl/FramebufferImpl/etc. "
        "and list them here before building with DirectX.")
elseif(ANDROMEDA_GRAPHICS_API STREQUAL "Metal")
    if(NOT APPLE)
        message(FATAL_ERROR
            "ANDROMEDA_GRAPHICS_API=Metal was selected, but modules/renderer_rhi has no Metal "
            "backend yet (only modules/renderer_rhi/OpenGL/ is implemented). Add "
            "modules/renderer_rhi/Metal/*.cpp implementing ConstantBufferImpl/FramebufferImpl/etc. "
            "and list them here before building with Metal.")
    endif()
elseif(ANDROMEDA_GRAPHICS_API STREQUAL "Unknown")
    message(FATAL_ERROR "Unknown ANDROMEDA_GRAPHICS_API '${ANDROMEDA_GRAPHICS_API}'. Valid values: OpenGL, Vulkan, DirectX, Metal.")
endif()

add_library(renderer_rhi STATIC
    ${RENDERER_RHI_BACKEND_SOURCES}
    # The SDL3 platform backend is API-neutral, but its Init call is per API
    # (InitForOpenGL/InitForVulkan/...), which the backend's IGraphicsContext::initGui() makes.
    ${CMAKE_SOURCE_DIR}/bindings/imgui_impl_sdl3.cpp
)
target_compile_definitions(renderer_rhi PRIVATE ${RENDERER_RHI_BACKEND_DEFINITIONS})

include(${CMAKE_SOURCE_DIR}/cmake/CompileShaders.cmake)

file(GLOB_RECURSE RHI_GLSL_SHADERS
     CONFIGURE_DEPENDS
     "${CMAKE_SOURCE_DIR}/modules/shader/*.vert"
     "${CMAKE_SOURCE_DIR}/modules/shader/*.frag"
     # particle.comp (GLSL) intentionally excluded - see comment in the root
     # CMakeLists.txt glob. Compute shaders are HLSL-only now.
)

compile_shaders(
    TARGET   renderer_rhi
    SHADERS  ${RHI_GLSL_SHADERS}
    OUT_DIR  "${CMAKE_BINARY_DIR}/shaders/spirv"
)

compile_hlsl_shader(
    TARGET       renderer_rhi
    SOURCE       "${CMAKE_SOURCE_DIR}/modules/shader/Compute/particle.hlsl"
    PROFILE      cs_6_0
    OUT_DIR      "${CMAKE_BINARY_DIR}/shaders/spirv"
    OUT_SPV_LIST HLSL_SPV_FILES
)
# Relayed up to the root CMakeLists.txt (a separate directory scope) so the
# HLSL-compiled .spv files also reach AndromedaReflector's ALL_SPV_FILES list.
set(RHI_HLSL_SPV_FILES ${HLSL_SPV_FILES} PARENT_SCOPE)

target_include_directories(renderer_rhi PUBLIC 
    .
    ${CMAKE_SOURCE_DIR}/bindings/
)
target_link_libraries(renderer_rhi PUBLIC
    sdl::sdl
    imgui::imgui
    glm::glm
    spirv-reflect-static

    definitions
)
# PRIVATE on purpose: code outside renderer_rhi cannot include the API headers (GL/glew.h, ...),
# so a direct API call outside the backend fails to compile instead of creeping back in.
target_link_libraries(renderer_rhi PRIVATE ${RENDERER_RHI_BACKEND_LIBRARIES})

andromeda_group_sources_by_folder()
