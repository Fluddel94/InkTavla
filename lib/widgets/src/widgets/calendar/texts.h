#pragma once

// Texts (labels) of the calendar widget on the display, German and English.

#include <string>

#include "ui/i18n.h"

namespace widgets::calendar {

enum class Label {
  kToday,           // agenda: "Heute"
  kTomorrow,        // agenda: "Morgen"
  kAllDay,          // after an all-day event: "ganztägig"
  kNoEvents,        // a day without events
  kRunning,         // an event that has started: "läuft"
  kUntil,           // end of a multi-day event: "bis Fr"
  kIn,              // countdown: "in 48 min"
  kHoursUnit,       // after a number of hours: "in 2 h"
  kWeekShort,       // week number in the column title: "KW 43"
  kAddressMissing,  // calendar widget without an iCal address
  kCheckAddress,    // the server rejected the iCal address or sent no iCal file
  kUnreachable,     // the calendar server could not be reached
};

const char* label(ui::Language language, Label id);

// Hint below a list of events that did not all fit: "+ 2 weitere Termine" /
// "+ 2 more events" (singular for 1).
std::string moreEvents(ui::Language language, int count);

}  // namespace widgets::calendar
