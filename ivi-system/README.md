# 模擬 IVI システム (IVI-HU01 / C++17)

`synthetic/docs/`（`requirements.md`, `architecture.md`, `detailed-design.md`）および合成25票（`synthetic/issues/issue-01.md`〜`issue-25.md`）に沿った、C++17 標準ライブラリのみ（外部依存なし）の模擬 IVI システム実装です。

## 対象モジュール（11モジュール）
- `AudioFocusManager` (`audio_focus.*`): 電話・メディア・ナビ・音声認識・警告音の優先順位調停とフォーカス復帰
- `PhoneManager / BluetoothAudio` (`phone_bt.*`): Bluetooth 複数台再接続優先・通話管理・着信拒否後の A2DP バッファ再同期
- `MediaPlayer` (`media_player.*`): USB 曲ID・再生位置保存と再挿入時のデバイス同一性判定
- `NaviEngine` (`navi_engine.*`): 50m 到着判定（ヒステリシス）・交通情報再探索の頻度制御・ルートキャッシュ上限管理
- `VoiceRecognition` (`voice_recognition.*`): 走行中規制および低信頼度認識時の確認ダイアログ保留
- `HmiManager / DisplayManager` (`hmi_display.*`): 起動復帰画面制御・リバースカメラ最優先・ロック非依存タッチ応答・照度輝度変化速度制限
- `CameraOverlay` (`camera_overlay.*`): 舵角信号からの予測進路ガイド線座標変換・無効値保護
- `VehicleIf` (`vehicle_if.*`): CAN 信号（車速 `0xFF`・ギア `0xF`・照度 `0xFFFF`・舵角 `0x7FFF`）のタイムアウト監視・ステアリングスイッチ・IGN スリープ制御
- `OtaManager & ConfigStore` (`ota_config.*`): OTA 適用中電源遮断時のロールバック・設定スキーマ移行・低電圧リセット時のキャッシュ退避
- `ProfileManager` (`profile_manager.*`): キー連動ユーザプロファイル切替と走行中ガード
- `PhoneLink` (`phone_link.*`): CarPlay / Android Auto 接続・トンネル内車両 GPS フォールバック・ケーブル抜挿再接続復旧

各モジュールは `Mode::Guarded`（対策済み、既定）と `Mode::Baseline`（v2.1.0 相当の未定義挙動再現）の両方を切り替え可能です。

## ビルド・実行・テスト

```sh
cd ivi-system

# ビルド（ivi_sim と ivi_test を生成）
make

# デモ実行（既定: Guarded モード）
make run

# デモ実行（Baseline v2.1.0 相当の再現モード）
make run-baseline

# C++ テスト実行（全11モジュール検証）
make test

# ビルド成果物の削除
make clean
```
