#pragma once

#ifdef SPDLOG_ACTIVE_LEVEL
#undef SPDLOG_ACTIVE_LEVEL
#endif
#define SPDLOG_ACTIVE_LEVEL SPDLOG_LEVEL_TRACE

#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/spdlog.h>

#include <memory>

namespace common {

/**
 * @brief Logger utility class for configuring and accessing a global spdlog logger.
 *
 * Provides static methods to initialize, retrieve, and set the log level for the global logger.
 * This class cannot be instantiated.
 */
class Logger {
   public:
    /**
     * @brief Initialize the global logger with a name and log level.
     * @param name The logger name (default: "console").
     * @param level The log level (default: spdlog::level::debug).
     */
    static void init(const std::string& name = "console",
                     spdlog::level::level_enum level = spdlog::level::debug);

    /**
     * @brief Get a reference to the global logger instance.
     * @return Shared pointer to the spdlog logger.
     */
    static std::shared_ptr<spdlog::logger>& get();

    /**
     * @brief Set the log level for the global logger.
     * @param level The log level to set.
     */
    static void set_level(spdlog::level::level_enum level);

   private:
    Logger() = delete;                               ///< Prevent instantiation
    static std::shared_ptr<spdlog::logger> logger_;  ///< Global logger instance
};
}  // namespace common

/**
 * @def LOG_TRACE(...)
 * @brief Log a trace-level message with source location.
 */
#define LOG_TRACE(...)                                                                  \
    common::Logger::get()->log(spdlog::source_loc{__FILE__, __LINE__, SPDLOG_FUNCTION}, \
                               spdlog::level::trace, __VA_ARGS__)

/**
 * @def LOG_DEBUG(...)
 * @brief Log a debug-level message with source location.
 */
#define LOG_DEBUG(...)                                                                  \
    common::Logger::get()->log(spdlog::source_loc{__FILE__, __LINE__, SPDLOG_FUNCTION}, \
                               spdlog::level::debug, __VA_ARGS__)

/**
 * @def LOG_INFO(...)
 * @brief Log an info-level message with source location.
 */
#define LOG_INFO(...)                                                                   \
    common::Logger::get()->log(spdlog::source_loc{__FILE__, __LINE__, SPDLOG_FUNCTION}, \
                               spdlog::level::info, __VA_ARGS__)

/**
 * @def LOG_WARN(...)
 * @brief Log a warning-level message with source location.
 */
#define LOG_WARN(...)                                                                   \
    common::Logger::get()->log(spdlog::source_loc{__FILE__, __LINE__, SPDLOG_FUNCTION}, \
                               spdlog::level::warn, __VA_ARGS__)

/**
 * @def LOG_ERROR(...)
 * @brief Log an error-level message with source location.
 */
#define LOG_ERROR(...)                                                                  \
    common::Logger::get()->log(spdlog::source_loc{__FILE__, __LINE__, SPDLOG_FUNCTION}, \
                               spdlog::level::err, __VA_ARGS__)

/**
 * @def LOG_CRITICAL(...)
 * @brief Log a critical-level message with source location.
 */
#define LOG_CRITICAL(...)                                                               \
    common::Logger::get()->log(spdlog::source_loc{__FILE__, __LINE__, SPDLOG_FUNCTION}, \
                               spdlog::level::critical, __VA_ARGS__)
// For backslash-newline warning