# [疑似IVI] ステアリング舵角を変えてもバックカメラ予測進路ガイド線が追従せずずれる

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.4 単体テスト
- 重要度: 中
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
ステアリングを切ってもバックカメラの予測進路ガイド線が追従せず、実車進路と大きくずれた。

## 再現手順
1. 上記条件を再現する
2. 対象機能の動作を確認する

## 期待値
仕様通りに動作すること。

## 実際値
上記現象の通り。

## 参照
- REQ-CAM-001 / CameraOverlay
- ログ: `synthetic/logs/issue-24.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
