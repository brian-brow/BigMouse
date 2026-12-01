#include "render.hpp"
#include "state.hpp"

#include <hyprutils/math/Region.hpp>
#include <optional>

#include <hyprland/src/render/Renderer.hpp>
#include <hyprland/src/render/pass/TexPassElement.hpp>
#include <hyprland/src/protocols/core/Compositor.hpp>
#include <hyprland/src/plugins/HookSystem.hpp>
#include <hyprland/src/pointer/PointerManager.hpp>
#include <plugins/PluginAPI.hpp>
#include <stdexcept>
#include <algorithm>

using origRenderSoftwareCursorsFor = void (*)(void*, PHLMONITOR, const Time::steady_tp&, CRegion&, std::optional<Vector2D>, bool, bool);
using origDamageIfSoftware = void (*)(void*);

static CFunctionHook* s_renderHook = nullptr;
static CFunctionHook* s_damageHook = nullptr;

static void drawScaled(PHLMONITOR pMonitor, const Time::steady_tp& now, double scale) {
    const auto& mgr = Pointer::mgr();

    auto texture = mgr->getCurrentCursorTexture();
    if (!texture)
        return;

    const Vector2D tip = mgr->position() - pMonitor->m_position;
    CBox box{tip - mgr->hotspot() * scale, mgr->cursorSizeLogical() * scale};

    if (box.intersection(CBox{{}, pMonitor->m_size}).empty())
        return;

    box.scale(pMonitor->m_scale).round();

    CTexPassElement::SRenderData data;
    data.tex = texture;
    data.box = box;

    g_pHyprRenderer->m_renderPass.add(makeUnique<CTexPassElement>(std::move(data)));

    if (auto surface = mgr->currentCursorImage().surface)
        surface->resource()->frame(now);
}

void damage_enlarged() {
    const auto& mgr = Pointer::mgr();
    const double s = std::max(g_animator->value() ,g_detector->target_scale());

    CBox box{mgr->position() - mgr->hotspot() * s, mgr->cursorSizeLogical() * s};
    g_pHyprRenderer->damageBox(box.expand(4));
}

static void hkRenderSoftwareCursorsFor(void* thisptr, PHLMONITOR pMonitor, const Time::steady_tp& now, CRegion& damage,
                                       std::optional<Vector2D> overridePos, bool screencopy, bool forceRender) {
    static bool once = false;

    const double ms = std::chrono::duration<double, std::milli>(now.time_since_epoch()).count();
    const double scale = g_animator->step(ms);

    if (!once) {
        once = true;
        HyprlandAPI::addNotification(PHANDLE, "[Cursor Shake] render hook called", CHyprColor{0.2, 0.6, 1.0, 1.0}, 3000);
    }

    if (scale > 1 && !screencopy) {
        drawScaled(pMonitor, now, scale);
    } else {
        (*(origRenderSoftwareCursorsFor)s_renderHook->m_original)(thisptr, pMonitor, now, damage, overridePos, screencopy, forceRender);
    }

    if (!g_animator->settled())
        damage_enlarged();
}

static void hkDamageIfSoftware(void* thisptr) {
    (*(origDamageIfSoftware)s_damageHook->m_original)(thisptr);
    if (g_animator->value() > 1 || g_detector->target_scale() > 1)
        damage_enlarged();
}

static void* find_function(const std::string& search, const std::string& demangled) {
    for (const auto& m : HyprlandAPI::findFunctionsByName(PHANDLE, search)) {
        if (m.demangled.contains(demangled))
            return m.address;
    }
    throw std::runtime_error("[Cursor Shake] " + search + " not found");
}

void render_init() {
    s_renderHook = HyprlandAPI::createFunctionHook(
        PHANDLE, find_function("renderSoftwareCursorsFor", "CPointerManager::renderSoftwareCursorsFor"),
        (void*)&hkRenderSoftwareCursorsFor);
    if (!s_renderHook || !s_renderHook->hook()) {
        throw std::runtime_error("[Cursor Shake] failed to hook renderSoftwareCursorsFor");
    }

    s_damageHook = HyprlandAPI::createFunctionHook(
        PHANDLE, find_function("damageIfSoftware", "CPointerManager::damageIfSoftware"),
        (void*)&hkDamageIfSoftware);
    if (!s_damageHook || !s_damageHook->hook()) {
        throw std::runtime_error("[Cursor Shake] failed to hook damageIfSoftware");
    }

    Pointer::mgr()->lockSoftwareAll();
}

void render_shutdown() {
    Pointer::mgr()->unlockSoftwareAll();
    if (s_renderHook) {
        HyprlandAPI::removeFunctionHook(PHANDLE, s_renderHook);
        s_renderHook = nullptr;
    }

    if (s_damageHook) {
        HyprlandAPI::removeFunctionHook(PHANDLE, s_damageHook);
        s_damageHook = nullptr;
    }
}
