#include "Logger.h"

namespace common {
std::shared_ptr<spdlog::logger> Logger::logger_ = nullptr;

void Logger::init(const std::string& name, spdlog::level::level_enum level) {
    if (!logger_) {
        spdlog::set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%n] [%^%l%$] [%s:%#] %v");
        logger_ = spdlog::stdout_color_mt(name);
        spdlog::set_level(level);
        logger_->set_level(level);
    }
}

std::shared_ptr<spdlog::logger>& Logger::get() {
    if (!logger_) {
        // If not initialized, create with defaults
        init();
    }
    return logger_;
}

void Logger::set_level(spdlog::level::level_enum level) {
    if (logger_) {
        logger_->set_level(level);
        spdlog::set_level(level);
    }
}
}  // namespace common
