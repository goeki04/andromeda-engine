find_package(SDL3 REQUIRED)
find_package(stb REQUIRED)

find_package(nlohmann_json REQUIRED)
find_package(imgui REQUIRED)
find_package(spdlog REQUIRED)
add_library(core STATIC
        "a_subsystem_manager.cpp"
        "window_manager.cpp"
    )

target_include_directories(core PUBLIC . service)
target_compile_definitions(core PRIVATE ASSET_PATH="${CMAKE_SOURCE_DIR}/assets/")
target_link_libraries(core PUBLIC
    sdl::sdl
    stb::stb
    spdlog::spdlog
    definitions
    # WindowManager asks the graphics backend which window it needs (IGraphicsContext).
    renderer_rhi
)

andromeda_group_sources_by_folder()
