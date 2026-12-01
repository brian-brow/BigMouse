#pragma once

#include <optional>
#include "shake/config.hpp"

namespace shake {
class Animator {
public:
    explicit Animator(const Config&);
    void set_target(double scale);
    double step(double now_ms);
    bool settled() const;
    double value() const { return x_; }
private:
    Config cfg_;
    double target_ = 1.0;
    double x_ = 1.0;
    double v_ = 0.0;
    std::optional<double> last_t_ms_;
};
}
