#pragma once
// =============================================================================
// EVAC-SIM: Parameter Loading and Validation
// =============================================================================
//
// THE IMMUTABLE PARAMETER CONTRACT:
//   1. Loaded ONCE at startup from params/*.toml
//   2. Passed by const reference to sim/ and hydraulic/
//   3. Never mutated; never accessed as TOML at runtime
//   4. Provenance census travels with the struct
//   5. The compliance_blocked flag is computed at load time
//
// This is the SINGLE SOURCE OF TRUTH for all physics constants.
// No hardcoded constants in C++ (FR-24); everything comes from here.
// =============================================================================

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include <cmath>

namespace evacsim {

// =============================================================================
// PROVENANCE TRACKING
// =============================================================================

enum class Provenance { P1, P2, P3, P2_PENDING };

inline const char* provenance_to_string(Provenance p) {
    switch (p) {
        case Provenance::P1:        return "P1";
        case Provenance::P2:        return "P2";
        case Provenance::P3:        return "P3";
        case Provenance::P2_PENDING: return "P2-pending";
    }
    return "?";
}

struct ProvenanceEntry {
    Provenance  tag;
    std::string locator;      // e.g., "SFPE 5th Ed., Ch. 59, Table 59.1"
    std::string source;       // e.g., "Gwynne & Rosenbaum 2016"
    std::string sample_size;  // e.g., "n=33"
    std::string event_type;   // e.g., "[ET]"
    std::string vintage;      // e.g., "post-1985"
};

// =============================================================================
// SFPE PARAMETERS (sfpe.toml)
// =============================================================================

struct BoundaryLayerParams {
    std::string id;
    std::string label;
    double      inches;
    double      meters;
    std::optional<std::string> note;
};

struct ComponentParams {
    std::string id;
    std::string label;
    double      riser_mm  = 0.0;  // 0 for non-stair components
    double      tread_mm  = 0.0;
    double      k1_ftmin;
    double      k2_ms;
    double      smax_ftmin;
    double      smax_ms;
    double      fsmax_pmin_ft;
    double      fsmax_ps_pm;
};

struct ConversionParams {
    std::string stair_id;
    double      factor;
};

struct StairInterpolationParams {
    double reference_k2_ms;
    double reference_riser_mm;
    double reference_tread_mm;
    std::vector<double> riser_valid_range_mm;  // [lo, hi]
    std::vector<double> tread_valid_range_mm;
};

struct DoorRuleParams {
    double max_flow_per_leaf_pmin;
    bool   applies_when_not_held_open;
    bool   data_age_caveat;
    bool   width_linearity_caveat;
};

struct TransitionParams {
    std::string root_selection;       // "smaller"
    std::string default_merge_policy; // "dominated"
};

struct PurserParams {
    double tp_e99_multiplier_min;
    double tp_e99_multiplier_max;
    std::string tp_e1_fallback;
    std::string distribution;
    std::string scenario2_speed_basis;
    std::string scenario2_distance_basis;
};

struct SafetyFactorParams {
    std::string error_model;
    bool        error_always_greater_than_one;
    std::string default_equation;
    std::vector<std::string> available_equations;
    std::string eq_59_20_source;
    bool        critical_safety_factor;
    std::vector<double> sweep_values;
};

struct SFPEParams {
    // Constants
    double a_m2_per_person;
    double density_unimpeded_pm2;
    double density_jam_pm2;
    double density_max_flow_pm2;
    double density_design_max_pm2;
    double density_crush_warn_pm2;

    // Boundary layers
    std::map<std::string, BoundaryLayerParams> boundary_layers;

    // Components (keyed by id: "corridor", "stair_70_11", etc.)
    std::map<std::string, ComponentParams> components;

    // Conversions (keyed by stair_id)
    std::map<std::string, double> conversions;

    // Stair interpolation
    StairInterpolationParams stair_interp;

    // Door rule
    DoorRuleParams door_rule;

    // Transitions
    TransitionParams transitions;

    // Purser method
    PurserParams purser;

    // Safety factor
    SafetyFactorParams safety_factor;
};

// =============================================================================
// WEIDMANN PARAMETERS (weidmann.toml)
// =============================================================================

struct WeidmannParams {
    double v0_ref_ms;
    double beta_per_m;
    double density_jam_pm2;
    double valid_min_pm2;
    double valid_max_pm2;
    double well_supported_max_pm2;
};

// =============================================================================
// PROFILE PARAMETERS (profiles.toml)
// =============================================================================

struct ProfileEntry {
    std::string id;
    std::string label;
    std::vector<double> radius_m;         // [lo, hi] or single value
    std::string footprint;               // "circle" | "rect"
    std::vector<double> footprint_m;      // for rect: [width, length]
    double      mass_kg;
    bool        stairs_allowed;
    std::string egress_class;             // standard|impaired|refuge|tethered
    std::optional<double> pre_movement_multiplier;
    std::optional<double> tether_max_m;
    std::optional<double> guardian_speed_factor;
};

struct SpeedEntry {
    std::string profile_id;
    std::string component;                // level|stair_down|stair_up|ramp|...
    double      mu_ms;
    double      sigma_ms;
    std::vector<double> trunc_ms;         // [lo, hi]
};

struct DoorTraversalEntry {
    std::string profile_id;
    double      mean_s;
    std::vector<double> range_s;
};

struct AssistedSpeedEntry {
    std::string device;
    std::string component;
    double      mu_ms;
};

struct ProfileParams {
    std::map<std::string, ProfileEntry> profiles;
    std::vector<SpeedEntry> speeds;
    std::vector<DoorTraversalEntry> door_traversals;
    std::vector<AssistedSpeedEntry> assisted_speeds;

    // Convenience: find speed entry for (profile, component)
    const SpeedEntry* find_speed(const std::string& profile_id,
                                 const std::string& component) const {
        for (const auto& s : speeds) {
            if (s.profile_id == profile_id && s.component == component) {
                return &s;
            }
        }
        return nullptr;
    }

    // Convenience: sample unimpeded speed for a profile
    // (Philox stream provided by caller for determinism)
    // Implemented in params.cpp
};

// =============================================================================
// PRE-MOVEMENT PARAMETERS (premovement.toml)
// =============================================================================

struct PreMovementDistribution {
    std::string alarm_quality;   // functioning|degraded|absent
    double      median_s;
    double      sigma_ln;
};

struct SeasonalAdder {
    std::string season;
    double      add_s;
};

struct CueFactor {
    std::string id;
    std::string label;
    double      multiplier;
    std::vector<double> range;   // [lo, hi]
};

struct OccupancyEntry {
    std::string id;
    std::string label;
    std::vector<PreMovementDistribution> distributions;
    std::vector<SeasonalAdder> seasonal_adders;
};

struct PreMovementParams {
    std::map<std::string, OccupancyEntry> occupancies;
    std::map<std::string, CueFactor> cue_factors;

    const PreMovementDistribution* find_distribution(
            const std::string& occupancy_id,
            const std::string& alarm_quality) const {
        auto it = occupancies.find(occupancy_id);
        if (it == occupancies.end()) return nullptr;
        for (const auto& d : it->second.distributions) {
            if (d.alarm_quality == alarm_quality) return &d;
        }
        return nullptr;
    }
};

// =============================================================================
// SLEEPING PARAMETERS (sleeping.toml)
// =============================================================================

struct AwakeningEntry {
    std::string signal;
    std::string population;
    double      p_awaken;
    std::optional<std::vector<double>> p_awaken_range;
    std::optional<double> time_to_awaken_median_s;
    std::optional<double> time_to_awaken_max_s;
    std::optional<double> intensity_dba;
    std::optional<std::string> note;
};

struct BACEffect {
    double      bac;
    std::optional<std::string> signal_class;
    std::string effect;
};

struct SleepingParams {
    std::vector<AwakeningEntry> awakening_matrix;
    std::vector<BACEffect> bac_effects;
    double prep_able_bodied_median_s;
    std::vector<double> prep_able_bodied_range_s;
    double prep_child_median_s;
    std::vector<double> prep_child_range_s;

    // Lookup: returns nullptr if (signal, population) not measured.
    // The caller MUST handle nullptr — no cross-population interpolation.
    const AwakeningEntry* lookup(const std::string& signal,
                                 const std::string& population) const {
        for (const auto& aw : awakening_matrix) {
            if (aw.signal == signal && aw.population == population) {
                return &aw;
            }
        }
        return nullptr;
    }
};

// =============================================================================
// NOTIFICATION PARAMETERS (notification.toml)
// =============================================================================

struct StaffDelayPreset {
    std::string id;
    std::string label;
    double      median_min;
    std::vector<double> range_min;
};

struct MessageGrade {
    std::string id;
    std::string label;
    std::vector<std::string> five_w;
};

struct NotificationParams {
    std::vector<StaffDelayPreset> staff_delay_presets;
    double failsafe_default_s;
    std::string staff_behavior_model;
    std::vector<MessageGrade> message_grades;

    const StaffDelayPreset* find_staff_delay(const std::string& id) const {
        for (const auto& sd : staff_delay_presets) {
            if (sd.id == id) return &sd;
        }
        return nullptr;
    }
};

// =============================================================================
// UNCALIBRATED PARAMETERS (orca, contact, impatience)
// =============================================================================

struct ORCAParams {
    double tau_agent_s;
    double tau_obstacle_s;
    int    max_neighbors;
    double neighbor_query_cap_m;
    std::string lp_failure_policy;
};

struct ContactParams {
    double k_spring_Npm;
    double mu_friction;
    double kappa_tangential;
    double f_cap_factor;
    int    substeps;
    double density_threshold_pm2;
};

struct ImpatienceParams {
    double T_I_s;
    double T_decay_s;
    double threshold_ratio;
    double speed_gain;
    std::string cap_at;
};

// =============================================================================
// CODE PARAMETERS (codes.toml)
// =============================================================================

struct OccupantLoadFactor {
    std::string occupancy;
    std::string label;
    double      ft2pp;
    double      m2pp;
    std::string basis;     // "net" | "gross"
};

struct CodeParams {
    bool extraction_complete = false;
    std::string extraction_status;
    std::vector<OccupantLoadFactor> nfpa_olf;
    std::vector<OccupantLoadFactor> ibc_olf;
    // Capacity factors and exit counts pending extraction
};

// =============================================================================
// THE AGGREGATE PARAMETER SET
// =============================================================================

struct ParamSet {
    SFPEParams         sfpe;
    WeidmannParams     weidmann;
    ProfileParams      profiles;
    PreMovementParams  premovement;
    SleepingParams     sleeping;
    NotificationParams notification;
    ORCAParams         orca;
    ContactParams      contact;
    ImpatienceParams   impatience;
    CodeParams         codes;

    // --- Provenance census (built at load time) ---
    std::map<std::string, ProvenanceEntry> provenance_census;
    int count_p1 = 0;
    int count_p2 = 0;
    int count_p3 = 0;
    int count_p2_pending = 0;

    // True if any P3 or P2-pending parameter materially affects this run.
    // When true, compliance-labeled output is BLOCKED.
    bool compliance_blocked = false;

    // Warning list (surfaced in the report; non-fatal)
    std::vector<std::string> load_warnings;
};

// =============================================================================
// LOADING AND VALIDATION
// =============================================================================

// Load all parameters from a directory containing *.toml files.
// Throws EvacsimError on any validation failure.
ParamSet load_parameters(const std::string& params_dir);

// Validate: cross-field derivation checks, referential integrity, ranges.
// Called by load_parameters; exposed separately for testing.
void validate_parameters(const ParamSet& params);

// Build the provenance census by parsing TOML comments.
// Called by load_parameters.
void build_provenance_census(ParamSet& params,
                             const std::string& params_dir);

// Convenience: get the SFPE speed at a given density for a component
// S = clamp(k*(1 - a*D), 0.0, S_max)
inline double sfpe_speed(const SFPEParams& sfpe,
                         const ComponentParams& comp,
                         double density_pm2) {
    double s = comp.k2_ms * (1.0 - sfpe.a_m2_per_person * density_pm2);
    if (s < 0.0) s = 0.0;
    if (s > comp.smax_ms) s = comp.smax_ms;
    return s;
}

// Convenience: Weidmann speed at a given density
// v = v0 * (1 - exp(-beta * (1/D - 1/D_max)))
inline double weidmann_speed(const WeidmannParams& w,
                             double v0_agent,
                             double density_pm2) {
    if (density_pm2 <= 0.0) return v0_agent;
    if (density_pm2 >= w.density_jam_pm2) return 0.0;
    double exponent = -w.beta_per_m * (1.0/density_pm2 - 1.0/w.density_jam_pm2);
    return v0_agent * (1.0 - std::exp(exponent));
}

// Convenience: effective width
inline double effective_width(double clear_width_m,
                              double boundary_layer_m_per_side) {
    return clear_width_m - 2.0 * boundary_layer_m_per_side;
}

}  // namespace evacsim