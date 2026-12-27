# [疑似IVI] OTA更新の適用中に電源遮断されるとロールバックされず起動不能になる

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.6 システムテスト
- 重要度: 高
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
OTA更新の適用中に電源遮断が起きた後、再起動してもロールバックされず起動不能になった。

## 再現手順
1. 上記条件を再現する
2. 対象機能の動作を確認する

## 期待値
仕様通りに動作すること。

## 実際値
上記現象の通り。

## 参照
- REQ-OTA-001 / OtaManager
- ログ: `synthetic/logs/issue-20.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
