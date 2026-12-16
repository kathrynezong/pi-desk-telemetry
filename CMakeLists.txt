cmake_minimum_required(VERSION 3.20)
project(pi_desk_telemetry LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(desk_core src/core/desk.cpp)
target_include_directories(desk_core PUBLIC src/core)

add_executable(desk_demo src/demo/main.cpp src/adapters/mock_sensor.cpp)
target_include_directories(desk_demo PRIVATE src/adapters)
target_link_libraries(desk_demo PRIVATE desk_core)
