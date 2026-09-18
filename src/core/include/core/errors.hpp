#pragma once
// =============================================================================
// EVAC-SIM: Typed Error System
// =============================================================================
// Every error has a code, a severity, a user-readable message, a context
// string identifying WHERE it occurred, and a remediation hint.
// Malformed input NEVER produces silent success (NFR-10).
// =============================================================================

#include <stdexcept>
#include <string>
#include <cstdint>  // toolchain drift fix: gcc>=15 / VS 18 no longer provide uint32_t transitively

namespace evacsim {

// =============================================================================
// ERROR CODES
// =============================================================================
// Organized by subsystem with numeric ranges:
//   1000-1999: Configuration
//   2000-2999: Building model
//   3000-3999: Navigation graph
//   4000-4999: Parameters
//   5000-5999: Runtime (simulation)
//   6000-6999: Resources
//   7000-7999: Analysis
// =============================================================================

enum class ErrorCode : uint32_t {
    // --- Configuration errors ---
    CONFIG_PARSE_FAILURE       = 1001,
    CONFIG_MISSING_FIELD       = 1002,
    CONFIG_INVALID_VALUE       = 1003,
    CONFIG_SCHEMA_MISMATCH     = 1004,
    CONFIG_UNKNOWN_PARAMETER   = 1005,
    CONFIG_TYPE_MISMATCH       = 1006,

    // --- Building model errors ---
    BUILDING_JSON_PARSE        = 2001,
    BUILDING_SCHEMA_INVALID    = 2002,
    BUILDING_DUPLICATE_ID      = 2003,
    BUILDING_INVALID_GEOMETRY  = 2004,
    BUILDING_UNREACHABLE_SPACE = 2005,  // The reachability gate failure
    BUILDING_INVALID_STAIR     = 2006,
    BUILDING_INVALID_DOOR      = 2007,
    BUILDING_NO_EXITS          = 2008,
    BUILDING_INVALID_POLYGON   = 2009,
    BUILDING_AREA_MISMATCH     = 2010,

    // --- Navigation graph errors ---
    GRAPH_DISCONNECTED         = 3001,
    GRAPH_INVALID_TRANSITION   = 3002,
    GRAPH_NO_PATH              = 3003,

    // --- Parameter errors ---
    PARAM_FILE_MISSING         = 4001,
    PARAM_SCHEMA_VERSION       = 4002,
    PARAM_VALIDATION_FAILURE   = 4003,  // Cross-field derivation check failed
    PARAM_PROVENANCE_MISSING   = 4004,
    PARAM_P3_IN_COMPLIANCE     = 4005,  // P3 value used in compliance output
    PARAM_RANGE_VIOLATION      = 4006,  // Value outside valid range
    PARAM_DERIVATION_MISMATCH  = 4007,  // Stored value != derived value

    // --- Runtime errors ---
    RUNTIME_NAN_DETECTED       = 5001,  // NaN reached integration (debug: crash)
    RUNTIME_LP_FAILURE         = 5002,  // ORCA LP infeasible (expected at jam)
    RUNTIME_LIVELOCK           = 5003,  // Livelock detector triggered
    RUNTIME_STABILITY_VIOLATION= 5004,  // Contact stability bound violated
    RUNTIME_AGENT_OVERFLOW     = 5005,  // More agents than allocated
    RUNTIME_CONVERGENCE_FAILURE= 5006,  // Simulation failed to converge

    // --- Resource errors ---
    RESOURCE_GPU_OOM           = 6001,  // GPU OOM -> CPU fallback
    RESOURCE_MEMORY_EXCEEDED   = 6002,
    RESOURCE_FILE_IO           = 6003,

    // --- Analysis errors ---
    ANALYSIS_INVALID_STATISTIC = 7001,
    ANALYSIS_MONTE_CARLO_FAILURE = 7002,
    ANALYSIS_REPORT_GENERATION   = 7003,
};

// =============================================================================
// SEVERITY
// =============================================================================

enum class ErrorSeverity {
    // INFO: logged but does not affect execution. Examples: stage-9
    // data-support warnings, perf notices.
    INFO,

    // WARNING: potentially affects result accuracy; surfaced in the report.
    // Examples: parameter provenance [P3] tags, OCR-quarantined values,
    // livelock detector firing, failsafe-override analysis mode.
    WARNING,

    // ERROR: the operation failed; the user must fix the input.
    // Examples: building schema violations, unreachable spaces,
    // parameter derivation mismatches.
    ERROR_,

    // FATAL: cannot continue; the simulation is halted and the process
    // exits with a diagnostic dump. Examples: NaN in debug builds,
    // contact-stability violation, memory exhaustion.
    FATAL,
};

// =============================================================================
// THE EXCEPTION
// =============================================================================

struct EvacsimError : public std::runtime_error {
    ErrorCode      code;
    ErrorSeverity  severity;
    std::string    context;       // e.g., "building.json: door D7"
    std::string    remediation;   // e.g., "Check door width >= 0.3 m"

    EvacsimError(ErrorCode c, ErrorSeverity s,
                 const std::string& msg,
                 const std::string& ctx,
                 const std::string& fix)
        : std::runtime_error(msg)
        , code(c)
        , severity(s)
        , context(ctx)
        , remediation(fix)
    {}

    // Convenience constructor for the common case
    EvacsimError(ErrorCode c, ErrorSeverity s,
                 const std::string& msg)
        : std::runtime_error(msg)
        , code(c)
        , severity(s)
        , context("")
        , remediation("")
    {}

    // Format as a human-readable diagnostic (for logging and CLI output)
    std::string format() const {
        std::string sev_str;
        switch (severity) {
            case ErrorSeverity::INFO:    sev_str = "INFO";    break;
            case ErrorSeverity::WARNING: sev_str = "WARNING"; break;
            case ErrorSeverity::ERROR_:  sev_str = "ERROR";   break;
            case ErrorSeverity::FATAL:   sev_str = "FATAL";   break;
        }
        std::string result = "[" + sev_str + " " + std::to_string(static_cast<uint32_t>(code)) + "] " + what();
        if (!context.empty()) {
            result += " (at " + context + ")";
        }
        if (!remediation.empty()) {
            result += "\n  Remediation: " + remediation;
        }
        return result;
    }
};

// =============================================================================
// CONVENIENCE THROW MACROS / FUNCTIONS
// =============================================================================

[[noreturn]] inline void throw_config_error(
        const std::string& msg, const std::string& ctx,
        const std::string& fix = "") {
    throw EvacsimError(ErrorCode::CONFIG_PARSE_FAILURE,
                       ErrorSeverity::ERROR_, msg, ctx, fix);
}

[[noreturn]] inline void throw_building_error(
        ErrorCode code, const std::string& msg, const std::string& ctx,
        const std::string& fix = "") {
    throw EvacsimError(code, ErrorSeverity::ERROR_, msg, ctx, fix);
}

[[noreturn]] inline void throw_param_error(
        ErrorCode code, const std::string& msg, const std::string& ctx,
        const std::string& fix = "") {
    throw EvacsimError(code, ErrorSeverity::ERROR_, msg, ctx, fix);
}

// NaN guard — the single most important runtime check.
// In debug builds: throws (crash early, catch in CI).
// In release builds: logs as WARNING and clamps (graceful degradation).
// The policy is set at compile time via EVACSIM_DEBUG_NAN_POLICY.
#ifdef NDEBUG
    #define EVACSIM_NAN_GUARD(value, context_str) \
        do { \
            if (std::isnan(value)) { \
                spdlog::warn("NaN detected: {} = {} at {}", \
                             #value, (value), context_str); \
                value = 0.0; /* clamp */ \
            } \
        } while(0)
#else
    #define EVACSIM_NAN_GUARD(value, context_str) \
        do { \
            if (std::isnan(value)) { \
                throw EvacsimError( \
                    ErrorCode::RUNTIME_NAN_DETECTED, \
                    ErrorSeverity::FATAL, \
                    "NaN detected: " #value " = " + std::to_string(value), \
                    context_str, \
                    "This is a bug. File an issue with the seed and config."); \
            } \
        } while(0)
#endif

}  // namespace evacsim