#include "config.hpp"

#include <algorithm>
#include "render.hpp"
#include "state.hpp"

#include <hyprland/src/config/values/types/FloatValue.hpp>
#include <hyprland/src/config/values/types/IntValue.hpp>
#include <hyprland/src/event/EventBus.hpp>
#include <plugins/PluginAPI.hpp>

using Config::Values::CFloatValue;
using Config::Values::CIntValue;

static SP<CFloatValue> s_windowMs;
static SP<CIntValue>   s_minReversals;
static SP<CIntValue>   s_fullReversals;
static SP<CFloatValue> s_minSpeed;
static SP<CFloatValue> s_minTravelPx;
static SP<CFloatValue> s_holdMs;
static SP<CFloatValue> s_maxScale;
static SP<CFloatValue> s_springStiffness;

static CHyprSignalListener s_reload;

static SP<CFloatValue> add_float(const char* name, const char* description, double def, float min) {
    auto value = makeShared<CFloatValue>(name, description, static_cast<Config::FLOAT>(def),
                                         Config::Values::SFloatValueOptions{.min = min});
    HyprlandAPI::addConfigValueV2(PHANDLE, value);
    return value;
}

static SP<CIntValue> add_int(const char* name, const char* description, int def, Config::INTEGER min) {
    auto value = makeShared<CIntValue>(name, description, def, Config::Values::SIntValueOptions{.min = min});
    HyprlandAPI::addConfigValueV2(PHANDLE, value);
    return value;
}

void config_init() {
    const shake::Config def{};

    s_windowMs        = add_float("plugin:shake_cursor:window_ms", "How far back the detector looks (ms)", def.window_ms, 50);
    s_minReversals    = add_int("plugin:shake_cursor:min_reversals", "Direction flips needed to count as a shake", def.min_reversals, 1);
    s_fullReversals   = add_int("plugin:shake_cursor:full_reversals", "Number of direction flips to max out cursor size", def.full_reversals, 1);
    s_minSpeed        = add_float("plugin:shake_cursor:min_speed", "Slower movement doesn't count (px/s)", def.min_speed, 0);
    s_minTravelPx     = add_float("plugin:shake_cursor:min_travel_px", "Ignore jitter smaller than this (px)", def.min_travel_px, 0);
    s_holdMs          = add_float("plugin:shake_cursor:hold_ms", "Stay big this long after the shake stops (ms)", def.hold_ms, 0);
    s_maxScale        = add_float("plugin:shake_cursor:max_scale", "How big the cursor gets", def.max_scale, 1);
    s_springStiffness = add_float("plugin:shake_cursor:spring_stiffness", "Higher = snappier animation", def.spring_stiffness, 1);

    s_reload = Event::bus()->m_events.config.reloaded.listen([] {
        damage_enlarged();
        const auto cfg = config_build();
        g_detector     = std::make_unique<shake::Detector>(cfg);
        g_animator     = std::make_unique<shake::Animator>(cfg);
    });

    HyprlandAPI::reloadConfig();
}

void config_shutdown() {
    s_reload.reset();
}

shake::Config config_build() {
    const int minReversals = static_cast<int>(s_minReversals->value());

    return shake::Config{
        .window_ms        = s_windowMs->value(),
        .min_reversals    = minReversals,
        .full_reversals   = std::max(static_cast<int>(s_fullReversals->value()), minReversals),
        .min_speed        = s_minSpeed->value(),
        .min_travel_px    = s_minTravelPx->value(),
        .hold_ms          = s_holdMs->value(),
        .max_scale        = s_maxScale->value(),
        .spring_stiffness = s_springStiffness->value(),
    };
}
