#pragma once

#include <cstdint>
#include <string>
#include "ivi_types.hpp"

namespace ivi {

enum class PhoneLinkProtocol {
    None,
    CarPlay,
    AndroidAuto,
};

struct GpsCoordinate {
    double lat = 0.0;
    double lon = 0.0;
    bool valid = false;
};

class PhoneLink {
public:
    static constexpr uint64_t kReconnectTimeoutMs = 5000;

    PhoneLink(Mode mode, Logger& logger);

    void connect(uint64_t tsMs, PhoneLinkProtocol proto);
    void onCableUnplug(uint64_t tsMs);
    void onCableReplug(uint64_t tsMs);
    void tick(uint64_t nowMs);

    // トンネル内などスマホGPS途絶時の測位ソース選択
    GpsCoordinate resolveGpsPosition(uint64_t tsMs, const GpsCoordinate& phoneGps,
                                     const GpsCoordinate& vehicleGps);

    bool sessionActive() const { return sessionActive_; }
    bool blackScreenStuck() const { return blackScreenStuck_; }
    PhoneLinkProtocol protocol() const { return protocol_; }
    const std::string& lastGpsSource() const { return lastGpsSource_; }

private:
    Mode mode_;
    Logger& logger_;
    PhoneLinkProtocol protocol_ = PhoneLinkProtocol::None;
    bool sessionActive_ = false;
    bool awaitingReconnect_ = false;
    bool blackScreenStuck_ = false;
    uint64_t replugStartedMs_ = 0;
    GpsCoordinate lastCoord_{};
    std::string lastGpsSource_ = "none";
};

}  // namespace ivi
