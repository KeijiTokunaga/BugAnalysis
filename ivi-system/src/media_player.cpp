#include "media_player.hpp"

#include <algorithm>

namespace ivi {

MediaPlayer::MediaPlayer(Mode mode, Logger& logger)
    : mode_(mode), logger_(logger) {}

void MediaPlayer::insertUsb(uint64_t tsMs, const UsbMediaDevice& dev) {
    mounted_ = true;
    currentUuid_ = dev.deviceUuid;

    if (dev.tracks.empty()) {
        current_ = PlaybackPosition{"", 0};
        logger_.log(tsMs, LogLevel::Warn, "MediaPlayer", "usb_empty", "uuid=" + dev.deviceUuid);
        return;
    }

    if (mode_ == Mode::Baseline) {
        // 票04相当: USB再挿入時の同一性判定がなく先頭曲から再生
        current_ = PlaybackPosition{dev.tracks.front(), 0};
        logger_.log(tsMs, LogLevel::Info, "MediaPlayer", "usb_reset_to_first",
                    "uuid=" + dev.deviceUuid + " track=" + current_.trackId);
        return;
    }

    auto it = savedByUuid_.find(dev.deviceUuid);
    if (it != savedByUuid_.end() &&
        std::find(dev.tracks.begin(), dev.tracks.end(), it->second.trackId) != dev.tracks.end()) {
        current_ = it->second;
        logger_.log(tsMs, LogLevel::Info, "MediaPlayer", "usb_resumed",
                    "uuid=" + dev.deviceUuid + " track=" + current_.trackId +
                        " offset=" + std::to_string(current_.offsetSec));
    } else {
        current_ = PlaybackPosition{dev.tracks.front(), 0};
        logger_.log(tsMs, LogLevel::Info, "MediaPlayer", "usb_started_first",
                    "uuid=" + dev.deviceUuid + " track=" + current_.trackId);
    }
}

void MediaPlayer::advancePlayback(uint64_t tsMs, const std::string& trackId,
                                  uint32_t offsetSec) {
    if (!mounted_) return;
    current_ = PlaybackPosition{trackId, offsetSec};
    savedByUuid_[currentUuid_] = current_;
    logger_.log(tsMs, LogLevel::Debug, "MediaPlayer", "usb_position_saved",
                "track=" + trackId + " offset=" + std::to_string(offsetSec));
}

void MediaPlayer::removeUsb(uint64_t tsMs) {
    if (!mounted_) return;
    savedByUuid_[currentUuid_] = current_;
    mounted_ = false;
    logger_.log(tsMs, LogLevel::Info, "MediaPlayer", "usb_removed",
                "uuid=" + currentUuid_);
}

}  // namespace ivi
