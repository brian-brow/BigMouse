find_package(PkgConfig REQUIRED)

# hyprland.pc pulls in its own dependencies (aquamarine, hyprutils, wayland-server, ...).
pkg_check_modules(HYPRLAND REQUIRED IMPORTED_TARGET hyprland)
pkg_check_modules(XCURSOR REQUIRED IMPORTED_TARGET xcursor)

add_library(shake_cursor SHARED
    src/main.cpp
    src/input.cpp
    src/render.cpp
    src/config.cpp
    src/cursor_image.cpp
    src/xcursor.cpp
)

# shake_cursor.so, not libshake_cursor.so
set_target_properties(shake_cursor PROPERTIES PREFIX "")

# Hyprland symbols stay undefined in the .so; they resolve against the running compositor at load time.
target_link_libraries(shake_cursor PRIVATE shake_core PkgConfig::HYPRLAND PkgConfig::XCURSOR)
# -fno-gnu-unique: without it dlclose() is a no-op, so unload+load keeps running the OLD code.
target_compile_options(shake_cursor PRIVATE -Wall -Wextra -fno-gnu-unique)
