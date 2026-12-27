#include "navi_engine.hpp"

namespace ivi {

NaviEngine::NaviEngine(Mode mode, Logger& logger, AudioFocusManager& audio)
    : mode_(mode), logger_(logger), audio_(audio) {}

void NaviEngine::startGuidance(uint64_t tsMs, const std::string& destination) {
    destination_ = destination;
    guidanceActive_ = true;
    arrived_ = false;
    logger_.log(tsMs, LogLevel::Info, "NaviEngine", "guidance_started",
                "dest=" + destination);
}

void NaviEngine::onPosition(uint64_t tsMs, double distanceToDestM) {
    if (mode_ == Mode::Baseline) {
        // 票03相当: 50m未満で即時終了・ヒステリシスなしで再案内と終了を反復
        if (guidanceActive_ && distanceToDestM < kArrivalThresholdM) {
            guidanceActive_ = false;
            arrived_ = true;
            arrivalEvents_++;
            logger_.log(tsMs, LogLevel::Info, "NaviEngine", "arrival_no_hysteresis",
                        "dist=" + std::to_string(distanceToDestM));
        } else if (arrived_ && distanceToDestM >= kArrivalThresholdM) {
            guidanceActive_ = true;
            arrived_ = false;
            rerouteCount_++;
            logger_.log(tsMs, LogLevel::Warn, "NaviEngine", "reguidance_flap",
                        "dist=" + std::to_string(distanceToDestM));
        }
        return;
    }

    // Guarded: 到着50m以内、再案内は80m以上離れた場合のみ（ヒステリシス）
    if (guidanceActive_ && distanceToDestM <= kArrivalThresholdM) {
        guidanceActive_ = false;
        arrived_ = true;
        arrivalEvents_++;
        logger_.log(tsMs, LogLevel::Info, "NaviEngine", "arrival_confirmed",
                    "dist=" + std::to_string(distanceToDestM));
    } else if (arrived_ && distanceToDestM >= kReenterThresholdM) {
        guidanceActive_ = true;
        arrived_ = false;
        rerouteCount_++;
        logger_.log(tsMs, LogLevel::Info, "NaviEngine", "reguidance_after_hysteresis",
                    "dist=" + std::to_string(distanceToDestM));
    }
}

void NaviEngine::onTrafficUpdate(uint64_t tsMs, int packetId, bool voiceGuidanceActive) {
    RouteBuffer buf{packetId, 1024};
    routeCache_.push_back(buf);
    allocatedBytes_ += buf.payloadBytes;

    if (mode_ == Mode::Guarded) {
        // 票23対策: 上限を超える古いルートバッファを解放
        while (routeCache_.size() > kMaxCacheEntries) {
            allocatedBytes_ -= routeCache_.front().payloadBytes;
            routeCache_.pop_front();
        }
        // 票11対策: 音声案内中・クールダウン中の再探索を抑制
        if (voiceGuidanceActive) {
            logger_.log(tsMs, LogLevel::Info, "NaviEngine", "reroute_deferred_voice_active",
                        "packet=" + std::to_string(packetId));
            return;
        }
        if (hasRerouted_ && tsMs < lastRerouteMs_ + kRerouteCooldownMs) {
            logger_.log(tsMs, LogLevel::Info, "NaviEngine", "reroute_throttled",
                        "packet=" + std::to_string(packetId));
            return;
        }
    } else {
        // 票11相当: 頻度制限なし、案内音声を中断して即再探索
        if (voiceGuidanceActive) {
            interruptedPrompts_++;
            audio_.releaseFocus(tsMs, AudioStream::Navi);
        }
    }

    hasRerouted_ = true;
    lastRerouteMs_ = tsMs;
    rerouteCount_++;
    logger_.log(tsMs, LogLevel::Info, "NaviEngine", "reroute_executed",
                "packet=" + std::to_string(packetId) +
                    " cache_entries=" + std::to_string(routeCache_.size()));
}

}  // namespace ivi
