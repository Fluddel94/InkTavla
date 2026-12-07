#pragma once

// Texts (labels) of the departures widget on the display, German and English.

#include "ui/i18n.h"

namespace widgets::mvg {

enum class Label {
  kNow,             // departure in this minute
  kNoDepartures,    // empty departure list
  kStationMissing,  // MVG widget without a station
};

const char* label(ui::Language language, Label id);

}  // namespace widgets::mvg
