// pi 向け伴走エージェント拡張スケルトン (試作)
// 目的: 質問フローと分類をコードで固定し、LLMの自由度を下げる。

export type Phase = "SWE.1" | "SWE.2" | "SWE.3" | "SWE.4" | "SWE.5" | "SWE.6";

export interface AnalysisResult {
  issueId: string;
  detectionPhase: Phase;
  shouldDetectPhase: Phase;
  injectionPhase: Phase;
  causeCategory: string; // タクソノミーから選択。自由記述禁止。
  evidence: string[];    // 仕様・設計・ログの引用
  confidence: number;    // 0-1
  uncertain: string[];
  countermeasurePrevention: string;
  countermeasureDetection: string;
}

// 質問フローは状態遷移で固定する。LLMは証拠提示と文章生成のみ担当。
export const QUESTION_FLOW = [
  { id: "phenomenon", phase: "SWE.6", ask: "現象と期待値は仕様書のどこに書かれていますか？" },
  { id: "requirement", phase: "SWE.1", ask: "条件・異常系・競合・優先順位は要件に書かれていましたか？" },
  { id: "architecture", phase: "SWE.2", ask: "責務分界、無効値・タイムアウト、画面/音声優先順位は決まっていましたか？" },
  { id: "design", phase: "SWE.3", ask: "境界・初期状態・例外時の遷移は詳細設計にありましたか？" },
  { id: "implementation", phase: "SWE.4", ask: "実装は設計書通りでしたか？" },
  { id: "detection", phase: "SWE.5", ask: "単体/結合テストでこの条件は試しましたか？なぜ見つからなかったのですか？" },
] as const;

export const CHOICES = ["合っている", "他に決めた資料がある", "分からない"] as const;

// 生成パラメータ固定の例
export const MODEL_CONFIG = {
  temperature: 0,
  // model: "固定したモデルバージョンをここに明記する",
  promptVersion: "defect-analysis-v0.1",
} as const;
