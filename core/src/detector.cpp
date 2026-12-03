#include <algorithm>
#include <shake/detector.hpp>
#include <ranges>
#include <cmath>

namespace shake {

Detector::Detector(const Config& cfg) : cfg_(cfg) {}

void Detector::push(Sample s) {
    window_.push_back(s);
    while (!window_.empty() && window_.front().t_ms < s.t_ms - cfg_.window_ms) window_.pop_front();

    double tx = 0, ty = 0;

    int rx = count_reversals(false, tx);
    int ry = count_reversals(true, ty);
    int max_r = std::max(rx, ry);
    peak_ = std::max(max_r, peak_);

    if (max_r >= cfg_.min_reversals) {
        intensity_ = std::clamp(static_cast<double>(peak_ - cfg_.min_reversals + 1) / (cfg_.full_reversals - cfg_.min_reversals + 1), 0.0, 1.0);
        last_shake_t_ = (rx >= ry) ? tx : ty;
    } else if (s.t_ms - last_shake_t_ > cfg_.hold_ms) {
        intensity_ = 0;
        peak_ = 0;
    }
}

double Detector::target_scale() const {
    return 1.0 + intensity_ * (cfg_.max_scale - 1.0);
}

int Detector::count_reversals(bool vertical, double &last_reversal_t) const {
    int     dir = 0;
    double  stroke_pos = 0;
    double  stroke_t = 0;
    int     count = 0;

    for (const auto& [prev, cur] : window_ | std::views::pairwise) {
        double p = vertical ? prev.y : prev.x;
        double c = vertical ? cur.y : cur.x;

        double d = c - p;
        if (d == 0) continue;
        int sign = (d > 0) ? +1 : -1;

        if (dir == 0) {
            dir = sign;
            stroke_pos = p;
            stroke_t = prev.t_ms;
            continue;
        }

        if (sign == dir) {
            continue;
        } else {
            double travel = std::abs(p - stroke_pos);
            double duration = prev.t_ms - stroke_t;

            if (duration > 0 && travel >= cfg_.min_travel_px && travel / duration * 1000 >= cfg_.min_speed) {
                count++;
                last_reversal_t = prev.t_ms;
            }
        }

        dir = sign;
        stroke_pos = p;
        stroke_t = prev.t_ms;
    }

    return count;
}

}
