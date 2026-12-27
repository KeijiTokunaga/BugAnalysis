#include "profile_manager.hpp"

#include <stdexcept>

namespace ivi {

ProfileManager::ProfileManager(Mode mode, Logger& logger, GlobalStore& store)
    : mode_(mode), logger_(logger), store_(store) {
    profiles_[1] = UserProfile{1, "DriverA", 50, 0, 12};
}

void ProfileManager::registerProfile(const UserProfile& profile) {
    profiles_[profile.id] = profile;
}

bool ProfileManager::onKeyDetected(uint64_t tsMs, int profileId) {
    if (profiles_.find(profileId) == profiles_.end()) {
        logger_.log(tsMs, LogLevel::Warn, "ProfileManager", "unknown_profile",
                    "id=" + std::to_string(profileId));
        return false;
    }
    if (store_.driving && mode_ == Mode::Guarded) {
        // 票21対策: 走行中のプロファイル自動切替を保留し、停車後に反映
        pendingProfileId_ = profileId;
        logger_.log(tsMs, LogLevel::Info, "ProfileManager", "switch_deferred_while_driving",
                    "pending_id=" + std::to_string(profileId));
        return false;
    }
    activeId_ = profileId;
    store_.activeProfileId = profileId;
    pendingProfileId_ = 0;
    const auto& p = profiles_.at(profileId);
    logger_.log(tsMs, LogLevel::Info, "ProfileManager", "profile_applied",
                "id=" + std::to_string(p.id) + " name=" + p.name +
                    " seat=" + std::to_string(p.seatPosition) +
                    " vol=" + std::to_string(p.volumeLevel));
    return true;
}

void ProfileManager::onVehicleStopped(uint64_t tsMs) {
    if (pendingProfileId_ == 0) return;
    const int target = pendingProfileId_;
    pendingProfileId_ = 0;
    activeId_ = target;
    store_.activeProfileId = target;
    const auto& p = profiles_.at(target);
    logger_.log(tsMs, LogLevel::Info, "ProfileManager", "pending_profile_applied",
                "id=" + std::to_string(p.id) + " name=" + p.name);
}

const UserProfile& ProfileManager::activeProfile() const {
    auto it = profiles_.find(activeId_);
    if (it == profiles_.end()) {
        throw std::runtime_error("Active profile not found");
    }
    return it->second;
}

}  // namespace ivi
