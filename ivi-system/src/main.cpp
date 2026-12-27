#include <iostream>
#include <string>
#include <vector>

#include "ivi_head_unit.hpp"

namespace {

void runDemo(ivi::Mode mode) {
    const std::string modeLabel = (mode == ivi::Mode::Guarded) ? "Guarded" : "Baseline(v2.1.0)";
    std::cout << "=== IVI Head Unit IVI-HU01 Simulator [" << modeLabel << "] ===\n";

    ivi::IviHeadUnit hu(mode, &std::cout);

    // 1. 起動・復帰画面 & プロファイル登録 (票15・票21)
    hu.hmi().onIgnOn(100, "Navi");
    hu.profiles().registerProfile({2, "DriverB", 70, 5, 22});

    // 2. USBメディア再生・抜挿再開 (票04)
    ivi::UsbMediaDevice usb{"USB-001", {"track01", "track02", "track03"}};
    hu.media().insertUsb(200, usb);
    hu.media().advancePlayback(300, "track02", 95);
    hu.media().removeUsb(400);
    hu.media().insertUsb(500, usb);

    // 3. Bluetooth複数台接続・通話・音声調停・着信拒否A2DP復帰 (票01・票05・票19・票25)
    hu.phone().registerDevice({"BT-FAM", "FamilyPhone", false, true, true});
    hu.phone().registerDevice({"BT-DRV", "DriverPhone", true, false, true});
    hu.phone().reconnect(600);
    hu.phone().startA2dpPlayback(700);
    hu.phone().onIncomingCall(800);
    hu.audio().requestFocus(850, ivi::AudioStream::Navi);
    hu.phone().rejectCall(900);
    hu.audio().requestFocus(950, ivi::AudioStream::Warning);
    hu.audio().requestFocus(980, ivi::AudioStream::Navi);
    hu.audio().releaseFocus(1050, ivi::AudioStream::Warning);

    // 4. 走行中CAN・車速0xFF・音声認識・プロファイル切替・ステアリングスイッチ (票06・票13・票14・票21)
    hu.vehicle().onVehicleSpeed(1100, 45);
    hu.voice().onRecognized(1150, {"Osaka Castle", 0.72, true});
    hu.profiles().onKeyDetected(1200, 2);
    hu.vehicle().onSteeringSwitch(1250, ivi::SteeringSwitch::VolumeUp);
    hu.vehicle().onVehicleSpeed(1300, ivi::VehicleIf::kSpeedInvalid);

    // 5. ナビ50m到着判定・交通情報再探索・長時間メモリ管理 (票03・票11・票23)
    hu.navi().startGuidance(1400, "Station");
    hu.navi().onPosition(1500, 48.0);
    hu.navi().onPosition(1600, 52.0);
    for (int i = 1; i <= 80; ++i) {
        hu.navi().onTrafficUpdate(1700 + static_cast<uint64_t>(i) * 500, i, i % 2 == 0);
    }

    // 6. 照度急変・リバースカメラ・着信競合・ガイド線・CAN途絶 (票07・票08・票12・票17・票24)
    hu.display().onAmbientLight(50000, 1000);
    hu.display().onAmbientLight(50500, 10);
    hu.vehicle().onGearPosition(51000, static_cast<uint8_t>(ivi::Gear::Reverse));
    hu.hmi().onReverseChanged(51050, true, false);
    hu.display().onReverseVideoState(51100, true, false, 2000);
    hu.hmi().onReverseChanged(51500, true, true);
    hu.hmi().onIncomingCallOverlay(51600, true);
    hu.overlay().computeGuideline(51700, 90);
    hu.vehicle().tick(53500);
    hu.hmi().onReverseChanged(53550, hu.store().reverseGear, true);

    // 7. HMI並行タッチ応答 (票18)
    hu.store().storeLocked = true;
    hu.hmi().onTouchMenuOpen(54000, ivi::ScreenId::Settings);
    hu.store().storeLocked = false;

    // 8. PhoneLink: トンネルGPS & Android Auto抜挿再接続 (票02・票16)
    hu.phoneLink().connect(55000, ivi::PhoneLinkProtocol::CarPlay);
    hu.phoneLink().resolveGpsPosition(55100, {0, 0, false}, {35.68, 139.76, true});
    hu.phoneLink().connect(55200, ivi::PhoneLinkProtocol::AndroidAuto);
    hu.phoneLink().onCableUnplug(55300);
    hu.phoneLink().onCableReplug(55400);

    // 9. ConfigStore移行・低電圧退避 & OTA電源遮断ロールバック (票09・票10・票20・票22)
    hu.config().saveFlash({2, {"BT-DRV"}, {"Tokyo"}, "2026-01-01T08:00:00Z", {"FM80.0"}});
    hu.config().updateVolatileCache(56000, "2026-01-01T08:30:00Z", {"FM80.0", "FM81.3"});
    hu.vehicle().onLowVoltage(56100, true);
    hu.config().onLowVoltageWarning(56150);
    hu.config().loadOnColdBoot(56200, 3);

    hu.ota().startUpdate(57000, "v2.2.0");
    hu.vehicle().onIgnitionState(57100, false);
    hu.ota().onPowerCutDuringApply(57200);
    hu.ota().rebootAfterUpdate(58000);

    std::cout << "=== Summary: total_logs=" << hu.logger().entries().size()
              << " route_cache=" << hu.navi().routeCacheSize()
              << " active_ver=" << hu.ota().activeVersion() << " ===\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    ivi::Mode mode = ivi::Mode::Guarded;
    if (argc > 1 && std::string(argv[1]) == "--baseline") {
        mode = ivi::Mode::Baseline;
    }
    runDemo(mode);
    return 0;
}
