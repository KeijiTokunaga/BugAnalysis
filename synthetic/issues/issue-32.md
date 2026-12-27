# [疑似IVI] 整備読出しで故障件数がゼロ

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.4 単体テスト
- 重要度: 中
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
UDSの保存済みDTC一覧に確認済み故障が出ない。

## 再現手順
1. 状態0x28の故障にマスク0x08で照会する
2. 対象機能の動作を確認する

## 期待値
指定ビットのいずれかが立つ故障を返す。

## 実際値
上記現象の通り。

## 参照
- REQ-DTC-001 / DTC
- ログ: `synthetic/logs/issue-32.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
