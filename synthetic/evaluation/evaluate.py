#!/usr/bin/env python3
"""分類結果の一致率を測る評価スクリプト (試作)。

使い方:
  python3 evaluate.py predicted.json expected.json

predicted / expected は次の形式のJSON配列:
  [{"issue": 1, "injection": "SWE.1"}, ...]
"""
import json, sys

def load(path):
    with open(path, encoding="utf-8") as f:
        return {row["issue"]: row["injection"] for row in json.load(f)}

def main():
    pred, exp = load(sys.argv[1]), load(sys.argv[2])
    keys = sorted(exp)
    correct = sum(1 for k in keys if pred.get(k) == exp[k])
    print(f"injection phase accuracy: {correct}/{len(keys)} = {correct/len(keys):.1%}")
    for k in keys:
        mark = "OK" if pred.get(k) == exp[k] else "NG"
        print(f"issue {k}: predicted={pred.get(k)} expected={exp[k]} {mark}")

if __name__ == "__main__":
    main()
