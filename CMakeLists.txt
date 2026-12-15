cmake_minimum_required(VERSION 3.16)
project(ParallelFractalRenderer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(OpenMP REQUIRED)

add_library(fractal_core src/fractal.cpp src/openmp_renderer.cpp)
target_include_directories(fractal_core PUBLIC include)
target_link_libraries(fractal_core PUBLIC OpenMP::OpenMP_CXX)

add_executable(fractal_renderer src/main.cpp)
target_link_libraries(fractal_renderer PRIVATE fractal_core)

find_package(MPI QUIET COMPONENTS CXX)
if(MPI_CXX_FOUND)
    add_executable(fractal_mpi src/mpi_main.cpp)
    target_link_libraries(fractal_mpi PRIVATE fractal_core MPI::MPI_CXX)
endif()

if(MSVC)
    target_compile_options(fractal_renderer PRIVATE /W4)
else()
    target_compile_options(fractal_renderer PRIVATE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(fractal_tests tests/fractal_tests.cpp)
    target_link_libraries(fractal_tests PRIVATE fractal_core)
    add_test(NAME fractal_tests COMMAND fractal_tests)
endif()

