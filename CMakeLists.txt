cmake_minimum_required(VERSION 3.20)
project(BanglarDhankhet VERSION 2.0.0 LANGUAGES C CXX)

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------
option(DHANKHET_BUILD_LEGACY "Also build the original fixed-pipeline GLUT version" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ---------------------------------------------------------------------------
# Dependencies (downloaded automatically at configure time)
# ---------------------------------------------------------------------------
include(FetchContent)
set(FETCHCONTENT_QUIET ON)

# GLFW: window, OpenGL context, keyboard and mouse input
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.4
    GIT_SHALLOW    TRUE)

# GLM: vector and matrix maths
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.1
    GIT_SHALLOW    TRUE)

# Dear ImGui: on-screen panels and text
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.91.9b
    GIT_SHALLOW    TRUE)

FetchContent_MakeAvailable(glfw glm imgui)

# GLAD (OpenGL 3.3 core loader) is generated once and kept in external/glad.
add_library(glad STATIC external/glad/src/gl.c)
target_include_directories(glad PUBLIC external/glad/include)

# Dear ImGui has no CMake file of its own, so build the parts we use.
add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw)

# stb single-header libraries
add_library(stb INTERFACE)
target_include_directories(stb INTERFACE external/stb)

find_package(OpenGL REQUIRED)

# ---------------------------------------------------------------------------
# The simulation
# ---------------------------------------------------------------------------
set(DHANKHET_SOURCES
    src/main.cpp
    src/app/Application.cpp
    src/app/CommandLine.cpp
    src/core/Noise.cpp
    src/core/Paths.cpp
    src/platform/Window.cpp
    src/renderer/DrawList.cpp
    src/renderer/Frustum.cpp
    src/renderer/Mesh.cpp
    src/renderer/Primitives.cpp
    src/renderer/Renderer.cpp
    src/renderer/Screenshot.cpp
    src/renderer/Shader.cpp
    src/renderer/Texture.cpp
    src/world/Environment.cpp
    src/world/Farmer.cpp
    src/world/FieldLayout.cpp
    src/world/Fields.cpp
    src/world/GroundTextures.cpp
    src/world/RiceField.cpp
    src/world/Terrain.cpp
    src/world/Water.cpp
    src/world/Sky.cpp
    src/world/Effects.cpp
    src/world/Village.cpp
    src/world/World.cpp
    src/gameplay/OrbitCamera.cpp
    src/ui/Hud.cpp)

add_executable(dhankhet ${DHANKHET_SOURCES})
target_include_directories(dhankhet PRIVATE src)
target_link_libraries(dhankhet PRIVATE glad glfw glm::glm imgui stb OpenGL::GL)
target_compile_definitions(dhankhet PRIVATE GLM_FORCE_SILENT_WARNINGS)

if(MSVC)
    target_compile_options(dhankhet PRIVATE /W4 /permissive-)
    target_compile_definitions(dhankhet PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
    set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT dhankhet)
else()
    target_compile_options(dhankhet PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    # No console window in Release builds on Windows.
    set_target_properties(dhankhet PROPERTIES WIN32_EXECUTABLE $<CONFIG:Release>)
    if(MINGW)
        target_link_options(dhankhet PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
endif()

# Copy shaders and assets next to the executable after every build.
add_custom_command(TARGET dhankhet POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:dhankhet>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:dhankhet>/assets
    COMMENT "Copying shaders and assets")

# ---------------------------------------------------------------------------
# Optional: the original single-file version, kept for reference
# ---------------------------------------------------------------------------
if(DHANKHET_BUILD_LEGACY)
    find_package(GLUT REQUIRED)
    add_executable(dhankhet_legacy legacy/main.cpp)
    target_link_libraries(dhankhet_legacy PRIVATE GLUT::GLUT OpenGL::GL OpenGL::GLU)
    set_target_properties(dhankhet_legacy PROPERTIES CXX_STANDARD 11)
endif()
