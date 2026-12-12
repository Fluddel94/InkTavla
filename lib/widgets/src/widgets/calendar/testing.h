#pragma once

// What the tests need to know about this widget (included by the tests only,
// not part of the firmware).

#include <cstdio>
#include <string>

#include "core/fetch_checkpoint.h"
#include "core/time.h"
#include "widgets/calendar/config.h"
#include "widgets/calendar/parser.h"
#include "widgets/calendar/widget.h"

namespace widgets::calendar::testing {

// Answers with *body instead of the network.
class Replay : public Source {
 public:
  const std::string* body = nullptr;
  bool configured() const override { return true; }
  bool fetchCalendar(Parser& parser) override {
    parser.feed(*body);
    core::fetchCheckpoint();  // like the body reader at the last block
    return true;
  }
};

// 3000 events of the next days (some all day, some repeating) with very long
// titles and places.
inline std::string largeResponse(int64_t now_s) {
  const std::string long_text(300, 'W');
  std::string out = "BEGIN:VCALENDAR\r\nVERSION:2.0\r\n";
  for (int i = 0; i < 3000; i++) {
    core::LocalTime t;
    core::toLocalTime(now_s + (i % 200) * 3600, t);
    char start[32];
    std::snprintf(start, sizeof(start), "%04d%02d%02dT%02d%02d00", t.year, t.month, t.day, t.hour,
                  t.minute);
    out += "BEGIN:VEVENT\r\nUID:" + std::to_string(i) + "\r\n";
    if (i % 5 == 0) {
      out += "DTSTART;VALUE=DATE:" + std::string(start, 8) + "\r\n";
    } else {
      out += std::string("DTSTART:") + start + "\r\n";
    }
    if (i % 7 == 0) out += "RRULE:FREQ=DAILY;COUNT=1000\r\n";
    out += "SUMMARY:" + long_text + " " + long_text + "\r\nLOCATION:" + long_text +
           "\r\nEND:VEVENT\r\n";
  }
  return out + "END:VCALENDAR\r\n";
}

// For test_widget_settings: reads the section and puts the value kept for a
// field of widget.json into out (lists: their length); false for a field not
// listed here.
inline bool readSetting(JsonObjectConst section, const std::string& key, JsonVariant out,
                        core::ConfigIssues& issues) {
  const Config c = parseConfig(section, issues);
  if (key == "days") return out.set(c.display.days);
  if (key == "all_day") return out.set(c.display.all_day);
  if (key == "past") return out.set(c.display.past);
  if (key == "location") return out.set(c.display.location);
  if (key == "more") return out.set(c.display.more);
  if (key == "wrap") return out.set(c.display.wrap);
  if (key == "exclude") return out.set(c.display.exclude.size());
  if (key == "refresh_minutes") return out.set(c.calendar.refresh_minutes);
  return key.empty();
}

}  // namespace widgets::calendar::testing
