# [疑似IVI] 短い欠測で縮退が続く

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.5 結合テスト
- 重要度: 中
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
一度のセンサー欠測と回線遅延の後、正常値に戻っても機能制限が残る。

## 再現手順
1. 欠測通知と同じ周期の遅延通知を続けて投入する
2. 対象機能の動作を確認する

## 期待値
異常が2周期連続した場合のみ縮退する。

## 実際値
上記現象の通り。

## 参照
- REQ-SAFE-001 / SAFE
- ログ: `synthetic/logs/issue-38.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
