#include "input.hpp"
#include "render.hpp"
#include "state.hpp"

#include <chrono>

#include <hyprland/src/pointer/PointerManager.hpp>
#include <hyprland/src/managers/eventLoop/EventLoopManager.hpp>
#include <hyprutils/memory/SharedPtr.hpp>
#include <hyprland/src/event/EventBus.hpp>

static SP<CEventLoopTimer> g_pollTimer;
static bool g_wasShaking = false;
static bool s_locked = false;

static CHyprSignalListener s_mouseMove;
static Vector2D s_lastPos;
static double s_lastMoveT = 0;
constexpr double IDLE_AFTER_MS = 500;

static void stop_polling();

static double now_ms() {
    using namespace std::chrono;
    return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

static void on_poll(SP<CEventLoopTimer> self, void*) {
    const Vector2D pos = Pointer::mgr()->position();
    const double now = now_ms();

    if (pos != s_lastPos) {
        s_lastPos = pos;
        s_lastMoveT = now;
    }

    g_detector->push(shake::Sample{pos.x, pos.y, now});
    g_animator->set_target(g_detector->target_scale());

    const double target = g_detector->target_scale();
    const bool shaking = target > 1.0;

    if (shaking && !s_locked) {
        Pointer::mgr()->lockSoftwareAll();
        s_locked = true;
    }

    if (s_locked && g_animator->settled() && g_animator->value() == 1.0) {
        Pointer::mgr()->unlockSoftwareAll();
        s_locked = false;
        damage_enlarged();
    }

    if (shaking != g_wasShaking) {
        g_wasShaking = shaking;
        damage_enlarged();
    }

    if (!shaking && now - s_lastMoveT > IDLE_AFTER_MS && !s_locked) {
        stop_polling();
        return;
    }

    self->updateTimeout(std::chrono::milliseconds(8));
}

static void start_polling() {
    if (g_pollTimer) return;

    g_pollTimer = makeShared<CEventLoopTimer>(std::chrono::milliseconds(8), on_poll, nullptr);
    g_pEventLoopManager->addTimer(g_pollTimer);
}

static void stop_polling() {
    if (!g_pollTimer) return;

    g_pEventLoopManager->removeTimer(g_pollTimer);
    g_pollTimer.reset();
}

void input_init() {
    s_mouseMove = Event::bus()->m_events.input.mouse.move.listen([] { start_polling(); });
    start_polling();
}

void input_shutdown() {
    s_mouseMove.reset();
    if (s_locked) {
        Pointer::mgr()->unlockSoftwareAll();
        s_locked = false;
        damage_enlarged();
    }

    stop_polling();
}
