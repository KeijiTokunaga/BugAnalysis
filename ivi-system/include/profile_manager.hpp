#pragma once

#include <string>
#include <unordered_map>
#include "ivi_types.hpp"

namespace ivi {

struct UserProfile {
    int id = 1;
    std::string name;
    int seatPosition = 50;
    int mirrorAngle = 0;
    int volumeLevel = 12;
};

class ProfileManager {
public:
    ProfileManager(Mode mode, Logger& logger, GlobalStore& store);

    void registerProfile(const UserProfile& profile);
    bool onKeyDetected(uint64_t tsMs, int profileId);
    void onVehicleStopped(uint64_t tsMs);

    int activeProfileId() const { return activeId_; }
    const UserProfile& activeProfile() const;
    bool hasPendingSwitch() const { return pendingProfileId_ != 0; }

private:
    Mode mode_;
    Logger& logger_;
    GlobalStore& store_;
    std::unordered_map<int, UserProfile> profiles_;
    int activeId_ = 1;
    int pendingProfileId_ = 0;
};

}  // namespace ivi
