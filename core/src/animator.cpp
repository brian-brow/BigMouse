#include <cmath>
#include <shake/animator.hpp>

namespace shake {

constexpr double kEps = 0.001;

Animator::Animator(const Config& cfg) : cfg_(cfg) {}

void Animator::set_target(double scale) {
    if (scale != target_ && settled())
        last_t_ms_.reset();
    target_ = scale;
}

bool Animator::settled() const {
    return std::abs(x_ - target_) < kEps && std::abs(v_) < kEps;
}

double Animator::step(double now_ms) {
    if (!last_t_ms_) { last_t_ms_ = now_ms; return x_; }

    double w = std::sqrt(cfg_.spring_stiffness);
    double e = x_ - target_;
    double a = v_ + w * e;

    double dt = (now_ms - *last_t_ms_) / 1000.0;
    last_t_ms_ = now_ms;
    double decay = std::exp(-w * dt);

    x_ = target_ + (e + a * dt) * decay;
    v_ = (v_ - w * a * dt) * decay;

    if (settled()) { x_ = target_; v_ = 0.0; }

    return x_;
}

}
