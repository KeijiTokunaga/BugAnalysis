# [疑似IVI] 試験ビーコンの距離が倍になる

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.4 単体テスト
- 重要度: 中
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
治具の距離入力だけ実測1mが2mになる。車両では未確認。

## 再現手順
1. 旧型模擬器の1m設定を距離変換器に入力する
2. 対象機能の動作を確認する

## 期待値
現行入力は1カウント10cmとして換算する。

## 実際値
上記現象の通り。

## 参照
- REQ-BEACON-001 / BEACON
- ログ: `synthetic/logs/issue-40.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
