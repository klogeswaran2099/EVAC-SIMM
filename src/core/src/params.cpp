#include "core/params.hpp"
#include "core/errors.hpp"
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
                           "Parameter directory not found: " + params_dir,
                           params_dir,
                           "Ensure params/ directory exists relative to executable");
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
                                   std::string("sfpe.toml: ") + e.what(),
                                   path.string(),
                                   "Fix the TOML syntax error");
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
                                   std::string("weidmann.toml: ") + e.what(),
                                   path.string(),
                                   "Fix the TOML syntax error");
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
                           "a must be positive",
                           "sfpe.constants",
                           "Check a_m2_per_person in sfpe.toml");
    }

    double expected_jam = 1.0 / params.sfpe.a_m2_per_person;
    if (std::abs(params.sfpe.density_jam_pm2 - expected_jam) > 0.01) {
        throw EvacsimError(ErrorCode::PARAM_VALIDATION_FAILURE,
                           ErrorSeverity::ERROR_,
                           "density_jam != 1/a",
                           "sfpe.constants",
                           "Jam density should equal 1/space_requirement");
    }
}

void build_provenance_census(ParamSet& params,
                             const std::string& params_dir) {
    // Phase 1: parse provenance comments
}

}  // namespace evacsim