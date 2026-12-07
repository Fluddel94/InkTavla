#pragma once

// Texts (labels) of the drive time widget on the display, German and English.

#include "ui/i18n.h"

namespace widgets::route {

enum class Label {
  kTitleDefault,   // column title without an own name: "Arbeit"
  kAlternatives,   // heading of the other routes: "Alternativen"
  kJam,            // jam within the travel time: "Stau:" (+ " 6min")
  kArrival,        // before the arrival time: "an"
  kNoTraffic,      // outside the window, travel time with free roads: "ohne Verkehr"
  kNextUpdate,     // outside the window: "Nächste Abfrage"
  kWindow,         // heading outside the window: "Zeitfenster"
  kKeyMissing,     // no TomTom key
  kCheckKey,       // key rejected
  kQuota,          // TomTom requests used up
  kPlacesMissing,  // start or goal missing
  kNoRoute,        // TomTom found no route
  kSideEast,       // side of a route: "Ost"
  kSideNorth,
  kSideWest,
  kSideSouth,
};

const char* label(ui::Language language, Label id);

}  // namespace widgets::route
