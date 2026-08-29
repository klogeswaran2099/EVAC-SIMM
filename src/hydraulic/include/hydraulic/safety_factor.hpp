#pragma once
#include <vector>
namespace evacsim {
struct SafetyFactorResult {
    std::vector<double> margins_at_sweep;
    double critical_safety_factor = 0.0;
};
}  // namespace evacsim
