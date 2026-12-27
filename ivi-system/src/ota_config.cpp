#include "ota_config.hpp"

namespace ivi {

ConfigStore::ConfigStore(Mode mode, Logger& logger)
    : mode_(mode), logger_(logger) {}

void ConfigStore::saveFlash(const PersistedConfig& cfg) {
    flash_ = cfg;
    volatileCache_ = cfg;
    dirty_ = false;
}

void ConfigStore::updateVolatileCache(uint64_t tsMs, const std::string& clockIso,
                                      const std::vector<std::string>& presets) {
    volatileCache_.clockIso = clockIso;
    volatileCache_.radioPresets = presets;
    dirty_ = true;
    logger_.log(tsMs, LogLevel::Debug, "ConfigStore", "cache_updated",
                "clock=" + clockIso + " presets=" + std::to_string(presets.size()));
}

void ConfigStore::onLowVoltageWarning(uint64_t tsMs) {
    if (!dirty_) return;
    if (mode_ == Mode::Baseline) {
        // 票22相当: 低電圧リセット時の即時退避なし
        logger_.log(tsMs, LogLevel::Warn, "ConfigStore", "low_voltage_no_flush", "");
        return;
    }
    // Guarded: 低電圧検知時に時計・ラジオプリセットを即時フラッシュ退避
    flash_.clockIso = volatileCache_.clockIso;
    flash_.radioPresets = volatileCache_.radioPresets;
    dirty_ = false;
    logger_.log(tsMs, LogLevel::Info, "ConfigStore", "low_voltage_flushed",
                "clock=" + flash_.clockIso);
}

PersistedConfig ConfigStore::loadOnColdBoot(uint64_t tsMs, int expectedVersion) {
    dirty_ = false;
    if (flash_.schemaVersion != expectedVersion) {
        if (mode_ == Mode::Baseline) {
            // 票09相当: バージョン不一致時の移行処理がなく初期化
            logger_.log(tsMs, LogLevel::Warn, "ConfigStore", "schema_mismatch_reset",
                        "stored=" + std::to_string(flash_.schemaVersion) +
                            " expected=" + std::to_string(expectedVersion));
            PersistedConfig blank{};
            blank.schemaVersion = expectedVersion;
            flash_ = blank;
            volatileCache_ = blank;
            return flash_;
        }
        // Guarded: 旧形式からデータ項目を保持しつつ移行
        logger_.log(tsMs, LogLevel::Info, "ConfigStore", "schema_migrated",
                    "from=" + std::to_string(flash_.schemaVersion) +
                        " to=" + std::to_string(expectedVersion));
        flash_.schemaVersion = expectedVersion;
    }
    volatileCache_ = flash_;
    logger_.log(tsMs, LogLevel::Info, "ConfigStore", "cold_boot_loaded",
                "devices=" + std::to_string(flash_.pairedDevices.size()) +
                    " presets=" + std::to_string(flash_.radioPresets.size()));
    return flash_;
}

OtaManager::OtaManager(Mode mode, Logger& logger, GlobalStore& store, ConfigStore& storeCfg)
    : mode_(mode), logger_(logger), store_(store), config_(storeCfg) {}

void OtaManager::startUpdate(uint64_t tsMs, const std::string& targetVersion) {
    pendingVersion_ = targetVersion;
    store_.otaInProgress = true;
    partitionCorrupted_ = false;
    rolledBack_ = false;
    logger_.log(tsMs, LogLevel::Info, "OtaManager", "ota_started", "target=" + targetVersion);
}

void OtaManager::onPowerCutDuringApply(uint64_t tsMs) {
    if (!store_.otaInProgress) return;
    partitionCorrupted_ = true;
    store_.otaInProgress = false;
    logger_.log(tsMs, LogLevel::Error, "OtaManager", "ota_power_cut",
                "pending=" + pendingVersion_);
}

OtaBootState OtaManager::rebootAfterUpdate(uint64_t tsMs) {
    if (!partitionCorrupted_) {
        logger_.log(tsMs, LogLevel::Info, "OtaManager", "boot_normal",
                    "version=" + activeVersion_);
        return OtaBootState::NormalBoot;
    }
    if (mode_ == Mode::Baseline) {
        // 票20相当: ロールバック手順・整合検証がなく起動不能
        logger_.log(tsMs, LogLevel::Error, "OtaManager", "boot_failed_no_rollback",
                    "pending=" + pendingVersion_);
        return OtaBootState::BootFailure;
    }
    // Guarded: 整合検証失敗を検知し旧スロットへロールバック
    partitionCorrupted_ = false;
    pendingVersion_.clear();
    rolledBack_ = true;
    logger_.log(tsMs, LogLevel::Warn, "OtaManager", "boot_rolled_back",
                "version=" + activeVersion_);
    return OtaBootState::RolledBack;
}

void OtaManager::completeUpdate(uint64_t tsMs, int newConfigSchemaVersion) {
    if (!store_.otaInProgress || partitionCorrupted_) return;
    activeVersion_ = pendingVersion_;
    pendingVersion_.clear();
    store_.otaInProgress = false;
    config_.loadOnColdBoot(tsMs, newConfigSchemaVersion);
    logger_.log(tsMs, LogLevel::Info, "OtaManager", "ota_completed",
                "version=" + activeVersion_);
}

}  // namespace ivi
