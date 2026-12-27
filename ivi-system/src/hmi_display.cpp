#include "hmi_display.hpp"

#include <algorithm>

namespace ivi {

HmiManager::HmiManager(Mode mode, Logger& logger, GlobalStore& store)
    : mode_(mode), logger_(logger), store_(store) {}

ScreenId HmiManager::fromName(const std::string& name) {
    if (name == "Navi") return ScreenId::Navi;
    if (name == "Media") return ScreenId::Media;
    if (name == "Phone") return ScreenId::Phone;
    if (name == "Settings") return ScreenId::Settings;
    if (name == "PhoneLink") return ScreenId::PhoneLink;
    return ScreenId::Home;
}

std::string HmiManager::toString(ScreenId id) {
    switch (id) {
        case ScreenId::Home:
            return "Home";
        case ScreenId::Navi:
            return "Navi";
        case ScreenId::Media:
            return "Media";
        case ScreenId::Phone:
            return "Phone";
        case ScreenId::Settings:
            return "Settings";
        case ScreenId::PhoneIncoming:
            return "PhoneIncoming";
        case ScreenId::RearCamera:
            return "RearCamera";
        case ScreenId::RearCameraFallback:
            return "RearCameraFallback";
        case ScreenId::PhoneLink:
            return "PhoneLink";
    }
    return "Home";
}

void HmiManager::onIgnOn(uint64_t tsMs, const std::string& savedScreen) {
    const ScreenId restored = fromName(savedScreen);
    baseScreen_ = restored;
    if (mode_ == Mode::Baseline) {
        // 票15相当: 復帰画面の前にホーム画面が一瞬（約300ms）表示される
        current_ = ScreenId::Home;
        homeFlashedOnBoot_ = (restored != ScreenId::Home);
        logger_.log(tsMs, LogLevel::Warn, "HmiManager", "boot_home_flash",
                    "flash_ms=300 target=" + toString(restored));
        current_ = restored;
    } else {
        // Guarded: 復帰画面ID確定まで初期描画を抑止し直接復帰画面へ遷移
        homeFlashedOnBoot_ = false;
        current_ = restored;
        logger_.log(tsMs, LogLevel::Info, "HmiManager", "boot_restored_direct",
                    "screen=" + toString(current_));
    }
}

void HmiManager::onReverseChanged(uint64_t tsMs, bool reverse, bool cameraVideoReady) {
    reverseActive_ = reverse;
    if (reverse) {
        if (cameraVideoReady) {
            current_ = ScreenId::RearCamera;
        } else if (mode_ == Mode::Guarded) {
            // 票08対策: 映像準備中・途絶時は前画面を残さず専用フォールバック画面を表示
            current_ = ScreenId::RearCameraFallback;
        } else {
            // 票08相当: 映像到着まで前画面が残る
            logger_.log(tsMs, LogLevel::Warn, "HmiManager", "reverse_wait_stale_screen",
                        "screen=" + toString(current_));
            return;
        }
        logger_.log(tsMs, LogLevel::Info, "HmiManager", "screen_switched",
                    "screen=" + toString(current_));
    } else {
        current_ = callOverlayActive_ ? ScreenId::PhoneIncoming : baseScreen_;
        logger_.log(tsMs, LogLevel::Info, "HmiManager", "reverse_exited",
                    "screen=" + toString(current_));
    }
}

void HmiManager::onIncomingCallOverlay(uint64_t tsMs, bool ringing) {
    callOverlayActive_ = ringing;
    if (ringing) {
        if (reverseActive_ && mode_ == Mode::Guarded) {
            // 票12対策: リバースカメラ表示を最優先し、着信画面で上書き・フリッカさせない
            logger_.log(tsMs, LogLevel::Info, "HmiManager", "call_overlay_suppressed_by_camera",
                        "screen=" + toString(current_));
            return;
        }
        current_ = ScreenId::PhoneIncoming;
        logger_.log(tsMs, LogLevel::Warn, "HmiManager", "call_overlay_shown",
                    "reverse=" + std::string(reverseActive_ ? "true" : "false"));
    } else {
        current_ = reverseActive_ ? ScreenId::RearCamera : baseScreen_;
        logger_.log(tsMs, LogLevel::Info, "HmiManager", "call_overlay_closed",
                    "screen=" + toString(current_));
    }
}

bool HmiManager::onTouchMenuOpen(uint64_t tsMs, ScreenId target) {
    if (store_.storeLocked && mode_ == Mode::Baseline) {
        // 票18相当: UIスレッドが共有ストアのロック待ちで数秒無反応
        lastTouchLatencyMs_ = 5000;
        logger_.log(tsMs, LogLevel::Warn, "HmiManager", "touch_freeze_lock_wait",
                    "latency_ms=5000");
        return false;
    }
    // Guarded: 非同期スナップショット参照でUI応答を維持
    lastTouchLatencyMs_ = 40;
    baseScreen_ = target;
    if (!reverseActive_) {
        current_ = target;
    }
    logger_.log(tsMs, LogLevel::Info, "HmiManager", "touch_menu_opened",
                "target=" + toString(target) + " latency_ms=40");
    return true;
}

DisplayManager::DisplayManager(Mode mode, Logger& logger)
    : mode_(mode), logger_(logger) {}

int DisplayManager::mapLuxToTarget(uint16_t lux) {
    if (lux <= 50) return 10;
    if (lux >= 1000) return 100;
    return 10 + static_cast<int>((lux - 50) * 90 / 950);
}

void DisplayManager::onAmbientLight(uint64_t tsMs, uint16_t lux) {
    int target = mapLuxToTarget(lux);
    if (mode_ == Mode::Baseline) {
        // 票07相当: 照度変化に応じて即時変更（変化速度制限・夜間最低輝度なし）
        brightness_ = target;
        logger_.log(tsMs, LogLevel::Info, "DisplayManager", "brightness_immediate",
                    "lux=" + std::to_string(lux) + " brightness=" + std::to_string(brightness_));
        return;
    }
    // Guarded: 夜間最低輝度下限と1ステップ当たり変化速度制限を適用
    target = std::max(target, kMinNightBrightness);
    const int diff = target - brightness_;
    if (diff > kMaxStepPerUpdate) {
        brightness_ += kMaxStepPerUpdate;
    } else if (diff < -kMaxStepPerUpdate) {
        brightness_ -= kMaxStepPerUpdate;
    } else {
        brightness_ = target;
    }
    logger_.log(tsMs, LogLevel::Info, "DisplayManager", "brightness_slewed",
                "lux=" + std::to_string(lux) + " target=" + std::to_string(target) +
                    " brightness=" + std::to_string(brightness_));
}

void DisplayManager::onReverseVideoState(uint64_t tsMs, bool reverse, bool videoArrived,
                                         uint32_t waitMs) {
    if (!reverse) {
        fallbackActive_ = false;
        staleFrameActive_ = false;
        return;
    }
    if (videoArrived) {
        fallbackActive_ = false;
        staleFrameActive_ = false;
        logger_.log(tsMs, LogLevel::Info, "DisplayManager", "camera_video_active",
                    "wait_ms=" + std::to_string(waitMs));
        return;
    }
    if (mode_ == Mode::Baseline) {
        staleFrameActive_ = true;
        fallbackActive_ = false;
        logger_.log(tsMs, LogLevel::Warn, "DisplayManager", "camera_video_delayed_stale",
                    "wait_ms=" + std::to_string(waitMs));
    } else {
        staleFrameActive_ = false;
        fallbackActive_ = true;
        logger_.log(tsMs, LogLevel::Warn, "DisplayManager", "camera_video_fallback",
                    "wait_ms=" + std::to_string(waitMs));
    }
}

}  // namespace ivi
