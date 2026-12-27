# 模擬 IVI システム (IVI-HU01 / C++17 + Interactive Web UI)

`synthetic/docs/`（`requirements.md`, `architecture.md`, `detailed-design.md`）および合成40票のうち先頭25票（`synthetic/issues/issue-01.md`〜`issue-25.md`）に沿った、C++17 標準ライブラリのみ（外部依存なし）の模擬 IVI システム実装と、POSIX ソケット HTTP サーバによるインタラクティブ Web コクピット画面です。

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

# 全バイナリ（ivi_sim, ivi_test, ivi_server）をビルド
make

# CLI デモ実行（既定: Guarded / Baseline再現は make run-baseline）
make run
make run-baseline

# Web コクピットシミュレータ起動（既定 http://127.0.0.1:8080）
make run-web
# ポート指定する場合
make run-web PORT=8090

# C++ テスト実行（全11モジュール + JSON/HTTP API 検証）
make test

# ビルド成果物の削除
make clean
```

## Web HTTP API 一覧（`ivi_server`）

静的ファイル配信（`ivi-system/web/` 配下の `index.html`, `style.css`, `app.js`）に加え、以下の JSON API を提供します。

| メソッド・パス | 用途 | リクエスト例 |
|---|---|---|
| `GET /` | コクピット画面 (`web/index.html`) | - |
| `GET /api/state` | 全11モジュールの状態・カメラガイド線・リアルタイムログ取得 | - |
| `POST /api/mode` | `Baseline` / `Guarded` 切替およびリセット | `{"mode":"Baseline","reset":true}` |
| `POST /api/action` | 個別操作・異常注入・地図操作（`screen_select`, `map_zoom_in/out`, `map_pan`, `map_recenter`, `map_set_destination`, `navi_step`, `navi_reroute`, 通話/音量/車速/0xFF/ギア/CAN途絶/舵角/トンネル/OTA/音声認識/USB/AA等） | `{"action":"map_set_destination","x":820,"y":180,"name":"駅"}` |
| `POST /api/scenario` | 合成25票（`01`〜`25`）のワンクリック再現 | `{"id":"24"}` |

## スクリーンショット

### 対話型ナビ地図画面（Guarded）
![対話型ナビ地図画面](docs/screenshots/ivi-navi-map.png)

### トンネル内 CarPlay GPS 固着と実車両 GPS ズレ可視化（Baseline・票02）
![トンネル内GPS固着可視化](docs/screenshots/ivi-navi-map-tunnel.png)

### コクピット全体画面
![コクピット全体画面](docs/screenshots/ivi-cockpit.png)

### バックカメラ予測進路ガイド線表示（票24）
![バックカメラガイド線表示](docs/screenshots/ivi-camera-24.png)
