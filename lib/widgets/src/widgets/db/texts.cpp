#include "widgets/db/texts.h"

namespace widgets::db {

const char* label(ui::Language language, Label id) {
  const bool de = language == ui::Language::kGerman;
  switch (id) {
    case Label::kNoDepartures:
      return de ? "Keine Abfahrten" : "No departures";
    case Label::kStationMissing:
      return de ? "Bahnhof fehlt" : "Station missing";
    case Label::kAccessMissing:
      return de ? "Zugang fehlt" : "Access missing";
    case Label::kTrainsMissing:
      return de ? "Keine Zugart gewählt" : "No kind of train chosen";
    case Label::kCheckAccess:
      return de ? "Zugang prüfen" : "Check the access";
    case Label::kQuota:
      return de ? "Zu viele Anfragen" : "Too many requests";
    case Label::kCheckStation:
      return de ? "Bahnhof prüfen" : "Check the station";
    case Label::kLongDistance:
      return de ? "Fernverkehr" : "Long-distance";
    case Label::kRegional:
      return de ? "Regionalverkehr" : "Regional";
    case Label::kPlatform:
      return de ? "Gl." : "Pl.";
  }
  return "";
}

}  // namespace widgets::db
