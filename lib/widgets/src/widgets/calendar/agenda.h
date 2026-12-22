#pragma once

// From parsed events to what the column shows: the occurrences of the coming
// days (series expanded, exceptions and moved occurrences applied, zones
// resolved) and the agenda built from them for the current time.

#include <cstdint>
#include <string>
#include <vector>

#include "ui/i18n.h"
#include "widgets/calendar/config.h"
#include "widgets/calendar/parser.h"

namespace widgets::calendar {

struct Occurrence {
  int64_t start = 0;      // UTC; all-day events: local midnight of the first day
  int64_t end = 0;        // UTC, exclusive
  int64_t first_day = 0;  // local days since 1970 (device time zone)
  int64_t last_day = 0;   // inclusive
  bool all_day = false;
  Text summary;
  Text location;
};

using Occurrences = std::vector<Occurrence, core::PsramAllocator<Occurrence>>;

// Most occurrences kept for the window; beyond it the latest ones are left
// out (the last days of the window first).
inline constexpr size_t kMaxOccurrences = 200;

// Occurrences that touch the local days first_day..last_day, sorted by day,
// all-day events first, then by start time. truncated (if given) tells
// whether kMaxOccurrences was reached.
Occurrences expandEvents(const Parser& parser, int64_t first_day, int64_t last_day,
                         bool* truncated = nullptr);

// --- Agenda ------------------------------------------------------------------

struct Entry {
  enum class Kind { kTimed, kAllDay, kNone };
  Kind kind = Kind::kTimed;
  std::string time;      // kTimed: "08:30"
  std::string end;       // kTimed: "09:15" if it ends the same day, else ""
  std::string title;     // kNone: "Keine Termine"
  std::string until;     // the end of an event of several days: "bis Fr", "bis 31.10.",
                         // on its last day "bis heute" or "bis 12:00"; else ""
  std::string location;  // "" if none
  std::string note;      // right edge: "in 48 min", "läuft"
  bool next = false;     // the next event of today (no longer drawn in bold)
  bool past = false;     // an event of today that is over (stays until midnight)
  // kAllDay: an event of today that began on an earlier day; the band does
  // not name it again every day.
  bool continues = false;
};

struct AgendaDay {
  int64_t day = 0;  // local days since 1970
  std::vector<Entry> entries;
};

// The countdown switches from minutes to hours from this many minutes on.
inline constexpr int kCountdownMinutes = 60;

// Agenda for the current time: today and the following display.days - 1
// days; today and tomorrow always (with a kNone entry if empty), the other
// days only if they have events. An event of several days is listed once,
// with its end: today if it is already running, else on its first day.
// Events of today that are over stay until the day changes (marked past)
// unless display.past is false. Without display.all_day all-day events and
// running events that began on an earlier day are left out; events whose
// title contains a word of display.exclude too.
std::vector<AgendaDay> buildAgenda(const Occurrences& occurrences, int64_t now_s,
                                   ui::Language language, const DisplayConfig& display = {});

// Local day (since 1970) of an instant in the device's time zone.
int64_t localDay(int64_t utc);

}  // namespace widgets::calendar
