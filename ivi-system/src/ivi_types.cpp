#include "ivi_types.hpp"

#include <iomanip>
#include <sstream>

namespace ivi {

namespace {

const char* levelLabel(LogLevel level) {
    switch (level) {
        case LogLevel::Debug:
            return "DEBUG";
        case LogLevel::Info:
            return "INFO ";
        case LogLevel::Warn:
            return "WARN ";
        case LogLevel::Error:
            return "ERROR";
    }
    return "INFO ";
}

}  // namespace

Logger::Logger(std::ostream* sink) : sink_(sink) {}

void Logger::log(uint64_t tsMs, LogLevel level, const std::string& component,
                 const std::string& event, const std::string& detail) {
    entries_.push_back(LogEntry{tsMs, level, component, event, detail});
    if (!sink_) return;

    const uint64_t sec = tsMs / 1000;
    const uint64_t ms = tsMs % 1000;
    const uint64_t hh = (sec / 3600) % 24;
    const uint64_t mm = (sec / 60) % 60;
    const uint64_t ss = sec % 60;

    std::ostringstream oss;
    oss << "2026-01-01T" << std::setfill('0') << std::setw(2) << hh << ':'
        << std::setw(2) << mm << ':' << std::setw(2) << ss << '.'
        << std::setw(3) << ms << " IVIHU01 " << levelLabel(level) << ' '
        << "comp=" << component << " event=" << event;
    if (!detail.empty()) {
        oss << ' ' << detail;
    }
    (*sink_) << oss.str() << '\n';
}

}  // namespace ivi
