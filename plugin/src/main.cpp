#include <hyprland/src/plugins/PluginAPI.hpp>
#include <stdexcept>
#include "config.hpp"
#include "render/cursor_image.hpp"
#include "render/render.hpp"
#include "shake/animator.hpp"
#include "shake/config.hpp"
#include "shake/detector.hpp"
#include "state.hpp"
#include "input/input.hpp"

// DO NOT CHANGE
APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    PHANDLE = handle;

    const std::string COMPOSITOR_HASH = __hyprland_api_get_hash();
    const std::string CLIENT_HASH = __hyprland_api_get_client_hash();

    if (COMPOSITOR_HASH != CLIENT_HASH) {
        HyprlandAPI::addNotification(PHANDLE, "[Big Mouse] Mismatched headers! Can't proceed.",
                                     CHyprColor{1.0, 0.2, 0.2, 1.0}, 5000);
        throw std::runtime_error("[Big Mouse] Version mismatch");
    }

    HyprlandAPI::addNotification(PHANDLE, "Loaded : )",
                                    CHyprColor{0.2, 1.0, 0.2, 1.0}, 5000);

    config_init();
    const auto cfg = config_build();
    g_detector = std::make_unique<shake::Detector>(cfg);
    g_animator = std::make_unique<shake::Animator>(cfg);

    render_init();
    input_init();
    cursor_image_init();

    return{"Big Mouse", "Grows your cursor when you shake it.", "Brian Brown", "1.0"};
}

APICALL EXPORT void PLUGIN_EXIT() {
    input_shutdown();
    render_shutdown();
    cursor_image_shutdown();
    config_shutdown();
    g_animator.reset();
    g_detector.reset();
}
