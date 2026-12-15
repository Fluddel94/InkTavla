#pragma once

// Texts of the DB departures widget on the display, German and English.

#include "ui/i18n.h"

namespace widgets::db {

enum class Label {
  kNoDepartures,    // empty list or section
  kStationMissing,  // no EVA number
  kAccessMissing,   // no client ID or no API key
  kTrainsMissing,   // all kinds of trains switched off
  kCheckAccess,     // 401/403
  kQuota,           // 429
  kCheckStation,    // 400
  kLongDistance,    // section title
  kRegional,        // section title
  kPlatform,        // "Gl." before the platform
};

const char* label(ui::Language language, Label id);

}  // namespace widgets::db
