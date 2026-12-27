#pragma once

#include <cstdint>
#include "ivi_types.hpp"

namespace ivi {

struct GuidelinePoint {
    int leftX = 0;
    int rightX = 0;
    int centerX = 640;
    bool valid = true;
};

class CameraOverlay {
public:
    static constexpr int kFrameWidth = 1280;
    static constexpr int kCenterX = 640;
    static constexpr int kHalfTrackPx = 180;
    static constexpr int kMaxSteerDeg = 540;
    static constexpr int16_t kSteerInvalid = 0x7FFF;

    CameraOverlay(Mode mode, Logger& logger);

    // 正の舵角 = 右旋回（+X方向へ移動）を標準規約とする
    GuidelinePoint computeGuideline(uint64_t tsMs, int16_t steeringDeg);

private:
    Mode mode_;
    Logger& logger_;
};

}  // namespace ivi
