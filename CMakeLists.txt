cmake_minimum_required(VERSION 3.15)

project(my_raylib_app C)

set(CMAKE_C_STANDARD 17)

find_package(raylib REQUIRED)

add_executable(my_raylib_app
    src/main.c
    src/addtnl.c
)

target_link_libraries(my_raylib_app
    raylib
)