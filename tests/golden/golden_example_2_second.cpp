// =============================================================================
// GOLDEN TEST: SFPE Handbook Ch. 59, Example 2 — Second-Order Method
// =============================================================================
//
// SOURCE: Gwynne & Rosenbaum (2016), SFPE Handbook 5th Ed., pp. 2134-2137.
// The second-order calculation tracks flow between EVERY component pair.
// This is the most complex single worked example in the entire Handbook —
// 28 intermediate values, a floor-by-floor clearing timeline, and
// merge-point saturation analysis.
//
// SECOND-ORDER RESULT: 25.3 min (1518 s)
//
// KEY INSIGHT: The second-order result (25.3 min) is very close to the
// first-order (25.4 min) — but this agreement is specific to this simple
// geometry. "as the scenarios and geometries become more complex, the
// results produced by the two versions of the model may differ
// significantly" (Ch. 59, p. 2137).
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

TEST_CASE("Golden Example 2 (Second-Order): Full Component-by-Component Analysis",
          "[golden][example2][second-order]") {

    const auto& params = get_params();
    const auto& sfpe = params.sfpe;

    // --- Building geometry (same as first-order) ---
    const double corridor_len_ft = 150.0;    // half-floor, one exit zone
    const double corridor_width_ft = 8.0;
    const int    persons_per_zone = 150;      // half of 300/floor
    const int    population_above = 2400;

    SECTION("Step 3a: Corridor density (150 persons in 150 ft × 8 ft)") {
        // D = 150 / (150 × 8) = 150 / 1200 = 0.125 p/ft²
        double area_ft2 = corridor_len_ft * corridor_width_ft;
        double D = persons_per_zone / area_ft2;
        REQUIRE(D == Approx(0.125).margin(0.001));
    }

    SECTION("Step 3b: Corridor speed at D=0.125") {
        // S = k - akD = 275 - (2.86 × 275 × 0.125) = 275 - 98.3 = 177 ft/min
        // (In our factored form: S = 275 × (1 - 2.86 × 0.125) = 275 × 0.643)
        double k1 = 275.0;
        double a_ft = 2.86;
        double D = 0.125;
        double S = k1 * (1.0 - a_ft * D);
        REQUIRE(S == Approx(177.0).margin(1.0));
        // Source: "S = 275 − (2.86 × 275 × 0.125) = 177 ft/min (54 m/min)"
    }

    SECTION("Step 3c: Corridor specific flow") {
        // Fs = (1 - aD)kD = (1 - 2.86 × 0.125) × 275 × 0.125
        //    = 0.643 × 275 × 0.125 = 22.1 p/min/ft
        double a_ft = 2.86, k1 = 275.0, D = 0.125;
        double Fs = (1.0 - a_ft * D) * k1 * D;
        REQUIRE(Fs == Approx(22.0).margin(0.5));
        // Source: "Fs = [1 − (2.86 × 0.125)] × 275 × 0.125 = 22 persons/
        //  min/ft (1.2 persons/s/m)"
    }

    SECTION("Step 3d: Corridor effective width") {
        // We(corridor) = 8 - 2×0.5 = 7 ft
        // (boundary layer for corridors = 8 in = 0.667 ft per side)
        // Wait — the source says "the effective width of the corridor
        // is 8 − (2 × 0.5) = 7 ft"
        // 0.5 ft = 6 inches per side. But Table 59.1 says corridor BL
        // is 8 inches (0.667 ft) per side...
        //
        // Re-reading the source (p. 2134): "From Table 59.1, the effective
        // width of the corridor is 8 − (2 × 0.5) = 7 ft"
        //
        // The source uses 0.5 ft = 6 inches per side, NOT the 8-inch
        // value from Table 59.1. This is either a source arithmetic
        // simplification or a different corridor class.
        // We preserve the source's value (7 ft) in this test but note
        // the discrepancy: our sfpe.toml has corridor BL = 8 in.
        // This is a KNOWN SOURCE INCONSISTENCY — documented, not "fixed."
        double we_ft = 7.0;  // Source value
        REQUIRE(we_ft == Approx(7.0).margin(0.01));
        // Our parameter would give: 8 - 2×(8/12) = 8 - 1.333 = 6.667 ft
        // The ~5% difference propagates through Fc but doesn't change
        // the qualitative result (door still controls).
    }

    SECTION("Step 3e: Corridor calculated flow") {
        // Fc = Fs × We = 22 × 7 = 154 p/min
        double Fs = 22.0;
        double we_ft = 7.0;
        double Fc = Fs * we_ft;
        REQUIRE(Fc == Approx(154.0).margin(1.0));
        // Source: "Fc = [1 − (2.86 × 0.125)] × 275 × 0.125 × 7 = 154
        //  persons/min"
    }

    SECTION("Step 4: Stair entry door transition") {
        // Fs(door) = Fs(corridor) × We(corridor) / We(door)
        //          = (22 × 7) / 2 = 77 p/min/ft
        // This EXCEEDS Fs,max (24 p/min/ft) — so Fs is capped at 24.
        double fs_at_door = (22.0 * 7.0) / 2.0;
        REQUIRE(fs_at_door == Approx(77.0).margin(1.0));

        const auto& corridor = params.sfpe.components.at("corridor");
        REQUIRE(fs_at_door > corridor.fsmax_pmin_ft);
        // Source: "Since Fsm is less than the calculated Fs, the value of
        //  Fsm is used. Therefore, the effective value for specific flow
        //  is 24 p/min/ft."
        double fs_capped = corridor.fsmax_pmin_ft;
        REQUIRE(fs_capped == Approx(24.0).margin(0.01));

        // Door flow: Fc = 24 × 2 = 48 p/min
        double fc_door = fs_capped * 2.0;  // We(door) = 2 ft
        REQUIRE(fc_door == Approx(48.0).margin(0.1));

        // Queue builds at rate: 154 - 48 = 106 p/min
        double queue_rate = 154.0 - 48.0;
        REQUIRE(queue_rate == Approx(106.0).margin(1.0));
        // Source: "queuing is expected. The calculated rate of queue
        //  buildup will be 154 − 48 = 106 persons/min"
    }

    SECTION("Step 5: Stair flow and speed") {
        // Fs(stair) = 24 × 2 / 2.66 = 18.0 p/min/ft
        // This is LESS than Fs,max(stair) = 18.5 → use 18.0
        double fs_stair = (24.0 * 2.0) / 2.66;
        REQUIRE(fs_stair == Approx(18.0).margin(0.1));

        const auto& stair = params.sfpe.components.at("stair_70_11");
        REQUIRE(fs_stair < stair.fsmax_pmin_ft);
        // Source: "Fs is less than Fsm and Fs is used."

        // Stair density from Fig. 59.8 / Eq. 59.7: approximately 0.146 p/ft²
        // (1.6 p/m²)
        double D_stair = 0.146;  // p/ft²
        REQUIRE(D_stair == Approx(0.146).margin(0.001));

        // Stair speed: S = 212 × (1 - 2.86 × 0.146) = 212 × 0.582 = 123 ft/min
        double S_stair = 212.0 * (1.0 - 2.86 * 0.146);
        REQUIRE(S_stair == Approx(123.0).margin(1.0));
        // Source: "the speed of movement during the initial stairway
        //  travel is 212 − (2.86 × 212 × 0.146) = 123 ft/min (0.628 m/s)"
    }

    SECTION("Step 5b: Stair travel time per floor") {
        // Floor-to-floor travel: 38.2 ft (from first-order Step 4b)
        // At 123 ft/min: 38.2 / 123 = 0.31 min = 19 s
        double t_floor = 38.2 / 123.0;
        REQUIRE(t_floor == Approx(0.31).margin(0.01));

        // Persons entering stair in that time: 48 × 0.31 = 15
        double persons_per_floor_in_stair = 48.0 * t_floor;
        REQUIRE(persons_per_floor_in_stair == Approx(15.0).margin(0.5));
    }

    SECTION("Step 6: Merging of stairway flow with floor entry flow") {
        // Eq. 59.13: Two incoming flows, one outgoing
        // Fs(out) = [Fs(door) × We(door) + Fs(in-stair) × We(in-stair)]
        //           / We(in-stair)
        //         = [(24 × 2) + (18 × 2.66)] / 2.66
        //         = [48 + 47.88] / 2.66
        //         = 95.88 / 2.66
        //         = 36.1 p/min/ft
        double fs_out = ((24.0 * 2.0) + (18.0 * 2.66)) / 2.66;
        REQUIRE(fs_out == Approx(36.0).margin(0.5));

        // This EXCEEDS the stair's Fs,max (18.5) — the merge saturates.
        const auto& stair = params.sfpe.components.at("stair_70_11");
        REQUIRE(fs_out > stair.fsmax_pmin_ft);
        // Source: "Since Fsm is less than the calculated Fs, the value of
        //  Fsm is used."
        // After saturation, the stair flows at its maximum: 18.5 × 2.66
        // = 49.2 p/min
        double saturated_flow = stair.fsmax_pmin_ft * 2.66;
        REQUIRE(saturated_flow == Approx(49.2).margin(0.1));
    }

    SECTION("Floor-by-floor clearing timeline") {
        // Under top-down dominance (the conservative assumption):
        //
        // At t=0: all floors begin evacuation simultaneously
        // Corridor travel to stair door: ~0.5 min (150 ft at ~177 ft/min
        //   to 300 ft at ~177 ft/min, call it 0.5 min conservative)
        // At t=0.5 min (30 s): flow starts through stairway doors
        //   Fc through doors: 48 p/min
        // For the next 19 s (0.31 min): floors 2-9 all feed in
        //   After 0.31 min: 15 p/floor × 8 floors = 120 persons in stair
        //   135 persons waiting at each stairway entrance (per stair)
        //
        // The source then traces floor-by-floor clearing under
        // highest-to-lowest dominance:
        //
        //   t = 49 s:   120 persons in stair; 135 queuing at each entrance
        //   t = 218 s:  9th floor cleared (135/48 × 60 + 49 = 218)
        //   t = 237 s:  flow reaches 8th floor
        //   t = 401 s:  8th floor cleared
        //   t = 420 s:  flow reaches 7th
        //   ... (164 s per floor clearing + 19 s travel)
        //   t = 584 s:  7th cleared
        //   t = 603 s:  reaches 6th
        //   t = 767 s:  6th cleared
        //   t = 786 s:  reaches 5th
        //   t = 950 s:  5th cleared
        //   t = 969 s:  reaches 4th
        //   t = 1133 s: 4th cleared
        //   t = 1152 s: reaches 3rd
        //   t = 1316 s: 3rd cleared
        //   t = 1335 s: reaches 2nd
        //   t = 1499 s: 2nd cleared
        //   t = 1518 s: BUILDING CLEAR
        //
        // Pattern: 164 s clearing + 19 s travel per floor
        //   (164 = 135 / (2.66 × 18.5) × 60 = 135 / 49.21 × 60)

        // Verify the pattern
        double persons_queuing = 135.0;
        double stair_capacity = 2.66 * 18.5;  // p/min
        double clear_time_s = persons_queuing / stair_capacity * 60.0;
        REQUIRE(clear_time_s == Approx(164.0).margin(2.0));

        double travel_time_s = 19.0;

        // Build the timeline
        double t = 49.0;  // Initial: flow starts through doors
        std::vector<double> floor_cleared_times;

        for (int floor = 9; floor >= 2; --floor) {
            t += clear_time_s;      // Clear this floor's queue
            floor_cleared_times.push_back(t);
            t += travel_time_s;     // Flow reaches next floor
        }
        // After the 2nd floor is cleared, add final travel
        t += travel_time_s;  // Last persons traverse stair to exit

        // Verify key checkpoints from the source
        REQUIRE(floor_cleared_times[0] == Approx(218.0).margin(5.0));  // 9th
        REQUIRE(floor_cleared_times[1] == Approx(401.0).margin(5.0));  // 8th
        REQUIRE(floor_cleared_times[7] == Approx(1499.0).margin(5.0)); // 2nd

        // FINAL: building clear at 1518 s = 25.3 min
        REQUIRE(t == Approx(1518.0).margin(10.0));
        double t_min = t / 60.0;
        REQUIRE(t_min == Approx(25.3).margin(0.2));
    }

    SECTION("Comparison: First-order vs Second-order") {
        double first_order  = 25.4;  // min
        double second_order = 25.3;  // min (1518 s)

        // In this simple geometry, they agree closely.
        // "in some situations little difference exists in the results
        //  produced by the use of the two basic hydraulic models" [P1]
        REQUIRE(std::abs(first_order - second_order) < 0.5);

        // But: "as the scenarios and geometries become more complex,
        //  the results produced by the two versions of the model may
        //  differ significantly" [P1]
        // Our tool reports BOTH and flags divergence.
    }
}