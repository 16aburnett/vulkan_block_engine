cmake_minimum_required(VERSION 3.20)
project(vulkan_block_game LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---- Dependencies ----

find_package(Vulkan REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(mimalloc CONFIG REQUIRED)

# Tinyobjloader: For loading .obj 3D model files
add_library(tinyobjloader INTERFACE)
# marked SYSTEM to suppress warnings from this third-party header
target_include_directories(tinyobjloader SYSTEM INTERFACE "${CMAKE_SOURCE_DIR}/external/tinyobjloader")

# stb_image: For loading images/textures
add_library(stb_image INTERFACE)
target_include_directories(stb_image SYSTEM INTERFACE "${CMAKE_SOURCE_DIR}/external/stb_image")

# Vulkan Memory Allocator: For efficient Vulkan memory management
# From: https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator
add_library(VMA INTERFACE)
target_include_directories(VMA SYSTEM INTERFACE "${CMAKE_SOURCE_DIR}/external/VulkanMemoryAllocator")

# ---- Main source code ----

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS ${PROJECT_SOURCE_DIR}/src/*.cpp)
add_executable(voxel_game ${SOURCES})
# stdc++exp - for newer features like std::print (this may only be necessary for MINGW)
target_link_libraries(voxel_game PRIVATE Vulkan::Vulkan glfw glm::glm tinyobjloader stb_image stdc++exp mimalloc)

# ---- Shader compilation (GLSL -> SPIR-V) ----
# find_package(Vulkan) locates glslc for us; Vulkan_GLSLC_EXECUTABLE is set
# by CMake's bundled FindVulkan module.
if (NOT Vulkan_GLSLC_EXECUTABLE)
    message(FATAL_ERROR "glslc not found - is the Vulkan SDK installed and on PATH?")
endif ()

file(GLOB SHADER_SOURCES
    "${CMAKE_SOURCE_DIR}/shaders/*.vert"
    "${CMAKE_SOURCE_DIR}/shaders/*.frag"
)

set(SPIRV_BINARY_FILES)
foreach (SHADER ${SHADER_SOURCES})
    get_filename_component(SHADER_NAME ${SHADER} NAME)
    set(SPIRV "${CMAKE_SOURCE_DIR}/shaders/${SHADER_NAME}.spv")
    add_custom_command(
        OUTPUT ${SPIRV}
        COMMAND ${Vulkan_GLSLC_EXECUTABLE} ${SHADER} -o ${SPIRV}
        DEPENDS ${SHADER}
        COMMENT "Compiling shader ${SHADER_NAME}"
        VERBATIM
    )
    list(APPEND SPIRV_BINARY_FILES ${SPIRV})
endforeach ()

add_custom_target(shaders DEPENDS ${SPIRV_BINARY_FILES})
add_dependencies(voxel_game shaders)
