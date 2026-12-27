# [疑似IVI] 障害物接近の警告音再生中にナビ案内が割り込み警告音が途切れる

- 対象: IVI Head Unit IVI-HU01 (仮想ターゲット)
- 検出工程: SWE.6 システムテスト
- 重要度: 高
- 対象バージョン: v2.1.0 (ベース) / 水平展開先ブランチ未定

## 現象
障害物接近の警告音が鳴っている最中にナビ案内が割り込み、警告音が途中で途切れた。

## 再現手順
1. 上記条件を再現する
2. 対象機能の動作を確認する

## 期待値
仕様通りに動作すること。

## 実際値
上記現象の通り。

## 参照
- REQ-AUDIO-001 / AudioFocusManager
- ログ: `synthetic/logs/issue-19.log`
- 要件: `synthetic/docs/requirements.md`
- アーキテクチャ: `synthetic/docs/architecture.md`
- 詳細設計: `synthetic/docs/detailed-design.md`
- テスト仕様: `synthetic/docs/test-spec.md`

## 現在の分析結果 (要再検討)
- 原因分類: コーディングミス
- 混入工程: 実装 (SWE.4)
- 原因詳細: プログラムの判定／処理が不適切だったため。
- 対策: 未記入
