#!/usr/bin/env python3
"""Creates all stub .cpp and .hpp files needed for the build to compile."""
import os
from pathlib import Path

def w(path, content):
    p = Path(path)
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(content.strip() + "\n", encoding='utf-8')
    print(f"  Created: {path}")

# ========================================================================
# CORE
# ========================================================================

w("src/core/src/philox.cpp", """
#include "core/philox.hpp"
namespace evacsim {
// Philox is header-only; this file satisfies the CMake target.
}  // namespace evacsim
""")

w("src/core/src/errors.cpp", """
#include "core/errors.hpp"
namespace evacsim {
// EvacsimError is fully defined in errors.hpp.
}  // namespace evacsim
""")

w("src/core/src/logging.cpp", """
#include "core/logging.hpp"
namespace evacsim {
// Logger is header-only (spdlog wrapper).
}  // namespace evacsim
""")

w("src/core/src/config.cpp", """
#include "core/config.hpp"
namespace evacsim {
// Phase 1: TOML scenario parsing
}  // namespace evacsim
""")

w("src/core/src/params.cpp", """
#include "core/params.hpp"
#include <toml++/toml.hpp>
#include <spdlog/spdlog.h>
#include <filesystem>
#include <cmath>

namespace evacsim {

ParamSet load_parameters(const std::string& params_dir) {
    ParamSet params;
    namespace fs = std::filesystem;
    fs::path dir(params_dir);

    if (!fs::exists(dir)) {
        throw EvacsimError(ErrorCode::PARAM_FILE_MISSING,
                           ErrorSeverity::ERROR_,
                           "Parameter directory not found: " + params_dir);
    }

    // Load sfpe.toml
    {
        auto path = dir / "sfpe.toml";
        if (fs::exists(path)) {
            try {
                auto tbl = toml::parse_file(path.string());
                params.sfpe.a_m2_per_person =
                    tbl["constants"]["a_m2_per_person"].value_or(0.266);
                params.sfpe.density_jam_pm2 =
                    tbl["constants"]["density_jam_pm2"].value_or(3.76);
                params.sfpe.density_max_flow_pm2 =
                    tbl["constants"]["density_max_flow_pm2"].value_or(1.88);
                params.sfpe.density_unimpeded_pm2 =
                    tbl["constants"]["density_unimpeded_pm2"].value_or(0.54);
            } catch (const toml::parse_error& e) {
                throw EvacsimError(ErrorCode::PARAM_FILE_MISSING,
                                   ErrorSeverity::ERROR_,
                                   std::string("sfpe.toml: ") + e.what());
            }
        }
    }

    // Load weidmann.toml
    {
        auto path = dir / "weidmann.toml";
        if (fs::exists(path)) {
            try {
                auto tbl = toml::parse_file(path.string());
                params.weidmann.v0_ref_ms =
                    tbl["relation"]["v0_ref_ms"].value_or(1.34);
                params.weidmann.beta_per_m =
                    tbl["relation"]["beta_per_m"].value_or(1.913);
                params.weidmann.density_jam_pm2 =
                    tbl["relation"]["density_jam_pm2"].value_or(5.4);
            } catch (const toml::parse_error& e) {
                throw EvacsimError(ErrorCode::PARAM_FILE_MISSING,
                                   ErrorSeverity::ERROR_,
                                   std::string("weidmann.toml: ") + e.what());
            }
        }
    }

    validate_parameters(params);
    return params;
}

void validate_parameters(const ParamSet& params) {
    if (params.sfpe.a_m2_per_person <= 0) {
        throw EvacsimError(ErrorCode::PARAM_VALIDATION_FAILURE,
                           ErrorSeverity::ERROR_,
                           "a must be positive", "sfpe.constants");
    }
    double expected_jam = 1.0 / params.sfpe.a_m2_per_person;
    if (std::abs(params.sfpe.density_jam_pm2 - expected_jam) > 0.01) {
        throw EvacsimError(ErrorCode::PARAM_VALIDATION_FAILURE,
                           ErrorSeverity::ERROR_,
                           "density_jam != 1/a", "sfpe.constants");
    }
}

void build_provenance_census(ParamSet& params,
                             const std::string& params_dir) {
    // Phase 1: parse provenance comments
}

}  // namespace evacsim
""")

w("src/core/include/core/config.hpp", """
#pragma once
#include <string>
#include <vector>
#include <cstdint>

namespace evacsim {

enum class SimulationMode { HYDRAULIC, STEERING };

struct ScenarioConfig {
    std::string name;
    SimulationMode mode = SimulationMode::STEERING;
    uint64_t seed = 42;
    double duration_s = 1200.0;
    int repeats = 1;
    std::string building_file;
    int total_population = 100;
    std::string placement = "load_factor";
    std::string notification_mode = "automatic";
    double aset_s = -1.0;
};

ScenarioConfig load_scenario(const std::string& filepath);

}  // namespace evacsim
""")

# ========================================================================
# HYDRAULIC
# ========================================================================

w("src/hydraulic/include/hydraulic/queue_sim.hpp", """
#pragma once
#include <string>
#include <vector>
#include <map>
#include "core/params.hpp"

namespace evacsim {

struct HydraulicComponent {
    std::string id;
    std::string type;
    double width_m;
    double length_m;
};

struct HydraulicScenario {
    std::vector<HydraulicComponent> components;
    int population = 0;
    double initial_density_pm2 = 0.0;
    bool door_held_open = true;

    void add_component(const std::string& id, const std::string& type,
                       double width_m, double length_m) {
        components.push_back({id, type, width_m, length_m});
    }
    void set_population(int n) { population = n; }
    void set_initial_density(double d) { initial_density_pm2 = d; }
    void set_door_held_open(bool held) { door_held_open = held; }
};

struct HydraulicResult {
    double total_evacuation_time_s = 0.0;
    std::string governing_regime;
};

class HydraulicQueueSim {
public:
    static HydraulicResult run(const HydraulicScenario& scenario,
                               const ParamSet& params);
};

}  // namespace evacsim
""")

w("src/hydraulic/src/queue_sim.cpp", """
#include "hydraulic/queue_sim.hpp"
namespace evacsim {
HydraulicResult HydraulicQueueSim::run(const HydraulicScenario& scenario,
                                        const ParamSet& params) {
    // Phase 2 implementation
    HydraulicResult result;
    return result;
}
}  // namespace evacsim
""")

w("src/hydraulic/include/hydraulic/network.hpp", """
#pragma once
#include <vector>
#include <string>
namespace evacsim {
struct EgressNetwork {
    // Phase 2
};
}  // namespace evacsim
""")

w("src/hydraulic/src/network.cpp", """
#include "hydraulic/network.hpp"
namespace evacsim {
}  // namespace evacsim
""")

w("src/hydraulic/include/hydraulic/transitions.hpp", """
#pragma once
namespace evacsim {
struct TransitionResult {
    double downstream_density_pm2 = 0.0;
    bool queue_forms = false;
};
}  // namespace evacsim
""")

w("src/hydraulic/src/transitions.cpp", """
#include "hydraulic/transitions.hpp"
namespace evacsim {
}  // namespace evacsim
""")

w("src/hydraulic/include/hydraulic/purser.hpp", """
#pragma once
namespace evacsim {
struct PurserResult {
    double scenario1_time_s = 0.0;
    double scenario2_time_s = 0.0;
};
}  // namespace evacsim
""")

w("src/hydraulic/src/purser.cpp", """
#include "hydraulic/purser.hpp"
namespace evacsim {
}  // namespace evacsim
""")

w("src/hydraulic/include/hydraulic/safety_factor.hpp", """
#pragma once
#include <vector>
namespace evacsim {
struct SafetyFactorResult {
    std::vector<double> margins_at_sweep;
    double critical_safety_factor = 0.0;
};
}  // namespace evacsim
""")

w("src/hydraulic/src/safety_factor.cpp", """
#include "hydraulic/safety_factor.hpp"
namespace evacsim {
}  // namespace evacsim
""")

# ========================================================================
# BUILDING (stubs)
# ========================================================================

for name in ["building", "geometry", "navgraph", "reachability", "schema"]:
    w(f"src/building/include/building/{name}.hpp", f"""
#pragma once
namespace evacsim {{
// {name.capitalize()} — Phase 1 implementation
}}  // namespace evacsim
""")
    w(f"src/building/src/{name}.cpp", f"""
#include "building/{name}.hpp"
namespace evacsim {{
}}  // namespace evacsim
""")

# ========================================================================
# SIM (stubs)
# ========================================================================

for name in ["agent", "spatial_hash", "flow_field", "orca",
             "contact", "behavior", "stairs", "integration"]:
    w(f"src/sim/include/sim/{name}.hpp", f"""
#pragma once
namespace evacsim {{
// {name} — Phase 3+ implementation
}}  // namespace evacsim
""")
    w(f"src/sim/src/{name}.cpp", f"""
#include "sim/{name}.hpp"
namespace evacsim {{
}}  // namespace evacsim
""")

# ========================================================================
# CLI
# ========================================================================

w("src/tools/cli.cpp", """
#include <cstdio>
#include <cstring>
#include <string>
#include "core/params.hpp"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::fprintf(stderr, "EVAC-SIM v1.1.0\\n");
        std::fprintf(stderr, "Usage: evacsim <command> [options]\\n");
        return 1;
    }
    std::string command = argv[1];
    if (command == "validate") {
        std::string params_dir = "params/";
        for (int i = 2; i < argc - 1; ++i) {
            if (std::strcmp(argv[i], "--params") == 0) {
                params_dir = argv[i + 1];
            }
        }
        try {
            auto params = evacsim::load_parameters(params_dir);
            std::printf("All parameter validations passed.\\n");
            return 0;
        } catch (const evacsim::EvacsimError& e) {
            std::fprintf(stderr, "%s\\n", e.format().c_str());
            return 1;
        }
    }
    std::printf("Command '%s' not yet implemented.\\n", command.c_str());
    return 0;
}
""")

# ========================================================================
# TEST STUBS (analytic, rimea, property)
# ========================================================================

analytic_tests = [
    "analytic_speed_law", "analytic_weidmann",
    "analytic_philox_vectors", "analytic_philox_streams",
    "analytic_packing", "analytic_contact_stability",
    "analytic_impatience_bounds", "analytic_door_rule",
    "analytic_premovement_lognormal", "analytic_sleeping_matrix",
]

for name in analytic_tests:
    w(f"tests/analytic/{name}.cpp", f"""
#include <catch2/catch_test_macros.hpp>
TEST_CASE("Analytic: {name}", "[analytic]") {{
    SUCCEED("Placeholder — implemented in Phase 2+");
}}
""")

rimea_tests = [
    "rimea_01_corridor_speed", "rimea_03_corridor_density",
    "rimea_05_narrowing", "rimea_06_t_junction",
    "rimea_08_exit_choice", "rimea_11_stair_single",
    "rimea_12_stairwell", "rimea_13_mixed_abilities",
    "rimea_14_detection_times",
]

for name in rimea_tests:
    w(f"tests/rimea/{name}.cpp", f"""
#include <catch2/catch_test_macros.hpp>
TEST_CASE("RiMEA: {name}", "[rimea]") {{
    SUCCEED("Placeholder — implemented in Phase 3+");
}}
""")

property_tests = [
    "property_speed_monotonic", "property_weidmann_monotonic",
    "property_no_nan", "property_agent_conservation",
]

for name in property_tests:
    w(f"tests/property/{name}.cpp", f"""
#include <catch2/catch_test_macros.hpp>
TEST_CASE("Property: {name}", "[property]") {{
    SUCCEED("Placeholder — implemented in Phase 2+");
}}
""")

# ========================================================================
# VERSION HEADER TEMPLATE
# ========================================================================

w("cmake/version.hpp.in", """
#pragma once
#define EVACSIM_VERSION_MAJOR @PROJECT_VERSION_MAJOR@
#define EVACSIM_VERSION_MINOR @PROJECT_VERSION_MINOR@
#define EVACSIM_VERSION_PATCH @PROJECT_VERSION_PATCH@
#define EVACSIM_VERSION_STRING "@PROJECT_VERSION@"
""")

print(f"\n{'=' * 50}")
print(f"All stub files created successfully.")
print(f"{'=' * 50}")
print(f"\nNext steps:")
print(f"  1. cmake --preset default")
print(f"  2. cmake --build --preset default")
print(f"  3. git add . && git commit -m 'Stub implementations'")
print(f"  4. git push")