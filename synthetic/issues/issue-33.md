# [疑似IVI] 駐車翌朝に始動不能

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.5 結合テスト
- 重要度: 中
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
地下駐車場で一晩後にバッテリー上がり。駐車10分後も暗電流が420mA。

## 再現手順
1. 送信待ち中に圏外にして電源を切る
2. 対象機能の動作を確認する

## 期待値
駐車5分以内に休止し暗電流を20mA以下にする。

## 実際値
上記現象の通り。

## 参照
- REQ-SLEEP-001 / SLEEP
- ログ: `synthetic/logs/issue-33.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
