# [疑似IVI] 直進中に自車方位が回る

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.6 システムテスト
- 重要度: 中
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
整備後、直線の地下道で方位が毎分約6度ずれる。

## 再現手順
1. 交換済みセンサーで静止後に衛星測位を遮断する
2. 対象機能の動作を確認する

## 期待値
交換後は静止校正を実施してから使用する。

## 実際値
上記現象の通り。

## 参照
- REQ-YAW-001 / YAW
- ログ: `synthetic/logs/issue-34.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
