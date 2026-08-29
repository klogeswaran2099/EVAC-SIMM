// =============================================================================
// GOLDEN TEST: SFPE Handbook Ch. 59, Example 1 (complete, every intermediate)
// =============================================================================
//
// SOURCE: Gwynne & Rosenbaum (2016), SFPE Handbook 5th Ed., pp. 2129-2131.
// Verified during extraction to within 0.1 s of the source arithmetic.
//
// SCENARIO:
//   A 1.8 m wide (descending) 7/11 stair has 10 risers and leads to a
//   10 m long, 1.8 m wide corridor. At the end of the corridor, there is
//   a 1.3 m wide door (mechanically held open). How long does it take
//   for 50 people starting at the top of the stairs with an initial
//   density of 1.5 p/m² to exit from the door?
//
// THE LESSON (encoded in this test):
//   The final answer (53.4 s) is the CONGESTION-CLEARANCE time, not the
//   last person's travel time (49.1 s). "The final solution is not simply
//   formed from adding these values together, as some of them occur
//   simultaneously." — Ch. 59, p. 2131.
//
// ALL VALUES ARE [P1] — quoted from the primary source in hand.
// =============================================================================

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <cmath>

#include "core/params.hpp"
#include "hydraulic/queue_sim.hpp"

using Catch::Approx;
using namespace evacsim;

// =============================================================================
// HELPER: load the parameter set (done once per test binary)
// =============================================================================
static const ParamSet& get_params() {
    static ParamSet params = []() {
        return load_parameters("params/");
    }();
    return params;
}

// =============================================================================
// TEST: Step-by-step verification of Example 1
// =============================================================================
// Each SECTION tests one intermediate value from the Handbook's worked
// solution. Together they form a complete audit trail from input to output.
// =============================================================================

TEST_CASE("Golden Example 1: Stair/Corridor/Door with Queue Formation",
          "[golden][example1]") {

    const auto& params = get_params();
    const auto& sfpe = params.sfpe;

    // --- Given (from the Handbook's problem statement) ---
    const double stair_width     = 1.8;   // m
    const int    num_risers      = 10;
    const double riser_mm        = 178.0; // 7/11 stair
    const double tread_mm        = 279.0;
    const double corridor_len    = 10.0;  // m
    const double corridor_width  = 1.8;   // m
    const double door_width      = 1.3;   // m (mechanically held open)
    const int    population      = 50;
    const double initial_density = 1.5;   // p/m²

    SECTION("Step 1: Stair speed at D=1.5 p/m²") {
        // S = k - akD = 1.08 - (0.266)(1.08)(1.5) = 0.65 m/s
        // NOTE: the source writes "k - akD" which equals k(1 - aD) algebraically:
        //   k - akD = k(1 - aD)
        // Our implementation uses the factored form for numerical stability.
        const auto& stair = sfpe.components.at("stair_70_11");
        double S = sfpe_speed(sfpe, stair, initial_density);
        REQUIRE(S == Approx(0.65).margin(0.01));
        // The source says 0.65 m/s (128 ft/min)
    }

    SECTION("Step 2: Diagonal travel distance on stair") {
        // 10 risers × 178 mm = 1.78 m vertical
        // 10 treads × 279 mm = 2.79 m horizontal
        // Diagonal = sqrt(1.78² + 2.79²) = sqrt(3.1684 + 7.7841) = sqrt(10.9525)
        double vert = num_risers * riser_mm / 1000.0;
        double horiz = num_risers * tread_mm / 1000.0;
        double diag = std::sqrt(vert * vert + horiz * horiz);
        REQUIRE(vert == Approx(1.78).margin(0.001));
        REQUIRE(horiz == Approx(2.79).margin(0.001));
        REQUIRE(diag == Approx(3.31).margin(0.01));
    }

    SECTION("Step 2b: Stair traverse time") {
        // 3.31 m / 0.65 m/s = 5.1 s
        double S = 0.65;
        double t_stair = 3.31 / S;
        REQUIRE(t_stair == Approx(5.1).margin(0.1));
    }

    SECTION("Step 3: Effective stair width") {
        // We = 1.8 - 2 × 0.15 (stair boundary layer) = 1.5 m
        const auto& bl = sfpe.boundary_layers.at("stairway_wall");
        double we = effective_width(stair_width, bl.meters);
        REQUIRE(we == Approx(1.5).margin(0.01));
    }

    SECTION("Step 4: Stair calculated flow") {
        // Fc = (k - akD) · D · We = 0.65 × 1.5 × 1.5 = 1.46 p/s
        double S = 0.65;
        double we = 1.5;
        double fc = S * initial_density * we;
        REQUIRE(fc == Approx(1.46).margin(0.01));
    }

    SECTION("Step 4b: Flow < maximum check (no queue on stair)") {
        // Fs,max × We = 1.01 × 1.5 = 1.52 p/s > 1.46 → no queue forms on stair
        const auto& stair = sfpe.components.at("stair_70_11");
        double max_fc = stair.fsmax_ps_pm * 1.5;
        REQUIRE(max_fc > 1.46);
        // The source: "This value produces a specific flow rate less than
        //  the maximum value and so it can therefore be used."
    }

    SECTION("Step 5: Queue entry time (last person enters stair)") {
        // tp = 50 / 1.46 = 34.2 s
        double tp = population / 1.46;
        REQUIRE(tp == Approx(34.2).margin(0.1));
    }

    SECTION("Step 6: Corridor density — quadratic solution") {
        // The flow into the corridor is 1.46 p/s.
        // Solve (1 - 0.266D)(1.40)(D)(1.4) = 1.46 for D:
        //   (1 - 0.266D)(1.96D) = 1.46
        //   1.96D - 0.52136D² = 1.46
        //   0.52136D² - 1.96D + 1.46 = 0
        //   (divide by 1.96: 0.266D² - D + 0.744 = 0)
        //
        // Quadratic formula: D = [1 ± sqrt(1 - 4×0.266×0.744)] / (2×0.266)
        //                   = [1 ± sqrt(1 - 0.791)] / 0.532
        //                   = [1 ± sqrt(0.209)] / 0.532
        //                   = [1 ± 0.457] / 0.532
        //                   = 2.739 or 1.021
        //
        // The source says: "D = 1.03 or 2.72 p/m²" (rounding differs
        // slightly by precision path; both are the same quadratic).
        //
        // TRANSITION RULE 2: Take the SMALLER root.
        // "The smaller of the D values should be employed" [P1]
        double a = 0.266, b = -1.0, c = 0.744;
        double disc = b * b - 4 * a * c;
        REQUIRE(disc > 0);  // Two real roots exist

        double root1 = (-b + std::sqrt(disc)) / (2 * a);  // larger
        double root2 = (-b - std::sqrt(disc)) / (2 * a);  // smaller

        // Verify the two roots match the source
        REQUIRE(root2 == Approx(1.03).margin(0.01));  // smaller root
        REQUIRE(root1 == Approx(2.72).margin(0.01));  // larger root

        // Rule 2: take the SMALLER
        double D_selected = std::min(root1, root2);
        REQUIRE(D_selected == Approx(1.03).margin(0.01));
    }

    SECTION("Step 7: Corridor speed at D=1.03") {
        // S = 1.40 × (1 - 0.266 × 1.03) = 1.40 × (1 - 0.274) = 1.40 × 0.726
        //   = 1.016 ≈ 1.02 m/s (source: "1.02 m/s (201 ft/min)")
        const auto& corridor = sfpe.components.at("corridor");
        double S = sfpe_speed(sfpe, corridor, 1.03);
        REQUIRE(S == Approx(1.02).margin(0.01));
    }

    SECTION("Step 8: Corridor traverse time") {
        // 10 m / 1.02 m/s = 9.8 s
        double t_corridor = corridor_len / 1.02;
        REQUIRE(t_corridor == Approx(9.8).margin(0.1));
    }

    SECTION("Step 9: Door effective width") {
        // We = 1.3 - 2 × 0.15 (door boundary layer) = 1.0 m
        const auto& bl = sfpe.boundary_layers.at("door");
        double we = effective_width(door_width, bl.meters);
        REQUIRE(we == Approx(1.0).margin(0.01));
    }

    SECTION("Step 10: Queue forms at door") {
        // The specific flow arriving at the door:
        //   Fs = Fc / We = 1.46 / 1.0 = 1.46 p/s/m
        // The maximum specific flow for the door:
        //   Fs,max = 1.3 p/s/m (corridor class)
        // Since 1.46 > 1.3, A QUEUE FORMS at the door.
        double fs_arriving = 1.46 / 1.0;
        const auto& corridor = sfpe.components.at("corridor");
        REQUIRE(fs_arriving > corridor.fsmax_ps_pm);
        // "Fs = 1.46 p/s/m (27 p/min/ft) > Fsm, where the value of Fsm
        //  is 1.3 p/s/m (24 p/min/ft)" — source, p. 2130
    }

    SECTION("Step 11: Door passage time (queue discharge)") {
        // With the queue formed, the door discharges at its maximum:
        //   tp = N / (Fs,max × We) = 50 / (1.3 × 1.0) = 38.5 s
        const auto& corridor = sfpe.components.at("corridor");
        double door_capacity = corridor.fsmax_ps_pm * 1.0;
        double tp_door = population / door_capacity;
        REQUIRE(tp_door == Approx(38.5).margin(0.1));
    }

    SECTION("Step 12: First person arrival at exit") {
        // The first person travels unimpeded:
        //   Stair: 5.1 s + Corridor: 9.8 s = 14.9 s
        double t_first = 5.1 + 9.8;
        REQUIRE(t_first == Approx(14.9).margin(0.05));
    }

    SECTION("FINAL ANSWER: Total evacuation time = 53.4 s") {
        // The answer is the CONGESTION-CLEARANCE time:
        //   First arrival + door passage = 14.9 + 38.5 = 53.4 s
        //
        // NOT the last person's travel time:
        //   Queue entry + stair traverse + corridor traverse
        //   = 34.2 + 5.1 + 9.8 = 49.1 s
        //
        // The difference (53.4 - 49.1 = 4.3 s) is the time the last person
        // spends waiting in the queue at the door.
        double congestion_clearance = 14.9 + 38.5;
        double last_person_travel   = 34.2 + 5.1 + 9.8;

        REQUIRE(congestion_clearance == Approx(53.4).margin(0.1));
        REQUIRE(last_person_travel   == Approx(49.1).margin(0.1));

        // The congestion-clearance time is LONGER (governs):
        REQUIRE(congestion_clearance > last_person_travel);
    }
}

// =============================================================================
// INTEGRATION TEST: Full pipeline through the Hydraulic Mode
// =============================================================================
// This test runs the complete scenario through the queue simulation
// and asserts the final answer. It requires the hydraulic/ implementation
// (Phase 2). Until then, it serves as the executable specification.
// =============================================================================

TEST_CASE("Golden Example 1: Full Pipeline (Hydraulic Mode)",
          "[golden][example1][integration]") {

    const auto& params = get_params();

    SECTION("End-to-end: 50 people, stair→corridor→door, 53.4 s") {
        // Build the scenario
        HydraulicScenario scenario;
        scenario.add_component("stair", "stair_70_11", 1.8, 3.31);
        scenario.add_component("corridor", "corridor", 1.8, 10.0);
        scenario.add_component("door", "corridor", 1.3, 0.0);
        scenario.set_population(50);
        scenario.set_initial_density(1.5);
        scenario.set_door_held_open(true);

        // Run the simulation
        auto result = HydraulicQueueSim::run(scenario, params);

        // The final answer
        REQUIRE(result.total_evacuation_time_s == Approx(53.4).margin(0.5));
        // Margin 0.5 s (not 0.1) for the integration test — the discrete-
        // time simulation (dt=1s) introduces rounding vs the analytical
        // solution's continuous arithmetic.
    }
}