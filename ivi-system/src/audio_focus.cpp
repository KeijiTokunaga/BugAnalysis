#include "audio_focus.hpp"

#include <vector>

namespace ivi {

AudioFocusManager::AudioFocusManager(Mode mode, Logger& logger)
    : mode_(mode), logger_(logger) {}

int AudioFocusManager::priorityOf(AudioStream stream) {
    // 優先順位: Warning > Call > Voice > Navi > Media
    switch (stream) {
        case AudioStream::Warning:
            return 50;
        case AudioStream::Call:
            return 40;
        case AudioStream::Voice:
            return 30;
        case AudioStream::Navi:
            return 20;
        case AudioStream::Media:
            return 10;
    }
    return 0;
}

std::string AudioFocusManager::toString(AudioStream stream) {
    switch (stream) {
        case AudioStream::Media:
            return "Media";
        case AudioStream::Navi:
            return "Navi";
        case AudioStream::Voice:
            return "Voice";
        case AudioStream::Call:
            return "Call";
        case AudioStream::Warning:
            return "Warning";
    }
    return "Unknown";
}

void AudioFocusManager::requestFocus(uint64_t tsMs, AudioStream stream) {
    if (mode_ == Mode::Baseline) {
        // detailed-design.md: 電話 > メディア のみ。ナビ・警告音との調停なし（票01・票19相当）
        if (stream == AudioStream::Call && state_.playing.count(AudioStream::Media)) {
            state_.playing.erase(AudioStream::Media);
            state_.paused.insert(AudioStream::Media);
        }
        if (stream == AudioStream::Navi && state_.playing.count(AudioStream::Warning)) {
            // 票19相当: 警告音優先順位未定義のためナビ案内割り込みで警告音が途切れる
            state_.playing.erase(AudioStream::Warning);
        }
        state_.playing.insert(stream);
        logger_.log(tsMs, LogLevel::Info, "AudioFocusManager", "focus_granted_baseline",
                    "stream=" + toString(stream));
        return;
    }

    // Guarded: 厳密優先順位に基づく調停
    const int reqPrio = priorityOf(stream);
    for (AudioStream active : state_.playing) {
        if (priorityOf(active) > reqPrio) {
            // 高優先ストリーム（例: Warning や Call）が再生中 -> 低優先（Navi等）を抑止/保留
            state_.paused.insert(stream);
            logger_.log(tsMs, LogLevel::Info, "AudioFocusManager", "focus_suppressed",
                        "stream=" + toString(stream) + " blocked_by=" + toString(active));
            return;
        }
    }

    std::vector<AudioStream> toDemote;
    for (AudioStream active : state_.playing) {
        if (priorityOf(active) < reqPrio) {
            toDemote.push_back(active);
        }
    }
    for (AudioStream low : toDemote) {
        state_.playing.erase(low);
        if (stream == AudioStream::Navi && low == AudioStream::Media) {
            state_.ducked.insert(low);
            state_.playing.insert(low);
        } else {
            state_.paused.insert(low);
        }
    }
    state_.paused.erase(stream);
    state_.ducked.erase(stream);
    state_.playing.insert(stream);
    logger_.log(tsMs, LogLevel::Info, "AudioFocusManager", "focus_granted",
                "stream=" + toString(stream));
}

void AudioFocusManager::releaseFocus(uint64_t tsMs, AudioStream stream) {
    state_.playing.erase(stream);
    state_.paused.erase(stream);
    state_.ducked.erase(stream);

    if (mode_ == Mode::Guarded) {
        // フォーカス喪失時の復帰条件: 最高優先の保留ストリームを復帰
        AudioStream best = AudioStream::Media;
        int bestPrio = -1;
        for (AudioStream p : state_.paused) {
            const int pr = priorityOf(p);
            if (pr > bestPrio) {
                bestPrio = pr;
                best = p;
            }
        }
        bool blockedByHigher = false;
        for (AudioStream active : state_.playing) {
            if (priorityOf(active) > bestPrio) {
                blockedByHigher = true;
            }
        }
        if (bestPrio >= 0 && !blockedByHigher) {
            state_.paused.erase(best);
            state_.playing.insert(best);
            logger_.log(tsMs, LogLevel::Info, "AudioFocusManager", "focus_restored",
                        "stream=" + toString(best));
        }
        if (stream == AudioStream::Navi && state_.ducked.count(AudioStream::Media)) {
            state_.ducked.erase(AudioStream::Media);
        }
    }

    logger_.log(tsMs, LogLevel::Info, "AudioFocusManager", "focus_released",
                "stream=" + toString(stream));
}

}  // namespace ivi
