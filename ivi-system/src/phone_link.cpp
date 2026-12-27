#include "phone_link.hpp"

namespace ivi {

PhoneLink::PhoneLink(Mode mode, Logger& logger)
    : mode_(mode), logger_(logger) {}

void PhoneLink::connect(uint64_t tsMs, PhoneLinkProtocol proto) {
    protocol_ = proto;
    sessionActive_ = (proto != PhoneLinkProtocol::None);
    awaitingReconnect_ = false;
    blackScreenStuck_ = false;
    logger_.log(tsMs, LogLevel::Info, "PhoneLink", "connected",
                proto == PhoneLinkProtocol::CarPlay ? "proto=CarPlay" : "proto=AndroidAuto");
}

void PhoneLink::onCableUnplug(uint64_t tsMs) {
    sessionActive_ = false;
    awaitingReconnect_ = true;
    logger_.log(tsMs, LogLevel::Info, "PhoneLink", "cable_unplugged", "");
}

void PhoneLink::onCableReplug(uint64_t tsMs) {
    replugStartedMs_ = tsMs;
    if (mode_ == Mode::Baseline) {
        // 票16相当: 再接続時のセッション破棄・再初期化がなく黒画面で固まる
        sessionActive_ = false;
        blackScreenStuck_ = true;
        logger_.log(tsMs, LogLevel::Warn, "PhoneLink", "replug_black_screen_stuck", "");
        return;
    }
    // Guarded: 旧セッションを破棄して再確立
    sessionActive_ = true;
    awaitingReconnect_ = false;
    blackScreenStuck_ = false;
    logger_.log(tsMs, LogLevel::Info, "PhoneLink", "replug_session_reestablished", "");
}

void PhoneLink::tick(uint64_t nowMs) {
    if (awaitingReconnect_ && mode_ == Mode::Guarded &&
        nowMs > replugStartedMs_ + kReconnectTimeoutMs) {
        awaitingReconnect_ = false;
        blackScreenStuck_ = false;
        protocol_ = PhoneLinkProtocol::None;
        logger_.log(nowMs, LogLevel::Warn, "PhoneLink", "reconnect_timeout_fallback_home", "");
    }
}

GpsCoordinate PhoneLink::resolveGpsPosition(uint64_t tsMs, const GpsCoordinate& phoneGps,
                                            const GpsCoordinate& vehicleGps) {
    if (phoneGps.valid) {
        lastCoord_ = phoneGps;
        lastGpsSource_ = "phone";
        logger_.log(tsMs, LogLevel::Debug, "PhoneLink", "gps_update", "src=phone");
        return lastCoord_;
    }
    if (mode_ == Mode::Guarded && vehicleGps.valid) {
        // 票02対策: トンネル内等でスマホGPS途絶時は車両GPSへフォールバック
        lastCoord_ = vehicleGps;
        lastGpsSource_ = "vehicle";
        logger_.log(tsMs, LogLevel::Info, "PhoneLink", "gps_fallback_vehicle", "src=vehicle");
        return lastCoord_;
    }
    // Baseline: スマホGPS途絶時に車両GPSを使えず座標が停止
    lastGpsSource_ = "stale";
    logger_.log(tsMs, LogLevel::Warn, "PhoneLink", "gps_stale", "src=stale");
    return lastCoord_;
}

}  // namespace ivi
