cmake_minimum_required(VERSION 3.16)
project(ParallelFractalRenderer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(fractal_renderer src/main.cpp)

if(MSVC)
    target_compile_options(fractal_renderer PRIVATE /W4)
else()
    target_compile_options(fractal_renderer PRIVATE -Wall -Wextra -Wpedantic)
endif()

