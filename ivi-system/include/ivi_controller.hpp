#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "ivi_head_unit.hpp"

namespace ivi {

// 外部依存なしの最小JSONヘルパー
std::string jsonEscape(const std::string& s);
std::optional<std::string> jsonGetString(const std::string& json, const std::string& key);
std::optional<int> jsonGetInt(const std::string& json, const std::string& key);
std::optional<bool> jsonGetBool(const std::string& json, const std::string& key);

struct MapPoint {
    int x = 0;
    int y = 0;
};

struct MapRect {
    int x1 = 0;
    int y1 = 0;
    int x2 = 0;
    int y2 = 0;
};

struct MapState {
    int egoX = 140;
    int egoY = 290;
    int heading = 90;
    int vehicleGpsX = 140;
    int vehicleGpsY = 290;
    bool gpsStalled = false;
    int destX = 860;
    int destY = 290;
    int distM = 720;
    int arrivalRadiusM = 50;
    std::vector<MapPoint> routePoints;
    size_t routeStepIndex = 0;
    MapRect tunnelZone{340, 245, 560, 335};
    MapRect congestionZone{585, 255, 745, 325};
    bool rerouting = false;
    std::string nextTurnText = "直進 720m → 東京駅方面";
    double zoom = 1.0;
    int panX = 0;
    int panY = 0;
    bool scrolling = false;
    int trafficPacketSeq = 0;
};

class IviController {
public:
    explicit IviController(Mode initialMode = Mode::Guarded);

    void reset(Mode mode);

    std::string stateJson() const;
    std::string handleMode(const std::string& body, bool& ok, std::string& err);
    std::string handleAction(const std::string& body, bool& ok, std::string& err);
    std::string handleScenario(const std::string& body, bool& ok, std::string& err);

    Mode mode() const { return mode_; }
    const IviHeadUnit& headUnit() const { return *hu_; }
    const MapState& mapState() const { return map_; }

private:
    Mode mode_;
    std::unique_ptr<IviHeadUnit> hu_;
    uint64_t clockMs_ = 0;
    int volume_ = 12;
    bool inTunnel_ = false;
    bool cameraVideoReady_ = true;
    int16_t lastSteerDeg_ = 0;
    GuidelinePoint lastGuideline_{};
    std::string activeScenario_;
    std::string lastAlert_;
    std::string lastBootState_ = "NormalBoot";
    MapState map_{};

    uint64_t nextTs(uint64_t stepMs = 100);
    void seedDefaults();
    void rebuildRoute(bool avoidCongestion);
    void updateNavigationMetrics();
    bool pointInRect(int x, int y, const MapRect& r) const;
};

}  // namespace ivi
