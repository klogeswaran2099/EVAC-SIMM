// =============================================================================
// GOLDEN TEST: SFPE Handbook Ch. 59, Example 2 — First-Order Method
// =============================================================================
//
// SOURCE: Gwynne & Rosenbaum (2016), SFPE Handbook 5th Ed., pp. 2132-2134.
//
// SCENARIO:
//   Office building, 9 floors, 300 ft × 80 ft.
//   Two stairways at building ends (no dead ends).
//   Each stair: 44 in (1.12 m) wide tread, handrails protruding 2.5 in.
//   Stair risers 7 in, treads 11 in.
//   Two 4×8 ft landings per floor of stairway travel.
//   One 36-in (0.91 m) clear-width door at each stairway entrance and
//     exit. NOT mechanically held open.
//   First floor does not exit through stairways.
//   Single 8-ft corridor per floor, full length.
//   Population: 300 persons/floor.
//   Total above first floor: 2400 persons.
//
// FIRST-ORDER RESULT: 25.4 min
// =============================================================================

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

TEST_CASE("Golden Example 2 (First-Order): Nine-Floor Office Building",
          "[golden][example2][first-order]") {

    const auto& params = get_params();
    const auto& sfpe = params.sfpe;

    // --- Given (from the Handbook's problem statement) ---
    const double stair_width_clear_in = 44.0;   // inches
    const double handrail_protrusion_in = 2.5;  // inches
    const double door_width_clear_in = 36.0;    // inches
    const double floor_height_ft = 12.0;
    const int    population_above_grade = 2400;
    const int    num_floors_above = 8;  // floors 2-9

    SECTION("Step 2: Effective stair width") {
        // We = 44 - 12 = 32 in = 2.66 ft (813 mm, 0.81 m)
        // Handrails protrude 2.5 in — EXACTLY at the threshold.
        // The source: "the effective width, We, of each stairway is
        //  44 − 12 = 32 in. (2.66 ft) (813 mm [0.81 m])."
        // Since the handrails protrude EXACTLY 2.5 in (not more than),
        // the wall boundary layer (6 in) governs and the handrail is
        // NOT counted separately. We = clear - 2×(stair wall BL).
        const auto& bl = sfpe.boundary_layers.at("stairway_wall");
        // Handrail check: protrusion <= 2.5 in means handrail is ignored
        REQUIRE(handrail_protrusion_in <= 2.5);
        // Effective width: 44 - 2×6 = 32 in
        double we_in = stair_width_clear_in - 2.0 * bl.inches;
        REQUIRE(we_in == Approx(32.0).margin(0.01));
        double we_ft = we_in / 12.0;
        REQUIRE(we_ft == Approx(2.66).margin(0.01));
    }

    SECTION("Step 2b: Stair maximum flow") {
        // Fs,max for 7/11 stair = 18.5 p/min/ft (Table 59.5)
        const auto& stair = sfpe.components.at("stair_70_11");
        REQUIRE(stair.fsmax_pmin_ft == Approx(18.5).margin(0.01));
        // Flow from each stairway = 18.5 × 2.66 = 49.2 p/min
        double stair_flow = stair.fsmax_pmin_ft * 2.66;
        REQUIRE(stair_flow == Approx(49.2).margin(0.1));
    }

    SECTION("Step 3: Effective door width and capacity") {
        // We(door) = 36 - 12 = 24 in = 2.0 ft
        const auto& bl = sfpe.boundary_layers.at("door");
        double we_ft = (door_width_clear_in - 2.0 * bl.inches) / 12.0;
        REQUIRE(we_ft == Approx(2.0).margin(0.01));

        // Fs,max for door (corridor class) = 24 p/min/ft (Table 59.5)
        const auto& corridor = sfpe.components.at("corridor");
        double door_capacity = corridor.fsmax_pmin_ft * we_ft;
        REQUIRE(door_capacity == Approx(48.0).margin(0.1));
        // Source: "the flow through the door is limited to 24 × 2 = 48
        //  persons/min"

        // Door is NOT mechanically held open:
        // Check against the 50 p/min/leaf rule
        // 48 < 50, so the width-based capacity governs
        REQUIRE(door_capacity < sfpe.door_rule.max_flow_per_leaf_pmin);
        // Source: "This is less than the maximum flow rate through an
        //  exit that is not mechanically held open (50 p/min)."
        // "Because the flow capacity of the doors is less than the flow
        //  capacity of the stairway served, the flow is controlled by
        //  the stairway exit doors (48 persons/stairway exit door/min)."
    }

    SECTION("Step 4: Speed of movement down stairs") {
        // From Eq. 59.5 (in ft/min units):
        //   S = 212 - (2.86 × 212 × 0.175) = 212 - 106 = 106 ft/min
        // Wait — the source uses k1=212 and a=2.86 for ft/min units:
        //   S = k - akD = 212 - (2.86 × 212 × 0.175)
        // Hmm, the source writes: "S = 212 - (2.86 × 212 × 0.175) = 105 ft/min"
        // Let me re-read the source text...
        //
        // Source p. 2133: "From Equation 59.5 the speed of movement down
        // the stairs is 212 − (2.86 × 212 × 0.175) = 105 ft/min (0.53 m/s)."
        //
        // This is: S = k - a×k×D = k(1 - a×D) with k=212, a=2.86, D=0.175
        //   = 212 × (1 - 2.86 × 0.175)
        //   = 212 × (1 - 0.5005)
        //   = 212 × 0.4995
        //   = 105.9 ≈ 105 ft/min ✓
        // Note: a=2.86 is the FT/MIN units version of a (for persons/ft²)
        double k1 = 212.0;    // ft/min
        double a_ft = 2.86;   // for persons/ft² density
        double D = 0.175;     // p/ft² (maximum flow density)
        double S_ftmin = k1 * (1.0 - a_ft * D);
        REQUIRE(S_ftmin == Approx(105.0).margin(1.0));
        // Source says 105 ft/min (0.53 m/s)
        double S_ms = S_ftmin * 0.3048 / 60.0;
        REQUIRE(S_ms == Approx(0.53).margin(0.01));
    }

    SECTION("Step 4b: Floor-to-floor travel distance") {
        // Travel distance between floors using the conversion factor:
        //   12 ft × 1.85 (Table 59.3, 7/11 stair) = 22.2 ft on the stair slope
        //   Plus 8 ft travel on each of two landings = 2 × 8 = 16 ft
        //   Total = 22.2 + 16 = 38.2 ft
        const double conversion = 1.85;  // 7/11 stair (Table 59.3)
        double stair_travel = floor_height_ft * conversion;
        double landing_travel = 2.0 * 8.0;  // two 8-ft landings per floor
        double total = stair_travel + landing_travel;
        REQUIRE(stair_travel == Approx(22.2).margin(0.1));
        REQUIRE(landing_travel == Approx(16.0).margin(0.01));
        REQUIRE(total == Approx(38.2).margin(0.1));
    }

    SECTION("Step 4c: Travel time per floor") {
        // 38.2 ft / 105 ft/min = 0.364 min/floor ≈ 0.36 min
        double travel_time = 38.2 / 105.0;
        REQUIRE(travel_time == Approx(0.36).margin(0.01));
    }

    SECTION("Step 5: Building evacuation time (FIRST-ORDER RESULT)") {
        // Both stairway exit doors discharge at 48 p/min each.
        // Total discharge = 2 × 48 = 96 p/min.
        // 2400 persons / 96 p/min = 25.0 min
        double discharge_rate = 2.0 * 48.0;
        double queue_clearance = population_above_grade / discharge_rate;
        REQUIRE(queue_clearance == Approx(25.0).margin(0.1));

        // Additional travel time from 2nd floor to exit:
        // 0.36 min/floor × 1 floor = 0.36 min
        double additional_travel = 0.36;

        // TOTAL: 25.0 + 0.36 = 25.4 min
        double total = queue_clearance + additional_travel;
        REQUIRE(total == Approx(25.4).margin(0.1));
        // Source: "The total minimum evacuation time for the 2400 persons
        //  located on floors 2 through 9 is estimated at 25.4 min."
    }

    SECTION("Variant: 75/25 route imbalance -> 37.9 min") {
        // If 75% of the population uses one stair:
        //   1800 / 48 = 37.5 min + 0.36 travel = 37.9 min
        double pop_dominant = 0.75 * population_above_grade;
        double time_dominant = pop_dominant / 48.0 + 0.36;
        REQUIRE(time_dominant == Approx(37.9).margin(0.1));
        // The other stair clears faster:
        double pop_other = 0.25 * population_above_grade;
        double time_other = pop_other / 48.0 + 0.36;
        REQUIRE(time_other == Approx(12.9).margin(0.1));
        // The dominant stair governs.
    }

    SECTION("Variant: Full staircase lost -> 50.4 min") {
        // If one entire staircase is lost (blocked by fire):
        //   2400 / 48 = 50.0 min + 0.36 travel = 50.4 min
        double time_single = population_above_grade / 48.0 + 0.36;
        REQUIRE(time_single == Approx(50.4).margin(0.1));
        // Source: "Instead of an overall evacuation time of 25.4 min,
        //  it instead required 50.4 min"
    }
}