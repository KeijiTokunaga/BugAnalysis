# 伴走CLIの構成

```mermaid
flowchart LR
    A["合成40票から1票と対応ログ、共通5資料"] --> B["harness/analysis.ts 行番号付与・旧分析除外"]
    B --> C["harness/cli.ts 質問・再調査・本人承認"]
    C -->|標準| M["模擬応答"]
    C -->|明示指定| L["harness/copilot.ts 認証・利用枠確認・SDK送信"]
    M & L --> V["形式・引用検証と条件付き監査"]
    V --> C
    C --> D["SQLite 履歴と承認済み結果"]
```

評価資料を読み込む経路はない。`.github/` の対話指示と `pi-extension/` の型・設定例は独立した試作。現行の[状態遷移](state-transition-diagram.md)と[検証方法](../../harness/README.md)を参照。
