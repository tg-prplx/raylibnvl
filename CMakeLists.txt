cmake_minimum_required(VERSION 3.15)

project(my_raylib_app C)

set(CMAKE_C_STANDARD 17)

option(PRODUCTION_BUILD "Reduce logging for production" ON)
option(STATIC_LINKING "Prefer static linking if static libs are available" OFF)
option(COPY_ASSETS "Copy assets/ into build output after build" OFF)

if(STATIC_LINKING)
    set(BUILD_SHARED_LIBS OFF)
    set(CMAKE_FIND_LIBRARY_SUFFIXES .a .lib ${CMAKE_FIND_LIBRARY_SUFFIXES})
    if(APPLE)
        message(WARNING "Full static linking is not supported on macOS; static libs will be used when possible.")
    elseif(MSVC)
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    elseif(MINGW)
        add_link_options(-static -static-libgcc -static-libstdc++)
    else()
        add_link_options(-static -static-libgcc -static-libstdc++)
    endif()
endif()

find_package(raylib REQUIRED)
find_package(Lua REQUIRED)

add_executable(my_raylib_app
    src/main.c
    src/addtnl.c
    src/jsmn.c
    src/flags.c
    src/scene.c
    src/save.c
    src/lua_scripting.c
    src/ui.c
    src/game.c
)

target_link_libraries(my_raylib_app
    raylib
    ${LUA_LIBRARIES}
)

target_include_directories(my_raylib_app PRIVATE
    ${LUA_INCLUDE_DIR}
)

if(PRODUCTION_BUILD)
    target_compile_definitions(my_raylib_app PRIVATE PRODUCTION_BUILD=1)
endif()

if(COPY_ASSETS)
    add_custom_command(TARGET my_raylib_app POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:my_raylib_app>/assets
    )
endif()
