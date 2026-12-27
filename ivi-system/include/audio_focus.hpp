#pragma once

#include <set>
#include <string>
#include "ivi_types.hpp"

namespace ivi {

enum class AudioStream {
    Media,
    Navi,
    Voice,
    Call,
    Warning,
};

struct AudioState {
    std::set<AudioStream> playing;
    std::set<AudioStream> paused;
    std::set<AudioStream> ducked;
};

class AudioFocusManager {
public:
    AudioFocusManager(Mode mode, Logger& logger);

    void requestFocus(uint64_t tsMs, AudioStream stream);
    void releaseFocus(uint64_t tsMs, AudioStream stream);

    const AudioState& state() const { return state_; }
    bool isPlaying(AudioStream stream) const { return state_.playing.count(stream) > 0; }
    bool isPaused(AudioStream stream) const { return state_.paused.count(stream) > 0; }
    bool isDucked(AudioStream stream) const { return state_.ducked.count(stream) > 0; }

    static int priorityOf(AudioStream stream);
    static std::string toString(AudioStream stream);

private:
    Mode mode_;
    Logger& logger_;
    AudioState state_{};
};

}  // namespace ivi
