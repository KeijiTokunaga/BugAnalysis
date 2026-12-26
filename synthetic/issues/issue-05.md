# [疑似] 雨滴センサ通信途絶でワイパーが停止する

- 対象: Comfort Body ECU CBE-01 (仮想ターゲット)
- 検出工程: SWE.6 システムテスト
- 重要度: 中
- 対象バージョン: v1.4.0 (ベース) / 水平展開先ブランチ未定

## 現象
雨天走行中に雨滴センサ信号が途絶し、ワイパーが間欠動作せず停止した。

## 再現手順
1. 上記条件を再現する
2. 対象機能の動作を確認する

## 期待値
仕様通りに動作すること。

## 実際値
上記現象の通り。

## 参照
- REQ-WIP-001 / Wiper
- ログ: `synthetic/logs/issue-05.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
