// 疑似実装スニペット: 実コードではない
void AudioFocus::onIncomingCall() { pauseMedia(); playCallAudio(); }
// ナビ音声・音声認識との調停なし
void Navi::onPosition(double dist_m) { if (dist_m < 50) finishGuidance(); }
void Display::onLight(int lux) { setBrightness(mapLux(lux)); } // 即時変更
void Power::onIgnOff() { startSleep(); } // 通話中・OTA中の例外なし
void Navi::onTrafficUpdate(int id) { routeCache.push(new RouteBuf(id)); } // 解放処理なし
int Overlay::calcGuideX(int steerDeg) { return centerX - steerDeg * 2; } // 舵角符号・係数の転記疑い
void Profile::onKeyDetected(int uid) { applyProfile(uid); } // 走行中判定なし
void BtAudio::onCallRejected() { resumeA2dp(); } // バッファ再同期なし
