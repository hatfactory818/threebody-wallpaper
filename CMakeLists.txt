cmake_minimum_required(VERSION 3.20)
project(ThreeBodyWallpaper LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(EPOXY REQUIRED epoxy)
pkg_check_modules(SDL2 REQUIRED sdl2)

add_library(threebody_engine
    src/physics/simulator.cpp
    src/scheduler/trajectory_scheduler.cpp
)
target_include_directories(threebody_engine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_link_libraries(threebody_engine PUBLIC Threads::Threads)

add_library(threebody_renderer
    src/renderer/renderer.cpp
)
target_include_directories(threebody_renderer PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${EPOXY_INCLUDE_DIRS}
    ${SDL2_INCLUDE_DIRS}
)
target_link_libraries(threebody_renderer PUBLIC
    threebody_engine
    ${SDL2_LIBRARIES}
    ${EPOXY_LIBRARIES}
)

add_executable(three_body_wallpaper
    src/main.cpp
)
target_link_libraries(three_body_wallpaper PRIVATE threebody_renderer)

enable_testing()
add_executable(threebody_tests
    tests/physics_tests.cpp
)
target_link_libraries(threebody_tests PRIVATE threebody_engine)
add_test(NAME threebody_tests COMMAND threebody_tests)
