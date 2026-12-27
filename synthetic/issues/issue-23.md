# [疑似IVI] 6時間以上の連続走行でメモリ使用量が増え続けナビが強制終了する

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.6 システムテスト
- 重要度: 高
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
6時間以上の連続走行で案内表示と経路更新を続けた結果、メモリ使用量が増え続けアプリが強制終了した。

## 再現手順
1. 上記条件を再現する
2. 対象機能の動作を確認する

## 期待値
仕様通りに動作すること。

## 実際値
上記現象の通り。

## 参照
- REQ-MEM-001 / NaviEngine
- ログ: `synthetic/logs/issue-23.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
