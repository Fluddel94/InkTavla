#include "widgets/weather/texts.h"

namespace widgets::weather {

const char* label(ui::Language language, Label id) {
  const bool de = language == ui::Language::kGerman;
  switch (id) {
    case Label::kLocationMissing:
      return de ? "Standort fehlt" : "Location missing";
  }
  return "";
}

}  // namespace widgets::weather
