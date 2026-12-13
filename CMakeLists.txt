cmake_minimum_required(VERSION 3.22)

project(SweetDreamLand LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(EMSCRIPTEN)
    set(CMAKE_C_EXTENSIONS ON)
else()
    set(CMAKE_C_EXTENSIONS OFF)
endif()

include(FetchContent)

FetchContent_Declare(
    lua
    URL https://www.lua.org/ftp/lua-5.4.9.tar.gz
    URL_HASH SHA256=2335b6c582a52654f94612bf10d2f4672805d05329aa6568b1d8cd9e5c6fb8e6
)

FetchContent_MakeAvailable(lua)

file(GLOB LUA_SOURCES "${lua_SOURCE_DIR}/src/*.c")

list(FILTER LUA_SOURCES EXCLUDE REGEX "/(lua|luac|onelua)[.]c$")

add_library(lua_runtime STATIC ${LUA_SOURCES})

target_include_directories(lua_runtime PUBLIC
    "${lua_SOURCE_DIR}/src"
)

if(NOT WIN32)
    target_link_libraries(lua_runtime PUBLIC m)
endif()

set(SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/scripts/game.lua")

set_property(DIRECTORY APPEND PROPERTY
    CMAKE_CONFIGURE_DEPENDS "${SCRIPT}"
)

file(READ "${SCRIPT}" SCRIPT_HEX HEX)

string(REGEX REPLACE "([0-9a-f][0-9a-f])"
    "0x\\1," SCRIPT_BYTES "${SCRIPT_HEX}"
)

file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/game_script.h"
    "static const unsigned char game_script[] = {${SCRIPT_BYTES}};\n"
)

add_executable(sweet_dream_land src/main.c)

target_include_directories(sweet_dream_land PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}"
)

target_link_libraries(sweet_dream_land PRIVATE lua_runtime)

# SDL3 platform layer

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    SDL3
    URL https://github.com/libsdl-org/SDL/releases/download/release-3.2.22/SDL3-3.2.22.tar.gz
)

FetchContent_MakeAvailable(SDL3)

target_sources(sweet_dream_land PRIVATE
    platform/sdl_platform.c
)

target_include_directories(sweet_dream_land PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(sweet_dream_land PRIVATE
    SDL3::SDL3
)

# WebAssembly build
if(EMSCRIPTEN)
    set_target_properties(sweet_dream_land PROPERTIES
        SUFFIX ".html"
    )
endif()


# Automated tests for native platforms
if(NOT EMSCRIPTEN)
    enable_testing()

    add_executable(game_tests
        tests/game_tests.c
        src/main.c
    )

    target_include_directories(game_tests PRIVATE
        $<TARGET_PROPERTY:sweet_dream_land,INCLUDE_DIRECTORIES>
    )

    target_link_libraries(game_tests PRIVATE lua_runtime)

    add_test(NAME unit_tests
        COMMAND game_tests unit
        "${CMAKE_CURRENT_SOURCE_DIR}/scripts/game.lua"
    )

    add_test(NAME integration_tests
        COMMAND game_tests integration
    )

    add_test(NAME property_tests
        COMMAND game_tests property
    )
endif()
