# ローカルLLM構築手順 (MacBook Air M4 / 32GB)

対象モデル: Muse Glimmer 1.5 (30B, 4bit量子化, Apache 2.0)
目的: 不具合分析伴走エージェントの試作・再現性検証。疑似データのみ扱う。

## 前提確認
- MacBook Air M4 / メモリ32GB
- macOS 26.2以降 (muse-inference公式前提)。未満ならOllama経路を使う
- 空き容量: モデル約22GB + 作業分で最低40GB確保
- 電源接続。ファンレスのため長時間連続実行は熱で遅くなる

## 経路A: Ollama (手軽・推奨スタート)
1. Ollamaをインストールする (公式サイトからMac版)
2. モデル取得と起動確認
   ollama run muse-glimmer-1.5
3. 別ターミナルでAPI確認
   curl http://localhost:11434/api/tags
4. 生成パラメータ固定の確認
   temperature 0 / seed固定 / num_ctx は必要最小限から

## 経路B: muse-inference (専用エンジン・高速)
1. Python 3.12環境を用意
   uv venv --python 3.12 .venv
   source .venv/bin/activate
2. インストール
   uv pip install muse-inference
3. モデル取得
   muse-inference pull glimmer_1_5
4. サーバー起動
   muse-inference serve
5. ローカルHTTPサーバーとして、pi / 自前ハーネスから接続する

## piとの接続
- piのプロバイダ設定でローカルエンドポイント (Ollama: http://localhost:11434) を指定
- モデル名を固定し、temperature 0、プロンプトバージョンを明記
- 質問フローは pi-extension/defect-analysis.ts の状態遷移を使う

## 動作確認チェックリスト
- [ ] モデルが起動し、日本語で応答する
- [ ] Issue #1 を入力し、状況証拠提示→選択肢確認の流れになる
- [ ] 同じ入力を3回流し、分類が一致するか記録する
- [ ] synthetic/evaluation/evaluate.py で15件の一致率を測る
- [ ] 実行ログ (入力・証拠・回答・分類・モデル/プロンプト版) を保存する

## トラブル対処
- メモリ不足: 他アプリを閉じる。コンテキスト長を下げる。20Bクラスに落とす
- 遅い: 電源接続、effortをlow/mediumにする、muse-inference経路を試す
- macOSが古い: Ollama経路を使うか、OS更新を検討する

## 安全ルール
- 家のローカル環境では疑似データのみ。お客様データは入れない
- APIキーやモデルファイルはGitHubに上げない
- ファイル書き込み・コマンド実行は承認制にする
