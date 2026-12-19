cmake_minimum_required(VERSION 3.14)
project(cpp_3d_renderer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Maths, scene data and the software renderer: standard library only.
add_library(renderer STATIC
  src/core/math.cpp
  src/core/camera.cpp
  src/core/image.cpp
  src/core/procedural.cpp
  src/software/rasterizer.cpp
  src/software/pipeline.cpp)
target_include_directories(renderer PUBLIC src)
if(MSVC)
  target_compile_options(renderer PUBLIC /W4)
else()
  target_compile_options(renderer PUBLIC -Wall -Wextra)
endif()

add_executable(software_gallery apps/software_gallery.cpp)
target_link_libraries(software_gallery PRIVATE renderer)

enable_testing()
add_executable(test_renderer tests/test_renderer.cpp)
target_link_libraries(test_renderer PRIVATE renderer)
add_test(NAME renderer COMMAND test_renderer)

# The OpenGL viewer is built only when SDL2 and OpenGL are installed.
find_package(SDL2 CONFIG QUIET)
find_package(OpenGL QUIET)
if(TARGET SDL2::SDL2 AND TARGET OpenGL::GL)
  add_executable(gl_viewer apps/gl_viewer.cpp src/gl/gl_api.cpp src/gl/gl_renderer.cpp)
  target_compile_definitions(gl_viewer PRIVATE
    SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders/" SDL_MAIN_HANDLED)
  target_link_libraries(gl_viewer PRIVATE renderer SDL2::SDL2 OpenGL::GL)
else()
  message(STATUS "SDL2 or OpenGL not found: gl_viewer will not be built")
endif()
