#include "ivi_head_unit.hpp"

namespace ivi {

IviHeadUnit::IviHeadUnit(Mode mode, std::ostream* logSink)
    : mode_(mode),
      logger_(logSink),
      store_(),
      vehicle_(mode, logger_, store_),
      audio_(mode, logger_),
      phone_(mode, logger_, store_, audio_),
      media_(mode, logger_),
      navi_(mode, logger_, audio_),
      voice_(mode, logger_, store_),
      hmi_(mode, logger_, store_),
      display_(mode, logger_),
      overlay_(mode, logger_),
      config_(mode, logger_),
      ota_(mode, logger_, store_, config_),
      profiles_(mode, logger_, store_),
      phoneLink_(mode, logger_) {}

}  // namespace ivi
