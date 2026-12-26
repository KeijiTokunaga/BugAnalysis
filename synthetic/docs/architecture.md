# ソフトウェアアーキテクチャ CBE-01 (疑似)

## コンポーネント
- KeyAuth: スマートキー認証、車内／車外判定
- BodyControl: ロック、ウィンドウ、ワイパー、ランプ制御
- PowerManager: 電源状態、負荷遮断
- DiagManager: DTC記録
- ConfigStore: ユーザ設定の保存・復元
- ComManager: CAN信号受信、無効値・タイムアウト管理

## IF定義 (抜粋)
| 信号 | 周期 | 無効値 | タイムアウト |
|---|---:|---|---:|
| VehicleSpeed | 20ms | 0xFF | 未定義 |
| RainSensor | 100ms | 0xFF | 未定義 |
| AmbientLight | 200ms | 0xFFFF | 1000ms |
| BatteryVoltage | 100ms | 0xFF | 500ms |

## 設計方針
- 各コンポーネントは 10ms 周期タスクで実行する。
- 共有データはグローバル変数で受け渡す (排他方針は未記載)。
- 電源状態遷移は PowerManager が一元管理するが、各機能の停止順序は各担当に委ねる。
