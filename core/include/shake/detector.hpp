#pragma once

#include <deque>

#include <shake/config.hpp>

namespace shake {
struct Sample { double x, y, t_ms; };

class Detector {
public:
    explicit Detector(const Config&);
    void push(Sample);
    double target_scale() const;
private:
    Config cfg_;
    std::deque<Sample> window_;
    double intensity_ = 0.0;
    double last_shake_t_ = 0.0;
    int peak_ = 0;

    int count_reversals(bool vertical, double& last_reversal_t) const;

};
}
