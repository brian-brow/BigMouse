#pragma once

#include <vector>
#include <shake/detector.hpp>

namespace synth {
  inline std::vector<shake::Sample> still(double x, double y, double duration_ms, double hz, double start_t_ms = 0.0) {
    std::vector<shake::Sample> out;

    const double step = 1000.0 / hz;
    const int n = static_cast<int>(duration_ms / step);

    for (int k = 0; k < n; ++k) {
      out.push_back(shake::Sample {x, y, start_t_ms + k * step});
    }

    return out;
  }

  inline std::vector<shake::Sample> shake(double x, double y, int reversals, double amplitude_px, double period_ms, double hz, double start_t_ms = 0.0) {
    std::vector<shake::Sample> out;

    const double duration_ms = (reversals + 1) * period_ms / 2;
    const double step = 1000.0 / hz;
    const double half = period_ms / 2;
    const int n = static_cast<int>(duration_ms / step);

    for (int k = 0; k < n; ++k) {
      const double t = k * step;
      const int stroke = static_cast<int>(t / half);
      const double p = (t - stroke * half) / half;
      const double offset = (stroke % 2 == 0)
        ? amplitude_px * p
        : amplitude_px * (1 - p);

      out.push_back(shake::Sample {x + offset, y, start_t_ms + t});
    }

    return out;
  }
}
