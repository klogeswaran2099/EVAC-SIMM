#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>
#include "core/params.hpp"

using Catch::Approx;
using namespace evacsim;

static const ParamSet& get_params() {
    static ParamSet params = []() {
        return load_parameters("params/");
    }();
    return params;
}

TEST_CASE("Must-Fail: v4.5 stair specific flow", "[golden][mustfail]") {
    const auto& stair = get_params().sfpe.components.at("stair_70_11");
    const auto& corridor = get_params().sfpe.components.at("corridor");

    // v4.5 used the corridor Fs,max (~1.3) for stairs
    REQUIRE(corridor.fsmax_ps_pm == Approx(1.3).margin(0.01));

    // The correct stair value is 1.01, not 1.3
    REQUIRE(stair.fsmax_ps_pm == Approx(1.01).margin(0.01));

    // They must be different
    REQUIRE(stair.fsmax_ps_pm < corridor.fsmax_ps_pm);
}