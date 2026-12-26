// 疑似実装スニペット: 実コードではない
void AudioFocus::onIncomingCall() { pauseMedia(); playCallAudio(); }
// ナビ音声・音声認識との調停なし
void Navi::onPosition(double dist_m) { if (dist_m < 50) finishGuidance(); }
void Display::onLight(int lux) { setBrightness(mapLux(lux)); } // 即時変更
void Power::onIgnOff() { startSleep(); } // 通話中・OTA中の例外なし
