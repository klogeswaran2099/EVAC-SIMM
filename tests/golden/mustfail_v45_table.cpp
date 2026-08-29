// =============================================================================
// MUST-FAIL TEST: The v4.5 Fabricated Verification Table
// =============================================================================
//
// The v4.5 spec contained a "verification table" for the SFPE linear model
// computed with the WRONG ALGEBRA: v = k - aD instead of v = k(1 - aD).
// The values were: 1.13, 0.87, 0.60, 0.34, 0.07 m/s at D = 1, 2, 3, 4, 5.
//
// The correct values are: 1.03, 0.66, 0.28, 0.00, 0.00 (clamped at jam).
//
// This test asserts that our implementation NEVER produces the v4.5 values.
// It is a PERMANENT reminder of the cost of hand-typed tables.
//
// This is the test that the generated-tables rule exists to make impossible
// to reintroduce.
// =============================================================================

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <cmath>
#include <vector>

#include "core/params.hpp"

using Catch::Approx;
using namespace evacsim;

static const ParamSet& get_params() {
    static ParamSet params = []() {
        return load_parameters("params/");
    }();
    return params;
}

TEST_CASE("Must-Fail: v4.5 wrong algebra (k - aD instead of k(1-aD))",
          "[golden][mustfail]") {

    const auto& params = get_params();
    const auto& corridor = params.sfpe.components.at("corridor");
    const double k = corridor.k2_ms;   // 1.40
    const double a = params.sfpe.a_m2_per_person;  // 0.266

    // The v4.5 WRONG values (computed as k - aD, without the k multiplier
    // inside the parentheses):
    const std::vector<double> v45_wrong = {1.13, 0.87, 0.60, 0.34, 0.07};
    // Wait — let me verify: k - aD with k=1.40, a=0.266:
    //   D=1: 1.40 - 0.266 = 1.134 ✓ (matches 1.13)
    //   D=2: 1.40 - 0.532 = 0.868 ✓ (matches 0.87)
    //   D=3: 1.40 - 0.798 = 0.602 ✓ (matches 0.60)
    //   D=4: 1.40 - 1.064 = 0.336 ✓ (matches 0.34)
    //   D=5: 1.40 - 1.330 = 0.070 ✓ (matches 0.07)
    // CONFIRMED: the v4.5 table was computed as k - aD.

    for (int i = 0; i < 5; ++i) {
        double D = static_cast<double>(i + 1);

        // The v4.5 WRONG formula
        double wrong = k - a * D;

        // Verify the wrong formula reproduces the v4.5 table
        REQUIRE(wrong == Approx(v45_wrong[i]).margin(0.01));

        // Our CORRECT implementation
        double correct = sfpe_speed(params.sfpe, corridor, D);

        // Above jam density (3.76), the correct value is 0 (clamped)
        if (D <= 3.0) {
            // For D=1,2,3: the correct value must differ from the wrong one
            REQUIRE(correct != Approx(wrong).margin(0.001));
            // Verify specific correct values:
            // D=1: 1.40×(1-0.266) = 1.40×0.734 = 1.028
            // D=2: 1.40×(1-0.532) = 1.40×0.468 = 0.655
            // D=3: 1.40×(1-0.798) = 1.40×0.202 = 0.283
        }
        if (D >= 4.0) {
            // Above jam: correct is 0, wrong is nonzero
            REQUIRE(correct == Approx(0.0).margin(0.001));
            REQUIRE(wrong > 0.0);  // The v4.5 error: nonzero at jam
        }
    }
}

TEST_CASE("Must-Fail: v4.5 stair specific flow (corridor value for stairs)",
          "[golden][mustfail]") {

    const auto& params = get_params();

    // v4.5 claimed stair specific flow = ~1.3 p/s/m.
    // Table 59.5 says: 7/11 stair Fs,max = 1.01 p/s/m.
    // The v4.5 value was the LEVEL-TRAVEL maximum (corridor class).
    const auto& stair = params.sfpe.components.at("stair_70_11");
    const auto& corridor = params.sfpe.components.at("corridor");

    // The v4.5 error: using the corridor Fs,max for stairs
    // Verify that corridor Fs,max is ~1.3 (what v4.5 used)
    REQUIRE(corridor.fsmax_ps_pm == Approx(1.3).margin(0.01));

    // Verify that the stair Fs,max is NOT 1.3 (it's 1.01)
    REQUIRE(stair.fsmax_ps_pm == Approx(1.01).margin(0.01));

    // And they are DIFFERENT:
    REQUIRE(stair.fsmax_ps_pm < corridor.fsmax_ps_pm);
    // The difference: 1.3 / 1.01 = 1.29 — the v4.5 error overstates
    // stair capacity by ~29%.
    double error_ratio = corridor.fsmax_ps_pm / stair.fsmax_ps_pm;
    REQUIRE(error_ratio == Approx(1.29).margin(0.02));
}

TEST_CASE("Must-Fail: v4.3 quartic formula at high density",
          "[golden][mustfail]") {

    const auto& params = get_params();
    const auto& weidmann = params.weidmann;

    // The v4.3 quartic: v = v_max × (1 - (D/D_max)^4)^0.25
    // with v_max=1.5, D_max=5.4
    // At D=4: v = 1.5 × (1 - (4/5.4)^4)^0.25 = 1.5 × (1 - 0.300)^0.25
    //        = 1.5 × (0.700)^0.25 = 1.5 × 0.915 = 1.37 m/s
    // This is ~8.5× the correct Weidmann value at D=4 (0.16 m/s).

    double D = 4.0;
    double v_max = 1.5;   // v4.3's parameter
    double D_max = 5.4;   // v4.3's parameter

    // The v4.3 quartic value
    double quartic = v_max * std::pow(1.0 - std::pow(D / D_max, 4), 0.25);
    REQUIRE(quartic == Approx(1.37).margin(0.01));

    // The correct Weidmann value at D=4
    double correct = weidmann_speed(weidmann, weidmann.v0_ref_ms, D);
    REQUIRE(correct == Approx(0.16).margin(0.01));

    // The quartic is ~8.5x too fast at D=4
    double error_ratio = quartic / correct;
    REQUIRE(error_ratio > 8.0);
    REQUIRE(error_ratio < 9.0);
}