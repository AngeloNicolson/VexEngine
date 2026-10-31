cmake_minimum_required(VERSION 3.10)
project(Kondor_Engine)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Vulkan REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_search_module(GLFW REQUIRED glfw3)

# ===== GLM (vendored, header-only) =====
# Vendored under third_party so the project builds without a system glm.
# Headers are included as <glm/...>, so the include root is third_party/.
set(GLM_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party)

# ===== IMGUI =====
set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui)
set(IMGUI_SOURCES
  ${IMGUI_DIR}/imgui.cpp
  ${IMGUI_DIR}/imgui_draw.cpp
  ${IMGUI_DIR}/imgui_tables.cpp
  ${IMGUI_DIR}/imgui_widgets.cpp
  ${IMGUI_DIR}/imgui_demo.cpp
  ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
  ${IMGUI_DIR}/backends/imgui_impl_vulkan.cpp
)

add_library(imgui STATIC ${IMGUI_SOURCES})
target_include_directories(imgui PUBLIC
  ${IMGUI_DIR}
  ${IMGUI_DIR}/backends
  ${Vulkan_INCLUDE_DIRS}
  ${GLFW_INCLUDE_DIRS}
)
target_link_libraries(imgui PUBLIC
  ${Vulkan_LIBRARIES}
  ${GLFW_LIBRARIES}
)

# ===== ENGINE LIBRARY =====
# Collect all engine source files
file(GLOB_RECURSE ENGINE_SOURCES 
  "engine/*.cpp"
  "engine/**/*.cpp"
)

# Create static library for the engine
add_library(kondor STATIC ${ENGINE_SOURCES})

# Engine include directories
target_include_directories(kondor PUBLIC
  ${Vulkan_INCLUDE_DIRS}
  ${GLFW_INCLUDE_DIRS}
  ${GLM_INCLUDE_DIR}
  ${IMGUI_DIR}
  ${IMGUI_DIR}/backends
  ${CMAKE_CURRENT_SOURCE_DIR}/engine
  ${CMAKE_CURRENT_SOURCE_DIR}  # For accessing engine from game
)

# Engine link libraries
target_link_libraries(kondor PUBLIC
  ${Vulkan_LIBRARIES}
  ${GLFW_LIBRARIES}
  imgui
  dl
  pthread
  X11
  Xxf86vm
  Xrandr
  Xi
)

# ===== MAIN EXECUTABLE =====
add_executable(Kondor engine/main.cpp)

# Link against engine
target_link_libraries(Kondor PRIVATE kondor)

# Include directories
target_include_directories(Kondor PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
)

# =====================================
# ======== Shader Compilation =========
#======================================
find_program(GLSLC glslc REQUIRED)

set(SHADER_OUTPUT_DIR "${CMAKE_BINARY_DIR}/shaders")
file(MAKE_DIRECTORY ${SHADER_OUTPUT_DIR})

file(GLOB SHADER_SOURCES
    "games/kondor/shaders/*.vert"
    "games/kondor/shaders/*.frag"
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
  add_dependencies(Kondor shaders)
