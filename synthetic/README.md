# 仮想開発ターゲット: IVI Head Unit (IVI-HU01)

> 本リポジトリの `synthetic/` 配下と Issue は、不具合分析伴走エージェントの試作・評価用に作成した**完全な疑似データ**です。実在のお客様・車両・仕様・ログは含みません。対象は車載インフォテインメント (IVI) で、ECU制御は含みません。

## 目的
現状の不具合票では原因がほぼ「コーディングミス」、検出工程がシステムテスト (ASPICE SWE.6) に偏りつつ、一部は本来の工程 (SWE.4/SWE.5) で検出されているものも混在し、本質的な弱点フェーズが見えない、という課題を再現する。

合成票とログは各40件。[実行手順](../harness/README.md)と[現行の状態遷移](agent/state-transition-diagram.md)を参照。IVIシミュレータの再現対象は01〜25。評価資料は分析入力から除く。

以下は分析観点の一覧。CLIでは冒頭の追加質問の後に反証・混入・検出漏れ・対策・本人承認を順に確認する。弱点の自動集計は未実装。

伴走エージェントには、各 Issue について次を質問・推論させる。
1. 仕様書にその条件は書かれていたか (SWE.1)
2. アーキテクチャ／インターフェースで決まっていたか (SWE.2)
3. 詳細設計に状態・例外・タイミングが落ちていたか (SWE.3)
4. 実装は設計通りか (SWE.4)
5. 単体テスト (SWE.4)／結合テスト (SWE.5) でなぜ検出できなかったか
6. 混入工程 × 検出工程のどこに弱点が集中するか

## 構成
- `synthetic/docs/requirements.md` ソフトウェア要件 (意図的に曖昧・欠落を含む)
- `synthetic/docs/architecture.md` ソフトウェアアーキテクチャ／IF
- `synthetic/docs/detailed-design.md` 詳細設計
- `synthetic/docs/test-spec.md` 単体・結合・システムテスト観点
- `synthetic/src/` 疑似実装スニペット
- `synthetic/logs/` 疑似ログ (Issue番号対応)
- `synthetic/issues/` Issue本文の原稿
- `synthetic/evaluation/answer-key.md` 評価用正解 (エージェント入力には含めないこと)

## 対象機能
ナビゲーション、メディア再生、Bluetooth電話／オーディオ、CarPlay／Android Auto、音声認識、ディスプレイ輝度、リアカメラ表示、OTA更新、ユーザプロファイル、オーディオフォーカス、ステアリングスイッチ、GPS／交通情報。
