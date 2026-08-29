#pragma once
namespace evacsim {
struct TransitionResult {
    double downstream_density_pm2 = 0.0;
    bool queue_forms = false;
};
}  // namespace evacsim
