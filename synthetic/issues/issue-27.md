# [疑似IVI] 遠隔施錠の表示が逆戻り

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.4 単体テスト
- 重要度: 中
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
遠隔施錠直後、ごくまれに解錠表示に戻るがドアは施錠済み。

## 再現手順
1. 状態照会の応答を遅らせて施錠通知を先着させる
2. 対象機能の動作を確認する

## 期待値
最新世代の状態を表示する。

## 実際値
上記現象の通り。

## 参照
- REQ-LOCK-001 / LOCK
- ログ: `synthetic/logs/issue-27.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
