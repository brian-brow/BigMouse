#include <hyprland/src/plugins/PluginAPI.hpp>
#include <stdexcept>
#include "render.hpp"
#include "shake/animator.hpp"
#include "shake/config.hpp"
#include "shake/detector.hpp"
#include "state.hpp"
#include "input.hpp"

// DO NOT CHANGE
APICALL EXPORT std::string PLUGIN_API_VERSION() {
    return HYPRLAND_API_VERSION;
}

APICALL EXPORT PLUGIN_DESCRIPTION_INFO PLUGIN_INIT(HANDLE handle) {
    PHANDLE = handle;

    const std::string COMPOSITOR_HASH = __hyprland_api_get_hash();
    const std::string CLIENT_HASH = __hyprland_api_get_client_hash();

    if (COMPOSITOR_HASH != CLIENT_HASH) {
        HyprlandAPI::addNotification(PHANDLE, "[Cursor Shake] Mismatched headers! Can't proceed.",
                                     CHyprColor{1.0, 0.2, 0.2, 1.0}, 5000);
        throw std::runtime_error("[Cursor Shake] Version mismatch");
    }

    HyprlandAPI::addNotification(PHANDLE, "Loaded : )",
                                    CHyprColor{0.2, 1.0, 0.2, 1.0}, 5000);

    g_detector = std::make_unique<shake::Detector>(shake::Config{});
    g_animator = std::make_unique<shake::Animator>(shake::Config{});

    render_init();
    input_init();

    return{"Cursor Shake", "It shakes the cursor.", "Brian Brown", "1.0"};
}

APICALL EXPORT void PLUGIN_EXIT() {
    input_shutdown();
    render_shutdown();
    g_detector.reset();
}
