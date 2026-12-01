#include <doctest/doctest.h>

#include <random>
#include <vector>

#include <shake/detector.hpp>
#include "synth.hpp"

namespace {

using Samples = std::vector<shake::Sample>;

constexpr double kHz = 120.0;

void feed(shake::Detector& d, const Samples& samples) {
  for (const auto& s : samples) d.push(s);
}

// Timestamp one step after the last sample, for chaining sequences.
double after(const Samples& s, double hz = kHz) {
  return s.back().t_ms + 1000.0 / hz;
}

bool is_shaking(const shake::Detector& d, const shake::Config& cfg) {
  return d.target_scale() == doctest::Approx(cfg.max_scale);
}

bool is_normal(const shake::Detector& d) {
  return d.target_scale() == doctest::Approx(1.0);
}

// A known-good shake against the default Config:
//   150px per 100ms stroke = 1500 px/s (> min_speed 1000)
//   6 reversals over 700ms, ~5 inside the 500ms window (>= min_reversals 4)
//   150px between reversals (> min_travel_px 30)
Samples good_shake(double hz = kHz, double start_t_ms = 0.0) {
  return synth::shake(500, 500, 6, 150, 200, hz, start_t_ms);
}

}  // namespace

TEST_CASE("stationary cursor stays normal size") {
  shake::Config cfg;
  shake::Detector d{cfg};

  feed(d, synth::still(500, 500, 1000, kHz));

  CHECK(is_normal(d));
}

TEST_CASE("fast horizontal shake grows the cursor") {
  shake::Config cfg;
  shake::Detector d{cfg};

  feed(d, good_shake());

  CHECK(is_shaking(d, cfg));
}

TEST_CASE("fast vertical shake grows the cursor") {
  shake::Config cfg;
  shake::Detector d{cfg};

  // Same shake with x and y swapped.
  Samples vertical = good_shake();
  for (auto& s : vertical) std::swap(s.x, s.y);
  feed(d, vertical);

  CHECK(is_shaking(d, cfg));
}

TEST_CASE("single fast swipe is not a shake") {
  // Fast (1000px in 500ms = 2000 px/s) but zero reversals.
  shake::Config cfg;
  shake::Detector d{cfg};

  feed(d, synth::shake(0, 500, 0, 1000, 1000, kHz));

  CHECK(is_normal(d));
}

TEST_CASE("slow wiggle is not a shake") {
  // Enough reversals and travel, but 50px per 100ms = 500 px/s (< min_speed).
  shake::Config cfg;
  shake::Detector d{cfg};

  feed(d, synth::shake(500, 500, 6, 50, 200, kHz));

  CHECK(is_normal(d));
}

TEST_CASE("tiny fast jitter is not a shake") {
  // Fast (10px per 8ms = 1250 px/s) with many reversals, but only 10px of travel
  // (< min_travel_px). Sampled at 1000Hz so the wave is actually captured.
  shake::Config cfg;
  shake::Detector d{cfg};

  feed(d, synth::shake(500, 500, 60, 10, 16, 1000));

  CHECK(is_normal(d));
}

TEST_CASE("cursor stays big during hold time, then returns to normal") {
  shake::Config cfg;
  shake::Detector d{cfg};

  const Samples shake = good_shake();
  feed(d, shake);
  REQUIRE(is_shaking(d, cfg));

  // The last reversal in good_shake() is at t=600ms (6 reversals * 100ms strokes).
  const double last_reversal_t = 600.0;

  SUBCASE("still big shortly after stopping") {
    const double until = last_reversal_t + cfg.hold_ms / 2;
    feed(d, synth::still(500, 500, until - after(shake), kHz, after(shake)));
    CHECK(is_shaking(d, cfg));
  }

  SUBCASE("back to normal after hold time") {
    const double until = last_reversal_t + cfg.hold_ms + 200;
    feed(d, synth::still(500, 500, until - after(shake), kHz, after(shake)));
    CHECK(is_normal(d));
  }
}

TEST_CASE("detection does not depend on sample rate") {
  for (double hz : {60.0, 120.0, 144.0, 240.0}) {
    INFO("sample rate: ", hz, " Hz");
    shake::Config cfg;
    shake::Detector d{cfg};

    feed(d, good_shake(hz));

    CHECK(is_shaking(d, cfg));
  }
}

TEST_CASE("slightly jittered timestamps don't break detection") {
  shake::Config cfg;
  shake::Detector d{cfg};

  // Fixed seed: the same "random" jitter every run.
  std::mt19937 rng{42};
  std::uniform_real_distribution<double> jitter{-2.0, 2.0};  // < half of 8.3ms step, stays ordered

  Samples samples = good_shake();
  for (auto& s : samples) s.t_ms += jitter(rng);
  feed(d, samples);

  CHECK(is_shaking(d, cfg));
}

TEST_CASE("stale samples from before a long gap are ignored") {
  shake::Config cfg;
  shake::Detector d{cfg};

  SUBCASE("two half-shakes separated by a gap don't add up") {
    // 3 reversals each (< min_reversals 4), 10s apart.
    const Samples first = synth::shake(500, 500, 3, 150, 200, kHz);
    const Samples second = synth::shake(500, 500, 3, 150, 200, kHz, after(first) + 10'000);
    feed(d, first);
    feed(d, second);

    CHECK(is_normal(d));
  }

  SUBCASE("a big jump in position after a gap is not a fast movement") {
    // Cursor sat still, then reappears 800px away 10s later (as after IDLE).
    const Samples before = synth::still(100, 500, 200, kHz);
    const Samples later = synth::still(900, 500, 200, kHz, after(before) + 10'000);
    feed(d, before);
    feed(d, later);

    CHECK(is_normal(d));
  }
}
