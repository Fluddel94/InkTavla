#include "widgets/route/texts.h"

namespace widgets::route {

const char* label(ui::Language language, Label id) {
  const bool de = language == ui::Language::kGerman;
  switch (id) {
    case Label::kTitleDefault:
      return de ? "Arbeit" : "Work";
    case Label::kAlternatives:
      return de ? "Alternativen" : "Alternatives";
    case Label::kJam:
      return de ? "Stau:" : "Jam:";
    case Label::kArrival:
      return de ? "an" : "arr.";
    case Label::kNoTraffic:
      return de ? "ohne Verkehr" : "no traffic";
    case Label::kNextUpdate:
      return de ? "Nächste Abfrage" : "Next update";
    case Label::kWindow:
      return de ? "Zeitfenster" : "Time window";
    case Label::kKeyMissing:
      return de ? "TomTom-Schlüssel fehlt" : "TomTom key missing";
    case Label::kCheckKey:
      return de ? "TomTom-Schlüssel prüfen" : "Check the TomTom key";
    case Label::kQuota:
      return de ? "TomTom-Kontingent aufgebraucht" : "TomTom quota used up";
    case Label::kPlacesMissing:
      return de ? "Start und Ziel fehlen" : "Start and goal missing";
    case Label::kNoRoute:
      return de ? "Keine Route gefunden" : "No route found";
    case Label::kSideEast:
      return de ? "Ost" : "East";
    case Label::kSideNorth:
      return de ? "Nord" : "North";
    case Label::kSideWest:
      return de ? "West" : "West";
    case Label::kSideSouth:
      return de ? "Süd" : "South";
  }
  return "";
}

}  // namespace widgets::route
