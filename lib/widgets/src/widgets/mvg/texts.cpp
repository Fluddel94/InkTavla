#include "widgets/mvg/texts.h"

namespace widgets::mvg {

const char* label(ui::Language language, Label id) {
  const bool de = language == ui::Language::kGerman;
  switch (id) {
    case Label::kNow:
      return de ? "jetzt" : "now";
    case Label::kNoDepartures:
      return de ? "Keine Abfahrten" : "No departures";
    case Label::kStationMissing:
      return de ? "Haltestelle fehlt" : "Station missing";
  }
  return "";
}

}  // namespace widgets::mvg
