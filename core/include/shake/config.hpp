#pragma once

namespace shake {
  struct Config {
    double window_ms = 500;
    int    min_reversals = 4;
    int    full_reversals = 8;
    double min_speed = 1000;
    double min_travel_px = 30;
    double hold_ms = 600;
    double max_scale = 3;
    double spring_stiffness = 1600;
  };
}
