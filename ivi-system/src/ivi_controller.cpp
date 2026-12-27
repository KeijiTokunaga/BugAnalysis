#include "ivi_controller.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <iomanip>
#include <sstream>

namespace ivi {

std::string jsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
            case '"':
                out += "\\\"";
                break;
            case '\\':
                out += "\\\\";
                break;
            case '\b':
                out += "\\b";
                break;
            case '\f':
                out += "\\f";
                break;
            case '\n':
                out += "\\n";
                break;
            case '\r':
                out += "\\r";
                break;
            case '\t':
                out += "\\t";
                break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned int>(c));
                    out += buf;
                } else {
                    out.push_back(static_cast<char>(c));
                }
        }
    }
    return out;
}

namespace {

size_t findJsonKeyValueStart(const std::string& json, const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    size_t pos = 0;
    while ((pos = json.find(needle, pos)) != std::string::npos) {
        size_t p = pos + needle.size();
        while (p < json.size() && std::isspace(static_cast<unsigned char>(json[p]))) ++p;
        if (p < json.size() && json[p] == ':') {
            ++p;
            while (p < json.size() && std::isspace(static_cast<unsigned char>(json[p]))) ++p;
            return p;
        }
        pos += needle.size();
    }
    return std::string::npos;
}

std::string gearToString(Gear g) {
    switch (g) {
        case Gear::Park:
            return "P";
        case Gear::Reverse:
            return "R";
        case Gear::Neutral:
            return "N";
        case Gear::Drive:
            return "D";
        case Gear::Invalid:
            return "INVALID";
    }
    return "P";
}

std::string protoToString(PhoneLinkProtocol p) {
    switch (p) {
        case PhoneLinkProtocol::None:
            return "None";
        case PhoneLinkProtocol::CarPlay:
            return "CarPlay";
        case PhoneLinkProtocol::AndroidAuto:
            return "AndroidAuto";
    }
    return "None";
}

std::string levelToString(LogLevel lv) {
    switch (lv) {
        case LogLevel::Debug:
            return "DEBUG";
        case LogLevel::Info:
            return "INFO";
        case LogLevel::Warn:
            return "WARN";
        case LogLevel::Error:
            return "ERROR";
    }
    return "INFO";
}

std::string streamSetToJson(const std::set<AudioStream>& s) {
    std::ostringstream oss;
    oss << "[";
    bool first = true;
    for (AudioStream st : s) {
        if (!first) oss << ",";
        first = false;
        oss << "\"" << AudioFocusManager::toString(st) << "\"";
    }
    oss << "]";
    return oss.str();
}

int computeHeadingDeg(int x1, int y1, int x2, int y2) {
    const double dx = static_cast<double>(x2 - x1);
    const double dy = static_cast<double>(y2 - y1);
    if (std::abs(dx) < 1e-6 && std::abs(dy) < 1e-6) return 90;
    // 画面座標系 (+x=東, +y=南) で北=0度, 東=90度
    const double rad = std::atan2(dx, -dy);
    int deg = static_cast<int>(std::lround(rad * 180.0 / 3.14159265358979323846));
    deg = ((deg % 360) + 360) % 360;
    return deg;
}

std::vector<MapPoint> sampleSegment(MapPoint a, MapPoint b, int stepPx) {
    std::vector<MapPoint> pts;
    const double dx = static_cast<double>(b.x - a.x);
    const double dy = static_cast<double>(b.y - a.y);
    const double dist = std::hypot(dx, dy);
    const int steps = std::max(1, static_cast<int>(std::ceil(dist / static_cast<double>(stepPx))));
    for (int i = 1; i <= steps; ++i) {
        const double t = static_cast<double>(i) / static_cast<double>(steps);
        pts.push_back(MapPoint{
            static_cast<int>(std::lround(a.x + dx * t)),
            static_cast<int>(std::lround(a.y + dy * t)),
        });
    }
    return pts;
}

}  // namespace

std::optional<std::string> jsonGetString(const std::string& json, const std::string& key) {
    const size_t start = findJsonKeyValueStart(json, key);
    if (start == std::string::npos || start >= json.size() || json[start] != '"') {
        return std::nullopt;
    }
    std::string value;
    for (size_t i = start + 1; i < json.size(); ++i) {
        if (json[i] == '\\' && i + 1 < json.size()) {
            const char next = json[++i];
            switch (next) {
                case '"':
                    value.push_back('"');
                    break;
                case '\\':
                    value.push_back('\\');
                    break;
                case 'n':
                    value.push_back('\n');
                    break;
                case 'r':
                    value.push_back('\r');
                    break;
                case 't':
                    value.push_back('\t');
                    break;
                default:
                    value.push_back(next);
                    break;
            }
        } else if (json[i] == '"') {
            return value;
        } else {
            value.push_back(json[i]);
        }
    }
    return std::nullopt;
}

std::optional<int> jsonGetInt(const std::string& json, const std::string& key) {
    const size_t start = findJsonKeyValueStart(json, key);
    if (start == std::string::npos || start >= json.size()) return std::nullopt;
    size_t i = start;
    bool neg = false;
    if (json[i] == '-') {
        neg = true;
        ++i;
    }
    if (i >= json.size() || !std::isdigit(static_cast<unsigned char>(json[i]))) {
        return std::nullopt;
    }
    int val = 0;
    while (i < json.size() && std::isdigit(static_cast<unsigned char>(json[i]))) {
        val = val * 10 + (json[i] - '0');
        ++i;
    }
    return neg ? -val : val;
}

std::optional<bool> jsonGetBool(const std::string& json, const std::string& key) {
    const size_t start = findJsonKeyValueStart(json, key);
    if (start == std::string::npos) return std::nullopt;
    if (json.compare(start, 4, "true") == 0) return true;
    if (json.compare(start, 5, "false") == 0) return false;
    return std::nullopt;
}

IviController::IviController(Mode initialMode) : mode_(initialMode) {
    reset(initialMode);
}

uint64_t IviController::nextTs(uint64_t stepMs) {
    clockMs_ += stepMs;
    return clockMs_;
}

bool IviController::pointInRect(int x, int y, const MapRect& r) const {
    return x >= r.x1 && x <= r.x2 && y >= r.y1 && y <= r.y2;
}

void IviController::rebuildRoute(bool avoidCongestion) {
    std::vector<MapPoint> waypoints;
    waypoints.push_back({map_.vehicleGpsX, map_.vehicleGpsY});

    if (avoidCongestion) {
        // 渋滞区間(x:585..745, y:255..325)を北側バイパス道路(y=150)へ迂回
        waypoints.push_back({map_.vehicleGpsX < 540 ? 540 : map_.vehicleGpsX, 290});
        waypoints.push_back({560, 150});
        waypoints.push_back({780, 150});
        waypoints.push_back({map_.destX, 150});
    } else if (map_.vehicleGpsX < 340 && map_.destX > 560 && std::abs(map_.destY - 290) <= 180) {
        // 東西幹線道路（トンネル区間 y=290 を通過）
        waypoints.push_back({280, 290});
        waypoints.push_back({560, 290});
        waypoints.push_back({map_.destX, 290});
    } else {
        // 一般道グリッド（L字ルート）
        waypoints.push_back({map_.destX, map_.vehicleGpsY});
    }
    waypoints.push_back({map_.destX, map_.destY});

    map_.routePoints.clear();
    map_.routePoints.push_back(waypoints.front());
    for (size_t i = 0; i + 1 < waypoints.size(); ++i) {
        auto seg = sampleSegment(waypoints[i], waypoints[i + 1], 55);
        for (const auto& pt : seg) {
            if (pt.x != map_.routePoints.back().x || pt.y != map_.routePoints.back().y) {
                map_.routePoints.push_back(pt);
            }
        }
    }
    map_.routeStepIndex = 0;
    updateNavigationMetrics();
}

void IviController::updateNavigationMetrics() {
    const double dx = static_cast<double>(map_.destX - map_.vehicleGpsX);
    const double dy = static_cast<double>(map_.destY - map_.vehicleGpsY);
    map_.distM = static_cast<int>(std::lround(std::hypot(dx, dy)));

    if (map_.routeStepIndex + 1 < map_.routePoints.size()) {
        const auto& cur = map_.routePoints[map_.routeStepIndex];
        const auto& nxt = map_.routePoints[map_.routeStepIndex + 1];
        map_.heading = computeHeadingDeg(cur.x, cur.y, nxt.x, nxt.y);
    }

    const std::string destName = hu_->navi().destination().empty() ? "目的地" : hu_->navi().destination();
    if (map_.distM <= map_.arrivalRadiusM) {
        map_.nextTurnText = "目的地周辺 (" + std::to_string(map_.distM) + "m / 50m圏内) " + destName;
    } else if (inTunnel_) {
        map_.nextTurnText = "トンネル直進 残" + std::to_string(map_.distM) + "m → " + destName;
    } else if (map_.rerouting) {
        map_.nextTurnText = "迂回ルート案内 残" + std::to_string(map_.distM) + "m → " + destName;
    } else if (map_.heading >= 45 && map_.heading <= 135) {
        map_.nextTurnText = "東へ直進 " + std::to_string(map_.distM) + "m → " + destName;
    } else if (map_.heading > 135 && map_.heading <= 225) {
        map_.nextTurnText = "南へ進行 " + std::to_string(map_.distM) + "m → " + destName;
    } else if (map_.heading > 225 && map_.heading <= 315) {
        map_.nextTurnText = "西へ進行 " + std::to_string(map_.distM) + "m → " + destName;
    } else {
        map_.nextTurnText = "北へ進行 " + std::to_string(map_.distM) + "m → " + destName;
    }
}

void IviController::seedDefaults() {
    hu_->profiles().registerProfile({1, "DriverA", 50, 0, 12});
    hu_->profiles().registerProfile({2, "FamilyB", 78, 8, 22});
    hu_->phone().registerDevice({"BT-FAM", "FamilyPhone", false, true, true});
    hu_->phone().registerDevice({"BT-DRV", "DriverPhone", true, false, true});
    hu_->config().saveFlash({3, {"BT-DRV", "BT-FAM"}, {"Tokyo Station"}, "2026-01-01T09:00:00Z", {"FM80.0", "FM81.3"}});
    hu_->hmi().onIgnOn(nextTs(50), "Navi");
    hu_->phone().reconnect(nextTs(50));
    hu_->navi().startGuidance(nextTs(20), "Tokyo Station");
    lastGuideline_ = hu_->overlay().computeGuideline(nextTs(10), 0);
    map_ = MapState{};
    rebuildRoute(false);
}

void IviController::reset(Mode mode) {
    mode_ = mode;
    hu_ = std::make_unique<IviHeadUnit>(mode, nullptr);
    clockMs_ = 0;
    volume_ = 12;
    inTunnel_ = false;
    cameraVideoReady_ = true;
    lastSteerDeg_ = 0;
    activeScenario_.clear();
    lastAlert_ = (mode == Mode::Baseline) ? "Baseline (v2.1.0 不具合再現モード) で初期化しました"
                                          : "Guarded (対策済みモード) で初期化しました";
    lastBootState_ = "NormalBoot";
    seedDefaults();
}

std::string IviController::stateJson() const {
    std::ostringstream oss;
    const auto& s = hu_->store();
    const auto& v = hu_->vehicle();
    const auto& a = hu_->audio();
    const auto& p = hu_->phone();
    const auto& m = hu_->media();
    const auto& n = hu_->navi();
    const auto& vr = hu_->voice();
    const auto& h = hu_->hmi();
    const auto& d = hu_->display();
    const auto& cfg = hu_->config();
    const auto& ota = hu_->ota();
    const auto& prof = hu_->profiles();
    const auto& pl = hu_->phoneLink();
    const auto& activeProf = prof.activeProfile();

    oss << "{";
    oss << "\"mode\":\"" << (mode_ == Mode::Baseline ? "Baseline" : "Guarded") << "\",";
    oss << "\"simClockMs\":" << clockMs_ << ",";
    oss << "\"activeScenario\":\"" << jsonEscape(activeScenario_) << "\",";
    oss << "\"lastAlert\":\"" << jsonEscape(lastAlert_) << "\",";

    oss << "\"audio\":{";
    oss << "\"volume\":" << volume_ << ",";
    oss << "\"playing\":" << streamSetToJson(a.state().playing) << ",";
    oss << "\"paused\":" << streamSetToJson(a.state().paused) << ",";
    oss << "\"ducked\":" << streamSetToJson(a.state().ducked);
    oss << "},";

    oss << "\"phone\":{";
    oss << "\"connectedDeviceId\":\"" << jsonEscape(p.connectedDeviceId()) << "\",";
    oss << "\"callActive\":" << (p.callActive() ? "true" : "false") << ",";
    oss << "\"a2dp\":{";
    oss << "\"playing\":" << (p.a2dp().playing ? "true" : "false") << ",";
    oss << "\"latencyMs\":" << p.a2dp().latencyMs << ",";
    oss << "\"droppedPackets\":" << p.a2dp().droppedPackets << ",";
    oss << "\"bufferResynced\":" << (p.a2dp().bufferResynced ? "true" : "false");
    oss << "}},";

    oss << "\"media\":{";
    oss << "\"mounted\":" << (m.mounted() ? "true" : "false") << ",";
    oss << "\"trackId\":\"" << jsonEscape(m.position().trackId) << "\",";
    oss << "\"offsetSec\":" << m.position().offsetSec;
    oss << "},";

    oss << "\"navi\":{";
    oss << "\"guidanceActive\":" << (n.guidanceActive() ? "true" : "false") << ",";
    oss << "\"destination\":\"" << jsonEscape(n.destination()) << "\",";
    oss << "\"arrivalEvents\":" << n.arrivalEvents() << ",";
    oss << "\"rerouteCount\":" << n.rerouteCount() << ",";
    oss << "\"interruptedPrompts\":" << n.interruptedPrompts() << ",";
    oss << "\"routeCacheSize\":" << n.routeCacheSize() << ",";
    oss << "\"routeCacheMax\":" << NaviEngine::kMaxCacheEntries << ",";
    oss << "\"allocatedBytes\":" << n.allocatedBytes() << ",";
    oss << "\"egoX\":" << map_.egoX << ",";
    oss << "\"egoY\":" << map_.egoY << ",";
    oss << "\"heading\":" << map_.heading << ",";
    oss << "\"vehicleGpsX\":" << map_.vehicleGpsX << ",";
    oss << "\"vehicleGpsY\":" << map_.vehicleGpsY << ",";
    oss << "\"gpsStalled\":" << (map_.gpsStalled ? "true" : "false") << ",";
    oss << "\"destX\":" << map_.destX << ",";
    oss << "\"destY\":" << map_.destY << ",";
    oss << "\"distM\":" << map_.distM << ",";
    oss << "\"arrivalRadiusM\":" << map_.arrivalRadiusM << ",";
    oss << "\"inTunnel\":" << (inTunnel_ ? "true" : "false") << ",";
    oss << "\"rerouting\":" << (map_.rerouting ? "true" : "false") << ",";
    oss << "\"nextTurnText\":\"" << jsonEscape(map_.nextTurnText) << "\",";
    oss << "\"voiceGuidancePlaying\":" << (a.isPlaying(AudioStream::Navi) ? "true" : "false") << ",";
    oss << "\"zoom\":" << std::fixed << std::setprecision(2) << map_.zoom << ",";
    oss << "\"panX\":" << map_.panX << ",";
    oss << "\"panY\":" << map_.panY << ",";
    oss << "\"scrolling\":" << (map_.scrolling ? "true" : "false") << ",";
    oss << "\"tunnelZone\":{\"x1\":" << map_.tunnelZone.x1 << ",\"y1\":" << map_.tunnelZone.y1
        << ",\"x2\":" << map_.tunnelZone.x2 << ",\"y2\":" << map_.tunnelZone.y2 << "},";
    oss << "\"congestionZone\":{\"x1\":" << map_.congestionZone.x1 << ",\"y1\":" << map_.congestionZone.y1
        << ",\"x2\":" << map_.congestionZone.x2 << ",\"y2\":" << map_.congestionZone.y2 << "},";
    oss << "\"routePoints\":[";
    for (size_t i = 0; i < map_.routePoints.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "{\"x\":" << map_.routePoints[i].x << ",\"y\":" << map_.routePoints[i].y << "}";
    }
    oss << "]},";

    oss << "\"voice\":{";
    oss << "\"activeDestination\":\"" << jsonEscape(vr.activeDestination()) << "\",";
    oss << "\"pendingConfirmation\":" << (vr.hasPendingConfirmation() ? "true" : "false");
    oss << "},";

    oss << "\"hmi\":{";
    oss << "\"currentScreen\":\"" << HmiManager::toString(h.currentScreen()) << "\",";
    oss << "\"homeFlashedOnBoot\":" << (h.homeFlashedOnBoot() ? "true" : "false") << ",";
    oss << "\"lastTouchLatencyMs\":" << h.lastTouchLatencyMs() << ",";
    oss << "\"storeLocked\":" << (s.storeLocked ? "true" : "false");
    oss << "},";

    oss << "\"display\":{";
    oss << "\"brightness\":" << d.brightness() << ",";
    oss << "\"showingFallback\":" << (d.showingFallbackScreen() ? "true" : "false") << ",";
    oss << "\"showingStaleFrame\":" << (d.showingStalePreviousFrame() ? "true" : "false") << ",";
    oss << "\"inTunnel\":" << (inTunnel_ ? "true" : "false");
    oss << "},";

    oss << "\"camera\":{";
    oss << "\"reverseGear\":" << (s.reverseGear ? "true" : "false") << ",";
    oss << "\"videoReady\":" << (cameraVideoReady_ ? "true" : "false") << ",";
    oss << "\"steeringDeg\":" << lastSteerDeg_ << ",";
    oss << "\"guideline\":{";
    oss << "\"leftX\":" << lastGuideline_.leftX << ",";
    oss << "\"rightX\":" << lastGuideline_.rightX << ",";
    oss << "\"centerX\":" << lastGuideline_.centerX << ",";
    oss << "\"valid\":" << (lastGuideline_.valid ? "true" : "false");
    oss << "}},";

    oss << "\"vehicle\":{";
    oss << "\"speedKmh\":" << static_cast<int>(v.signals().vehicleSpeedKmh) << ",";
    oss << "\"driving\":" << (s.driving ? "true" : "false") << ",";
    oss << "\"gear\":\"" << gearToString(v.signals().gear) << "\",";
    oss << "\"gearTimedOut\":" << (v.gearTimedOut() ? "true" : "false") << ",";
    oss << "\"speedTimedOut\":" << (v.speedTimedOut() ? "true" : "false") << ",";
    oss << "\"ambientLux\":" << v.signals().ambientLux << ",";
    oss << "\"ignitionOn\":" << (v.signals().ignitionOn ? "true" : "false") << ",";
    oss << "\"lowVoltage\":" << (v.signals().lowVoltageDetected ? "true" : "false") << ",";
    oss << "\"sleepRequested\":" << (v.sleepRequested() ? "true" : "false");
    oss << "},";

    oss << "\"ota\":{";
    oss << "\"activeVersion\":\"" << jsonEscape(ota.activeVersion()) << "\",";
    oss << "\"inProgress\":" << (s.otaInProgress ? "true" : "false") << ",";
    oss << "\"rollbackExecuted\":" << (ota.rollbackExecuted() ? "true" : "false") << ",";
    oss << "\"lastBootState\":\"" << jsonEscape(lastBootState_) << "\",";
    oss << "\"schemaVersion\":" << cfg.flashData().schemaVersion << ",";
    oss << "\"pairedDevicesCount\":" << cfg.flashData().pairedDevices.size() << ",";
    oss << "\"destinationHistoryCount\":" << cfg.flashData().destinationHistory.size() << ",";
    oss << "\"clockIso\":\"" << jsonEscape(cfg.flashData().clockIso) << "\",";
    oss << "\"radioPresetsCount\":" << cfg.flashData().radioPresets.size() << ",";
    oss << "\"dirtyCache\":" << (cfg.dirtyCache() ? "true" : "false");
    oss << "},";

    oss << "\"profile\":{";
    oss << "\"activeId\":" << prof.activeProfileId() << ",";
    oss << "\"activeName\":\"" << jsonEscape(activeProf.name) << "\",";
    oss << "\"seatPosition\":" << activeProf.seatPosition << ",";
    oss << "\"mirrorAngle\":" << activeProf.mirrorAngle << ",";
    oss << "\"volumeLevel\":" << activeProf.volumeLevel << ",";
    oss << "\"hasPendingSwitch\":" << (prof.hasPendingSwitch() ? "true" : "false");
    oss << "},";

    oss << "\"phoneLink\":{";
    oss << "\"protocol\":\"" << protoToString(pl.protocol()) << "\",";
    oss << "\"sessionActive\":" << (pl.sessionActive() ? "true" : "false") << ",";
    oss << "\"blackScreenStuck\":" << (pl.blackScreenStuck() ? "true" : "false") << ",";
    oss << "\"lastGpsSource\":\"" << jsonEscape(pl.lastGpsSource()) << "\"";
    oss << "},";

    const auto& entries = hu_->logger().entries();
    const size_t maxLogs = 120;
    const size_t startIdx = entries.size() > maxLogs ? entries.size() - maxLogs : 0;
    oss << "\"logs\":[";
    for (size_t i = startIdx; i < entries.size(); ++i) {
        if (i > startIdx) oss << ",";
        const auto& e = entries[i];
        oss << "{";
        oss << "\"tsMs\":" << e.timestampMs << ",";
        oss << "\"level\":\"" << levelToString(e.level) << "\",";
        oss << "\"component\":\"" << jsonEscape(e.component) << "\",";
        oss << "\"event\":\"" << jsonEscape(e.event) << "\",";
        oss << "\"detail\":\"" << jsonEscape(e.detail) << "\"";
        oss << "}";
    }
    oss << "]}";
    return oss.str();
}

std::string IviController::handleMode(const std::string& body, bool& ok, std::string& err) {
    auto modeStr = jsonGetString(body, "mode");
    auto doReset = jsonGetBool(body, "reset");
    Mode nextMode = mode_;
    if (modeStr.has_value()) {
        if (*modeStr == "Baseline" || *modeStr == "baseline") {
            nextMode = Mode::Baseline;
        } else if (*modeStr == "Guarded" || *modeStr == "guarded") {
            nextMode = Mode::Guarded;
        } else {
            ok = false;
            err = "mode must be Baseline or Guarded";
            return "";
        }
    } else if (!doReset.value_or(false)) {
        ok = false;
        err = "mode or reset is required";
        return "";
    }
    reset(nextMode);
    ok = true;
    return stateJson();
}

std::string IviController::handleAction(const std::string& body, bool& ok, std::string& err) {
    auto actOpt = jsonGetString(body, "action");
    if (!actOpt.has_value()) {
        ok = false;
        err = "missing action field";
        return "";
    }
    const std::string& act = *actOpt;
    const int val = jsonGetInt(body, "value").value_or(0);
    activeScenario_.clear();
    ok = true;

    if (act == "reset") {
        reset(mode_);
    } else if (act == "screen_select") {
        const std::string scr = jsonGetString(body, "screen")
                                    .value_or(jsonGetString(body, "param").value_or("Navi"));
        ScreenId target = ScreenId::Navi;
        if (scr == "Home") {
            target = ScreenId::Home;
        } else if (scr == "Navi") {
            target = ScreenId::Navi;
        } else if (scr == "Media") {
            target = ScreenId::Media;
        } else if (scr == "Phone") {
            target = ScreenId::Phone;
        } else if (scr == "Settings") {
            target = ScreenId::Settings;
        } else {
            ok = false;
            err = "unknown screen: " + scr;
            return "";
        }
        const bool wasScrolling = map_.scrolling;
        if (target == ScreenId::Settings && wasScrolling) {
            hu_->store().storeLocked = true;
        }
        bool responsive = hu_->hmi().onTouchMenuOpen(nextTs(), target);
        hu_->store().storeLocked = false;
        if (target != ScreenId::Navi) {
            map_.scrolling = false;
        }
        lastAlert_ = responsive ? ("画面切替: " + scr)
                                : "地図スクロール中の設定切替で 5000ms タッチ無反応発生";
    } else if (act == "map_zoom_in") {
        map_.zoom = std::min(2.4, std::round((map_.zoom + 0.2) * 100.0) / 100.0);
        hu_->logger().log(nextTs(30), LogLevel::Debug, "NaviEngine", "map_zoom",
                          "zoom=" + std::to_string(map_.zoom));
        lastAlert_ = "地図ズームイン (" + std::to_string(static_cast<int>(std::lround(map_.zoom * 100))) + "%)";
    } else if (act == "map_zoom_out") {
        map_.zoom = std::max(0.6, std::round((map_.zoom - 0.2) * 100.0) / 100.0);
        hu_->logger().log(nextTs(30), LogLevel::Debug, "NaviEngine", "map_zoom",
                          "zoom=" + std::to_string(map_.zoom));
        lastAlert_ = "地図ズームアウト (" + std::to_string(static_cast<int>(std::lround(map_.zoom * 100))) + "%)";
    } else if (act == "map_pan") {
        const int dx = jsonGetInt(body, "dx").value_or(0);
        const int dy = jsonGetInt(body, "dy").value_or(0);
        map_.panX = std::max(-400, std::min(400, map_.panX + dx));
        map_.panY = std::max(-260, std::min(260, map_.panY + dy));
        map_.scrolling = jsonGetBool(body, "scrolling").value_or(dx != 0 || dy != 0);
        hu_->logger().log(nextTs(20), LogLevel::Debug, "HmiManager", "map_pan",
                          "panX=" + std::to_string(map_.panX) + " panY=" + std::to_string(map_.panY) +
                              " scrolling=" + std::string(map_.scrolling ? "true" : "false"));
        lastAlert_ = "地図スクロール中 (pan=" + std::to_string(map_.panX) + "," +
                     std::to_string(map_.panY) + ")";
    } else if (act == "map_recenter") {
        map_.panX = 0;
        map_.panY = 0;
        map_.scrolling = false;
        hu_->logger().log(nextTs(20), LogLevel::Info, "HmiManager", "map_recenter", "");
        lastAlert_ = "自車位置へ地図を中央復帰しました";
    } else if (act == "map_set_destination") {
        const int x = std::max(40, std::min(960, jsonGetInt(body, "x").value_or(860)));
        const int y = std::max(40, std::min(560, jsonGetInt(body, "y").value_or(290)));
        const std::string name = jsonGetString(body, "name")
                                     .value_or(jsonGetString(body, "destination").value_or("マップ指定地点"));
        map_.destX = x;
        map_.destY = y;
        map_.rerouting = false;
        hu_->navi().startGuidance(nextTs(), name);
        hu_->audio().requestFocus(nextTs(20), AudioStream::Navi);
        rebuildRoute(false);
        lastAlert_ = "目的地設定: " + name + " (" + std::to_string(x) + "," + std::to_string(y) +
                     ") 残" + std::to_string(map_.distM) + "m";
    } else if (act == "navi_step") {
        if (map_.routePoints.empty()) {
            rebuildRoute(false);
        }
        const bool wasInTunnel = inTunnel_;
        if (map_.routeStepIndex + 1 < map_.routePoints.size()) {
            ++map_.routeStepIndex;
            const auto& pt = map_.routePoints[map_.routeStepIndex];
            map_.vehicleGpsX = pt.x;
            map_.vehicleGpsY = pt.y;
        }
        if (hu_->vehicle().signals().vehicleSpeedKmh == 0) {
            hu_->vehicle().onVehicleSpeed(nextTs(10), 50);
        }

        const bool nowInTunnel = pointInRect(map_.vehicleGpsX, map_.vehicleGpsY, map_.tunnelZone);
        inTunnel_ = nowInTunnel;

        if (nowInTunnel) {
            if (!wasInTunnel) {
                hu_->vehicle().onAmbientLight(nextTs(20), 15);
                hu_->display().onAmbientLight(nextTs(20), 15);
            } else {
                hu_->display().onAmbientLight(nextTs(20), 15);
            }
            const GpsCoordinate phoneGps{0.0, 0.0, false};
            const GpsCoordinate vehGps{static_cast<double>(map_.vehicleGpsX),
                                       static_cast<double>(map_.vehicleGpsY), true};
            hu_->phoneLink().resolveGpsPosition(nextTs(20), phoneGps, vehGps);
            if (mode_ == Mode::Baseline) {
                // 票02: トンネル内でCarPlay表示座標(ego)が入口付近で固着し、実車両GPSのみ進む
                map_.gpsStalled = true;
            } else {
                // Guarded: 車両GPSフォールバックによりトンネル内でも滑らかに追従
                map_.egoX = map_.vehicleGpsX;
                map_.egoY = map_.vehicleGpsY;
                map_.gpsStalled = false;
            }
        } else {
            if (wasInTunnel) {
                hu_->vehicle().onAmbientLight(nextTs(20), 1000);
                hu_->display().onAmbientLight(nextTs(20), 1000);
                hu_->phoneLink().resolveGpsPosition(
                    nextTs(20),
                    {static_cast<double>(map_.vehicleGpsX), static_cast<double>(map_.vehicleGpsY), true},
                    {static_cast<double>(map_.vehicleGpsX), static_cast<double>(map_.vehicleGpsY), true});
            }
            const bool jumped = map_.gpsStalled;
            map_.egoX = map_.vehicleGpsX;
            map_.egoY = map_.vehicleGpsY;
            map_.gpsStalled = false;
            if (jumped) {
                hu_->logger().log(nextTs(10), LogLevel::Warn, "PhoneLink", "gps_exit_jump",
                                  "x=" + std::to_string(map_.egoX) + " y=" + std::to_string(map_.egoY));
            }
        }

        if (pointInRect(map_.vehicleGpsX, map_.vehicleGpsY, map_.congestionZone)) {
            const int beforeReroute = hu_->navi().rerouteCount();
            hu_->navi().onTrafficUpdate(nextTs(50), ++map_.trafficPacketSeq,
                                        hu_->audio().isPlaying(AudioStream::Navi));
            map_.rerouting = (hu_->navi().rerouteCount() > beforeReroute);
        } else {
            map_.rerouting = false;
        }

        updateNavigationMetrics();
        hu_->navi().onPosition(nextTs(30), static_cast<double>(map_.distM));
        updateNavigationMetrics();

        if (map_.gpsStalled) {
            lastAlert_ = "トンネル走行中: Baseline GPS固着 (表示=" + std::to_string(map_.egoX) +
                         ", 実車両GPS=" + std::to_string(map_.vehicleGpsX) + ")";
        } else if (map_.distM <= map_.arrivalRadiusM) {
            lastAlert_ = "50m到着判定圏内 (残" + std::to_string(map_.distM) + "m / 到着回数=" +
                         std::to_string(hu_->navi().arrivalEvents()) + ")";
        } else {
            lastAlert_ = "走行ステップ進行: (" + std::to_string(map_.egoX) + "," +
                         std::to_string(map_.egoY) + ") 残" + std::to_string(map_.distM) + "m";
        }
    } else if (act == "navi_reroute") {
        hu_->navi().onTrafficUpdate(nextTs(50), ++map_.trafficPacketSeq,
                                    hu_->audio().isPlaying(AudioStream::Navi));
        map_.rerouting = true;
        rebuildRoute(true);
        lastAlert_ = "手動再探索完了: 渋滞回避ルートを再計算 (回数=" +
                     std::to_string(hu_->navi().rerouteCount()) + ")";
    } else if (act == "incoming_call") {
        hu_->phone().onIncomingCall(nextTs());
        hu_->hmi().onIncomingCallOverlay(nextTs(20), true);
        lastAlert_ = "着信イベントを注入しました";
    } else if (act == "answer_call") {
        hu_->phone().answerCall(nextTs());
        hu_->hmi().onIncomingCallOverlay(nextTs(20), false);
        lastAlert_ = "通話応答しました";
    } else if (act == "reject_call") {
        hu_->phone().rejectCall(nextTs());
        hu_->hmi().onIncomingCallOverlay(nextTs(20), false);
        lastAlert_ = hu_->phone().a2dp().latencyMs >= 1000
                         ? "着信拒否後 A2DP 約1秒遅延・音飛び発生"
                         : "着信拒否・A2DP バッファ再同期完了";
    } else if (act == "end_call") {
        hu_->phone().endCall(nextTs());
        hu_->hmi().onIncomingCallOverlay(nextTs(20), false);
        lastAlert_ = "通話を終了しました";
    } else if (act == "a2dp_play") {
        hu_->phone().startA2dpPlayback(nextTs());
        lastAlert_ = "Bluetooth A2DP 音楽再生を開始しました";
    } else if (act == "navi_voice") {
        hu_->audio().requestFocus(nextTs(), AudioStream::Navi);
        lastAlert_ = hu_->audio().isPlaying(AudioStream::Navi)
                         ? "ナビ音声案内を再生中"
                         : "高優先音声によりナビ案内を抑止中";
    } else if (act == "warning_chime") {
        hu_->audio().requestFocus(nextTs(), AudioStream::Warning);
        lastAlert_ = "障害物接近 警告音を鳴動中";
    } else if (act == "warning_clear") {
        hu_->audio().releaseFocus(nextTs(), AudioStream::Warning);
        lastAlert_ = "警告音を解除しました";
    } else if (act == "bt_reconnect") {
        std::string dev = hu_->phone().reconnect(nextTs());
        lastAlert_ = "Bluetooth 再接続先: " + dev;
    } else if (act == "usb_insert") {
        UsbMediaDevice usb{"USB-001", {"track01", "track02", "track03"}};
        hu_->media().insertUsb(nextTs(), usb);
        lastAlert_ = "USB 挿入: " + hu_->media().position().trackId + " @" +
                     std::to_string(hu_->media().position().offsetSec) + "s";
    } else if (act == "usb_advance") {
        if (!hu_->media().mounted()) {
            UsbMediaDevice usb{"USB-001", {"track01", "track02", "track03"}};
            hu_->media().insertUsb(nextTs(), usb);
        }
        hu_->media().advancePlayback(nextTs(), "track02", 95);
        lastAlert_ = "USB 再生位置を track02 / 95秒へ進行・保存";
    } else if (act == "usb_remove") {
        hu_->media().removeUsb(nextTs());
        lastAlert_ = "USB を抜去しました";
    } else if (act == "vol_up") {
        int delta = hu_->vehicle().onSteeringSwitch(nextTs(), SteeringSwitch::VolumeUp);
        volume_ = std::max(0, std::min(30, volume_ + delta));
        lastAlert_ = delta > 0 ? "ステアリング音量＋ (+1)" : "ステアリング音量＋ → 転記ミスで音量低下 (-1)";
    } else if (act == "vol_down") {
        int delta = hu_->vehicle().onSteeringSwitch(nextTs(), SteeringSwitch::VolumeDown);
        volume_ = std::max(0, std::min(30, volume_ + delta));
        lastAlert_ = delta < 0 ? "ステアリング音量− (-1)" : "ステアリング音量− → 転記ミスで音量上昇 (+1)";
    } else if (act == "speed_set") {
        int clamped = std::max(0, std::min(200, val));
        hu_->vehicle().onVehicleSpeed(nextTs(), static_cast<uint8_t>(clamped));
        if (clamped == 0) hu_->profiles().onVehicleStopped(nextTs(20));
        lastAlert_ = "車速 CAN 受信: " + std::to_string(clamped) + " km/h";
    } else if (act == "speed_0xff") {
        hu_->vehicle().onVehicleSpeed(nextTs(), VehicleIf::kSpeedInvalid);
        lastAlert_ = "車速 0xFF 無効値を注入 (driving=" +
                     std::string(hu_->store().driving ? "true" : "false") + ")";
    } else if (act == "gear_p") {
        hu_->vehicle().onGearPosition(nextTs(), static_cast<uint8_t>(Gear::Park));
        hu_->hmi().onReverseChanged(nextTs(20), false, cameraVideoReady_);
        hu_->display().onReverseVideoState(nextTs(20), false, cameraVideoReady_, 0);
        lastAlert_ = "ギア P へ変更";
    } else if (act == "gear_d") {
        hu_->vehicle().onGearPosition(nextTs(), static_cast<uint8_t>(Gear::Drive));
        hu_->hmi().onReverseChanged(nextTs(20), false, cameraVideoReady_);
        hu_->display().onReverseVideoState(nextTs(20), false, cameraVideoReady_, 0);
        lastAlert_ = "ギア D へ変更";
    } else if (act == "gear_r") {
        hu_->vehicle().onGearPosition(nextTs(), static_cast<uint8_t>(Gear::Reverse));
        hu_->hmi().onReverseChanged(nextTs(20), true, cameraVideoReady_);
        hu_->display().onReverseVideoState(nextTs(20), true, cameraVideoReady_, cameraVideoReady_ ? 50 : 2000);
        lastGuideline_ = hu_->overlay().computeGuideline(nextTs(10), lastSteerDeg_);
        lastAlert_ = "ギア R (リアカメラ表示要求)";
    } else if (act == "gear_can_timeout") {
        hu_->vehicle().tick(nextTs(2500));
        hu_->hmi().onReverseChanged(nextTs(20), hu_->store().reverseGear, cameraVideoReady_);
        lastAlert_ = hu_->store().reverseGear
                         ? "GearPosition CAN途絶2.5秒: リバース表示が残存"
                         : "GearPosition CAN途絶2.5秒: タイムアウト検知でリバース解除";
    } else if (act == "steer_set") {
        lastSteerDeg_ = static_cast<int16_t>(std::max(-540, std::min(540, val)));
        hu_->vehicle().onSteeringAngle(nextTs(), lastSteerDeg_);
        lastGuideline_ = hu_->overlay().computeGuideline(nextTs(10), lastSteerDeg_);
        lastAlert_ = "舵角 " + std::to_string(lastSteerDeg_) + "° → ガイド中心X=" +
                     std::to_string(lastGuideline_.centerX);
    } else if (act == "steer_invalid") {
        hu_->vehicle().onSteeringAngle(nextTs(), VehicleIf::kSteerInvalid);
        lastGuideline_ = hu_->overlay().computeGuideline(nextTs(10), CameraOverlay::kSteerInvalid);
        lastAlert_ = "舵角 0x7FFF 無効値を注入";
    } else if (act == "camera_video_delay") {
        cameraVideoReady_ = false;
        hu_->hmi().onReverseChanged(nextTs(), hu_->store().reverseGear, false);
        hu_->display().onReverseVideoState(nextTs(20), hu_->store().reverseGear, false, 2000);
        lastAlert_ = "バックカメラ映像2秒遅延/途絶を注入";
    } else if (act == "camera_video_ready") {
        cameraVideoReady_ = true;
        hu_->hmi().onReverseChanged(nextTs(), hu_->store().reverseGear, true);
        hu_->display().onReverseVideoState(nextTs(20), hu_->store().reverseGear, true, 50);
        lastAlert_ = "バックカメラ映像到着";
    } else if (act == "tunnel_enter") {
        inTunnel_ = true;
        map_.vehicleGpsX = 460;
        map_.vehicleGpsY = 290;
        if (mode_ == Mode::Baseline) {
            map_.egoX = 340;
            map_.egoY = 290;
            map_.gpsStalled = true;
        } else {
            map_.egoX = 460;
            map_.egoY = 290;
            map_.gpsStalled = false;
        }
        hu_->vehicle().onAmbientLight(nextTs(), 15);
        hu_->display().onAmbientLight(nextTs(20), 15);
        if (hu_->phoneLink().protocol() == PhoneLinkProtocol::None) {
            hu_->phoneLink().connect(nextTs(10), PhoneLinkProtocol::CarPlay);
        }
        hu_->phoneLink().resolveGpsPosition(nextTs(20), {0, 0, false}, {460.0, 290.0, true});
        updateNavigationMetrics();
        lastAlert_ = "トンネル進入: 照度15lux / GPS=" + hu_->phoneLink().lastGpsSource();
    } else if (act == "tunnel_exit") {
        inTunnel_ = false;
        map_.vehicleGpsX = 590;
        map_.vehicleGpsY = 290;
        map_.egoX = 590;
        map_.egoY = 290;
        map_.gpsStalled = false;
        hu_->vehicle().onAmbientLight(nextTs(), 1000);
        hu_->display().onAmbientLight(nextTs(20), 1000);
        hu_->phoneLink().resolveGpsPosition(nextTs(20), {590.0, 290.0, true}, {590.0, 290.0, true});
        updateNavigationMetrics();
        lastAlert_ = "トンネル脱出: 照度1000lux / 輝度=" + std::to_string(hu_->display().brightness());
    } else if (act == "ign_off") {
        hu_->vehicle().onIgnitionState(nextTs(), false);
        lastAlert_ = hu_->vehicle().shouldSleepNow() ? "IGN OFF: スリープ遷移を開始"
                                                     : "IGN OFF: 通話/OTA中のためスリープ延期";
    } else if (act == "ign_on") {
        hu_->vehicle().onIgnitionState(nextTs(), true);
        hu_->hmi().onIgnOn(nextTs(20), "Navi");
        lastAlert_ = hu_->hmi().homeFlashedOnBoot() ? "IGN ON: ホーム画面が一瞬(300ms)表示後に復帰"
                                                    : "IGN ON: 前回画面へ直接復帰";
    } else if (act == "low_voltage_crank") {
        hu_->config().updateVolatileCache(nextTs(), "2026-01-01T10:30:00Z", {"FM80.0", "FM81.3", "AM954"});
        hu_->vehicle().onLowVoltage(nextTs(20), true);
        hu_->config().onLowVoltageWarning(nextTs(20));
        hu_->config().loadOnColdBoot(nextTs(100), hu_->config().flashData().schemaVersion);
        lastAlert_ = "低電圧クランキング・コールドブート実行 (プリセット=" +
                     std::to_string(hu_->config().flashData().radioPresets.size()) + "件)";
    } else if (act == "ota_start") {
        hu_->ota().startUpdate(nextTs(), "v2.2.0");
        lastAlert_ = "OTA 更新 (v2.2.0) 適用開始";
    } else if (act == "ota_power_cut") {
        hu_->ota().onPowerCutDuringApply(nextTs());
        lastAlert_ = "OTA 適用中に電源遮断発生";
    } else if (act == "ota_reboot") {
        auto st = hu_->ota().rebootAfterUpdate(nextTs());
        lastBootState_ = st == OtaBootState::NormalBoot ? "NormalBoot"
                         : st == OtaBootState::RolledBack ? "RolledBack"
                                                          : "BootFailure";
        lastAlert_ = "OTA後再起動結果: " + lastBootState_;
    } else if (act == "ota_complete") {
        hu_->config().saveFlash({2, {"BT-DRV"}, {"Tokyo"}, "2026-01-01T09:00:00Z", {"FM80.0"}});
        hu_->ota().startUpdate(nextTs(), "v2.2.0");
        hu_->ota().completeUpdate(nextTs(200), 3);
        lastAlert_ = "OTA 完了・設定移行後 登録機器=" +
                     std::to_string(hu_->config().flashData().pairedDevices.size());
    } else if (act == "profile_key_switch") {
        bool switched = hu_->profiles().onKeyDetected(nextTs(), 2);
        if (switched) volume_ = hu_->profiles().activeProfile().volumeLevel;
        lastAlert_ = switched ? "別キー検知によりプロファイル切替を実行"
                              : "走行中のためプロファイル切替を保留";
    } else if (act == "voice_low_conf") {
        auto out = hu_->voice().onRecognized(nextTs(), {"Osaka Castle (誤認識候補)", 0.68, true});
        lastAlert_ = out == VoiceOutcome::ConfirmationPending
                         ? "音声認識: 確認ダイアログ表示中（即実行を抑止）"
                         : "音声認識: 確認なしで目的地を即変更";
    } else if (act == "voice_confirm") {
        hu_->voice().confirmPending(nextTs(), true);
        lastAlert_ = "音声認識候補を承認し目的地を更新";
    } else if (act == "voice_cancel") {
        hu_->voice().confirmPending(nextTs(), false);
        lastAlert_ = "音声認識候補をキャンセル";
    } else if (act == "navi_start") {
        hu_->navi().startGuidance(nextTs(), "Tokyo Station");
        rebuildRoute(false);
        lastAlert_ = "ナビ案内開始: Tokyo Station";
    } else if (act == "navi_near_50m") {
        if (!hu_->navi().guidanceActive()) hu_->navi().startGuidance(nextTs(), "Parking Lot");
        map_.vehicleGpsX = map_.destX - 48;
        map_.vehicleGpsY = map_.destY;
        map_.egoX = map_.vehicleGpsX;
        map_.egoY = map_.vehicleGpsY;
        hu_->navi().onPosition(nextTs(50), 48.0);
        hu_->navi().onPosition(nextTs(50), 53.0);
        hu_->navi().onPosition(nextTs(50), 47.0);
        updateNavigationMetrics();
        lastAlert_ = "目的地50m付近を往復 (到着イベント=" + std::to_string(hu_->navi().arrivalEvents()) +
                     ", 再探索=" + std::to_string(hu_->navi().rerouteCount()) + ")";
    } else if (act == "navi_traffic_burst") {
        if (!hu_->navi().guidanceActive()) hu_->navi().startGuidance(nextTs(), "Highway");
        for (int i = 1; i <= 80; ++i) {
            hu_->navi().onTrafficUpdate(nextTs(200), ++map_.trafficPacketSeq, true);
        }
        map_.rerouting = true;
        updateNavigationMetrics();
        lastAlert_ = "交通情報・経路更新80回連続注入 (キャッシュ=" +
                     std::to_string(hu_->navi().routeCacheSize()) + ", 案内中断=" +
                     std::to_string(hu_->navi().interruptedPrompts()) + ")";
    } else if (act == "touch_settings_locked") {
        map_.scrolling = true;
        hu_->store().storeLocked = true;
        bool responsive = hu_->hmi().onTouchMenuOpen(nextTs(), ScreenId::Settings);
        hu_->store().storeLocked = false;
        lastAlert_ = responsive ? "設定メニュー開放 (応答 40ms)"
                                : "共有ストア競合でタッチ無反応 (5000ms フリーズ)";
    } else if (act == "touch_home") {
        hu_->hmi().onTouchMenuOpen(nextTs(), ScreenId::Home);
        lastAlert_ = "ホーム画面へ遷移";
    } else if (act == "aa_connect") {
        hu_->phoneLink().connect(nextTs(), PhoneLinkProtocol::AndroidAuto);
        hu_->hmi().onTouchMenuOpen(nextTs(20), ScreenId::PhoneLink);
        lastAlert_ = "Android Auto 接続確立";
    } else if (act == "aa_replug") {
        if (hu_->phoneLink().protocol() != PhoneLinkProtocol::AndroidAuto) {
            hu_->phoneLink().connect(nextTs(), PhoneLinkProtocol::AndroidAuto);
        }
        hu_->phoneLink().onCableUnplug(nextTs(50));
        hu_->phoneLink().onCableReplug(nextTs(100));
        lastAlert_ = hu_->phoneLink().blackScreenStuck()
                         ? "Android Auto 抜挿後: 黒画面フリーズ"
                         : "Android Auto 抜挿後: セッション自動再確立";
    } else if (act == "carplay_connect") {
        hu_->phoneLink().connect(nextTs(), PhoneLinkProtocol::CarPlay);
        hu_->hmi().onTouchMenuOpen(nextTs(20), ScreenId::PhoneLink);
        lastAlert_ = "CarPlay 接続確立";
    } else {
        ok = false;
        err = "unknown action: " + act;
        return "";
    }

    return stateJson();
}

std::string IviController::handleScenario(const std::string& body, bool& ok, std::string& err) {
    auto idOpt = jsonGetString(body, "id");
    if (!idOpt.has_value()) {
        ok = false;
        err = "missing scenario id (01..25)";
        return "";
    }
    std::string id = *idOpt;
    if (id.size() == 1 && std::isdigit(static_cast<unsigned char>(id[0]))) {
        id = "0" + id;
    }

    reset(mode_);
    activeScenario_ = id;
    ok = true;

    if (id == "01") {
        hu_->audio().requestFocus(nextTs(), AudioStream::Media);
        hu_->phone().onIncomingCall(nextTs());
        hu_->phone().answerCall(nextTs());
        hu_->audio().requestFocus(nextTs(), AudioStream::Navi);
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票01] 通話中にナビ音声が重なり両方再生中"
                         : "[票01] 通話優先によりナビ音声を抑止";
    } else if (id == "02") {
        hu_->phoneLink().connect(nextTs(), PhoneLinkProtocol::CarPlay);
        hu_->hmi().onTouchMenuOpen(nextTs(20), ScreenId::Navi);
        inTunnel_ = true;
        map_.vehicleGpsX = 485;
        map_.vehicleGpsY = 290;
        if (mode_ == Mode::Baseline) {
            map_.egoX = 345;
            map_.egoY = 290;
            map_.gpsStalled = true;
        } else {
            map_.egoX = 485;
            map_.egoY = 290;
            map_.gpsStalled = false;
        }
        hu_->phoneLink().resolveGpsPosition(nextTs(), {0, 0, false}, {485.0, 290.0, true});
        updateNavigationMetrics();
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票02] トンネル内CarPlay: 自車表示が入口で停止、実車両GPSのみ前進"
                         : "[票02] トンネル内CarPlay: 車両GPSへフォールバックし正常追従";
    } else if (id == "03") {
        hu_->navi().startGuidance(nextTs(), "Large Parking");
        map_.vehicleGpsX = map_.destX - 48;
        map_.vehicleGpsY = map_.destY;
        map_.egoX = map_.vehicleGpsX;
        map_.egoY = map_.vehicleGpsY;
        hu_->navi().onPosition(nextTs(), 48.0);
        hu_->navi().onPosition(nextTs(), 52.0);
        hu_->navi().onPosition(nextTs(), 49.0);
        updateNavigationMetrics();
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票03] 50m付近往復で到着終了と再探索を反復"
                         : "[票03] ヒステリシスにより50m付近での反復を防止";
    } else if (id == "04") {
        UsbMediaDevice usb{"USB-001", {"track01", "track02", "track03"}};
        hu_->media().insertUsb(nextTs(), usb);
        hu_->media().advancePlayback(nextTs(), "track02", 125);
        hu_->media().removeUsb(nextTs());
        hu_->media().insertUsb(nextTs(), usb);
        hu_->hmi().onTouchMenuOpen(nextTs(20), ScreenId::Media);
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票04] USB再挿入後: 同一性未判定で先頭曲(track01)へリセット"
                         : "[票04] USB再挿入後: 前回位置(track02/125s)から再開";
    } else if (id == "05") {
        std::string dev = hu_->phone().reconnect(nextTs());
        hu_->hmi().onTouchMenuOpen(nextTs(20), ScreenId::Phone);
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票05] BT再接続: 運転者端末があるのに後席端末(" + dev + ")へ接続"
                         : "[票05] BT再接続: 運転者端末(" + dev + ")を優先接続";
    } else if (id == "06") {
        hu_->vehicle().onVehicleSpeed(nextTs(), 60);
        hu_->voice().onRecognized(nextTs(), {"Similar City (誤認識)", 0.65, true});
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票06] 走行中の音声誤認識を確認なしで即目的地変更"
                         : "[票06] 走行中・低確度のため確認ダイアログで保留";
    } else if (id == "07") {
        hu_->display().onAmbientLight(nextTs(), 1000);
        inTunnel_ = true;
        map_.vehicleGpsX = 440;
        map_.egoX = 440;
        hu_->display().onAmbientLight(nextTs(500), 10);
        updateNavigationMetrics();
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票07] 連続トンネルで輝度が100→10へ即時急変"
                         : "[票07] 変化速度制限＋最低輝度15で滑らかに調整 (現在=" +
                               std::to_string(hu_->display().brightness()) + ")";
    } else if (id == "08") {
        cameraVideoReady_ = false;
        hu_->vehicle().onGearPosition(nextTs(), static_cast<uint8_t>(Gear::Reverse));
        hu_->hmi().onReverseChanged(nextTs(20), true, false);
        hu_->display().onReverseVideoState(nextTs(20), true, false, 2000);
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票08] リバース後2秒間、前画面が残留"
                         : "[票08] 映像待機中は専用フォールバック画面へ即時遷移";
    } else if (id == "09") {
        hu_->config().saveFlash({2, {"BT-DRV", "BT-FAM"}, {"Tokyo", "Osaka"}, "2026-01-01T09:00:00Z", {"FM80.0"}});
        hu_->ota().startUpdate(nextTs(), "v2.2.0");
        hu_->ota().completeUpdate(nextTs(200), 3);
        hu_->hmi().onTouchMenuOpen(nextTs(20), ScreenId::Settings);
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票09] OTA後スキーマ不一致で登録機器・目的地履歴が初期化"
                         : "[票09] OTA後スキーマv2→v3移行で登録機器・履歴を保持";
    } else if (id == "10") {
        hu_->phone().onIncomingCall(nextTs());
        hu_->phone().answerCall(nextTs());
        hu_->vehicle().onIgnitionState(nextTs(), false);
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票10] 通話中IGN OFFで即スリープ遷移し通話切断"
                         : "[票10] 通話中のためIGN OFFスリープを延期し通話維持";
    } else if (id == "11") {
        hu_->navi().startGuidance(nextTs(), "Congested Route");
        hu_->audio().requestFocus(nextTs(), AudioStream::Navi);
        map_.vehicleGpsX = 640;
        map_.egoX = 640;
        for (int i = 1; i <= 10; ++i) {
            hu_->navi().onTrafficUpdate(nextTs(1000), ++map_.trafficPacketSeq, true);
        }
        map_.rerouting = (mode_ == Mode::Baseline);
        updateNavigationMetrics();
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票11] 交通情報受信ごとに再探索し音声案内が10回中断"
                         : "[票11] 音声案内中の再探索を抑制し中断0回を維持";
    } else if (id == "12") {
        hu_->vehicle().onGearPosition(nextTs(), static_cast<uint8_t>(Gear::Reverse));
        hu_->hmi().onReverseChanged(nextTs(20), true, true);
        hu_->hmi().onIncomingCallOverlay(nextTs(20), true);
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票12] リバース中に着信画面がカメラ表示を上書き"
                         : "[票12] リバースカメラ最優先により着信画面割り込みを抑止";
    } else if (id == "13") {
        int d = hu_->vehicle().onSteeringSwitch(nextTs(), SteeringSwitch::VolumeUp);
        volume_ = std::max(0, std::min(30, volume_ + d));
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票13] 音量＋押下→転記ミスで音量が低下 (" + std::to_string(volume_) + ")"
                         : "[票13] 音量＋押下→正常に音量が上昇 (" + std::to_string(volume_) + ")";
    } else if (id == "14") {
        hu_->vehicle().onVehicleSpeed(nextTs(), 0);
        hu_->vehicle().onVehicleSpeed(nextTs(100), VehicleIf::kSpeedInvalid);
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票14] 停車中車速0xFFで走行判定が不定"
                         : "[票14] 車速0xFF無効値を安全側(driving=true)へフェイルセーフ";
    } else if (id == "15") {
        hu_->hmi().onIgnOn(nextTs(), "Navi");
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票15] IGN ON直後にホーム画面が300ms一瞬表示"
                         : "[票15] IGN ON時に前回画面(Navi)へ直接復帰";
    } else if (id == "16") {
        hu_->phoneLink().connect(nextTs(), PhoneLinkProtocol::AndroidAuto);
        hu_->hmi().onTouchMenuOpen(nextTs(20), ScreenId::PhoneLink);
        hu_->phoneLink().onCableUnplug(nextTs(50));
        hu_->phoneLink().onCableReplug(nextTs(100));
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票16] Android Autoケーブル抜挿後、黒画面のまま固着"
                         : "[票16] Android Autoケーブル抜挿後、セッション自動再確立";
    } else if (id == "17") {
        hu_->vehicle().onGearPosition(nextTs(), static_cast<uint8_t>(Gear::Reverse));
        hu_->hmi().onReverseChanged(nextTs(20), true, true);
        hu_->vehicle().tick(nextTs(2500));
        hu_->hmi().onReverseChanged(nextTs(20), hu_->store().reverseGear, true);
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票17] GearPosition CAN2.5秒途絶: リバース表示から戻れない"
                         : "[票17] GearPosition CANタイムアウト検知でリバース安全解除";
    } else if (id == "18") {
        map_.scrolling = true;
        hu_->store().storeLocked = true;
        hu_->hmi().onTouchMenuOpen(nextTs(), ScreenId::Settings);
        hu_->store().storeLocked = false;
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票18] 地図スクロール中設定操作で5000msタッチ無反応"
                         : "[票18] 非同期参照により40msで設定画面へ遷移";
    } else if (id == "19") {
        hu_->audio().requestFocus(nextTs(), AudioStream::Warning);
        hu_->audio().requestFocus(nextTs(), AudioStream::Navi);
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票19] ナビ案内割り込みで障害物警告音が途切れ"
                         : "[票19] 警告音最優先によりナビ割り込みを抑止";
    } else if (id == "20") {
        hu_->ota().startUpdate(nextTs(), "v2.2.0");
        hu_->ota().onPowerCutDuringApply(nextTs(100));
        auto st = hu_->ota().rebootAfterUpdate(nextTs(200));
        lastBootState_ = st == OtaBootState::RolledBack ? "RolledBack" : "BootFailure";
        hu_->hmi().onTouchMenuOpen(nextTs(20), ScreenId::Settings);
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票20] OTA適用中電源遮断→ロールバックせず起動不能"
                         : "[票20] OTA適用中電源遮断→整合検証でv2.1.0へ安全ロールバック";
    } else if (id == "21") {
        hu_->vehicle().onVehicleSpeed(nextTs(), 65);
        bool sw = hu_->profiles().onKeyDetected(nextTs(), 2);
        if (sw) volume_ = hu_->profiles().activeProfile().volumeLevel;
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票21] 走行中に別キー検知でプロファイル急変(シート/音量変更)"
                         : "[票21] 走行中ガードによりプロファイル切替を停車まで保留";
    } else if (id == "22") {
        hu_->config().updateVolatileCache(nextTs(), "2026-01-01T11:45:00Z", {"FM80.0", "FM81.3", "AM954"});
        hu_->vehicle().onLowVoltage(nextTs(20), true);
        hu_->config().onLowVoltageWarning(nextTs(20));
        hu_->config().loadOnColdBoot(nextTs(100), 3);
        hu_->hmi().onTouchMenuOpen(nextTs(20), ScreenId::Settings);
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票22] 低電圧リセット後、未退避の時計・ラジオプリセットが消失"
                         : "[票22] 低電圧検知時の即時退避により時計・プリセットを保持";
    } else if (id == "23") {
        hu_->navi().startGuidance(nextTs(), "Long Trip 6h");
        for (int i = 1; i <= 100; ++i) {
            hu_->navi().onTrafficUpdate(nextTs(500), ++map_.trafficPacketSeq, false);
        }
        updateNavigationMetrics();
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票23] 長時間経路更新でキャッシュ未解放(100件/" +
                               std::to_string(hu_->navi().allocatedBytes()) + "B)"
                         : "[票23] キャッシュ上限64件で解放しメモリ使用量を安定維持";
    } else if (id == "24") {
        hu_->vehicle().onGearPosition(nextTs(), static_cast<uint8_t>(Gear::Reverse));
        hu_->hmi().onReverseChanged(nextTs(20), true, true);
        lastSteerDeg_ = 120;
        hu_->vehicle().onSteeringAngle(nextTs(), lastSteerDeg_);
        lastGuideline_ = hu_->overlay().computeGuideline(nextTs(10), lastSteerDeg_);
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票24] 右舵角+120°なのにガイド線が左(X=" +
                               std::to_string(lastGuideline_.centerX) + ")へ反転ズレ"
                         : "[票24] 右舵角+120°に追従しガイド線が右(X=" +
                               std::to_string(lastGuideline_.centerX) + ")へ正常表示";
    } else if (id == "25") {
        hu_->phone().startA2dpPlayback(nextTs());
        hu_->phone().onIncomingCall(nextTs(50));
        hu_->phone().rejectCall(nextTs(50));
        hu_->hmi().onTouchMenuOpen(nextTs(20), ScreenId::Media);
        lastAlert_ = (mode_ == Mode::Baseline)
                         ? "[票25] 着信拒否後A2DPバッファ未再同期(遅延1050ms/音飛び12)"
                         : "[票25] 着信拒否後A2DPバッファ再同期(遅延85ms/音飛び0)";
    } else {
        ok = false;
        err = "scenario id must be 01..25";
        return "";
    }

    return stateJson();
}

}  // namespace ivi
