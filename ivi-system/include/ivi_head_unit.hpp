#pragma once

#include <ostream>
#include "audio_focus.hpp"
#include "camera_overlay.hpp"
#include "hmi_display.hpp"
#include "ivi_types.hpp"
#include "media_player.hpp"
#include "navi_engine.hpp"
#include "ota_config.hpp"
#include "phone_bt.hpp"
#include "phone_link.hpp"
#include "profile_manager.hpp"
#include "vehicle_if.hpp"
#include "voice_recognition.hpp"

namespace ivi {

class IviHeadUnit {
public:
    IviHeadUnit(Mode mode, std::ostream* logSink = nullptr);

    Mode mode() const { return mode_; }
    Logger& logger() { return logger_; }
    GlobalStore& store() { return store_; }
    VehicleIf& vehicle() { return vehicle_; }
    AudioFocusManager& audio() { return audio_; }
    PhoneManager& phone() { return phone_; }
    MediaPlayer& media() { return media_; }
    NaviEngine& navi() { return navi_; }
    const NaviEngine& navi() const { return navi_; }
    VoiceRecognition& voice() { return voice_; }
    HmiManager& hmi() { return hmi_; }
    const HmiManager& hmi() const { return hmi_; }
    DisplayManager& display() { return display_; }
    const DisplayManager& display() const { return display_; }
    CameraOverlay& overlay() { return overlay_; }
    ConfigStore& config() { return config_; }
    OtaManager& ota() { return ota_; }
    ProfileManager& profiles() { return profiles_; }
    PhoneLink& phoneLink() { return phoneLink_; }

private:
    Mode mode_;
    Logger logger_;
    GlobalStore store_;
    VehicleIf vehicle_;
    AudioFocusManager audio_;
    PhoneManager phone_;
    MediaPlayer media_;
    NaviEngine navi_;
    VoiceRecognition voice_;
    HmiManager hmi_;
    DisplayManager display_;
    CameraOverlay overlay_;
    ConfigStore config_;
    OtaManager ota_;
    ProfileManager profiles_;
    PhoneLink phoneLink_;
};

}  // namespace ivi
