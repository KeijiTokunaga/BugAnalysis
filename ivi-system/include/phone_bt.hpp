#pragma once

#include <string>
#include <vector>
#include "audio_focus.hpp"
#include "ivi_types.hpp"

namespace ivi {

struct BtDevice {
    std::string id;
    std::string name;
    bool isDriver = false;
    bool lastConnected = false;
    bool inRange = true;
};

struct A2dpStatus {
    bool playing = false;
    int latencyMs = 80;
    int droppedPackets = 0;
    bool bufferResynced = false;
};

class PhoneManager {
public:
    PhoneManager(Mode mode, Logger& logger, GlobalStore& store, AudioFocusManager& audio);

    void registerDevice(const BtDevice& dev);
    std::string reconnect(uint64_t tsMs);

    void startA2dpPlayback(uint64_t tsMs);
    void onIncomingCall(uint64_t tsMs);
    void answerCall(uint64_t tsMs);
    void rejectCall(uint64_t tsMs);
    void endCall(uint64_t tsMs);

    const std::string& connectedDeviceId() const { return connectedId_; }
    const A2dpStatus& a2dp() const { return a2dp_; }
    bool callActive() const { return callActive_; }

private:
    Mode mode_;
    Logger& logger_;
    GlobalStore& store_;
    AudioFocusManager& audio_;
    std::vector<BtDevice> devices_;
    std::string connectedId_;
    bool callActive_ = false;
    bool incomingRinging_ = false;
    bool a2dpWasPlaying_ = false;
    A2dpStatus a2dp_{};
};

}  // namespace ivi
