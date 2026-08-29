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
