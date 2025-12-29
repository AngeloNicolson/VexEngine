cmake_minimum_required(VERSION 3.10)
project(WildCore_Engine)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Vulkan REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_search_module(GLFW REQUIRED glfw3)

# ===== ENGINE LIBRARY =====
# Collect all engine source files
file(GLOB_RECURSE ENGINE_SOURCES 
  "engine/*.cpp"
  "engine/**/*.cpp"
)

# Create static library for the engine
add_library(wildcore STATIC ${ENGINE_SOURCES})

# Engine include directories
target_include_directories(wildcore PUBLIC
  ${Vulkan_INCLUDE_DIRS}
  ${GLFW_INCLUDE_DIRS}
  ${CMAKE_CURRENT_SOURCE_DIR}/engine
  ${CMAKE_CURRENT_SOURCE_DIR}  # For accessing engine from game
)

# Engine link libraries
target_link_libraries(wildcore PUBLIC
  ${Vulkan_LIBRARIES}
  ${GLFW_LIBRARIES}
  dl
  pthread
  X11
  Xxf86vm
  Xrandr
  Xi
)

# ===== MAIN EXECUTABLE =====
add_executable(WildCore main.cpp)

# Link against engine
target_link_libraries(WildCore PRIVATE wildcore)

# Include directories
target_include_directories(WildCore PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
)

# =====================================
# ======== Shader Compilation =========
#======================================
find_program(GLSLC glslc REQUIRED)

set(SHADER_OUTPUT_DIR "${CMAKE_BINARY_DIR}/shaders")
file(MAKE_DIRECTORY ${SHADER_OUTPUT_DIR})

file(GLOB SHADER_SOURCES
    "shaders/*.vert"
    "shaders/*.frag"
)

foreach(SHADER ${SHADER_SOURCES})
    get_filename_component(SHADER_NAME ${SHADER} NAME)
    set(SPIRV_OUTPUT "${SHADER_OUTPUT_DIR}/${SHADER_NAME}.spv")

    add_custom_command(
      OUTPUT ${SPIRV_OUTPUT}
      COMMAND ${GLSLC} ${SHADER} -o ${SPIRV_OUTPUT}
      DEPENDS ${SHADER}
      COMMENT "Compiling ${SHADER_NAME}"
    )

    list(APPEND SPIRV_FILES ${SPIRV_OUTPUT})
  endforeach()

  add_custom_target(shaders DEPENDS ${SPIRV_FILES})
  add_dependencies(WildCore shaders)
