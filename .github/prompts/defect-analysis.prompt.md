---
mode: agent
description: IVI不具合チケット1件の伴走分析を開始する
---

次の不具合チケットを、ASPICE SWE.1〜SWE.6 の順序で伴走分析してください。

合成票のみを扱い、旧分析欄、ログの旧分類、評価資料を除外する。証拠不足は未確定とし、本人承認を待つ。

入力:
- チケット: ${input:ticket:チケット本文またはIssue番号}
- 参照資料: synthetic/docs/requirements.md, synthetic/docs/architecture.md, synthetic/docs/detailed-design.md, synthetic/docs/test-spec.md
- ログ: ${input:log:ログファイルパス}

進め方:
1. 現象と期待値を整理し、仕様書の該当箇所を引用する。
2. 状況証拠を提示し、選択肢形式で確認を促す。
3. 混入工程・原因分類・本来検出すべき工程を、根拠付きで提案する。
4. 対策を混入防止と検出強化に分けて出す。
