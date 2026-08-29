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
