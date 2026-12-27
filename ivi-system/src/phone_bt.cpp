#include "phone_bt.hpp"

namespace ivi {

PhoneManager::PhoneManager(Mode mode, Logger& logger, GlobalStore& store,
                           AudioFocusManager& audio)
    : mode_(mode), logger_(logger), store_(store), audio_(audio) {}

void PhoneManager::registerDevice(const BtDevice& dev) {
    devices_.push_back(dev);
}

std::string PhoneManager::reconnect(uint64_t tsMs) {
    connectedId_.clear();
    if (mode_ == Mode::Guarded) {
        // 票05対策: 運転者端末が範囲内にあれば前回接続の後席端末より優先
        for (const auto& d : devices_) {
            if (d.inRange && d.isDriver) {
                connectedId_ = d.id;
                logger_.log(tsMs, LogLevel::Info, "PhoneManager", "bt_connected_driver",
                            "id=" + d.id + " name=" + d.name);
                return connectedId_;
            }
        }
    }
    // Baseline（または運転者不在時）: 前回接続機器を優先
    for (const auto& d : devices_) {
        if (d.inRange && d.lastConnected) {
            connectedId_ = d.id;
            logger_.log(tsMs, LogLevel::Info, "PhoneManager", "bt_connected_last",
                        "id=" + d.id + " name=" + d.name);
            return connectedId_;
        }
    }
    for (const auto& d : devices_) {
        if (d.inRange) {
            connectedId_ = d.id;
            logger_.log(tsMs, LogLevel::Info, "PhoneManager", "bt_connected_fallback",
                        "id=" + d.id);
            return connectedId_;
        }
    }
    return connectedId_;
}

void PhoneManager::startA2dpPlayback(uint64_t tsMs) {
    a2dp_.playing = true;
    a2dp_.latencyMs = 80;
    a2dp_.droppedPackets = 0;
    a2dp_.bufferResynced = true;
    audio_.requestFocus(tsMs, AudioStream::Media);
    logger_.log(tsMs, LogLevel::Info, "BluetoothAudio", "a2dp_started", "latency_ms=80");
}

void PhoneManager::onIncomingCall(uint64_t tsMs) {
    incomingRinging_ = true;
    a2dpWasPlaying_ = a2dp_.playing;
    if (a2dp_.playing) {
        a2dp_.playing = false;
    }
    audio_.requestFocus(tsMs, AudioStream::Call);
    logger_.log(tsMs, LogLevel::Info, "PhoneManager", "incoming_call", "");
}

void PhoneManager::answerCall(uint64_t tsMs) {
    if (!incomingRinging_) return;
    incomingRinging_ = false;
    callActive_ = true;
    store_.inCall = true;
    logger_.log(tsMs, LogLevel::Info, "PhoneManager", "call_answered", "");
}

void PhoneManager::rejectCall(uint64_t tsMs) {
    if (!incomingRinging_) return;
    incomingRinging_ = false;
    callActive_ = false;
    store_.inCall = false;
    audio_.releaseFocus(tsMs, AudioStream::Call);
    if (a2dpWasPlaying_) {
        a2dp_.playing = true;
        if (mode_ == Mode::Baseline) {
            // 票25相当: A2DPバッファを再初期化せず約1秒遅延・音飛び
            a2dp_.latencyMs = 1050;
            a2dp_.droppedPackets = 12;
            a2dp_.bufferResynced = false;
            logger_.log(tsMs, LogLevel::Warn, "BluetoothAudio", "a2dp_resumed_desync",
                        "latency_ms=1050 dropped=12");
        } else {
            // Guarded: A2DPバッファを再同期して低遅延で復帰
            a2dp_.latencyMs = 85;
            a2dp_.droppedPackets = 0;
            a2dp_.bufferResynced = true;
            logger_.log(tsMs, LogLevel::Info, "BluetoothAudio", "a2dp_resumed_resynced",
                        "latency_ms=85 dropped=0");
        }
    }
}

void PhoneManager::endCall(uint64_t tsMs) {
    callActive_ = false;
    incomingRinging_ = false;
    store_.inCall = false;
    audio_.releaseFocus(tsMs, AudioStream::Call);
    logger_.log(tsMs, LogLevel::Info, "PhoneManager", "call_ended", "");
}

}  // namespace ivi
