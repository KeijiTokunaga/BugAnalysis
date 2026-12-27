#include "camera_overlay.hpp"

#include <algorithm>

namespace ivi {

CameraOverlay::CameraOverlay(Mode mode, Logger& logger)
    : mode_(mode), logger_(logger) {}

GuidelinePoint CameraOverlay::computeGuideline(uint64_t tsMs, int16_t steeringDeg) {
    if (steeringDeg == kSteerInvalid) {
        logger_.log(tsMs, LogLevel::Warn, "CameraOverlay", "steer_invalid_hide_guide", "");
        return GuidelinePoint{0, 0, kCenterX, false};
    }

    const int clampedDeg = std::max(-kMaxSteerDeg, std::min(kMaxSteerDeg, static_cast<int>(steeringDeg)));
    int centerX = kCenterX;
    if (mode_ == Mode::Baseline) {
        // 票24相当: ivi_snippets.cpp の符号反転・係数転記ミス
        centerX = kCenterX - clampedDeg * 2;
    } else {
        // Guarded: 右旋回(+deg)で +X 方向へシフト、画面幅内にクランプ
        const int shiftPx = clampedDeg / 2;
        centerX = std::max(kHalfTrackPx, std::min(kFrameWidth - kHalfTrackPx, kCenterX + shiftPx));
    }

    GuidelinePoint pt{centerX - kHalfTrackPx, centerX + kHalfTrackPx, centerX, true};
    logger_.log(tsMs, LogLevel::Debug, "CameraOverlay", "guideline_updated",
                "steer_deg=" + std::to_string(clampedDeg) +
                    " center_x=" + std::to_string(pt.centerX));
    return pt;
}

}  // namespace ivi
