# [疑似IVI] 二台接続で通話先が変わる

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.5 結合テスト
- 重要度: 中
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
投影中に別端末がBT接続すると「声が消えた」と申告。相手側の状況は不明。

## 再現手順
1. 端末AでCarPlay通話中に端末BをHFP接続する
2. 対象機能の動作を確認する

## 期待値
接続端末で快適に通話できること。

## 実際値
上記現象の通り。

## 参照
- REQ-ROUTE-001 / ROUTE
- ログ: `synthetic/logs/issue-31.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
