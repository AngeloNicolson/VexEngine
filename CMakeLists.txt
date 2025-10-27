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
add_library(vexengine STATIC ${ENGINE_SOURCES})

# Engine include directories
target_include_directories(vexengine PUBLIC
  ${Vulkan_INCLUDE_DIRS}
  ${GLFW_INCLUDE_DIRS}
  ${CMAKE_CURRENT_SOURCE_DIR}/engine
  ${CMAKE_CURRENT_SOURCE_DIR}  # For accessing engine from game
)

# Engine link libraries
target_link_libraries(vexengine PUBLIC
  ${Vulkan_LIBRARIES}
  ${GLFW_LIBRARIES}
  dl
  pthread
  X11
  Xxf86vm
  Xrandr
  Xi
)

# ===== GAME EXECUTABLE =====
# Collect game source files
file(GLOB_RECURSE GAME_SOURCES "game/*.cpp")

# Create game executable
add_executable(CubeDemo ${GAME_SOURCES})

# Link game against engine
target_link_libraries(CubeDemo PRIVATE vexengine)

# Game include directories
target_include_directories(CubeDemo PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
)