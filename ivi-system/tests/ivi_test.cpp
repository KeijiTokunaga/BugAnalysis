#include <cassert>
#include <iostream>
#include <string>

#include "ivi_head_unit.hpp"

namespace {

int gPassed = 0;

void check(bool cond, const std::string& label) {
    if (!cond) {
        std::cerr << "[FAIL] " << label << "\n";
        std::exit(1);
    }
    ++gPassed;
}

void testAudioFocus() {
    // Guarded: Call suppresses Navi, Warning suppresses Navi, focus restores on release
    ivi::IviHeadUnit g(ivi::Mode::Guarded);
    g.audio().requestFocus(10, ivi::AudioStream::Media);
    g.audio().requestFocus(20, ivi::AudioStream::Call);
    g.audio().requestFocus(30, ivi::AudioStream::Navi);
    check(g.audio().isPlaying(ivi::AudioStream::Call), "audio guarded: call playing");
    check(!g.audio().isPlaying(ivi::AudioStream::Navi), "audio guarded: navi suppressed during call");
    check(g.audio().isPaused(ivi::AudioStream::Media), "audio guarded: media paused during call");
    g.audio().releaseFocus(40, ivi::AudioStream::Call);
    check(g.audio().isPlaying(ivi::AudioStream::Navi), "audio guarded: navi restored after call");

    g.audio().requestFocus(50, ivi::AudioStream::Warning);
    g.audio().requestFocus(60, ivi::AudioStream::Navi);
    check(g.audio().isPlaying(ivi::AudioStream::Warning), "audio guarded: warning wins over navi");
    check(!g.audio().isPlaying(ivi::AudioStream::Navi), "audio guarded: navi blocked by warning");

    // Baseline: reproduces ticket 01 overlap and ticket 19 warning drop
    ivi::IviHeadUnit b(ivi::Mode::Baseline);
    b.audio().requestFocus(10, ivi::AudioStream::Media);
    b.audio().requestFocus(20, ivi::AudioStream::Call);
    b.audio().requestFocus(30, ivi::AudioStream::Navi);
    check(b.audio().isPlaying(ivi::AudioStream::Call) && b.audio().isPlaying(ivi::AudioStream::Navi),
          "audio baseline: call+navi overlap");
    b.audio().requestFocus(40, ivi::AudioStream::Warning);
    b.audio().requestFocus(50, ivi::AudioStream::Navi);
    check(!b.audio().isPlaying(ivi::AudioStream::Warning), "audio baseline: warning interrupted by navi");
}

void testPhoneBt() {
    ivi::IviHeadUnit g(ivi::Mode::Guarded);
    g.phone().registerDevice({"BT-FAM", "Family", false, true, true});
    g.phone().registerDevice({"BT-DRV", "Driver", true, false, true});
    check(g.phone().reconnect(10) == "BT-DRV", "bt guarded: prefers driver device");
    g.phone().startA2dpPlayback(20);
    g.phone().onIncomingCall(30);
    g.phone().rejectCall(40);
    check(g.phone().a2dp().playing && g.phone().a2dp().bufferResynced &&
              g.phone().a2dp().latencyMs < 150 && g.phone().a2dp().droppedPackets == 0,
          "bt guarded: a2dp resynced cleanly after reject");

    ivi::IviHeadUnit b(ivi::Mode::Baseline);
    b.phone().registerDevice({"BT-FAM", "Family", false, true, true});
    b.phone().registerDevice({"BT-DRV", "Driver", true, false, true});
    check(b.phone().reconnect(10) == "BT-FAM", "bt baseline: connects last family phone");
    b.phone().startA2dpPlayback(20);
    b.phone().onIncomingCall(30);
    b.phone().rejectCall(40);
    check(b.phone().a2dp().latencyMs >= 1000 && b.phone().a2dp().droppedPackets > 0,
          "bt baseline: reproduces 1s delay and drops");
}

void testMediaPlayer() {
    ivi::UsbMediaDevice usb{"USB-A", {"t1", "t2", "t3"}};
    ivi::IviHeadUnit g(ivi::Mode::Guarded);
    g.media().insertUsb(10, usb);
    g.media().advancePlayback(20, "t2", 120);
    g.media().removeUsb(30);
    g.media().insertUsb(40, usb);
    check(g.media().position().trackId == "t2" && g.media().position().offsetSec == 120,
          "media guarded: resumes same USB track and offset");

    ivi::IviHeadUnit b(ivi::Mode::Baseline);
    b.media().insertUsb(10, usb);
    b.media().advancePlayback(20, "t2", 120);
    b.media().removeUsb(30);
    b.media().insertUsb(40, usb);
    check(b.media().position().trackId == "t1" && b.media().position().offsetSec == 0,
          "media baseline: resets to first track");
}

void testNaviEngine() {
    ivi::IviHeadUnit g(ivi::Mode::Guarded);
    g.navi().startGuidance(10, "Airport");
    g.navi().onPosition(20, 48.0);
    g.navi().onPosition(30, 55.0);
    check(!g.navi().guidanceActive() && g.navi().arrivalEvents() == 1,
          "navi guarded: 50m hysteresis prevents flap");
    for (int i = 0; i < 100; ++i) {
        g.navi().onTrafficUpdate(1000 + static_cast<uint64_t>(i) * 1000, i, true);
    }
    check(g.navi().interruptedPrompts() == 0, "navi guarded: no voice prompt interruption");
    check(g.navi().routeCacheSize() == ivi::NaviEngine::kMaxCacheEntries,
          "navi guarded: bounded route cache prevents leak");

    ivi::IviHeadUnit b(ivi::Mode::Baseline);
    b.navi().startGuidance(10, "Airport");
    b.navi().onPosition(20, 48.0);
    b.navi().onPosition(30, 52.0);
    check(b.navi().guidanceActive() && b.navi().rerouteCount() == 1,
          "navi baseline: flaps around 50m");
    for (int i = 0; i < 100; ++i) {
        b.navi().onTrafficUpdate(1000 + static_cast<uint64_t>(i) * 1000, i, true);
    }
    check(b.navi().routeCacheSize() == 100 && b.navi().interruptedPrompts() == 100,
          "navi baseline: unbounded cache and prompt interruption");
}

void testVoiceRecognition() {
    ivi::IviHeadUnit g(ivi::Mode::Guarded);
    g.vehicle().onVehicleSpeed(10, 50);
    auto out = g.voice().onRecognized(20, {"Shinjuku", 0.70, true});
    check(out == ivi::VoiceOutcome::ConfirmationPending && g.voice().activeDestination() == "Home",
          "voice guarded: requests confirmation while driving / low confidence");
    g.voice().confirmPending(30, false);
    check(g.voice().activeDestination() == "Home", "voice guarded: cancel preserves destination");

    ivi::IviHeadUnit b(ivi::Mode::Baseline);
    b.vehicle().onVehicleSpeed(10, 50);
    auto bout = b.voice().onRecognized(20, {"Shinjuku", 0.70, true});
    check(bout == ivi::VoiceOutcome::Executed && b.voice().activeDestination() == "Shinjuku",
          "voice baseline: executes immediately without confirmation");
}

void testHmiAndDisplay() {
    ivi::IviHeadUnit g(ivi::Mode::Guarded);
    g.hmi().onIgnOn(10, "Navi");
    check(!g.hmi().homeFlashedOnBoot() && g.hmi().currentScreen() == ivi::ScreenId::Navi,
          "hmi guarded: direct restore without 300ms home flash");
    g.hmi().onReverseChanged(20, true, false);
    check(g.hmi().currentScreen() == ivi::ScreenId::RearCameraFallback,
          "hmi guarded: fallback screen while camera warming up");
    g.hmi().onReverseChanged(30, true, true);
    g.hmi().onIncomingCallOverlay(40, true);
    check(g.hmi().currentScreen() == ivi::ScreenId::RearCamera,
          "hmi guarded: reverse camera beats incoming call overlay");
    g.store().storeLocked = true;
    check(g.hmi().onTouchMenuOpen(50, ivi::ScreenId::Settings) && g.hmi().lastTouchLatencyMs() < 100,
          "hmi guarded: touch stays responsive during store lock");

    g.display().onAmbientLight(60, 1000);
    int b1 = g.display().brightness();
    g.display().onAmbientLight(70, 0);
    int b2 = g.display().brightness();
    check(b1 - b2 <= ivi::DisplayManager::kMaxStepPerUpdate &&
              b2 >= ivi::DisplayManager::kMinNightBrightness,
          "display guarded: slewed brightness with night floor");

    ivi::IviHeadUnit b(ivi::Mode::Baseline);
    b.hmi().onIgnOn(10, "Navi");
    check(b.hmi().homeFlashedOnBoot(), "hmi baseline: reproduces home flash on boot");
    b.hmi().onReverseChanged(20, true, true);
    b.hmi().onIncomingCallOverlay(30, true);
    check(b.hmi().currentScreen() == ivi::ScreenId::PhoneIncoming,
          "hmi baseline: call overlay overrides reverse camera");
    b.store().storeLocked = true;
    check(!b.hmi().onTouchMenuOpen(40, ivi::ScreenId::Settings) && b.hmi().lastTouchLatencyMs() == 5000,
          "hmi baseline: reproduces 5s touch freeze");
}

void testCameraOverlay() {
    ivi::IviHeadUnit g(ivi::Mode::Guarded);
    auto right = g.overlay().computeGuideline(10, 100);
    auto left = g.overlay().computeGuideline(20, -100);
    auto invalid = g.overlay().computeGuideline(30, ivi::CameraOverlay::kSteerInvalid);
    check(right.valid && right.centerX > ivi::CameraOverlay::kCenterX,
          "overlay guarded: positive steering shifts right");
    check(left.valid && left.centerX < ivi::CameraOverlay::kCenterX,
          "overlay guarded: negative steering shifts left");
    check(!invalid.valid, "overlay guarded: hides guideline on 0x7FFF invalid");

    ivi::IviHeadUnit b(ivi::Mode::Baseline);
    auto bright = b.overlay().computeGuideline(10, 100);
    check(bright.centerX < ivi::CameraOverlay::kCenterX,
          "overlay baseline: reproduces inverted sign bug");
}

void testVehicleIfAndPower() {
    ivi::IviHeadUnit g(ivi::Mode::Guarded);
    g.vehicle().onVehicleSpeed(100, 0);
    g.vehicle().onVehicleSpeed(200, ivi::VehicleIf::kSpeedInvalid);
    check(g.store().driving, "vehicle guarded: 0xFF fails safe to driving=true");
    check(g.vehicle().onSteeringSwitch(300, ivi::SteeringSwitch::VolumeUp) == +1,
          "vehicle guarded: volume+ increases volume");
    g.vehicle().onGearPosition(400, static_cast<uint8_t>(ivi::Gear::Reverse));
    check(g.store().reverseGear, "vehicle guarded: reverse active");
    g.vehicle().tick(2500);
    check(g.vehicle().gearTimedOut() && !g.store().reverseGear,
          "vehicle guarded: gear CAN timeout clears reverse");
    g.store().inCall = true;
    g.vehicle().onIgnitionState(3000, false);
    check(!g.vehicle().shouldSleepNow(), "vehicle guarded: defers sleep during active call");

    ivi::IviHeadUnit b(ivi::Mode::Baseline);
    check(b.vehicle().onSteeringSwitch(300, ivi::SteeringSwitch::VolumeUp) == -1,
          "vehicle baseline: volume+ inverted");
    b.vehicle().onGearPosition(400, static_cast<uint8_t>(ivi::Gear::Reverse));
    b.vehicle().tick(2500);
    check(b.store().reverseGear, "vehicle baseline: gear timeout leaves reverse stuck");
    b.store().inCall = true;
    b.vehicle().onIgnitionState(3000, false);
    check(b.vehicle().shouldSleepNow(), "vehicle baseline: sleeps immediately during call");
}

void testOtaAndConfigStore() {
    ivi::IviHeadUnit g(ivi::Mode::Guarded);
    g.config().saveFlash({2, {"BT-1"}, {"Kyoto"}, "2026-01-01T00:00:00Z", {"FM80"}});
    g.config().updateVolatileCache(100, "2026-01-01T09:15:00Z", {"FM80", "FM82"});
    g.config().onLowVoltageWarning(150);
    auto loaded = g.config().loadOnColdBoot(200, 3);
    check(loaded.schemaVersion == 3 && loaded.pairedDevices.size() == 1 &&
              loaded.clockIso == "2026-01-01T09:15:00Z" && loaded.radioPresets.size() == 2,
          "config guarded: migrates v2->v3 and preserves low-voltage flushed cache");

    g.ota().startUpdate(300, "v2.2.0");
    g.ota().onPowerCutDuringApply(350);
    check(g.ota().rebootAfterUpdate(400) == ivi::OtaBootState::RolledBack &&
              g.ota().activeVersion() == "v2.1.0",
          "ota guarded: rolls back safely after power cut");

    ivi::IviHeadUnit b(ivi::Mode::Baseline);
    b.config().saveFlash({2, {"BT-1"}, {"Kyoto"}, "2026-01-01T00:00:00Z", {"FM80"}});
    auto bloaded = b.config().loadOnColdBoot(200, 3);
    check(bloaded.pairedDevices.empty(), "config baseline: resets data on schema mismatch");
    b.ota().startUpdate(300, "v2.2.0");
    b.ota().onPowerCutDuringApply(350);
    check(b.ota().rebootAfterUpdate(400) == ivi::OtaBootState::BootFailure,
          "ota baseline: boot failure without rollback");
}

void testProfileManager() {
    ivi::IviHeadUnit g(ivi::Mode::Guarded);
    g.profiles().registerProfile({2, "Family", 80, 10, 25});
    g.vehicle().onVehicleSpeed(10, 60);
    check(!g.profiles().onKeyDetected(20, 2) && g.profiles().activeProfileId() == 1 &&
              g.profiles().hasPendingSwitch(),
          "profile guarded: defers profile switch while driving");
    g.vehicle().onVehicleSpeed(30, 0);
    g.profiles().onVehicleStopped(40);
    check(g.profiles().activeProfileId() == 2, "profile guarded: applies deferred switch when stopped");

    ivi::IviHeadUnit b(ivi::Mode::Baseline);
    b.profiles().registerProfile({2, "Family", 80, 10, 25});
    b.vehicle().onVehicleSpeed(10, 60);
    check(b.profiles().onKeyDetected(20, 2) && b.profiles().activeProfileId() == 2,
          "profile baseline: switches immediately while driving");
}

void testPhoneLink() {
    ivi::IviHeadUnit g(ivi::Mode::Guarded);
    g.phoneLink().connect(10, ivi::PhoneLinkProtocol::CarPlay);
    auto pos = g.phoneLink().resolveGpsPosition(20, {0, 0, false}, {35.68, 139.76, true});
    check(pos.valid && g.phoneLink().lastGpsSource() == "vehicle",
          "phonelink guarded: falls back to vehicle GPS in tunnel");
    g.phoneLink().connect(30, ivi::PhoneLinkProtocol::AndroidAuto);
    g.phoneLink().onCableUnplug(40);
    g.phoneLink().onCableReplug(50);
    check(g.phoneLink().sessionActive() && !g.phoneLink().blackScreenStuck(),
          "phonelink guarded: reestablishes Android Auto on replug");

    ivi::IviHeadUnit b(ivi::Mode::Baseline);
    b.phoneLink().connect(10, ivi::PhoneLinkProtocol::CarPlay);
    b.phoneLink().resolveGpsPosition(20, {0, 0, false}, {35.68, 139.76, true});
    check(b.phoneLink().lastGpsSource() == "stale", "phonelink baseline: GPS stalls in tunnel");
    b.phoneLink().connect(30, ivi::PhoneLinkProtocol::AndroidAuto);
    b.phoneLink().onCableUnplug(40);
    b.phoneLink().onCableReplug(50);
    check(!b.phoneLink().sessionActive() && b.phoneLink().blackScreenStuck(),
          "phonelink baseline: black screen stuck on replug");
}

}  // namespace

int main() {
    testAudioFocus();
    testPhoneBt();
    testMediaPlayer();
    testNaviEngine();
    testVoiceRecognition();
    testHmiAndDisplay();
    testCameraOverlay();
    testVehicleIfAndPower();
    testOtaAndConfigStore();
    testProfileManager();
    testPhoneLink();
    std::cout << "ivi_test: ALL " << gPassed << " assertions passed across 11 modules.\n";
    return 0;
}
