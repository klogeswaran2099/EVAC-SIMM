#pragma once
// =============================================================================
// EVAC-SIM: Logging (spdlog wrapper)
// =============================================================================
// Structured logging that feeds the audit trail. Every WARNING and above
// is captured for the run report. INFO is console-only in verbose mode.
// =============================================================================

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>

#include <memory>
#include <string>
#include <vector>

namespace evacsim {

class Logger {
public:
    // Initialize the logging system. Call once at startup.
    // log_file is optional; if empty, file logging is disabled.
    static void init(const std::string& log_file = "",
                     spdlog::level::level_enum console_level
                         = spdlog::level::info) {
        std::vector<spdlog::sink_ptr> sinks;

        auto console = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
        console->set_level(console_level);
        sinks.push_back(console);

        if (!log_file.empty()) {
            auto file = std::make_shared<
                spdlog::sinks::basic_file_sink_mt>(log_file, true);
            file->set_level(spdlog::level::trace);
            sinks.push_back(file);
        }

        auto logger = std::make_shared<spdlog::logger>(
            "evacsim", sinks.begin(), sinks.end());
        logger->set_level(spdlog::level::trace);
        logger->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] %v");
        spdlog::set_default_logger(logger);
    }

    // Capture a warning for the report (in addition to logging it).
    // The report's "load_warnings" section is populated from these.
    static void report_warning(const std::string& msg) {
        spdlog::warn("{}", msg);
        warnings_.push_back(msg);
    }

    // Retrieve all report warnings (for the run report generator)
    static const std::vector<std::string>& get_report_warnings() {
        return warnings_;
    }

    // Clear (for testing / multiple runs in one process)
    static void clear_report_warnings() {
        warnings_.clear();
    }

private:
    static inline std::vector<std::string> warnings_ = {};
};

}  // namespace evacsim

// Convenience macros
#define EVACSIM_LOG_TRACE(...)    SPDLOG_TRACE(__VA_ARGS__)
#define EVACSIM_LOG_DEBUG(...)    SPDLOG_DEBUG(__VA_ARGS__)
#define EVACSIM_LOG_INFO(...)     SPDLOG_INFO(__VA_ARGS__)
#define EVACSIM_LOG_WARN(...)     SPDLOG_WARN(__VA_ARGS__)
#define EVACSIM_LOG_ERROR(...)    SPDLOG_ERROR(__VA_ARGS__)
#define EVACSIM_LOG_CRITICAL(...) SPDLOG_CRITICAL(__VA_ARGS__)

// Report warning: logs AND captures for the report
#define EVACSIM_REPORT_WARN(...)  ::evacsim::Logger::report_warning(__VA_ARGS__)