# ソフトウェアアーキテクチャ IVI-HU01 (疑似)

## コンポーネント
- HmiManager: 画面遷移、表示優先順位
- AudioFocusManager: メディア／電話／ナビ／音声認識／警告音の調停
- NaviEngine: ルート探索、案内、到着判定
- MediaPlayer: USB／Bluetooth／CarPlayメディア
- PhoneManager: Bluetooth HFP、CarPlay電話
- VoiceAgent: 音声認識、走行中規制
- DisplayManager: 輝度、カメラ表示
- OtaManager / ConfigStore: 更新、設定保存・移行
- VehicleIf: 車速、ギア、照度、IGN状態などの車両信号受信

## IF定義 (抜粋)
| 信号 | 周期 | 無効値 | タイムアウト |
|---|---:|---|---:|
| VehicleSpeed | 100ms | 0xFF | 未定義 |
| GearPosition | 100ms | 0xF | 未定義 |
| AmbientLight | 500ms | 0xFFFF | 2000ms |
| IgnitionState | イベント | - | 未定義 |

## 設計方針
- 各コンポーネントはイベント駆動。共有状態はグローバルストアで受け渡す (排他・整合方針は未記載)。
- 画面優先順位は HmiManager が管理するが、割り込み画面 (カメラ・着信・警告) の競合ルールは各担当に委ねる。
- スマホ連携 (CarPlay/Android Auto) と車両側機能の責務分界は図のみで、異常系は未記載。

## 追加コンポーネント・IF (抜粋)
- ProfileManager: ユーザプロファイル切替、キー連動、シート／音量設定反映
- PhoneLink: CarPlay / Android Auto 接続・セッション管理
- SteeringAngle | 20ms | 0x7FFF | 未定義
- 長時間連続動作時のメモリ上限監視や、低電圧リセット時の非同期保存完了保証は未記載。

## 追加資料（26〜40）
- AMP: アンプ保護状態は電源基板内で管理し、制御IFには起動通知のみ渡す。
- HEAT: 熱制限通知の宛先は周波数制御部のみ。
- INDEX: 更新と案内のワーカーは同じCPUプールを使う。
