#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include "audio_focus.hpp"
#include "ivi_types.hpp"

namespace ivi {

struct RouteBuffer {
    int trafficPacketId = 0;
    size_t payloadBytes = 1024;
};

class NaviEngine {
public:
    static constexpr double kArrivalThresholdM = 50.0;
    static constexpr double kReenterThresholdM = 80.0;
    static constexpr uint64_t kRerouteCooldownMs = 30000;
    static constexpr size_t kMaxCacheEntries = 64;

    NaviEngine(Mode mode, Logger& logger, AudioFocusManager& audio);

    void startGuidance(uint64_t tsMs, const std::string& destination);
    void onPosition(uint64_t tsMs, double distanceToDestM);
    void onTrafficUpdate(uint64_t tsMs, int packetId, bool voiceGuidanceActive);

    bool guidanceActive() const { return guidanceActive_; }
    const std::string& destination() const { return destination_; }
    int arrivalEvents() const { return arrivalEvents_; }
    int rerouteCount() const { return rerouteCount_; }
    int interruptedPrompts() const { return interruptedPrompts_; }
    size_t routeCacheSize() const { return routeCache_.size(); }
    size_t allocatedBytes() const { return allocatedBytes_; }

private:
    Mode mode_;
    Logger& logger_;
    AudioFocusManager& audio_;
    bool guidanceActive_ = false;
    bool arrived_ = false;
    std::string destination_;
    uint64_t lastRerouteMs_ = 0;
    bool hasRerouted_ = false;
    int arrivalEvents_ = 0;
    int rerouteCount_ = 0;
    int interruptedPrompts_ = 0;
    std::deque<RouteBuffer> routeCache_;
    size_t allocatedBytes_ = 0;
};

}  // namespace ivi
