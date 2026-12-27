#include "voice_recognition.hpp"

namespace ivi {

VoiceRecognition::VoiceRecognition(Mode mode, Logger& logger, GlobalStore& store)
    : mode_(mode), logger_(logger), store_(store) {}

VoiceOutcome VoiceRecognition::onRecognized(uint64_t tsMs, const VoiceCommand& cmd) {
    if (mode_ == Mode::Baseline) {
        // 票06相当: 認識結果を即実行（走行中規制・確認ダイアログなし）
        activeDestination_ = cmd.recognizedText;
        logger_.log(tsMs, LogLevel::Warn, "VoiceAgent", "executed_immediately",
                    "dest=" + cmd.recognizedText);
        return VoiceOutcome::Executed;
    }

    // Guarded: 走行中の低信頼度またはナビ変更は確認を要求
    if (cmd.modifiesNavigation &&
        (cmd.confidence < kConfidenceThreshold || store_.driving)) {
        pending_ = true;
        pendingText_ = cmd.recognizedText;
        logger_.log(tsMs, LogLevel::Info, "VoiceAgent", "confirmation_requested",
                    "candidate=" + cmd.recognizedText +
                        " driving=" + std::string(store_.driving ? "true" : "false"));
        return VoiceOutcome::ConfirmationPending;
    }

    activeDestination_ = cmd.recognizedText;
    logger_.log(tsMs, LogLevel::Info, "VoiceAgent", "executed",
                "dest=" + cmd.recognizedText);
    return VoiceOutcome::Executed;
}

VoiceOutcome VoiceRecognition::confirmPending(uint64_t tsMs, bool accepted) {
    if (!pending_) return VoiceOutcome::Executed;
    pending_ = false;
    if (accepted) {
        activeDestination_ = pendingText_;
        logger_.log(tsMs, LogLevel::Info, "VoiceAgent", "confirmed_and_executed",
                    "dest=" + activeDestination_);
        pendingText_.clear();
        return VoiceOutcome::Executed;
    }
    logger_.log(tsMs, LogLevel::Info, "VoiceAgent", "confirmation_cancelled",
                "rejected=" + pendingText_);
    pendingText_.clear();
    return VoiceOutcome::BlockedWhileDriving;
}

}  // namespace ivi
