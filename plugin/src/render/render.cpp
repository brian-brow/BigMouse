#include "render/render.hpp"
#include "hooks.hpp"
#include "render/cursor_image.hpp"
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

using origRenderSoftwareCursorsFor = void (*)(void*, Render::CRenderContext&, PHLMONITOR, const Time::steady_tp&, CRegion&, std::optional<Vector2D>, bool, bool);
using origDamageIfSoftware = void (*)(void*);

static CFunctionHook* s_renderHook = nullptr;
static CFunctionHook* s_damageHook = nullptr;

static void drawScaled(Render::CRenderContext& ctx, PHLMONITOR pMonitor, const Time::steady_tp& now, double scale) {
    const auto& mgr = Pointer::mgr();

    auto texture = big_cursor_texture();
    if (!texture)
        texture = mgr->getCurrentCursorTexture();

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

    g_pHyprRenderer->addPassElement(ctx, makeUnique<CTexPassElement>(std::move(data)));

    if (auto surface = mgr->currentCursorImage().surface; surface && !ctx.m_blockSurfaceFeedback)
        surface->resource()->frame(now);
}

void damage_enlarged() {
    const auto& mgr = Pointer::mgr();
    const double s = std::max(g_animator->value() ,g_detector->target_scale());

    CBox box{mgr->position() - mgr->hotspot() * s, mgr->cursorSizeLogical() * s};
    g_pHyprRenderer->damageBox(box.expand(4));
}

static void hkRenderSoftwareCursorsFor(void* thisptr, Render::CRenderContext& ctx, PHLMONITOR pMonitor, const Time::steady_tp& now, CRegion& damage,
                                       std::optional<Vector2D> overridePos, bool screencopy, bool forceRender) {
    const double ms = std::chrono::duration<double, std::milli>(now.time_since_epoch()).count();
    const double scale = g_animator->step(ms);

    if (scale > 1 && !screencopy) {
        drawScaled(ctx, pMonitor, now, scale);
    } else {
        (*(origRenderSoftwareCursorsFor)s_renderHook->m_original)(thisptr, ctx, pMonitor, now, damage, overridePos, screencopy, forceRender);
    }

    if (!g_animator->settled())
        damage_enlarged();
}

static void hkDamageIfSoftware(void* thisptr) {
    (*(origDamageIfSoftware)s_damageHook->m_original)(thisptr);
    if (g_animator->value() > 1 || g_detector->target_scale() > 1)
        damage_enlarged();
}

void render_init() {
    s_renderHook = HyprlandAPI::createFunctionHook(
        PHANDLE, find_function("renderSoftwareCursorsFor", "CPointerManager::renderSoftwareCursorsFor"),
        (void*)&hkRenderSoftwareCursorsFor);
    if (!s_renderHook || !s_renderHook->hook()) {
        throw std::runtime_error("[Big Mouse] failed to hook renderSoftwareCursorsFor");
    }

    s_damageHook = HyprlandAPI::createFunctionHook(
        PHANDLE, find_function("damageIfSoftware", "CPointerManager::damageIfSoftware"),
        (void*)&hkDamageIfSoftware);
    if (!s_damageHook || !s_damageHook->hook()) {
        throw std::runtime_error("[Big Mouse] failed to hook damageIfSoftware");
    }
}

void render_shutdown() {
    if (s_renderHook) {
        HyprlandAPI::removeFunctionHook(PHANDLE, s_renderHook);
        s_renderHook = nullptr;
    }

    if (s_damageHook) {
        HyprlandAPI::removeFunctionHook(PHANDLE, s_damageHook);
        s_damageHook = nullptr;
    }
}
