#include "widgets/calendar/texts.h"

namespace widgets::calendar {

const char* label(ui::Language language, Label id) {
  const bool de = language == ui::Language::kGerman;
  switch (id) {
    case Label::kToday:
      return de ? "Heute" : "Today";
    case Label::kTomorrow:
      return de ? "Morgen" : "Tomorrow";
    case Label::kNoEvents:
      return de ? "Keine Termine" : "No events";
    case Label::kRunning:
      return de ? "läuft" : "now";
    case Label::kUntil:
      return de ? "bis" : "until";
    case Label::kUntilToday:
      return de ? "bis heute" : "until today";
    case Label::kIn:
      return "in";
    case Label::kHoursUnit:
      return "h";
    case Label::kWeekShort:
      return de ? "KW" : "Wk";
    case Label::kAddressMissing:
      return de ? "Kalender-Adresse fehlt" : "Calendar address missing";
    case Label::kCheckAddress:
      return de ? "Kalender-Adresse prüfen" : "Check the calendar address";
    case Label::kUnreachable:
      return de ? "Kalender nicht erreichbar" : "Calendar not reachable";
  }
  return "";
}

std::string moreEvents(ui::Language language, int count) {
  const bool one = count == 1;
  std::string out = "+ " + std::to_string(count) + " ";
  if (language == ui::Language::kGerman) {
    out += one ? "weiterer Termin" : "weitere Termine";
  } else {
    out += one ? "more event" : "more events";
  }
  return out;
}

}  // namespace widgets::calendar
