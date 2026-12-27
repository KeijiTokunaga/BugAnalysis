#pragma once

#include <string>
#include <unordered_map>
#include <vector>
#include "ivi_types.hpp"

namespace ivi {

struct UsbMediaDevice {
    std::string deviceUuid;
    std::vector<std::string> tracks;
};

struct PlaybackPosition {
    std::string trackId;
    uint32_t offsetSec = 0;
};

class MediaPlayer {
public:
    MediaPlayer(Mode mode, Logger& logger);

    void insertUsb(uint64_t tsMs, const UsbMediaDevice& dev);
    void advancePlayback(uint64_t tsMs, const std::string& trackId, uint32_t offsetSec);
    void removeUsb(uint64_t tsMs);

    bool mounted() const { return mounted_; }
    const PlaybackPosition& position() const { return current_; }

private:
    Mode mode_;
    Logger& logger_;
    bool mounted_ = false;
    std::string currentUuid_;
    PlaybackPosition current_{};
    std::unordered_map<std::string, PlaybackPosition> savedByUuid_;
};

}  // namespace ivi
