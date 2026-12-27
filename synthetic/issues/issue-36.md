# [疑似IVI] 辞書配信時に案内が遅れる

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.5 結合テスト
- 重要度: 中
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
差分辞書の展開中だけ交差点を過ぎてから案内が出る。

## 再現手順
1. 辞書再構築と経路再計算を同時に開始する
2. 対象機能の動作を確認する

## 期待値
配信中も案内計算を200ms以内に完了する。

## 実際値
上記現象の通り。

## 参照
- REQ-INDEX-001 / INDEX
- ログ: `synthetic/logs/issue-36.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
