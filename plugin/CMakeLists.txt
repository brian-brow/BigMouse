find_package(PkgConfig REQUIRED)

# hyprland.pc pulls in its own dependencies (aquamarine, hyprutils, wayland-server, ...).
pkg_check_modules(HYPRLAND REQUIRED IMPORTED_TARGET hyprland)
pkg_check_modules(XCURSOR REQUIRED IMPORTED_TARGET xcursor)

add_library(big_mouse SHARED
    src/main.cpp
    src/config.cpp
    src/hooks.cpp
    src/input/input.cpp
    src/render/render.cpp
    src/render/cursor_image.cpp
    src/render/xcursor.cpp
)

# Includes are written from src/: "render/render.hpp", "state.hpp", ...
target_include_directories(big_mouse PRIVATE src)

# big_mouse.so, not libbig_mouse.so
set_target_properties(big_mouse PROPERTIES PREFIX "")

# Hyprland symbols stay undefined in the .so; they resolve against the running compositor at load time.
target_link_libraries(big_mouse PRIVATE shake_core PkgConfig::HYPRLAND PkgConfig::XCURSOR)
# -fno-gnu-unique: without it dlclose() is a no-op, so unload+load keeps running the OLD code.
target_compile_options(big_mouse PRIVATE -Wall -Wextra -fno-gnu-unique)
