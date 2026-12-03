#include "render/cursor_image.hpp"
#include "hooks.hpp"
#include "render/xcursor.hpp"
#include "state.hpp"

#include <format>
#include <pointer/PointerManager.hpp>
#include <render/Texture.hpp>
#include <string>

#include <hyprland/src/plugins/HookSystem.hpp>
#include <hyprland/src/pointer/cursor/CursorManager.hpp>
#include <hyprland/src/render/Renderer.hpp>
#include <hyprland/src/pointer/PointerManager.hpp>
#include <drm_fourcc.h>

using origSetCursorFromName = void (*)(void*, const std::string&);

static CFunctionHook* s_cursorHook = nullptr;

static SP<Render::ITexture> s_texture = nullptr;
static std::string s_cursorName = "default";
static bool s_textureTried = false;


SP<Render::ITexture> big_cursor_texture() {
    if (Pointer::mgr()->currentCursorImage().surface)
        return nullptr;

    if (s_textureTried || s_texture)
        return s_texture;

    auto img = load_xcursor(s_cursorName, 100);

    if (img) {
        s_texture = g_pHyprRenderer->createTexture(DRM_FORMAT_ARGB8888, reinterpret_cast<uint8_t*>(img->pixels.data()), img->width * 4, {img->width, img->height});
    }

    s_textureTried = true;

    return s_texture ? s_texture : nullptr;
}

static void hkSetCursorFromName(void* thisptr, const std::string& name) {
    if (s_cursorName != name) {
        s_cursorName = name;
        s_texture.reset();
        s_textureTried = false;
    }
    (*(origSetCursorFromName)s_cursorHook->m_original)(thisptr, name);
}

void cursor_image_init() {
    s_cursorHook = HyprlandAPI::createFunctionHook(
        PHANDLE, find_function("setCursorFromName", "CCursorManager::setCursorFromName"),
        (void*)&hkSetCursorFromName);
    if (!s_cursorHook || !s_cursorHook->hook()) {
        throw std::runtime_error("[Big Mouse] failed to hook setCursorFromName");
    }
}

void cursor_image_shutdown() {
    if (s_cursorHook) {
        HyprlandAPI::removeFunctionHook(PHANDLE, s_cursorHook);
        s_cursorHook = nullptr;
        s_textureTried = false;
        s_texture.reset();
    }
}
