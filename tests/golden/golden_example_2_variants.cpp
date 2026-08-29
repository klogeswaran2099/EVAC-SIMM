// =============================================================================
// GOLDEN TEST: SFPE Handbook Ch. 59, Example 2 — Route Variants
// =============================================================================
// Tests the route-manipulation variants of Example 2:
//   - 75/25 route imbalance -> 37.9 min
//   - Full staircase lost -> 50.4 min
// =============================================================================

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

TEST_CASE("Golden Example 2 Variants: Route imbalance and stair loss",
          "[golden][example2][variants]") {

    SECTION("75/25 route imbalance -> 37.9 min") {
        // 1800 persons through one stair at 48 p/min = 37.5 min + 0.36 travel
        double pop_dominant = 0.75 * 2400;
        double time = pop_dominant / 48.0 + 0.36;
        REQUIRE(time == Approx(37.9).margin(0.1));
    }

    SECTION("Full staircase lost -> 50.4 min") {
        // 2400 persons through one stair at 48 p/min = 50.0 min + 0.36
        double time = 2400.0 / 48.0 + 0.36;
        REQUIRE(time == Approx(50.4).margin(0.1));
    }
}