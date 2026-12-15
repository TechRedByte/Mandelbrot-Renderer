cmake_minimum_required(VERSION 3.25)

project(MandelbrotRenderer
    VERSION 0.1.0
    LANGUAGES CXX
)

# C++ configuration
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Dependencies
find_package(SDL3 CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)

# Main executable
add_executable(mandelbrot
    include
    src/main.cpp
    src/logger.cpp
    src/gui/gui.cpp
    src/core/renderer.cpp
    src/core/render_manager.cpp
    src/gui/imgui.cpp
    src/gui/sdl3.cpp
)

target_include_directories(mandelbrot PRIVATE
    include
)

target_link_libraries(mandelbrot PRIVATE
    SDL3::SDL3
    imgui::imgui
)