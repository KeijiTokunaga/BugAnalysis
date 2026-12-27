#pragma once

#include <cstdint>
#include <string>
#include "ivi_types.hpp"

namespace ivi {

enum class ScreenId {
    Home,
    Navi,
    Media,
    Phone,
    Settings,
    PhoneIncoming,
    RearCamera,
    RearCameraFallback,
    PhoneLink,
};

class HmiManager {
public:
    HmiManager(Mode mode, Logger& logger, GlobalStore& store);

    void onIgnOn(uint64_t tsMs, const std::string& savedScreen);
    void onReverseChanged(uint64_t tsMs, bool reverse, bool cameraVideoReady);
    void onIncomingCallOverlay(uint64_t tsMs, bool ringing);
    bool onTouchMenuOpen(uint64_t tsMs, ScreenId target);

    ScreenId currentScreen() const { return current_; }
    bool homeFlashedOnBoot() const { return homeFlashedOnBoot_; }
    int lastTouchLatencyMs() const { return lastTouchLatencyMs_; }

    static std::string toString(ScreenId id);

private:
    Mode mode_;
    Logger& logger_;
    GlobalStore& store_;
    ScreenId current_ = ScreenId::Home;
    ScreenId baseScreen_ = ScreenId::Home;
    bool reverseActive_ = false;
    bool callOverlayActive_ = false;
    bool homeFlashedOnBoot_ = false;
    int lastTouchLatencyMs_ = 0;

    static ScreenId fromName(const std::string& name);
};

class DisplayManager {
public:
    static constexpr int kMinNightBrightness = 15;
    static constexpr int kMaxStepPerUpdate = 10;

    DisplayManager(Mode mode, Logger& logger);

    void onAmbientLight(uint64_t tsMs, uint16_t lux);
    void onReverseVideoState(uint64_t tsMs, bool reverse, bool videoArrived, uint32_t waitMs);

    int brightness() const { return brightness_; }
    bool showingFallbackScreen() const { return fallbackActive_; }
    bool showingStalePreviousFrame() const { return staleFrameActive_; }

private:
    Mode mode_;
    Logger& logger_;
    int brightness_ = 50;
    bool fallbackActive_ = false;
    bool staleFrameActive_ = false;

    static int mapLuxToTarget(uint16_t lux);
};

}  // namespace ivi
