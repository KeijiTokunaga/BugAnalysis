# [疑似IVI] 天気だけ通信不能

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.6 システムテスト
- 重要度: 中
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
天気更新時に「圏外」。同時刻に地図検索は成功した。

## 再現手順
1. 年明けに試験局の天気を更新する
2. 対象機能の動作を確認する

## 期待値
信頼できる有効期間内の証明書だけを受理する。

## 実際値
上記現象の通り。

## 参照
- REQ-CLOUD-001 / CLOUD
- ログ: `synthetic/logs/issue-28.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
