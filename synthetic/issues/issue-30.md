# [疑似IVI] 炎天下で地図と音が断続的に停止

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.6 システムテスト
- 重要度: 中
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
日なたで約40分後、地図が12fpsに落ち、読み上げも途切れる。

## 再現手順
1. 高温槽で立体地図と案内を連続動作させる
2. 対象機能の動作を確認する

## 期待値
高温制限中も案内音声と20fpsを維持する。

## 実際値
上記現象の通り。

## 参照
- REQ-HEAT-001 / HEAT
- ログ: `synthetic/logs/issue-30.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
