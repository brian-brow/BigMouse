cmake_minimum_required(VERSION 3.27)
project(shake_cursor VERSION 0.1.0 LANGUAGES CXX)

# Hyprland is built with C++23; match it so the plugin can include its headers.
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Writes build/compile_commands.json for clangd.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

option(SHAKE_BUILD_TESTS  "Build the core unit tests"        ON)
# OFF until M3: plugin/ sources don't exist yet.
option(SHAKE_BUILD_PLUGIN "Build the Hyprland plugin (.so)" OFF)

add_subdirectory(core)

if(SHAKE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(SHAKE_BUILD_PLUGIN)
    add_subdirectory(plugin)
endif()
