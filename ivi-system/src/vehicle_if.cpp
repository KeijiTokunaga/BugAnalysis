#include "vehicle_if.hpp"

namespace ivi {

VehicleIf::VehicleIf(Mode mode, Logger& logger, GlobalStore& store)
    : mode_(mode), logger_(logger), store_(store) {}

void VehicleIf::onVehicleSpeed(uint64_t tsMs, uint8_t rawSpeed) {
    lastSpeedMs_ = tsMs;
    speedTimedOut_ = false;
    if (rawSpeed == kSpeedInvalid) {
        if (mode_ == Mode::Baseline) {
            // 票14相当: 0xFF 無効値を未定義のまま評価し走行判定が不定になる
            signals_.vehicleSpeedKmh = rawSpeed;
            store_.driving = (tsMs % 2 == 0);
            logger_.log(tsMs, LogLevel::Warn, "VehicleIf", "speed_invalid_unhandled",
                        "raw=0xFF driving=" + std::string(store_.driving ? "true" : "false"));
            return;
        }
        // Guarded: 無効値はフェイルセーフとして直前値を保持せず走行中規制側(安全側)へ倒す
        store_.driving = true;
        logger_.log(tsMs, LogLevel::Warn, "VehicleIf", "speed_invalid_failsafe",
                    "raw=0xFF driving=true");
        return;
    }
    signals_.vehicleSpeedKmh = rawSpeed;
    store_.driving = (rawSpeed > 0);
    logger_.log(tsMs, LogLevel::Debug, "VehicleIf", "speed_rx",
                "kmh=" + std::to_string(rawSpeed));
}

void VehicleIf::onGearPosition(uint64_t tsMs, uint8_t rawGear) {
    lastGearMs_ = tsMs;
    gearTimedOut_ = false;
    if (rawGear == static_cast<uint8_t>(Gear::Invalid)) {
        signals_.gear = Gear::Invalid;
        if (mode_ == Mode::Guarded) {
            store_.reverseGear = false;
        }
        logger_.log(tsMs, LogLevel::Warn, "VehicleIf", "gear_invalid", "raw=0xF");
        return;
    }
    signals_.gear = static_cast<Gear>(rawGear);
    store_.reverseGear = (signals_.gear == Gear::Reverse);
    logger_.log(tsMs, LogLevel::Info, "VehicleIf", "gear_rx",
                "gear=" + std::to_string(rawGear));
}

void VehicleIf::onAmbientLight(uint64_t tsMs, uint16_t rawLux) {
    lastLuxMs_ = tsMs;
    luxTimedOut_ = false;
    if (rawLux == kLuxInvalid) {
        logger_.log(tsMs, LogLevel::Warn, "VehicleIf", "ambient_lux_invalid", "raw=0xFFFF");
        return;
    }
    signals_.ambientLux = rawLux;
    logger_.log(tsMs, LogLevel::Debug, "VehicleIf", "ambient_lux_rx",
                "lux=" + std::to_string(rawLux));
}

void VehicleIf::onSteeringAngle(uint64_t tsMs, int16_t rawDeg) {
    if (rawDeg == kSteerInvalid) {
        logger_.log(tsMs, LogLevel::Warn, "VehicleIf", "steer_invalid", "raw=0x7FFF");
        return;
    }
    signals_.steeringAngleDeg = rawDeg;
    logger_.log(tsMs, LogLevel::Debug, "VehicleIf", "steer_rx",
                "deg=" + std::to_string(rawDeg));
}

void VehicleIf::onIgnitionState(uint64_t tsMs, bool ignOn) {
    signals_.ignitionOn = ignOn;
    store_.ignitionOn = ignOn;
    if (!ignOn) {
        if (mode_ == Mode::Baseline) {
            // 票10・票20相当: 通話中・OTA中でも即スリープ遷移
            sleepRequested_ = true;
            logger_.log(tsMs, LogLevel::Info, "PowerManager", "sleep_immediate",
                        "in_call=" + std::string(store_.inCall ? "true" : "false") +
                            " ota=" + std::string(store_.otaInProgress ? "true" : "false"));
            return;
        }
        if (store_.inCall || store_.otaInProgress) {
            sleepRequested_ = false;
            logger_.log(tsMs, LogLevel::Info, "PowerManager", "sleep_deferred",
                        "reason=" + std::string(store_.otaInProgress ? "ota_active" : "call_active"));
        } else {
            sleepRequested_ = true;
            logger_.log(tsMs, LogLevel::Info, "PowerManager", "sleep_started", "");
        }
    } else {
        sleepRequested_ = false;
        logger_.log(tsMs, LogLevel::Info, "PowerManager", "ign_on", "");
    }
}

void VehicleIf::onLowVoltage(uint64_t tsMs, bool lowVolt) {
    signals_.lowVoltageDetected = lowVolt;
    logger_.log(tsMs, LogLevel::Warn, "VehicleIf", "low_voltage",
                lowVolt ? "state=active" : "state=cleared");
}

void VehicleIf::tick(uint64_t nowMs) {
    if (lastSpeedMs_ > 0 && nowMs > lastSpeedMs_ + kSpeedTimeoutMs) {
        speedTimedOut_ = true;
        if (mode_ == Mode::Guarded) {
            store_.driving = true;
        }
        logger_.log(nowMs, LogLevel::Warn, "VehicleIf", "speed_timeout", "");
    }
    if (lastGearMs_ > 0 && nowMs > lastGearMs_ + kGearTimeoutMs) {
        gearTimedOut_ = true;
        if (mode_ == Mode::Guarded) {
            // 票17対策: GearPosition途絶タイムアウトでリバース強制解除
            signals_.gear = Gear::Invalid;
            store_.reverseGear = false;
            logger_.log(nowMs, LogLevel::Warn, "VehicleIf", "gear_timeout_cleared_reverse", "");
        } else {
            // 票17相当: タイムアウト未定義で直前のリバース状態が残る
            logger_.log(nowMs, LogLevel::Warn, "VehicleIf", "gear_timeout_unhandled",
                        "reverse_stuck=" + std::string(store_.reverseGear ? "true" : "false"));
        }
    }
    if (lastLuxMs_ > 0 && nowMs > lastLuxMs_ + kLuxTimeoutMs) {
        luxTimedOut_ = true;
        logger_.log(nowMs, LogLevel::Warn, "VehicleIf", "ambient_lux_timeout", "");
    }
}

int VehicleIf::onSteeringSwitch(uint64_t tsMs, SteeringSwitch sw) {
    int delta = 0;
    if (sw == SteeringSwitch::VolumeUp) {
        // 票13相当: Baseline では転記ミスにより音量が下がる
        delta = (mode_ == Mode::Baseline) ? -1 : +1;
    } else if (sw == SteeringSwitch::VolumeDown) {
        delta = (mode_ == Mode::Baseline) ? +1 : -1;
    }
    logger_.log(tsMs, LogLevel::Info, "VehicleIf", "steering_switch",
                "delta=" + std::to_string(delta));
    return delta;
}

bool VehicleIf::shouldSleepNow() const {
    return sleepRequested_;
}

}  // namespace ivi
