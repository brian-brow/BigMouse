#pragma once

#include <hyprland/src/helpers/memory/Memory.hpp>
#include <hyprland/src/render/Texture.hpp>

void cursor_image_init();
void cursor_image_shutdown();

SP<Render::ITexture> big_cursor_texture();
