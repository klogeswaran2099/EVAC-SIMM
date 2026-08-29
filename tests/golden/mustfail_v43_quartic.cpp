#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include <cmath>
#include "core/params.hpp"

using Catch::Approx;
using namespace evacsim;

static const ParamSet& get_params() {
    static ParamSet params = []() {
        return load_parameters("params/");
    }();
    return params;
}

TEST_CASE("Must-Fail: v4.3 quartic formula at high density", "[golden][mustfail]") {
    // The v4.3 quartic at D=4 gives ~1.37 m/s; correct Weidmann gives 0.16
    double D = 4.0;
    double v_max = 1.5;
    double D_max = 5.4;
    double quartic = v_max * std::pow(1.0 - std::pow(D / D_max, 4), 0.25);
    REQUIRE(quartic == Approx(1.37).margin(0.02));

    auto& w = get_params().weidmann;
    double correct = w.v0_ref_ms * (1.0 - std::exp(-w.beta_per_m * (1.0/D - 1.0/w.density_jam_pm2)));
    REQUIRE(correct == Approx(0.16).margin(0.01));

    // The error ratio is ~8.5x
    REQUIRE(quartic / correct > 8.0);
}