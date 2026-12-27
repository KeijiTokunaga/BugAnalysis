#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include "ivi_types.hpp"

namespace ivi {

enum class Gear : uint8_t {
    Park = 0,
    Reverse = 1,
    Neutral = 2,
    Drive = 3,
    Invalid = 0x0F,
};

enum class SteeringSwitch {
    VolumeUp,
    VolumeDown,
    VoiceTrigger,
};

struct CanSignals {
    uint8_t vehicleSpeedKmh = 0;        // 0xFF = 無効値
    Gear gear = Gear::Park;             // 0xF = 無効値
    uint16_t ambientLux = 500;          // 0xFFFF = 無効値
    int16_t steeringAngleDeg = 0;       // 0x7FFF = 無効値
    bool ignitionOn = true;
    bool lowVoltageDetected = false;
};

class VehicleIf {
public:
    static constexpr uint8_t kSpeedInvalid = 0xFF;
    static constexpr uint16_t kLuxInvalid = 0xFFFF;
    static constexpr int16_t kSteerInvalid = 0x7FFF;
    static constexpr uint64_t kSpeedTimeoutMs = 500;
    static constexpr uint64_t kGearTimeoutMs = 1000;
    static constexpr uint64_t kLuxTimeoutMs = 2000;

    VehicleIf(Mode mode, Logger& logger, GlobalStore& store);

    void onVehicleSpeed(uint64_t tsMs, uint8_t rawSpeed);
    void onGearPosition(uint64_t tsMs, uint8_t rawGear);
    void onAmbientLight(uint64_t tsMs, uint16_t rawLux);
    void onSteeringAngle(uint64_t tsMs, int16_t rawDeg);
    void onIgnitionState(uint64_t tsMs, bool ignOn);
    void onLowVoltage(uint64_t tsMs, bool lowVolt);

    // 定期タイムアウト監視
    void tick(uint64_t nowMs);

    // ステアリングスイッチ -> 音量増減 delta (+1 / -1 / 0)
    int onSteeringSwitch(uint64_t tsMs, SteeringSwitch sw);

    // PowerManager 相当: IGN OFF 時のスリープ可否
    bool shouldSleepNow() const;

    const CanSignals& signals() const { return signals_; }
    bool speedTimedOut() const { return speedTimedOut_; }
    bool gearTimedOut() const { return gearTimedOut_; }
    bool luxTimedOut() const { return luxTimedOut_; }
    bool sleepRequested() const { return sleepRequested_; }

private:
    Mode mode_;
    Logger& logger_;
    GlobalStore& store_;
    CanSignals signals_{};
    uint64_t lastSpeedMs_ = 0;
    uint64_t lastGearMs_ = 0;
    uint64_t lastLuxMs_ = 0;
    bool speedTimedOut_ = false;
    bool gearTimedOut_ = false;
    bool luxTimedOut_ = false;
    bool sleepRequested_ = false;
};

}  // namespace ivi
