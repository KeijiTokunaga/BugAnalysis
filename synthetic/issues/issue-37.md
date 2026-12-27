# [疑似IVI] 初期化後に日本語と英国時刻が混在

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.6 システムテスト
- 重要度: 中
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
工場出荷初期化後、日本語なのに冬の東京で時計が9時間遅い。

## 再現手順
1. 英国設定から国内向け初期化を行い通信前に確認する
2. 対象機能の動作を確認する

## 期待値
国内向け初期化で言語と時間帯を国内値に戻す。

## 実際値
上記現象の通り。

## 参照
- REQ-LOCALE-001 / LOCALE
- ログ: `synthetic/logs/issue-37.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
