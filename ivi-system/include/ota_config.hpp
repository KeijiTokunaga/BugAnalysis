#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include "ivi_types.hpp"

namespace ivi {

struct PersistedConfig {
    int schemaVersion = 3;
    std::vector<std::string> pairedDevices;
    std::vector<std::string> destinationHistory;
    std::string clockIso = "2026-01-01T00:00:00Z";
    std::vector<std::string> radioPresets;
};

class ConfigStore {
public:
    ConfigStore(Mode mode, Logger& logger);

    void saveFlash(const PersistedConfig& cfg);
    void updateVolatileCache(uint64_t tsMs, const std::string& clockIso,
                             const std::vector<std::string>& presets);
    void onLowVoltageWarning(uint64_t tsMs);
    PersistedConfig loadOnColdBoot(uint64_t tsMs, int expectedVersion);

    const PersistedConfig& flashData() const { return flash_; }
    bool dirtyCache() const { return dirty_; }

private:
    Mode mode_;
    Logger& logger_;
    PersistedConfig flash_{};
    PersistedConfig volatileCache_{};
    bool dirty_ = false;
};

enum class OtaBootState {
    NormalBoot,
    RolledBack,
    BootFailure,
};

class OtaManager {
public:
    OtaManager(Mode mode, Logger& logger, GlobalStore& store, ConfigStore& storeCfg);

    void startUpdate(uint64_t tsMs, const std::string& targetVersion);
    void onPowerCutDuringApply(uint64_t tsMs);
    OtaBootState rebootAfterUpdate(uint64_t tsMs);
    void completeUpdate(uint64_t tsMs, int newConfigSchemaVersion);

    const std::string& activeVersion() const { return activeVersion_; }
    bool rollbackExecuted() const { return rolledBack_; }

private:
    Mode mode_;
    Logger& logger_;
    GlobalStore& store_;
    ConfigStore& config_;
    std::string activeVersion_ = "v2.1.0";
    std::string pendingVersion_;
    bool partitionCorrupted_ = false;
    bool rolledBack_ = false;
};

}  // namespace ivi
