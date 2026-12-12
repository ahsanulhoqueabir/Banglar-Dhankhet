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

# miniaudio: sound output (single header; SOURCE_SUBDIR keeps its own CMake
# project, examples and tests out of the build)
FetchContent_Declare(miniaudio
    GIT_REPOSITORY https://github.com/mackron/miniaudio.git
    GIT_TAG        0.11.22
    GIT_SHALLOW    TRUE
    SOURCE_SUBDIR  do-not-build)

FetchContent_MakeAvailable(glfw glm imgui miniaudio)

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

# miniaudio is compiled once in src/platform/Audio.cpp.
add_library(miniaudio INTERFACE)
target_include_directories(miniaudio INTERFACE ${miniaudio_SOURCE_DIR})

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
    src/platform/Audio.cpp
    src/platform/Window.cpp
    src/renderer/DrawList.cpp
    src/renderer/Frustum.cpp
    src/renderer/Mesh.cpp
    src/renderer/Primitives.cpp
    src/renderer/RenderTarget.cpp
    src/renderer/ShadowMap.cpp
    src/renderer/PostProcess.cpp
    src/renderer/Renderer.cpp
    src/renderer/Screenshot.cpp
    src/renderer/Shader.cpp
    src/renderer/Texture.cpp
    src/world/Environment.cpp
    src/world/Farmer.cpp
    src/world/FieldLayout.cpp
    src/world/FoliageMeshes.cpp
    src/world/Fields.cpp
    src/world/GroundTextures.cpp
    src/world/Homestead.cpp
    src/world/Animals.cpp
    src/world/Villagers.cpp
    src/world/InfoPoints.cpp
    src/world/RiceField.cpp
    src/world/Terrain.cpp
    src/world/Water.cpp
    src/world/Sky.cpp
    src/world/Effects.cpp
    src/world/Vegetation.cpp
    src/world/Village.cpp
    src/world/World.cpp
    src/gameplay/Collision.cpp
    src/gameplay/Footsteps.cpp
    src/gameplay/AmbienceSounds.cpp
    src/gameplay/Ambience.cpp
    src/gameplay/OrbitCamera.cpp
    src/gameplay/Player.cpp
    src/ui/Hud.cpp)

add_executable(dhankhet ${DHANKHET_SOURCES})
target_include_directories(dhankhet PRIVATE src)
target_link_libraries(dhankhet PRIVATE glad glfw glm::glm imgui stb miniaudio OpenGL::GL)
if(UNIX AND NOT APPLE)
    target_link_libraries(dhankhet PRIVATE ${CMAKE_DL_LIBS} pthread m)
endif()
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
    if(MSVC)
        # Keep the plain main() entry point with the Windows (no console) subsystem.
        target_link_options(dhankhet PRIVATE "/ENTRY:mainCRTStartup")
    endif()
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
# Optional: headless tests (no window needed)
# ---------------------------------------------------------------------------
option(DHANKHET_BUILD_TESTS "Build the headless tests" OFF)
if(DHANKHET_BUILD_TESTS)
    enable_testing()
    set(TEST_SOURCES ${DHANKHET_SOURCES})
    list(REMOVE_ITEM TEST_SOURCES src/main.cpp)
    add_executable(movement_test tests/movement_test.cpp ${TEST_SOURCES})
    target_include_directories(movement_test PRIVATE src)
    target_link_libraries(movement_test PRIVATE glad glfw glm::glm imgui stb miniaudio OpenGL::GL)
    if(UNIX AND NOT APPLE)
        target_link_libraries(movement_test PRIVATE ${CMAKE_DL_LIBS} pthread m)
    endif()
    target_compile_definitions(movement_test PRIVATE GLM_FORCE_SILENT_WARNINGS)
    if(MSVC)
        target_compile_definitions(movement_test PRIVATE _CRT_SECURE_NO_WARNINGS NOMINMAX)
    endif()
    add_test(NAME movement COMMAND movement_test)

    add_executable(ambience_test tests/ambience_test.cpp src/gameplay/AmbienceSounds.cpp)
    target_include_directories(ambience_test PRIVATE src)
    add_test(NAME ambience COMMAND ambience_test)
endif()

# ---------------------------------------------------------------------------
# Optional: the original single-file version, kept for reference
# ---------------------------------------------------------------------------
if(DHANKHET_BUILD_LEGACY)
    find_package(GLUT REQUIRED)
    add_executable(dhankhet_legacy legacy/main.cpp)
    target_link_libraries(dhankhet_legacy PRIVATE GLUT::GLUT OpenGL::GL OpenGL::GLU)
    set_target_properties(dhankhet_legacy PROPERTIES CXX_STANDARD 11)
endif()

# ---------------------------------------------------------------------------
# Packaging: `cmake --build build --target package` makes a ZIP (or tar.gz on
# Linux) with the program, shaders, assets and docs side by side, so it can be
# unpacked anywhere and run.
# ---------------------------------------------------------------------------
install(TARGETS dhankhet RUNTIME DESTINATION .)
install(DIRECTORY shaders assets DESTINATION .)
install(FILES README.md DESTINATION .)
install(DIRECTORY docs DESTINATION .)
set(CPACK_PACKAGE_NAME "BanglarDhankhet")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_FILE_NAME "BanglarDhankhet-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}")
if(WIN32)
    set(CPACK_GENERATOR ZIP)
else()
    set(CPACK_GENERATOR TGZ)
endif()
include(CPack)
