#pragma once

#include <string>
#include "ivi_types.hpp"

namespace ivi {

enum class VoiceOutcome {
    Executed,
    ConfirmationPending,
    BlockedWhileDriving,
};

struct VoiceCommand {
    std::string recognizedText;
    double confidence = 1.0;
    bool modifiesNavigation = true;
};

class VoiceRecognition {
public:
    static constexpr double kConfidenceThreshold = 0.85;

    VoiceRecognition(Mode mode, Logger& logger, GlobalStore& store);

    VoiceOutcome onRecognized(uint64_t tsMs, const VoiceCommand& cmd);
    VoiceOutcome confirmPending(uint64_t tsMs, bool accepted);

    const std::string& activeDestination() const { return activeDestination_; }
    bool hasPendingConfirmation() const { return pending_; }

private:
    Mode mode_;
    Logger& logger_;
    GlobalStore& store_;
    std::string activeDestination_ = "Home";
    bool pending_ = false;
    std::string pendingText_;
};

}  // namespace ivi
