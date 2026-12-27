#pragma once

#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

namespace ivi {

enum class Mode {
    Baseline,  // v2.1.0 相当（仕様・設計の未定義箇所が残る動作）
    Guarded,   // 異常系・競合・境界対策を反映した動作
};

enum class LogLevel {
    Debug,
    Info,
    Warn,
    Error,
};

struct LogEntry {
    uint64_t timestampMs = 0;
    LogLevel level = LogLevel::Info;
    std::string component;
    std::string event;
    std::string detail;
};

class Logger {
public:
    explicit Logger(std::ostream* sink = nullptr);

    void log(uint64_t tsMs, LogLevel level, const std::string& component,
             const std::string& event, const std::string& detail = "");
    const std::vector<LogEntry>& entries() const { return entries_; }
    void clear() { entries_.clear(); }

private:
    std::ostream* sink_;
    std::vector<LogEntry> entries_;
};

// コンポーネント間の共有状態（architecture.md のグローバルストア相当）
struct GlobalStore {
    bool driving = false;
    bool reverseGear = false;
    bool ignitionOn = true;
    bool inCall = false;
    bool otaInProgress = false;
    bool storeLocked = false;
    int activeProfileId = 1;
    std::string lastScreen = "Navi";
};

}  // namespace ivi
