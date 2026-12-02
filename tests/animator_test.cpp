#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <functional>

#include <shake/animator.hpp>

namespace {

// Steps from `from_ms` to exactly `to_ms` at `hz`, calling `on_frame` with each value.
// Returns the final value.
double run(shake::Animator& a, double from_ms, double to_ms, double hz,
           const std::function<void(double)>& on_frame = {}) {
    const double step = 1000.0 / hz;
    const int n = static_cast<int>(std::ceil((to_ms - from_ms) / step));
    double x = 0.0;
    for (int k = 1; k <= n; ++k) {
        x = a.step(std::min(from_ms + k * step, to_ms));
        if (on_frame) on_frame(x);
    }
    return x;
}

// A fresh animator whose clock has started at t=0.
shake::Animator started() {
    shake::Animator a{shake::Config{}};
    a.step(0.0);
    return a;
}

// A fresh animator aimed at `target`, with its clock started at t=0.
shake::Animator aimed_at(double target) {
    shake::Animator a{shake::Config{}};
    a.set_target(target);
    a.step(0.0);
    return a;
}

}  // namespace

TEST_CASE("starts settled at normal size") {
    shake::Animator a{shake::Config{}};

    CHECK(a.step(0.0) == 1.0);
    CHECK(a.settled());
}

TEST_CASE("first step only starts the clock") {
    shake::Animator a{shake::Config{}};
    a.set_target(3.0);

    CHECK(a.step(1000.0) == 1.0);
}

TEST_CASE("is not settled while moving") {
    auto a = aimed_at(3.0);
    a.step(16.0);

    CHECK_FALSE(a.settled());
}

TEST_CASE("grows to the target and lands exactly on it") {
    auto a = started();
    a.set_target(3.0);

    const double x = run(a, 0.0, 1000.0, 60.0);

    CHECK(x == 3.0);
    CHECK(a.settled());
}

TEST_CASE("shrinks back to normal and lands exactly on it") {
    auto a = started();
    a.set_target(3.0);
    run(a, 0.0, 1000.0, 60.0);
    a.set_target(1.0);

    const double x = run(a, 1000.0, 2000.0, 60.0);

    CHECK(x == 1.0);
    CHECK(a.settled());
}

TEST_CASE("never overshoots") {
    auto a = started();

    SUBCASE("growing") {
        a.set_target(3.0);
        double max_seen = 0.0;
        run(a, 0.0, 1000.0, 144.0, [&](double x) { max_seen = std::max(max_seen, x); });
        CHECK(max_seen <= 3.0);
    }

    SUBCASE("shrinking") {
        a.set_target(3.0);
        run(a, 0.0, 1000.0, 144.0);
        a.set_target(1.0);
        double min_seen = 3.0;
        run(a, 1000.0, 2000.0, 144.0, [&](double x) { min_seen = std::min(min_seen, x); });
        CHECK(min_seen >= 1.0);
    }
}

TEST_CASE("changing target mid-animation doesn't jump") {
    auto a = started();
    a.set_target(3.0);
    const double before = run(a, 0.0, 80.0, 60.0);
    REQUIRE(before > 1.5);
    REQUIRE(before < 2.9);

    a.set_target(1.0);
    const double after = a.step(81.0);  // 1ms later

    // Position is continuous: over 1ms it can only move by velocity * 1ms.
    CHECK(std::abs(after - before) < 0.05);
}

TEST_CASE("result does not depend on frame rate") {
    // Same moment in time, reached through different frame rates.
    auto at_60 = aimed_at(3.0);
    auto at_144 = aimed_at(3.0);
    auto at_once = aimed_at(3.0);

    const double x60 = run(at_60, 0.0, 120.0, 60.0);
    const double x144 = run(at_144, 0.0, 120.0, 144.0);
    const double x_once = at_once.step(120.0);

    CHECK(x60 == doctest::Approx(x144));
    CHECK(x60 == doctest::Approx(x_once));
}

TEST_CASE("value matches the last step without advancing") {
    auto a = started();
    CHECK(a.value() == 1.0);

    a.set_target(3.0);
    const double x = a.step(50.0);

    CHECK(a.value() == x);
    CHECK(a.value() == x);
}

TEST_CASE("a long stall lands on the target instead of exploding") {
    auto a = aimed_at(3.0);

    const double x = a.step(5000.0);

    CHECK(x == 3.0);
    CHECK(a.settled());
}

TEST_CASE("time spent settled doesn't count once the target changes") {
    auto a = started();
    a.set_target(3.0);
    run(a, 0.0, 1000.0, 60.0);
    REQUIRE(a.settled());

    a.set_target(1.0);  // no frames for 600ms before this frame

    CHECK(a.step(1600.0) == 3.0);  // only restarts the clock

    const double x = a.step(1616.0);
    CHECK(x < 3.0);
    CHECK(x > 2.5);
}
